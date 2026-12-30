#include "viewer.h"
#include "task_pool.h"
#include "command.h"
#include "filelist.h"
#include "i18n.h"
#include "statusbar.h"
#include "decoder.h"
#include "orientation.h"
#include "nav.h"
#include "view_scale.h"
#include "gif_blit.h"
#include "cache.h"
#include "stream_cache.h"
#include "utils.h"
#include "file_utils.h"
#include "media.h"
#include "window.h"
#include "viewer_toolbar.h"
#include "archive.h"
#include "prefetch.h"
#include "settings.h"
#include "sharp_region.h"
#include "path_info.h"
#include "click_zones.h"
#include "page_gauge.h"
#include "touch_math.h"
#include "apng.h"
#include "image_extra.h"
#include "correction_view.h"
#include "correction_dialog.h"
#include "upscale.h"
#include <unordered_set>
#include <list>
#include <mutex>
#include <atomic>
#include <dwrite.h>
#include <webp/decode.h>
#include <webp/demux.h>

// 型安全なWebPAnimDecoderアクセサ（AnimState用）
static WebPAnimDecoder* GetWebPDecoder(AnimState& a) { return static_cast<WebPAnimDecoder*>(a.webpDecoder); }
static void DeleteWebPDecoder(AnimState& a) {
    if (a.webpDecoder) { WebPAnimDecoderDelete(static_cast<WebPAnimDecoder*>(a.webpDecoder)); a.webpDecoder = nullptr; }
}

// AnimState::Reset の実装
void AnimStateReset(AnimState& a) {
    if (a.webpDecoder) DeleteWebPDecoder(a);
    a.webpFileData.clear();
    a.webpFileData.shrink_to_fit();
    a.webpCanvasW = a.webpCanvasH = 0;
    a.webpPrevTimestamp = 0;
    a.gifDecoder.Reset();
    a.gifCanvas.Reset();
    a.gifPrevCanvas.Reset();
    a.gifData.reset();
    a.gifCanvasW = a.gifCanvasH = 0;
    a.gifFrameCount = a.gifCurrentFrame = 0;
    a.apng.reset();
    a.apngCanvas.clear(); a.apngCanvas.shrink_to_fit();
    a.apngPrev.clear(); a.apngPrev.shrink_to_fit();
    a.apngFrame = 0;
    a.type = AnimState::None;
    a.nextDelay = 100;
    a.elapsed = 0;
}

static bool LoadBitmapCached(const std::wstring& path, ComPtr<ID2D1Bitmap>& out);
static bool GetImageSize(const std::wstring& path, UINT& w, UINT& h, bool cacheOnly, UINT* outFrameCount);
static std::atomic<int> g_asyncDecodeGeneration{0};
static constexpr UINT_PTR kAnimTimerId = 42;
static bool GifDecodeNextFrame(AnimState& anim, ComPtr<ID2D1Bitmap>& outBmp, int& outDelay);
static bool WebPDecodeNextFrame(AnimState& anim, ComPtr<ID2D1Bitmap>& outBmp, int& outDelay);
static bool ApngDecodeNextFrame(AnimState& anim, ComPtr<ID2D1Bitmap>& outBmp, int& outDelay);

static IWICImagingFactory* GetAsyncWicFactory();
static void AlignToReadingStart(D2D1_SIZE_F view, float w, float h);
static D2D1_SIZE_F PageAreaSize(ID2D1RenderTarget* rt); // 画像に使える範囲（常に出しているページゲージの帯を除く）

// === PDF の拡大時の描き直し ===
// PDF のページは画面の高さで描いているので、拡大すると引き伸ばされてぼやける。
// 拡大している時だけ、見えている部分をその倍率で描き直し、ページの上に重ねる
static constexpr UINT_PTR kSharpTimerId = 43;
static constexpr UINT kSharpDelayMs = 150; // ズーム・スクロールが落ち着くまで待つ
constexpr UINT WM_SHARP_DONE = WM_APP + 70;
constexpr UINT WM_REFINE_DONE = WM_APP + 15; // 速く読んだページの差し替え
struct RefineDoneMsg;
static void OnRefineDone(HWND hwnd, RefineDoneMsg* m);

struct SharpOverlay { ComPtr<ID2D1Bitmap> base, bmp; SharpRect rect; unsigned outW = 0; };
struct SharpLayout { ID2D1Bitmap* base = nullptr; D2D1_RECT_F dest{}; int rotation = 0; D2D1_POINT_2F center{}; };
struct SharpJob { std::wstring pdf, entry; SharpRect rect; unsigned outW, outH; int serial; HWND hwnd; };
struct SharpDoneMsg { IWICBitmap* wic; int serial; };

static SharpOverlay g_sharp[2];          // 重ねる絵（ページの絵ごと）
static SharpLayout g_sharpLayout[2];      // 直前の描画での、ページの位置
static int g_sharpLayoutCount = 0;
static struct {
    ComPtr<ID2D1Bitmap> base; SharpRect rect; unsigned outW = 0; bool busy = false;
} g_sharpPending;                         // 描き直し中（1つずつ）
static int g_sharpSerial = 0;             // 古い結果を捨てる
static ComPtr<ID2D1Bitmap> g_sharpSkip[2]; // PDF でない、または描けなかったページの絵

static bool IsShownBitmap(ID2D1Bitmap* b)
{
    return b && (b == g_app.viewer.bitmap.Get() || (g_app.viewer.isSpreadActive && b == g_app.viewer.bitmap2.Get()));
}

static void SharpReset()
{
    for (auto& o : g_sharp) o = SharpOverlay{};
    for (auto& s : g_sharpSkip) s.Reset();
    g_sharpPending.base.Reset();
    g_sharpPending.busy = false;
    ++g_sharpSerial;
    g_sharpLayoutCount = 0;
}

// 元の 1 画素が、画面の何画素になっているか
static float PagePixelScale(ID2D1DeviceContext* rt, ID2D1Bitmap* base, const D2D1_RECT_F& dest)
{
    float dpiX = 96, dpiY = 96;
    rt->GetDpi(&dpiX, &dpiY);
    const float w = base->GetSize().width;
    return w > 0 ? (dest.right - dest.left) * dpiX / 96.0f / w : 0;
}

// ページの絵を描いた直後に呼ぶ（回転の変換はかかったまま）。位置を覚え、描き直した絵があれば重ねる
static void SharpDrawOver(ID2D1DeviceContext* rt, ID2D1Bitmap* base, const D2D1_RECT_F& dest, int rotation, D2D1_POINT_2F center)
{
    if (!base || g_sharpLayoutCount >= 2) return;
    g_sharpLayout[g_sharpLayoutCount++] = { base, dest, rotation, center };
    if (ID2D1Bitmap* fine = UpscaleFind(base, PagePixelScale(rt, base, dest))) // AI で高画質にした絵
        rt->DrawBitmap(fine, &dest, 1.0f, D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC, nullptr);
    for (auto& o : g_sharp)
    {
        if (o.base.Get() != base || !o.bmp) continue;
        const float W = dest.right - dest.left, H = dest.bottom - dest.top;
        const D2D1_RECT_F r = D2D1::RectF(dest.left + o.rect.x * W, dest.top + o.rect.y * H,
                                          dest.left + (o.rect.x + o.rect.w) * W, dest.top + (o.rect.y + o.rect.h) * H);
        rt->DrawBitmap(o.bmp.Get(), &r, 1.0f, D2D1_INTERPOLATION_MODE_LINEAR, nullptr);
    }
}

static bool SharpComputeNeed(const SharpLayout& l, SharpNeed& need)
{
    if (!g_app.viewer.deviceContext) return false;
    float dpiX = 96, dpiY = 96;
    g_app.viewer.deviceContext->GetDpi(&dpiX, &dpiY);
    const D2D1_SIZE_F view = PageAreaSize(g_app.viewer.deviceContext.Get());
    const D2D1_SIZE_U px = l.base->GetPixelSize();
    need = ComputeSharpNeed(l.dest.left, l.dest.top, l.dest.right, l.dest.bottom, view.width, view.height,
                            l.rotation, l.center.x, l.center.y, dpiX / 96.0f, px.width);
    return need.need;
}

static SharpOverlay* SharpFind(ID2D1Bitmap* base)
{
    for (auto& o : g_sharp) if (o.base.Get() == base) return &o;
    return nullptr;
}

static bool SharpSkipped(ID2D1Bitmap* base)
{
    for (auto& s : g_sharpSkip) if (s.Get() == base) return true;
    return false;
}

// 描画の後: 要らなくなった重ね絵を捨て、描き直しが要るなら少し待ってから要求する
static void SharpAfterPaint(HWND hwnd)
{
    for (auto& o : g_sharp) if (o.base && !IsShownBitmap(o.base.Get())) o = SharpOverlay{};
    for (auto& s : g_sharpSkip) if (s && !IsShownBitmap(s.Get())) s.Reset();
    bool want = false;
    for (int i = 0; i < g_sharpLayoutCount; i++)
    {
        const SharpLayout& l = g_sharpLayout[i];
        if (!IsShownBitmap(l.base) || SharpSkipped(l.base)) continue;
        SharpNeed need;
        SharpOverlay* o = SharpFind(l.base);
        if (!SharpComputeNeed(l, need)) { if (o) *o = SharpOverlay{}; continue; } // 拡大をやめた
        if (o && o->bmp && SharpCovers(o->rect, o->outW, need.rect, need.outW)) continue;
        want = true;
    }
    if (want) SetTimer(hwnd, kSharpTimerId, kSharpDelayMs, nullptr); // 動いている間は延び続ける
}

static void SharpWork(void* ctx)
{
    std::unique_ptr<SharpJob> job(static_cast<SharpJob*>(ctx));
    IWICBitmap* wic = nullptr;
    std::vector<BYTE> bytes;
    if (RenderPdfRegion(job->pdf, job->entry, job->rect.x, job->rect.y, job->rect.w, job->rect.h,
                        job->outW, job->outH, bytes))
    {
        ComPtr<IWICBitmap> w;
        IWICImagingFactory* factory = GetAsyncWicFactory();
        if (factory && SUCCEEDED(DecodeMemoryToWicBitmap(bytes.data(), bytes.size(), factory, w.GetAddressOf())))
            wic = w.Detach();
    }
    auto* msg = new SharpDoneMsg{ wic, job->serial };
    if (!PostMessageW(job->hwnd, WM_SHARP_DONE, 0, (LPARAM)msg)) { if (wic) wic->Release(); delete msg; }
}

static void SharpRequest(HWND hwnd)
{
    if (g_sharpPending.busy) return; // 終わったら描画からもう一度ここへ来る
    for (int i = 0; i < g_sharpLayoutCount; i++)
    {
        const SharpLayout& l = g_sharpLayout[i];
        if (!IsShownBitmap(l.base) || SharpSkipped(l.base)) continue;
        SharpNeed need;
        if (!SharpComputeNeed(l, need)) continue;
        SharpOverlay* o = SharpFind(l.base);
        if (o && o->bmp && SharpCovers(o->rect, o->outW, need.rect, need.outW)) continue;

        // その絵のパス（キャッシュに入れた時の鍵）が PDF のページか
        std::wstring pdf, entry;
        const std::wstring key = CacheFindKey(l.base);
        if (key.empty() || !SplitArchivePath(key, pdf, entry) || _wcsicmp(PathFindExtensionW(pdf.c_str()), L".pdf") != 0)
        {
            for (auto& s : g_sharpSkip) if (!s || !IsShownBitmap(s.Get())) { s = l.base; break; }
            continue;
        }
        auto* job = new SharpJob{ pdf, entry, need.rect, need.outW, need.outH, ++g_sharpSerial, hwnd };
        g_sharpPending.base = l.base;
        g_sharpPending.rect = need.rect;
        g_sharpPending.outW = need.outW;
        g_sharpPending.busy = true;
        if (!TaskSubmit(SharpWork, job)) { delete job; g_sharpPending.busy = false; g_sharpPending.base.Reset(); }
        return;
    }
}

static void SharpOnDone(HWND hwnd, IWICBitmap* wic, int serial)
{
    if (serial != g_sharpSerial || !g_sharpPending.busy) return; // 古い要求
    g_sharpPending.busy = false;
    ComPtr<ID2D1Bitmap> base = std::move(g_sharpPending.base);
    InvalidateRect(hwnd, nullptr, FALSE); // 描画から、次に要るものをまた調べる
    if (!base || !IsShownBitmap(base.Get())) return; // ページが変わった
    ComPtr<ID2D1Bitmap> bmp;
    if (!wic || !g_app.viewer.deviceContext ||
        FAILED(WicBitmapToD2D(wic, g_app.viewer.deviceContext.Get(), bmp.GetAddressOf())))
    {
        for (auto& s : g_sharpSkip) if (!s || !IsShownBitmap(s.Get())) { s = base; break; } // 繰り返さない
        return;
    }
    SharpOverlay* o = SharpFind(base.Get());
    if (!o) o = &g_sharp[base.Get() == g_app.viewer.bitmap.Get() ? 0 : 1];
    *o = SharpOverlay{ base, bmp, g_sharpPending.rect, g_sharpPending.outW };
}

static HRESULT CreateViewerRenderTarget(HWND hwnd)
{
    auto& dc = g_app.viewer.deviceContext;
    if (!dc) return E_FAIL;

    // 古いリソースを解放
    dc->SetTarget(nullptr);
    g_app.viewer.backBuffer.Reset();
    g_app.viewer.swapChain.Reset();

    RECT rc;
    GetClientRect(hwnd, &rc);
    UINT width = std::max(1L, rc.right - rc.left);
    UINT height = std::max(1L, rc.bottom - rc.top);

    // DXGIファクトリ取得
    ComPtr<IDXGIDevice> dxgiDevice;
    HRESULT hr = g_app.viewer.d3dDevice.As(&dxgiDevice);
    if (FAILED(hr)) return E_FAIL;
    ComPtr<IDXGIAdapter> adapter;
    hr = dxgiDevice->GetAdapter(adapter.GetAddressOf());
    if (FAILED(hr)) return E_FAIL;
    ComPtr<IDXGIFactory2> dxgiFactory;
    hr = adapter->GetParent(IID_PPV_ARGS(dxgiFactory.GetAddressOf()));
    if (FAILED(hr)) return E_FAIL;

    // スワップチェーン作成
    DXGI_SWAP_CHAIN_DESC1 desc = {};
    desc.Width = width;
    desc.Height = height;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;

    hr = dxgiFactory->CreateSwapChainForHwnd(
        g_app.viewer.d3dDevice.Get(), hwnd, &desc,
        nullptr, nullptr, g_app.viewer.swapChain.GetAddressOf());
    if (FAILED(hr)) return hr;

    // バックバッファ取得 → D2Dターゲット設定
    ComPtr<IDXGISurface> surface;
    hr = g_app.viewer.swapChain->GetBuffer(0, IID_PPV_ARGS(surface.GetAddressOf()));
    if (FAILED(hr)) return hr;

    D2D1_BITMAP_PROPERTIES1 bmpProps = {};
    bmpProps.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM;
    bmpProps.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED;
    bmpProps.bitmapOptions = D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW;
    float dpiX, dpiY;
    dc->GetDpi(&dpiX, &dpiY);
    bmpProps.dpiX = dpiX;
    bmpProps.dpiY = dpiY;

    hr = dc->CreateBitmapFromDxgiSurface(surface.Get(), &bmpProps,
                                          g_app.viewer.backBuffer.GetAddressOf());
    if (FAILED(hr)) return hr;

    dc->SetTarget(g_app.viewer.backBuffer.Get());
    return S_OK;
}

// 「ウィンドウに合わせる」で小さい画像を拡大するか
static bool IsAutoEnlarge()
{
    return g_app.viewer.scaleMode == FitWindow && GetCachedSettings().enlargeSmallImages;
}

static float CalcBaseScale(D2D1_SIZE_F rtSize, D2D1_SIZE_F bmpSize)
{
    switch (g_app.viewer.scaleMode)
    {
    case FitWindow:
    {
        float s = std::min(rtSize.width / bmpSize.width, rtSize.height / bmpSize.height);
        return LimitFitScale(s, IsAutoEnlarge());
    }
    case FitWidth:
        return rtSize.width / bmpSize.width;
    case FitHeight:
        return rtSize.height / bmpSize.height;
    case Original:
        return 1.0f;
    }
    return 1.0f;
}

// 単独ページ描画
static void PaintSingle(ID2D1DeviceContext* rt)
{
    if (!g_app.viewer.bitmap) return;

    const D2D1_SIZE_F rtSize = PageAreaSize(rt);
    const D2D1_SIZE_F bmpSize = g_app.viewer.bitmap->GetSize(); // デコード時に縮小していても、元の大きさ

    // 回転90/270度時は幅高さを入れ替えてスケール計算
    bool rotated = (g_app.viewer.rotation == 90 || g_app.viewer.rotation == 270);
    D2D1_SIZE_F logicalSize = rotated
        ? D2D1::SizeF(bmpSize.height, bmpSize.width)
        : bmpSize;

    float baseScale = CalcBaseScale(rtSize, logicalSize);
    float scale = baseScale * g_app.viewer.zoom;

    float drawW = logicalSize.width * scale;
    float drawH = logicalSize.height * scale;
    AlignToReadingStart(rtSize, drawW, drawH);
    float cx = rtSize.width / 2.0f + g_app.viewer.scrollX;
    float cy = rtSize.height / 2.0f + g_app.viewer.scrollY;

    auto interpMode = UseSharpPixels(scale, g_app.viewer.zoom, IsAutoEnlarge())
        ? D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR
        : D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC;

    // 回転変換
    if (g_app.viewer.rotation != 0)
    {
        rt->SetTransform(
            D2D1::Matrix3x2F::Rotation((float)g_app.viewer.rotation, D2D1::Point2F(cx, cy)));
    }

    // 回転後の描画矩形（回転前の座標系で原画像サイズ基準）
    float origDrawW = bmpSize.width * scale;
    float origDrawH = bmpSize.height * scale;
    float x = cx - origDrawW / 2.0f;
    float y = cy - origDrawH / 2.0f;

    D2D1_RECT_F destRect = D2D1::RectF(x, y, x + origDrawW, y + origDrawH);
    rt->DrawBitmap(g_app.viewer.bitmap.Get(), &destRect, 1.0f, interpMode, nullptr);
    SharpDrawOver(rt, g_app.viewer.bitmap.Get(), destRect, g_app.viewer.rotation, D2D1::Point2F(cx, cy));

    if (g_app.viewer.rotation != 0)
        rt->SetTransform(D2D1::Matrix3x2F::Identity());
}

// 見開き描画: 2枚を左右に隙間なく中央配置
static void PaintSpread(ID2D1DeviceContext* rt)
{
    if (!g_app.viewer.bitmap || !g_app.viewer.bitmap2) return;

    const D2D1_SIZE_F rtSize = PageAreaSize(rt);

    // 左右どちらのページか（RTL対応）
    ID2D1Bitmap* leftBmp = g_app.viewer.isRTL ? g_app.viewer.bitmap2.Get() : g_app.viewer.bitmap.Get();
    ID2D1Bitmap* rightBmp = g_app.viewer.isRTL ? g_app.viewer.bitmap.Get() : g_app.viewer.bitmap2.Get();
    const D2D1_SIZE_F leftSize = leftBmp->GetSize(); // デコード時に縮小していても、元の大きさ
    const D2D1_SIZE_F rightSize = rightBmp->GetSize();

    // 高さ基準でス���ール合わせ
    float scaleL, scaleR;
    SpreadPageScales((int)g_app.viewer.scaleMode, rtSize.width, rtSize.height,
                     leftSize.width, leftSize.height, rightSize.width, rightSize.height,
                     IsAutoEnlarge(), scaleL, scaleR);

    float drawLW = leftSize.width * scaleL;
    float drawLH = leftSize.height * scaleL;
    float drawRW = rightSize.width * scaleR;
    float drawRH = rightSize.height * scaleR;
    float totalW = drawLW + drawRW;

    // ズーム適用
    drawLW *= g_app.viewer.zoom; drawLH *= g_app.viewer.zoom;
    drawRW *= g_app.viewer.zoom; drawRH *= g_app.viewer.zoom;
    totalW *= g_app.viewer.zoom;
    AlignToReadingStart(rtSize, totalW, std::max(drawLH, drawRH));

    float startX = (rtSize.width - totalW) / 2.0f + g_app.viewer.scrollX;
    float maxDrawH = std::max(drawLH, drawRH);
    float baseY = (rtSize.height - maxDrawH) / 2.0f + g_app.viewer.scrollY;

    // 補間モード（スケールベースで切替、PaintSingleと統一）
    float maxScale = std::max(drawLW / leftSize.width, drawRW / rightSize.width);
    auto interpMode = UseSharpPixels(maxScale, g_app.viewer.zoom, IsAutoEnlarge())
        ? D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR
        : D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC;

    // 左ページ
    float ly = baseY + (maxDrawH - drawLH) / 2.0f;
    D2D1_RECT_F leftRect = D2D1::RectF(startX, ly, startX + drawLW, ly + drawLH);
    rt->DrawBitmap(leftBmp, &leftRect, 1.0f, interpMode, nullptr);
    SharpDrawOver(rt, leftBmp, leftRect, 0, D2D1::Point2F(0, 0));

    // 右ページ
    float rx = startX + drawLW;
    float ry = baseY + (maxDrawH - drawRH) / 2.0f;
    D2D1_RECT_F rightRect = D2D1::RectF(rx, ry, rx + drawRW, ry + drawRH);
    rt->DrawBitmap(rightBmp, &rightRect, 1.0f, interpMode, nullptr);
    SharpDrawOver(rt, rightBmp, rightRect, 0, D2D1::Point2F(0, 0));
}

// 見つからないファイルを、画面の中央に文字で知らせる（上に理由、下にパス。長いパスは折り返す）
static IDWriteFactory* ViewerDWrite()
{
    static ComPtr<IDWriteFactory> factory;
    if (!factory && FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown**>(factory.GetAddressOf())))) return nullptr;
    return factory.Get();
}

static void PaintMissing(ID2D1DeviceContext* rt, HWND hwnd)
{
    static ComPtr<IDWriteTextFormat> format;
    static UINT formatDpi = 0;

    IDWriteFactory* factory = ViewerDWrite();
    if (!factory) return;
    const UINT dpi = GetDpiForWindow(hwnd);
    const float unit = dpi / 96.0f; // 描く先の 1 は 1 ピクセル
    if (!format || formatDpi != dpi)
    {
        format.Reset();
        if (FAILED(factory->CreateTextFormat(L"Yu Gothic UI", nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL, 14.0f * unit, L"", format.GetAddressOf()))) return;
        format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        formatDpi = dpi;
    }

    const std::wstring title = I18nGet(L"status.notfound");
    const std::wstring text = title + L"\n\n" + g_app.viewer.missingPath;
    const D2D1_SIZE_F size = rt->GetSize();
    const float margin = std::min(32.0f * unit, size.width / 8);
    ComPtr<IDWriteTextLayout> layout;
    if (FAILED(factory->CreateTextLayout(text.c_str(), (UINT32)text.size(), format.Get(),
            std::max(1.0f, size.width - margin * 2), size.height, layout.GetAddressOf()))) return;
    layout->SetFontSize(18.0f * unit, { 0, (UINT32)title.size() });

    ComPtr<ID2D1SolidColorBrush> brush;
    if (FAILED(rt->CreateSolidColorBrush(D2D1::ColorF(0xB0B0B0), brush.GetAddressOf()))) return;
    rt->SetTransform(D2D1::Matrix3x2F::Identity());
    rt->DrawTextLayout(D2D1::Point2F(margin, 0), layout.Get(), brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
}

// === 画像の端のクリック（設定でオンの時） ===
// 端に乗っている間だけ、その辺に半透明の帯と矢印・文字を出す。押して離すとその操作（click_zones.h）
static ClickZone g_hoverZone = ClickZone::None; // 乗っている端（案内を出している所）
static ClickZone g_downZone = ClickZone::None;  // 左ボタンを押した端
static bool g_zoneTracking = false;             // WM_MOUSELEAVE を待っている（端・ページゲージ）

// === ページゲージ（設定 pageGauge、pageGaugeAlways） ===
// 下の帯にカーソルが入っている間だけ、画像の上に半透明で重ねる。押してドラッグし、離した所のページを開く（page_gauge.h）
// 「常に表示」では、窓の下に専用の細い帯を取り、画像は残りの範囲（PageAreaSize・PageAreaH）に描く
static bool g_gaugeHover = false;     // 帯に乗っている（出している）
static bool g_gaugeDragging = false;  // 左ボタンで動かしている
static int g_gaugeDragIndex = 0;      // 動かしている間のページ

// 常に出しているか。読み込み中・読めなかった画像でも帯は残す（ページをめくるたびに画像の大きさが変わらないように）
static bool PageGaugeAlways()
{
    return GetCachedSettings().pageGaugeAlways
        && !g_app.nav.isMediaMode && g_app.viewer.missingPath.empty()
        && g_app.nav.viewableFiles.size() >= 2 && g_app.nav.currentFileIndex >= 0;
}

static bool PageGaugeActive()
{
    if (PageGaugeAlways()) return true;
    return GetCachedSettings().pageGauge
        && !g_app.nav.isMediaMode && g_app.viewer.bitmap && g_app.viewer.missingPath.empty()
        && g_app.nav.viewableFiles.size() >= 2 && g_app.nav.currentFileIndex >= 0;
}

static float GaugeUnit(HWND hwnd) { return GetDpiForWindow(hwnd) / 96.0f; } // 描く先の 1 は 1 ピクセル
static int GaugeStripH(HWND hwnd) { return (int)((PageGaugeAlways() ? 28 : 48) * GaugeUnit(hwnd)); }
static float GaugeMargin(HWND hwnd) { return 24 * GaugeUnit(hwnd); }

static int PageAreaH(HWND hwnd, int clientH)
{
    return PageGaugeAlways() ? PageGaugeAreaH(clientH, GaugeStripH(hwnd)) : clientH;
}

static D2D1_SIZE_F PageAreaSize(ID2D1RenderTarget* rt)
{
    D2D1_SIZE_F size = rt->GetSize();
    if (PageGaugeAlways()) size.height = (float)PageAreaH(g_app.wnd.hwndViewer, (int)size.height);
    return size;
}

// ゲージに使う幅（常に表示の時は、右端のページ番号の分を除く）
static float GaugeWidth(HWND hwnd, float clientW)
{
    return PageGaugeAlways() ? clientW - PageGaugeLabelW(clientW, (int)g_app.nav.viewableFiles.size(), GaugeUnit(hwnd)) : clientW;
}

static bool OnGaugeLabel(HWND hwnd, int x)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    return (float)x >= GaugeWidth(hwnd, (float)rc.right);
}

static bool InPageGauge(HWND hwnd, int y)
{
    if (!PageGaugeActive()) return false;
    RECT rc;
    GetClientRect(hwnd, &rc);
    return PageGaugeInStrip(y, rc.bottom, GaugeStripH(hwnd));
}

static int GaugeIndexAt(HWND hwnd, int x)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    return PageGaugeIndexAt((float)x, GaugeWidth(hwnd, (float)rc.right), GaugeMargin(hwnd),
                            (int)g_app.nav.viewableFiles.size(), g_app.viewer.isRTL);
}

// カーソルを当てているページ（ページ番号の上では -1）
static int GaugeHoverIndexAt(HWND hwnd, int x) { return OnGaugeLabel(hwnd, x) ? -1 : GaugeIndexAt(hwnd, x); }

// --- ページゲージのプレビュー（カーソルを当てた・ドラッグ中のページの小さな絵） ---
// 絵はファイル一覧のサムネイルと同じ MakePathThumbnail で裏で作る。1つずつ作り、作っている間に別のページを
// 当てたら、終わった時に一番新しい物だけを続けて作る。作った絵は最近の 64 枚まで覚える
constexpr UINT WM_GAUGE_PREVIEW_DONE = WM_APP + 71;
constexpr COLORREF kGaugePreviewBk = RGB(24, 24, 24); // 枠の地（サムネイルの余白も同じ色で塗る）
constexpr size_t kGaugePreviewMax = 64;
static int g_gaugeHoverIndex = -1; // カーソルを当てているページ（-1 は無し）
static std::list<std::pair<std::wstring, ComPtr<ID2D1Bitmap>>> g_previewLru; // 前ほど新しい
static std::unordered_map<std::wstring, std::list<std::pair<std::wstring, ComPtr<ID2D1Bitmap>>>::iterator> g_previewMap;
static bool g_previewBusy = false;  // 裏で作っている
static std::wstring g_previewNext;  // 作り終わったら次に作るページ
static int g_previewGen = 0;        // 捨てた後に届いた結果を使わない

struct GaugePreviewJob { std::wstring path, key; int size; int gen; HWND hwnd; };
struct GaugePreviewDone { std::wstring key; HBITMAP bmp; int gen; };

// プレビューの長い辺。480px（DPI 倍）で、窓が低い時はビューアーの高さの 60% まで。
// 40px 刻みに丸める（鍵に入るので、窓の大きさを少し変えるたびに作り直さない）
static int GaugePreviewSize(HWND hwnd)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    int s = std::min((int)(480 * GaugeUnit(hwnd)), (int)(rc.bottom * 0.6f));
    s = s / 40 * 40;
    return std::max(80, s);
}
static std::wstring GaugePreviewKey(HWND hwnd, const std::wstring& path)
{
    return path + L"|" + std::to_wstring(GaugePreviewSize(hwnd)); // 拡大率が変わったら別の絵
}

static ID2D1Bitmap* GaugePreviewFind(const std::wstring& key)
{
    auto it = g_previewMap.find(key);
    if (it == g_previewMap.end()) return nullptr;
    g_previewLru.splice(g_previewLru.begin(), g_previewLru, it->second);
    return it->second->second.Get();
}

static void GaugePreviewReset() // デバイスロスト（D2D の絵は作り直す）
{
    g_previewMap.clear();
    g_previewLru.clear();
    g_previewNext.clear();
    ++g_previewGen;
}

static void StartGaugePreview(HWND hwnd, const std::wstring& path)
{
    auto* job = new GaugePreviewJob{ path, GaugePreviewKey(hwnd, path), GaugePreviewSize(hwnd), g_previewGen, hwnd };
    g_previewBusy = true;
    if (!TaskSubmit([](void* ctx) {
            std::unique_ptr<GaugePreviewJob> j(static_cast<GaugePreviewJob*>(ctx));
            static const std::atomic<bool> kNoCancel{ false };
            HBITMAP bmp = MakePathThumbnail(j->path, j->size, j->size, kNoCancel, kGaugePreviewBk);
            auto* done = new GaugePreviewDone{ j->key, bmp, j->gen };
            if (!PostMessageW(j->hwnd, WM_GAUGE_PREVIEW_DONE, 0, (LPARAM)done))
            {
                if (bmp) DeleteObject(bmp);
                delete done;
            }
        }, job))
    {
        delete job;
        g_previewBusy = false;
    }
}

static void RequestGaugePreview(HWND hwnd, int index)
{
    if (index < 0 || index >= (int)g_app.nav.viewableFiles.size()) return;
    const std::wstring& path = g_app.nav.viewableFiles[index];
    if (g_previewMap.count(GaugePreviewKey(hwnd, path))) return;
    if (g_previewBusy) { g_previewNext = path; return; }
    StartGaugePreview(hwnd, path);
}

// HBITMAP（32bpp の DIB）を D2D の絵に
static ComPtr<ID2D1Bitmap> GaugePreviewToD2D(HBITMAP bmp)
{
    ComPtr<ID2D1Bitmap> out;
    BITMAP bm = {};
    if (!g_app.viewer.deviceContext || !GetObjectW(bmp, sizeof(bm), &bm) || bm.bmWidth <= 0 || bm.bmHeight <= 0) return out;
    // 並びの向きは GetObject では当てにならない（上から下の DIB でも biHeight が正で返る）ので、
    // GetDIBits で「上から下・32bpp」を指定して取り出す
    const UINT w = (UINT)bm.bmWidth, h = (UINT)bm.bmHeight, pitch = w * 4;
    std::vector<BYTE> pixels((size_t)pitch * h);
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = (LONG)w;
    bi.bmiHeader.biHeight = -(LONG)h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    HDC dc = GetDC(nullptr);
    const int lines = GetDIBits(dc, bmp, 0, h, pixels.data(), &bi, DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);
    if (lines != (int)h) return out;
    const BYTE* bits = pixels.data();
    // MakePathThumbnail が四角に合わせて塗った余白（kGaugePreviewBk）を切り落とし、絵の形にする
    const DWORD bk = 0x181818u; // kGaugePreviewBk（RGB 24,24,24）の BGRA の並び
    auto px = [&](UINT x, UINT y) { return *reinterpret_cast<const DWORD*>(bits + (size_t)y * pitch + x * 4) & 0xFFFFFFu; };
    auto rowBlank = [&](UINT y) { for (UINT x = 0; x < w; x++) if (px(x, y) != bk) return false; return true; };
    UINT t = 0, b = h, l = 0, r = w;
    while (t < b && rowBlank(t)) t++;
    while (b > t && rowBlank(b - 1)) b--;
    auto colBlank = [&](UINT x) { for (UINT y = t; y < b; y++) if (px(x, y) != bk) return false; return true; };
    while (l < r && colBlank(l)) l++;
    while (r > l && colBlank(r - 1)) r--;
    if (t >= b || l >= r) { t = 0; b = h; l = 0; r = w; } // 全部が地の色（真っ暗な絵）なら切らない
    const D2D1_BITMAP_PROPERTIES props = D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
    g_app.viewer.deviceContext->CreateBitmap(D2D1::SizeU(r - l, b - t), bits + (size_t)t * pitch + l * 4, pitch, props, out.GetAddressOf());
    return out;
}

static void OnGaugePreviewDone(HWND hwnd, GaugePreviewDone* d)
{
    std::unique_ptr<GaugePreviewDone> done(d);
    g_previewBusy = false;
    if (done->bmp)
    {
        if (done->gen == g_previewGen && !g_previewMap.count(done->key))
        {
            if (ComPtr<ID2D1Bitmap> b = GaugePreviewToD2D(done->bmp))
            {
                g_previewLru.emplace_front(done->key, b);
                g_previewMap[done->key] = g_previewLru.begin();
                while (g_previewLru.size() > kGaugePreviewMax)
                {
                    g_previewMap.erase(g_previewLru.back().first);
                    g_previewLru.pop_back();
                }
                if (g_gaugeHover || g_gaugeDragging) InvalidateRect(hwnd, nullptr, FALSE);
            }
        }
        DeleteObject(done->bmp);
    }
    if (!g_previewNext.empty())
    {
        const std::wstring next = std::move(g_previewNext);
        g_previewNext.clear();
        if (!g_previewMap.count(GaugePreviewKey(hwnd, next))) StartGaugePreview(hwnd, next);
    }
}

static void SetGaugeHover(HWND hwnd, bool hover)
{
    if (!hover) g_gaugeHoverIndex = -1;
    if (g_gaugeHover == hover) return;
    g_gaugeHover = hover;
    InvalidateRect(hwnd, nullptr, FALSE);
}

// 帯の中でカーソルを動かした時。当てているページが変わったら、その絵を頼んで描き直す
static void SetGaugeHoverIndex(HWND hwnd, int index)
{
    if (g_gaugeHoverIndex == index) return;
    g_gaugeHoverIndex = index;
    RequestGaugePreview(hwnd, index);
    InvalidateRect(hwnd, nullptr, FALSE);
}

static void StartGaugeDrag(HWND hwnd, int x)
{
    g_gaugeDragging = true;
    g_gaugeHover = true;
    g_gaugeDragIndex = GaugeIndexAt(hwnd, x);
    RequestGaugePreview(hwnd, g_gaugeDragIndex);
    SetCapture(hwnd);
    InvalidateRect(hwnd, nullptr, FALSE);
}

bool ViewerPageGaugeAt(POINT screenPt)
{
    HWND hwnd = g_app.wnd.hwndViewer;
    if (!hwnd) return false;
    ScreenToClient(hwnd, &screenPt);
    RECT rc;
    GetClientRect(hwnd, &rc);
    return screenPt.x >= 0 && screenPt.x < rc.right && InPageGauge(hwnd, screenPt.y);
}

void ViewerPageGaugeChanged()
{
    HWND hwnd = g_app.wnd.hwndViewer;
    if (!hwnd || PageGaugeActive()) return;
    if (g_gaugeDragging)
    {
        g_gaugeDragging = false;
        if (GetCapture() == hwnd) ReleaseCapture();
    }
    SetGaugeHover(hwnd, false);
}

void ViewerPageGaugeRefresh()
{
    if (g_app.wnd.hwndViewer && GetCachedSettings().pageGaugeAlways) InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
}

void ViewerPageGaugeToggleAlways()
{
    AppSettings s;
    LoadSettings(s);
    s.pageGaugeAlways = !s.pageGaugeAlways;
    SaveSettings(s);
    InvalidateSettingsCache();
    ViewerPageGaugeChanged();
    ViewerClickZonesChanged(); // 場所の分け方が変わるので、出している案内を消して描き直す
}

static void PaintPageGauge(ID2D1DeviceContext* rt, HWND hwnd)
{
    const bool always = PageGaugeAlways();
    if ((!always && !g_gaugeHover && !g_gaugeDragging) || !PageGaugeActive()) return;
    static ComPtr<IDWriteTextFormat> format;
    static UINT formatDpi = 0;
    IDWriteFactory* factory = ViewerDWrite();
    if (!factory) return;
    const UINT dpi = GetDpiForWindow(hwnd);
    const float unit = dpi / 96.0f;
    if (!format || formatDpi != dpi)
    {
        format.Reset();
        if (FAILED(factory->CreateTextFormat(L"Yu Gothic UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL, 13.0f * unit, L"", format.GetAddressOf()))) return;
        format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        formatDpi = dpi;
    }

    const int count = (int)g_app.nav.viewableFiles.size();
    const int index = g_gaugeDragging ? g_gaugeDragIndex : g_app.nav.currentFileIndex;
    const bool rtl = g_app.viewer.isRTL;
    const D2D1_SIZE_F size = rt->GetSize();
    const float strip = (float)GaugeStripH(hwnd);
    const float margin = GaugeMargin(hwnd);
    const float top = size.height - strip;
    const float railY = size.height - 14.0f * unit; // 常に表示の帯（28）では上下の真ん中
    const float gaugeW = GaugeWidth(hwnd, size.width);
    const float railH = 4.0f * unit;

    ComPtr<ID2D1SolidColorBrush> shade, rail, ink;
    if (FAILED(rt->CreateSolidColorBrush(always ? D2D1::ColorF(24 / 255.0f, 24 / 255.0f, 24 / 255.0f, 1.0f) // 拡大してはみ出した画像を隠す
                                                : D2D1::ColorF(0, 0, 0, 0.55f), shade.GetAddressOf())) ||
        FAILED(rt->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 0.3f), rail.GetAddressOf())) ||
        FAILED(rt->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 0.95f), ink.GetAddressOf()))) return;

    rt->SetTransform(D2D1::Matrix3x2F::Identity());
    rt->FillRectangle(D2D1::RectF(0, top, size.width, size.height), shade.Get());
    const float left = margin, right = std::max(margin, gaugeW - margin);
    rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(left, railY - railH / 2, right, railY + railH / 2), railH / 2, railH / 2), rail.Get());
    const float knobX = PageGaugeKnobX(index, gaugeW, margin, count, rtl);
    const float start = rtl ? right : left; // 1ページ目の端から今のページまでを塗る
    rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(std::min(start, knobX), railY - railH / 2, std::max(start, knobX), railY + railH / 2),
        railH / 2, railH / 2), ink.Get());
    const float knobR = 7.0f * unit;
    rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(knobX, railY), knobR, knobR), ink.Get());

    wchar_t buf[32];
    if (gaugeW < size.width)
    {
        swprintf_s(buf, _countof(buf), L"%d / %d", index + 1, count);
        rt->DrawTextW(buf, (UINT32)wcslen(buf), format.Get(), D2D1::RectF(gaugeW - margin / 2, top, size.width - margin / 4, size.height),
                      ink.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }

    // プレビュー: ドラッグ中はそのページ、当てているだけの時はカーソルの所のページ。
    // そのページの位置（つまみと同じ計算）の真上、帯のすぐ上に、絵と「12 / 200」
    const int shown = g_gaugeDragging ? g_gaugeDragIndex : g_gaugeHoverIndex;
    if (shown < 0 || shown >= count) return;
    // 枠は絵の形（余白を切った大きさ）に合わせる。絵がまだ無い時は番号の行だけ
    ID2D1Bitmap* pic = GaugePreviewFind(GaugePreviewKey(hwnd, g_app.nav.viewableFiles[shown]));
    const float labelH = 24.0f * unit, gap = 6.0f * unit, edge = 4.0f * unit;
    float picW = 0, picH = 0;
    if (pic)
    {
        const D2D1_SIZE_U ps = pic->GetPixelSize();
        picW = (float)ps.width;
        picH = (float)ps.height;
    }
    const float boxW = std::max(picW, 100.0f * unit);
    float boxL = PageGaugeKnobX(shown, gaugeW, margin, count, rtl) - boxW / 2;
    if (boxL > size.width - boxW - edge) boxL = size.width - boxW - edge;
    if (boxL < edge) boxL = edge;
    const float boxB = top - gap, boxT = boxB - picH - labelH;
    const D2D1_ROUNDED_RECT box = D2D1::RoundedRect(D2D1::RectF(boxL, boxT, boxL + boxW, boxB), 4.0f * unit, 4.0f * unit);
    ComPtr<ID2D1SolidColorBrush> ground, frame;
    if (FAILED(rt->CreateSolidColorBrush(D2D1::ColorF(24 / 255.0f, 24 / 255.0f, 24 / 255.0f, 1.0f) /* kGaugePreviewBk */, ground.GetAddressOf())) ||
        FAILED(rt->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 0.25f), frame.GetAddressOf()))) return;
    rt->FillRoundedRectangle(box, ground.Get());
    if (pic)
    {
        const float picL = boxL + (boxW - picW) / 2; // 絵が番号の行より細い時は真ん中に
        rt->DrawBitmap(pic, D2D1::RectF(picL, boxT, picL + picW, boxT + picH), 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    }
    rt->DrawRoundedRectangle(box, frame.Get(), 1.0f);
    swprintf_s(buf, _countof(buf), L"%d / %d", shown + 1, count);
    rt->DrawTextW(buf, (UINT32)wcslen(buf), format.Get(), D2D1::RectF(boxL, boxB - labelH, boxL + boxW, boxB), ink.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
}

static bool ClickZonesActive()
{
    return GetCachedSettings().clickZones && g_app.viewer.bitmap && g_app.viewer.missingPath.empty();
}

// マスに割り当てた操作（空なら何もしない）
static std::wstring ZoneAction(ClickZone zone)
{
    if (zone == ClickZone::None) return L"";
    const AppSettings& s = GetCachedSettings();
    return ClickZoneActionFor(zone, s.clickZoneActions[(int)zone], s.reversePageButtons);
}

static ClickZone ClickZoneOf(HWND hwnd, int x, int y)
{
    if (!ClickZonesActive()) return ClickZone::None;
    if (InPageGauge(hwnd, y)) return ClickZone::None; // 下の帯はページゲージが優先
    RECT rc;
    GetClientRect(hwnd, &rc);
    const AppSettings& cs = GetCachedSettings();
    ClickZone zone = ClickZoneAt(x, y, rc.right, PageAreaH(hwnd, rc.bottom), cs.clickZoneEdge, cs.clickZonesMore);
    if (ZoneAction(zone).empty()) zone = ClickZoneParent(zone); // 足した場所が「なし」なら、隣の真ん中のボタンの一部
    return ZoneAction(zone).empty() ? ClickZone::None : zone; // 「なし」のマスは押せない所と同じ（パン・ダブルクリック）
}

static void SetHoverZone(HWND hwnd, ClickZone zone)
{
    if (g_hoverZone == zone) return;
    g_hoverZone = zone;
    InvalidateRect(hwnd, nullptr, FALSE);
}

static void RunClickZone(ClickZone zone)
{
    const std::wstring action = ZoneAction(zone);
    if (action == kZonePrevBook || action == kZoneNextBook)
    {
        // 前の本・次の本: 書庫の時は書庫、フォルダの時はフォルダを移る
        const int dir = action == kZonePrevBook ? -1 : 1;
        if (g_app.nav.inArchiveMode && !g_app.nav.currentArchive.empty())
            NavigateToSiblingArchive(dir);
        else
            NavigateToSiblingFolder(dir);
        return;
    }
    RunViewerAction(action);
}

void ViewerClickZonesChanged()
{
    if (!g_app.wnd.hwndViewer) return;
    SetHoverZone(g_app.wnd.hwndViewer, ClickZone::None);
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
}

static void PaintClickZone(ID2D1DeviceContext* rt, HWND hwnd)
{
    if (g_hoverZone == ClickZone::None || !ClickZonesActive()) return;
    const std::wstring action = ZoneAction(g_hoverZone);
    if (action.empty()) return;
    static ComPtr<IDWriteTextFormat> format;
    static UINT formatDpi = 0;
    IDWriteFactory* factory = ViewerDWrite();
    if (!factory) return;
    const UINT dpi = GetDpiForWindow(hwnd);
    const float unit = dpi / 96.0f; // 描く先の 1 は 1 ピクセル
    if (!format || formatDpi != dpi)
    {
        format.Reset();
        if (FAILED(factory->CreateTextFormat(L"Yu Gothic UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL, 13.0f * unit, L"", format.GetAddressOf()))) return;
        format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        formatDpi = dpi;
    }

    // マスの範囲（click_zones.h の ClickZoneBounds）。左右の列は端から 96px まで、上下の真ん中は 64px までの帯にする
    const D2D1_SIZE_F size = PageAreaSize(rt);
    const float W = size.width, H = size.height;
    const int edgePct = ClickZoneClampEdge(GetCachedSettings().clickZoneEdge); // 操作する場所の広さ（設定）
    const bool more = GetCachedSettings().clickZonesMore;
    ClickZoneBox box = ClickZoneBounds(g_hoverZone, edgePct, more);
    if (more) // 「なし」の足した場所は、このボタンに含めているので、帯もそこまで広げる
        for (int i = 0; i < kClickZoneCount; i++)
        {
            const ClickZone z = static_cast<ClickZone>(i);
            if (z != g_hoverZone && ClickZoneParent(z) == g_hoverZone && ZoneAction(z).empty())
                box = ClickZoneUnion(box, ClickZoneBounds(z, edgePct, more));
        }
    const int row = ClickZoneRow(g_hoverZone);
    const bool centerCol = g_hoverZone == ClickZone::Top || g_hoverZone == ClickZone::Center || g_hoverZone == ClickZone::Bottom;
    D2D1_RECT_F band = D2D1::RectF(W * box.left, H * box.top, W * box.right, H * box.bottom);
    if (row == 1 && !centerCol)
    {
        const float side = std::min(96.0f * unit, band.right - band.left);
        if (box.left <= 0.0f) band.right = side; // 左の列
        else band.left = W - side;               // 右の列
    }
    else if (row != 1 && centerCol)
    {
        const float edge = std::min(64.0f * unit, band.bottom - band.top);
        if (row == 0) band.bottom = edge;
        else band.top = H - edge;
    }
    if (g_hoverZone == ClickZone::Center) // 真ん中は画像を覆わないよう、真ん中に小さな札だけ
    {
        const float w = std::min(220.0f * unit, size.width / 2), h = 40.0f * unit;
        band = D2D1::RectF(size.width / 2 - w / 2, size.height / 2 - h / 2, size.width / 2 + w / 2, size.height / 2 + h / 2);
    }

    // ページ・本の移動は、場所に合わせた矢印も出す
    const bool book = g_app.nav.inArchiveMode && !g_app.nav.currentArchive.empty();
    std::wstring label;
    const wchar_t* arrow = L"";
    static const wchar_t* const kArrows[kClickZoneCount] = { // click_zones.h の並び
        L"|◀", L"|◀", L"|◀", L"▲", L"▶|", L"▶|", L"▶|",
        L"◀", L"◀", L"◀", L"", L"▶", L"▶", L"▶",
        L"◀", L"◀", L"◀", L"▼", L"▶", L"▶", L"▶" };
    if (action == L"prev_page") label = I18nGet(L"viewer.zone.prevpage");
    else if (action == L"next_page") label = I18nGet(L"viewer.zone.nextpage");
    else if (action == kZonePrevBook) label = I18nGet(book ? L"viewer.zone.prevbook" : L"viewer.zone.prevfolder");
    else if (action == kZoneNextBook) label = I18nGet(book ? L"viewer.zone.nextbook" : L"viewer.zone.nextfolder");
    else label = ActionDisplayName(action);
    if (action == L"prev_page" || action == L"next_page" || action == L"first_page" || action == L"last_page" ||
        action == kZonePrevBook || action == kZoneNextBook)
        arrow = kArrows[(int)g_hoverZone];
    const bool vertical = !centerCol; // 左右の列は矢印の下に文字、真ん中の列は矢印の横に文字
    const std::wstring text = *arrow ? std::wstring(arrow) + (vertical ? L"\n" : L"  ") + label : label;

    ComPtr<ID2D1SolidColorBrush> shade, ink;
    if (FAILED(rt->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 0.35f), shade.GetAddressOf())) ||
        FAILED(rt->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 0.9f), ink.GetAddressOf()))) return;
    ComPtr<IDWriteTextLayout> layout;
    const float pad = 6.0f * unit;
    if (FAILED(factory->CreateTextLayout(text.c_str(), (UINT32)text.size(), format.Get(),
            std::max(1.0f, band.right - band.left - pad * 2), std::max(1.0f, band.bottom - band.top), layout.GetAddressOf()))) return;
    if (*arrow) layout->SetFontSize(20.0f * unit, { 0, (UINT32)wcslen(arrow) }); // 矢印を大きく
    rt->SetTransform(D2D1::Matrix3x2F::Identity());
    if (g_hoverZone == ClickZone::Center)
        rt->FillRoundedRectangle(D2D1::RoundedRect(band, 6.0f * unit, 6.0f * unit), shade.Get());
    else
        rt->FillRectangle(band, shade.Get());
    rt->DrawTextLayout(D2D1::Point2F(band.left + pad, band.top), layout.Get(), ink.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
}

static void OnViewerPaint(HWND hwnd)
{
    if (!g_app.viewer.deviceContext || !g_app.viewer.swapChain) return;

    // 裏で読む側に、画像に使える大きさを知らせる（帯を出している間と、やめた直後だけ。普段は window.cpp の配置で決まる）
    static bool areaReduced = false;
    if (const bool always = PageGaugeAlways(); always || areaReduced)
    {
        const D2D1_SIZE_F area = PageAreaSize(g_app.viewer.deviceContext.Get());
        g_app.viewer.cachedViewW.store((UINT)area.width, std::memory_order_relaxed);
        g_app.viewer.cachedViewH.store((UINT)area.height, std::memory_order_relaxed);
        areaReduced = always;
    }

    const bool wantCorrection = CorrectionPrepare(g_app.viewer.deviceContext.Get());
    g_app.viewer.deviceContext->BeginDraw();
    g_app.viewer.deviceContext->Clear(D2D1::ColorF(D2D1::ColorF::Black));
    g_sharpLayoutCount = 0;
    const bool corrected = wantCorrection && CorrectionBegin(g_app.viewer.deviceContext.Get()); // ページだけ別の面へ

    if (g_app.viewer.isSpreadActive && g_app.viewer.bitmap2)
        PaintSpread(g_app.viewer.deviceContext.Get());
    else if (!g_app.viewer.bitmap && !g_app.viewer.missingPath.empty())
        PaintMissing(g_app.viewer.deviceContext.Get(), hwnd);
    else
        PaintSingle(g_app.viewer.deviceContext.Get());
    if (corrected)
    {
        CorrectionPage pages[2] = {};
        for (int i = 0; i < g_sharpLayoutCount; i++)
        {
            const SharpLayout& l = g_sharpLayout[i];
            pages[i] = { l.base, l.dest };
            if (l.rotation == 90 || l.rotation == 270) // 描いた時の回転に合わせ、中心のまわりで縦横を入れ替える
            {
                const float hw = (l.dest.right - l.dest.left) / 2, hh = (l.dest.bottom - l.dest.top) / 2;
                pages[i].rect = D2D1::RectF(l.center.x - hh, l.center.y - hw, l.center.x + hh, l.center.y + hw);
            }
        }
        CorrectionEnd(g_app.viewer.deviceContext.Get(), pages, g_sharpLayoutCount);
    }
    PaintClickZone(g_app.viewer.deviceContext.Get(), hwnd);
    PaintPageGauge(g_app.viewer.deviceContext.Get(), hwnd);

    HRESULT hr = g_app.viewer.deviceContext->EndDraw();
    if (hr == D2DERR_RECREATE_TARGET)
    {
        g_app.viewer.deviceContext->SetTarget(nullptr);
        g_app.viewer.deviceContext.Reset();
        g_app.viewer.backBuffer.Reset();
        g_app.viewer.swapChain.Reset();
        g_app.viewer.d3dDevice.Reset();
        g_app.viewer.bitmap.Reset();
        g_app.viewer.bitmap2.Reset();
        SharpReset();
        GaugePreviewReset();
        CorrectionDeviceLost();
        UpscaleDeviceLost();
        CacheClear(); // キャッシュ内の無効ビットマップを全削除
        if (SUCCEEDED(InitD2D()))
            CreateViewerRenderTarget(hwnd);
        // デバイスロスト回復後に現在の画像を再デコード・再表示
        if (g_app.nav.currentFileIndex >= 0)
            GoToFile(g_app.nav.currentFileIndex);
    }
    else if (SUCCEEDED(hr))
    {
        // 静止画はVSyncなし（即時表示）、アニメ時はVSyncあり
        if (g_app.viewer.isAnimating)
            g_app.viewer.swapChain->Present(1, 0);
        else
            g_app.viewer.swapChain->Present(0, 0);
        SharpAfterPaint(hwnd);
        UpscalePage pages[2] = {};
        for (int i = 0; i < g_sharpLayoutCount; i++)
            pages[i] = { g_sharpLayout[i].base, PagePixelScale(g_app.viewer.deviceContext.Get(), g_sharpLayout[i].base, g_sharpLayout[i].dest) };
        UpscaleAfterPaint(hwnd, pages, g_sharpLayoutCount);
    }
    else if (corrected) CorrectionDrawFailed(); // 黒いままにせず、補正なしで描き直す
}

static bool IsImageOverflowing()
{
    if (!g_app.viewer.bitmap || !g_app.viewer.deviceContext) return false;

    const D2D1_SIZE_F rtSize = PageAreaSize(g_app.viewer.deviceContext.Get());
    const float zoom = g_app.viewer.zoom;
    float w, h;
    if (g_app.viewer.isSpreadActive && g_app.viewer.bitmap2)
    {
        // 見開き: 2ページ合計の幅と、高い方の高さ（PaintSpread と同じ計算）
        const D2D1_SIZE_F a = g_app.viewer.bitmap->GetSize(), b = g_app.viewer.bitmap2->GetSize();
        float sA, sB;
        SpreadPageScales((int)g_app.viewer.scaleMode, rtSize.width, rtSize.height,
                         a.width, a.height, b.width, b.height, IsAutoEnlarge(), sA, sB);
        w = (a.width * sA + b.width * sB) * zoom;
        h = std::max(a.height * sA, b.height * sB) * zoom;
    }
    else
    {
        // 1枚: 回転後の大きさで（PaintSingle と同じ計算）
        const D2D1_SIZE_F bmpSize = g_app.viewer.bitmap->GetSize();
        const bool rotated = (g_app.viewer.rotation == 90 || g_app.viewer.rotation == 270);
        const D2D1_SIZE_F logical = rotated ? D2D1::SizeF(bmpSize.height, bmpSize.width) : bmpSize;
        const float scale = CalcBaseScale(rtSize, logical) * zoom;
        w = logical.width * scale;
        h = logical.height * scale;
    }
    // 端数の誤差で動かせるようにならないよう、少し余裕を見る
    return w > rtSize.width + 0.5f || h > rtSize.height + 0.5f;
}

bool ViewerCanPan() { return IsImageOverflowing(); }

// タッチのジェスチャー。処理したら true（ハンドルを閉じる）
static bool HandleTouchGesture(HWND hwnd, LPARAM lParam)
{
    static bool panning = false, swiping = false, ignoring = false;
    static POINT panLast = {}, panStart = {};
    static ULONGLONG zoomLastDist = 0;

    GESTUREINFO gi = { sizeof(GESTUREINFO) };
    if (!GetGestureInfo((HGESTUREINFO)lParam, &gi)) return false;
    POINT pt = { gi.ptsLocation.x, gi.ptsLocation.y };
    ScreenToClient(hwnd, &pt);
    const bool begin = (gi.dwFlags & GF_BEGIN) != 0, end = (gi.dwFlags & GF_END) != 0;
    if (!g_app.viewer.bitmap || g_app.nav.isMediaMode) return false;

    if (gi.dwID == GID_ZOOM)
    {
        if (begin) { zoomLastDist = gi.ullArguments; ignoring = false; }
        else if (zoomLastDist > 0 && gi.ullArguments > 0)
        {
            const float oldZoom = g_app.viewer.zoom;
            const float newZoom = std::clamp(oldZoom * (float)gi.ullArguments / (float)zoomLastDist, kZoomMin, kZoomMax);
            zoomLastDist = gi.ullArguments;
            if (newZoom != oldZoom)
            {
                // 指の間の真ん中の下にある所が動かないように
                RECT rc;
                GetClientRect(hwnd, &rc);
                const float ratio = newZoom / oldZoom;
                g_app.viewer.scrollX = ZoomScrollAround((float)pt.x, (float)rc.right, g_app.viewer.scrollX, ratio);
                g_app.viewer.scrollY = ZoomScrollAround((float)pt.y, (float)PageAreaH(hwnd, rc.bottom), g_app.viewer.scrollY, ratio);
                g_app.viewer.zoom = newZoom;
                InvalidateRect(hwnd, nullptr, FALSE);
                UpdateZoomLabel();
            }
        }
        if (end && !IsImageOverflowing())
        {
            // 窓に収まったなら、ずれた位置で止めずに真ん中へ
            g_app.viewer.scrollX = g_app.viewer.scrollY = 0.0f;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        CloseGestureInfoHandle((HGESTUREINFO)lParam);
        return true;
    }

    if (gi.dwID == GID_PAN)
    {
        if (begin)
        {
            // 下の帯（ページゲージ）の上では何もしない
            ignoring = InPageGauge(hwnd, pt.y);
            panning = !ignoring && IsImageOverflowing(); // はみ出していれば動かす、そうでなければ払ってめくる
            swiping = !ignoring && !panning;
            panStart = panLast = pt;
        }
        if (ignoring) { if (end) ignoring = false; return false; }
        if (panning && !begin)
        {
            g_app.viewer.scrollX += (float)(pt.x - panLast.x);
            g_app.viewer.scrollY += (float)(pt.y - panLast.y);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        panLast = pt;
        if (end)
        {
            if (swiping)
            {
                RECT rc;
                GetClientRect(hwnd, &rc);
                const int dir = SwipeDirection((float)(pt.x - panStart.x), (float)(pt.y - panStart.y),
                                               (float)rc.right, GetDpiForWindow(hwnd) / 96.0f);
                // 左へ払う＝右端のクリック、右へ払う＝左端のクリックと同じページ送り（綴じ方向の設定にそろう）
                if (dir != 0)
                    RunViewerAction(ClickZoneDefaultAction(dir < 0 ? ClickZone::Right : ClickZone::Left,
                                                           GetCachedSettings().reversePageButtons));
            }
            panning = swiping = false;
        }
        CloseGestureInfoHandle((HGESTUREINFO)lParam);
        return true;
    }
    return false;
}

// === カーソルを隠す（設定 hideCursor） ===
// 画像の上でしばらく動かさないでいると、カーソルと、乗っている端の案内を消す。動かすと戻る
static constexpr UINT_PTR kCursorTimerId = 44;
static constexpr UINT kCursorIdleMs = 3000; // 動画の全画面と同じ
static bool g_cursorHidden = false;
static bool g_cursorTimer = false;
static POINT g_cursorPos = { LONG_MIN, LONG_MIN }; // 最後に動いた所（画面の座標）

static bool CursorMoved()
{
    POINT pt;
    return GetCursorPos(&pt) && (pt.x != g_cursorPos.x || pt.y != g_cursorPos.y);
}

void ViewerShowCursor()
{
    if (!g_cursorHidden) return;
    g_cursorHidden = false;
    SetCursor(LoadCursorW(nullptr, IDC_ARROW)); // 捕捉中とメニューでは WM_SETCURSOR が来ない
}

// WM_MOUSEMOVE の初めに。窓の出し入れでも同じ場所のまま届くので、本当に動いたかを見る。
// 戻り値 true = 隠したままにする（案内も出さない）
static bool OnCursorMove(HWND hwnd)
{
    const bool moved = CursorMoved();
    if (g_cursorHidden && !moved) return true;
    ViewerShowCursor();
    if (moved || !g_cursorTimer)
    {
        GetCursorPos(&g_cursorPos);
        g_cursorTimer = GetCachedSettings().hideCursor && SetTimer(hwnd, kCursorTimerId, kCursorIdleMs, nullptr);
    }
    return false;
}

static void OnCursorTimer(HWND hwnd)
{
    POINT pt;
    if (!GetCachedSettings().hideCursor || !GetCursorPos(&pt) || WindowFromPoint(pt) != hwnd)
    {
        KillTimer(hwnd, kCursorTimerId); // 戻ってきたら WM_MOUSEMOVE で数え直す
        g_cursorTimer = false;
        return;
    }
    // 今は隠せない時（ドラッグ・メニュー・ページゲージ・ほかのアプリを使っている）は、次の回にまた見る
    POINT client = pt;
    ScreenToClient(hwnd, &client);
    GUITHREADINFO gi = { sizeof(gi) };
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (GetCapture() || InPageGauge(hwnd, client.y) || !g_app.viewer.bitmap || pid != GetCurrentProcessId()
        || !IsWindowEnabled(GetAncestor(hwnd, GA_ROOT))
        || (GetGUIThreadInfo(GetCurrentThreadId(), &gi) && (gi.flags & (GUI_INMENUMODE | GUI_POPUPMENUMODE))))
        return;
    KillTimer(hwnd, kCursorTimerId);
    g_cursorTimer = false;
    g_cursorPos = pt;
    g_cursorHidden = true;
    SetCursor(nullptr);
    SetHoverZone(hwnd, ClickZone::None);
}

static LRESULT CALLBACK ViewerWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
        DragAcceptFiles(hwnd, TRUE);
        CreateViewerRenderTarget(hwnd);
        return 0;

    case WM_SIZE:
        if (g_app.viewer.deviceContext && g_app.viewer.swapChain)
        {
            RECT rc;
            GetClientRect(hwnd, &rc);
            UINT width = std::max(1L, rc.right - rc.left);
            UINT height = std::max(1L, rc.bottom - rc.top);

            // バックバッファ解放 → リサイズ → 再取得
            g_app.viewer.deviceContext->SetTarget(nullptr);
            g_app.viewer.backBuffer.Reset();
            HRESULT hr = g_app.viewer.swapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
            if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET)
            {
                // デバイスロスト: D2Dデバイスも完全再作成
                g_app.viewer.deviceContext.Reset();
                g_app.viewer.swapChain.Reset();
                g_app.viewer.d3dDevice.Reset();
                g_app.viewer.bitmap.Reset();
                g_app.viewer.bitmap2.Reset();
                GaugePreviewReset();
                CorrectionDeviceLost();
                CacheClear();
                if (SUCCEEDED(InitD2D()))
                    CreateViewerRenderTarget(hwnd);
                if (g_app.nav.currentFileIndex >= 0)
                    GoToFile(g_app.nav.currentFileIndex);
            }
            else if (SUCCEEDED(hr))
            {
                ComPtr<IDXGISurface> surface;
                hr = g_app.viewer.swapChain->GetBuffer(0, IID_PPV_ARGS(surface.GetAddressOf()));
                if (SUCCEEDED(hr))
                {
                    D2D1_BITMAP_PROPERTIES1 bmpProps = {};
                    bmpProps.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM;
                    bmpProps.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED;
                    bmpProps.bitmapOptions = D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW;
                    float dpiX, dpiY;
                    g_app.viewer.deviceContext->GetDpi(&dpiX, &dpiY);
                    bmpProps.dpiX = dpiX;
                    bmpProps.dpiY = dpiY;
                    g_app.viewer.deviceContext->CreateBitmapFromDxgiSurface(
                        surface.Get(), &bmpProps, g_app.viewer.backBuffer.GetAddressOf());
                    g_app.viewer.deviceContext->SetTarget(g_app.viewer.backBuffer.Get());
                }
            }
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        OnViewerPaint(hwnd);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_REFINE_DONE:
        OnRefineDone(hwnd, reinterpret_cast<RefineDoneMsg*>(lParam));
        return 0;

    case WM_GAUGE_PREVIEW_DONE:
        OnGaugePreviewDone(hwnd, reinterpret_cast<GaugePreviewDone*>(lParam));
        return 0;

    case WM_SHARP_DONE:
    {
        auto* m = reinterpret_cast<SharpDoneMsg*>(lParam);
        ComPtr<IWICBitmap> wic;
        wic.Attach(m->wic);
        const int serial = m->serial;
        delete m;
        SharpOnDone(hwnd, wic.Get(), serial);
        return 0;
    }

    case WM_UPSCALE_DONE:
        UpscaleOnDone(hwnd, lParam);
        return 0;

    case WM_TIMER:
    {
        if (UpscaleOnTimer(hwnd, wParam)) return 0;
        if (wParam == kSharpTimerId) { KillTimer(hwnd, kSharpTimerId); SharpRequest(hwnd); return 0; }
        if (wParam == kCursorTimerId) { OnCursorTimer(hwnd); return 0; }
        if (wParam != kAnimTimerId || !g_app.viewer.isAnimating) return 0;

        // 最小化時はアニメーション更新を停止（CPU/メモリ節約）
        if (IsIconic(GetAncestor(hwnd, GA_ROOT)))
            return 0;

        KillTimer(hwnd, kAnimTimerId);

        ULONGLONG now = GetTickCount64();
        ULONGLONG dt = now - g_app.viewer.lastAnimTick;
        if (dt > 5000) dt = 16; // 異常値ガード
        g_app.viewer.lastAnimTick = now;
        bool needRepaint = false;

        // anim1 (bitmap)
        auto& a1 = g_app.viewer.anim1;
        if (a1.IsActive())
        {
            a1.elapsed += (int)dt;
            if (a1.elapsed >= a1.nextDelay)
            {
                a1.elapsed = 0;
                int delay = 100;
                bool ok = false;
                if (a1.type == AnimState::Gif)
                    ok = GifDecodeNextFrame(a1, g_app.viewer.bitmap, delay);
                else if (a1.type == AnimState::WebP)
                    ok = WebPDecodeNextFrame(a1, g_app.viewer.bitmap, delay);
                else if (a1.type == AnimState::Apng)
                    ok = ApngDecodeNextFrame(a1, g_app.viewer.bitmap, delay);
                if (ok) a1.nextDelay = delay;
                needRepaint = true;
            }
        }

        // anim2 (bitmap2)
        auto& a2 = g_app.viewer.anim2;
        if (a2.IsActive())
        {
            a2.elapsed += (int)dt;
            if (a2.elapsed >= a2.nextDelay)
            {
                a2.elapsed = 0;
                int delay = 100;
                bool ok = false;
                if (a2.type == AnimState::Gif)
                    ok = GifDecodeNextFrame(a2, g_app.viewer.bitmap2, delay);
                else if (a2.type == AnimState::WebP)
                    ok = WebPDecodeNextFrame(a2, g_app.viewer.bitmap2, delay);
                else if (a2.type == AnimState::Apng)
                    ok = ApngDecodeNextFrame(a2, g_app.viewer.bitmap2, delay);
                if (ok) a2.nextDelay = delay;
                needRepaint = true;
            }
        }

        // レガシーアニメ（animFrames）
        if (!a1.IsActive() && !a2.IsActive() && !g_app.viewer.animFrames.empty())
        {
            g_app.viewer.animCurrentFrame = (g_app.viewer.animCurrentFrame + 1) % (int)g_app.viewer.animFrames.size();
            g_app.viewer.bitmap = g_app.viewer.animFrames[g_app.viewer.animCurrentFrame];
            needRepaint = true;
        }

        if (needRepaint)
            InvalidateRect(hwnd, nullptr, FALSE);

        // 次回タイマー間隔
        int r1 = a1.IsActive() ? (std::max)(1, a1.nextDelay - a1.elapsed) : INT_MAX;
        int r2 = a2.IsActive() ? (std::max)(1, a2.nextDelay - a2.elapsed) : INT_MAX;
        int next = (std::min)(r1, r2);
        if (next == INT_MAX)
        {
            // レガシーフォールバック
            if (!g_app.viewer.animFrames.empty())
                next = g_app.viewer.animDelays[g_app.viewer.animCurrentFrame];
            else
                next = 100;
        }
        g_app.viewer.animTimer = SetTimer(hwnd, kAnimTimerId, next, nullptr);
        return 0;
    }

    // === タッチ（ピンチで拡大・縮小、1 本指で動かす・払ってページをめくる）。タップは Windows がクリックに置き換える ===
    case WM_GESTURENOTIFY:
    {
        GESTURECONFIG configs[] = {
            { GID_ZOOM, GC_ZOOM, 0 },
            { GID_PAN, GC_PAN | GC_PAN_WITH_SINGLE_FINGER_VERTICALLY | GC_PAN_WITH_SINGLE_FINGER_HORIZONTALLY,
              GC_PAN_WITH_GUTTER | GC_PAN_WITH_INERTIA },
            { GID_ROTATE, 0, GC_ROTATE },
            { GID_TWOFINGERTAP, 0, GC_TWOFINGERTAP },
            { GID_PRESSANDTAP, 0, GC_PRESSANDTAP },
        };
        SetGestureConfig(hwnd, 0, _countof(configs), configs, sizeof(GESTURECONFIG));
        break; // DefWindowProc へ
    }

    case WM_GESTURE:
        if (HandleTouchGesture(hwnd, lParam)) return 0;
        break; // 処理しなかった物は DefWindowProc へ（そこで閉じられる）

    case WM_LBUTTONDOWN:
    {
        if (InPageGauge(hwnd, (short)HIWORD(lParam))) // 下の帯ではパン・端のクリックの代わりにページゲージ
        {
            g_downZone = ClickZone::None;
            if (OnGaugeLabel(hwnd, (short)LOWORD(lParam))) return 0; // ページ番号の上では何もしない
            StartGaugeDrag(hwnd, (short)LOWORD(lParam));
            return 0;
        }
        // パン開始準備（左のジェスチャーは ViewerCanPan が false の時だけ。command.cpp）（5px threshold で実際のパン開始を判定）
        g_app.viewer.panStart = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
        g_app.viewer.panScrollStartX = g_app.viewer.scrollX;
        g_app.viewer.panScrollStartY = g_app.viewer.scrollY;
        g_app.viewer.isPanning = false; // まだ開始しない
        g_downZone = ClickZoneOf(hwnd, (short)LOWORD(lParam), (short)HIWORD(lParam));
        SetCapture(hwnd);
        return 0;
    }

    case WM_MOUSEMOVE:
    {
        if (OnCursorMove(hwnd)) return 0;
        if (g_gaugeDragging)
        {
            const int i = GaugeIndexAt(hwnd, (short)LOWORD(lParam));
            if (i != g_gaugeDragIndex)
            {
                g_gaugeDragIndex = i;
                RequestGaugePreview(hwnd, i);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        if (GetCapture() == hwnd)
        {
            int mx = (short)LOWORD(lParam);
            int my = (short)HIWORD(lParam);
            int dx = mx - g_app.viewer.panStart.x;
            int dy = my - g_app.viewer.panStart.y;

            if (!g_app.viewer.isPanning)
            {
                // 5px threshold
                if ((dx * dx + dy * dy) >= 25 && IsImageOverflowing())
                {
                    g_app.viewer.isPanning = true;
                    g_downZone = ClickZone::None; // 動かしたのでクリックではない
                    SetHoverZone(hwnd, ClickZone::None);
                    SetCursor(LoadCursorW(nullptr, IDC_SIZEALL));
                }
            }

            if (g_app.viewer.isPanning)
            {
                float newX = g_app.viewer.panScrollStartX + dx;
                float newY = g_app.viewer.panScrollStartY + dy;
                if (newX != g_app.viewer.scrollX || newY != g_app.viewer.scrollY)
                {
                    g_app.viewer.scrollX = newX;
                    g_app.viewer.scrollY = newY;
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
        }
        else
        {
            SetGaugeHover(hwnd, InPageGauge(hwnd, (short)HIWORD(lParam)));
            if (g_gaugeHover) SetGaugeHoverIndex(hwnd, GaugeHoverIndexAt(hwnd, (short)LOWORD(lParam)));
            SetHoverZone(hwnd, ClickZoneOf(hwnd, (short)LOWORD(lParam), (short)HIWORD(lParam)));
            if ((g_hoverZone != ClickZone::None || g_gaugeHover) && !g_zoneTracking)
            {
                TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
                g_zoneTracking = TrackMouseEvent(&tme) != FALSE;
            }
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        g_zoneTracking = false;
        SetHoverZone(hwnd, ClickZone::None);
        if (!g_gaugeDragging) SetGaugeHover(hwnd, false);
        return 0;

    case WM_CAPTURECHANGED:
        if (g_gaugeDragging && (HWND)lParam != hwnd) // 離す前に捕捉を失った（ページは開かない）
        {
            g_gaugeDragging = false;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        break;

    case WM_SETCURSOR:
        if (g_cursorHidden && LOWORD(lParam) == HTCLIENT)
        {
            if (!CursorMoved()) { SetCursor(nullptr); return TRUE; }
            g_cursorHidden = false; // 動いた。この後の普段の処理で形を決める
        }
        if (LOWORD(lParam) == HTCLIENT && GetCapture() != hwnd)
        {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if ((InPageGauge(hwnd, pt.y) && !OnGaugeLabel(hwnd, pt.x)) || ClickZoneOf(hwnd, pt.x, pt.y) != ClickZone::None)
            {
                SetCursor(LoadCursorW(nullptr, IDC_HAND));
                return TRUE;
            }
        }
        break;

    case WM_LBUTTONUP:
    {
        if (g_gaugeDragging)
        {
            g_gaugeDragging = false; // 捕捉を外す前に（WM_CAPTURECHANGED で取り消しにしない）
            if (GetCapture() == hwnd) ReleaseCapture();
            const int index = g_gaugeDragIndex;
            g_gaugeHover = InPageGauge(hwnd, (short)HIWORD(lParam));
            g_gaugeHoverIndex = g_gaugeHover ? GaugeHoverIndexAt(hwnd, (short)LOWORD(lParam)) : -1;
            InvalidateRect(hwnd, nullptr, FALSE);
            if (PageGaugeActive() && index != g_app.nav.currentFileIndex
                && index >= 0 && index < (int)g_app.nav.viewableFiles.size())
                GoToFile(index);
            return 0;
        }
        if (GetCapture() == hwnd)
        {
            const bool panned = g_app.viewer.isPanning;
            g_app.viewer.isPanning = false;
            ReleaseCapture();
            if (!g_cursorHidden) SetCursor(LoadCursorW(nullptr, IDC_ARROW)); // 隠したまま押した時は隠したまま
            // 端で押して、動かさずに同じ端で離したら、その操作
            const ClickZone down = g_downZone;
            g_downZone = ClickZone::None;
            if (!panned && down != ClickZone::None && ClickZoneOf(hwnd, (short)LOWORD(lParam), (short)HIWORD(lParam)) == down)
                RunClickZone(down);
        }
        return 0;
    }

    case WM_LBUTTONDBLCLK:
    {
        if (InPageGauge(hwnd, (short)HIWORD(lParam))) // ページゲージでは2回目の押下として扱う（全画面にしない）
        {
            if (!OnGaugeLabel(hwnd, (short)LOWORD(lParam))) StartGaugeDrag(hwnd, (short)LOWORD(lParam));
            return 0;
        }
        // 割り当てのあるマスでは全画面にしない。ページ・本の移動は2回目のクリックとしてもう一度（速く続けて押した時）。
        // 切り替えなどの操作は2回続けると元に戻ってしまうので、2回目は何もしない。割り当ての無い所は今まで通り
        const ClickZone zone = ClickZoneOf(hwnd, (short)LOWORD(lParam), (short)HIWORD(lParam));
        if (zone != ClickZone::None)
        {
            const std::wstring action = ZoneAction(zone);
            if (action == L"prev_page" || action == L"next_page" || action == L"prev_archive" || action == L"next_archive" ||
                action == kZonePrevBook || action == kZoneNextBook)
                RunClickZone(zone);
        }
        else PostDoubleClick();
        return 0;
    }

    case WM_RBUTTONUP:
    {
        POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
        ClientToScreen(hwnd, &pt);
        PostMessageW(g_app.wnd.hwndMain, WM_SHOW_CONTEXT_MENU, 1, MAKELPARAM(pt.x, pt.y));
        return 0;
    }

    case WM_CORRECTION_SCOPE:
        UpdateViewerToolbarState();
        CorrectionDialogSync();
        return 0;

    case WM_DROPFILES:
    {
        OpenDroppedFiles((HDROP)wParam);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool RegisterViewerClass(HINSTANCE hInst)
{
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = ViewerWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"KarikariViewer";
    return RegisterClassExW(&wc) != 0;
}

HWND CreateViewer(HWND parent, HINSTANCE hInst)
{
    HWND hwnd = CreateWindowExW(
        WS_EX_ACCEPTFILES,
        L"KarikariViewer", nullptr,
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, // 重ねたツールバー（autoHideViewerToolbar）の上に描かない
        0, 0, 100, 100,
        parent, (HMENU)(UINT_PTR)IDC_VIEWER, hInst, nullptr);
    g_app.wnd.hwndViewer = hwnd;
    return hwnd;
}

// === GIFメタデータヘルパー ===
static UINT GetMetadataUI2(IWICMetadataQueryReader* meta, const wchar_t* name, UINT def)
{
    PROPVARIANT val; PropVariantInit(&val);
    if (SUCCEEDED(meta->GetMetadataByName(name, &val)) && val.vt == VT_UI2)
    { UINT r = val.uiVal; PropVariantClear(&val); return r; }
    PropVariantClear(&val); return def;
}
static UINT GetMetadataUI1(IWICMetadataQueryReader* meta, const wchar_t* name, UINT def)
{
    PROPVARIANT val; PropVariantInit(&val);
    if (SUCCEEDED(meta->GetMetadataByName(name, &val)) && val.vt == VT_UI1)
    { UINT r = val.bVal; PropVariantClear(&val); return r; }
    PropVariantClear(&val); return def;
}

// === GIFストリーミング: 1フレーム合成してD2Dビットマップを返す ===
static bool GifDecodeNextFrame(AnimState& anim, ComPtr<ID2D1Bitmap>& outBmp, int& outDelay)
{
    auto& v = g_app.viewer;
    if (!anim.gifDecoder || !anim.gifCanvas || !v.wicFactory || !v.deviceContext) return false;

    if (anim.gifCurrentFrame >= anim.gifFrameCount)
    {
        // ループ: キャンバスクリアして先頭へ
        anim.gifCurrentFrame = 0;
        ComPtr<IWICBitmapLock> lock;
        WICRect lockRc = { 0, 0, (int)anim.gifCanvasW, (int)anim.gifCanvasH };
        if (FAILED(anim.gifCanvas->Lock(&lockRc, WICBitmapLockWrite, lock.GetAddressOf()))) return false;
        UINT bufSize = 0; BYTE* pBuf = nullptr;
        lock->GetDataPointer(&bufSize, &pBuf);
        if (pBuf) memset(pBuf, 0, bufSize);
    }

    ComPtr<IWICBitmapFrameDecode> frame;
    if (FAILED(anim.gifDecoder->GetFrame(anim.gifCurrentFrame, frame.GetAddressOf()))) return false;

    int delay = 100;
    UINT frameLeft = 0, frameTop = 0, disposal = 0;
    ComPtr<IWICMetadataQueryReader> meta;
    if (SUCCEEDED(frame->GetMetadataQueryReader(meta.GetAddressOf())))
    {
        delay = (int)GetMetadataUI2(meta.Get(), L"/grctlext/Delay", 10) * 10;
        disposal = GetMetadataUI1(meta.Get(), L"/grctlext/Disposal", 0);
        frameLeft = GetMetadataUI2(meta.Get(), L"/imgdesc/Left", 0);
        frameTop = GetMetadataUI2(meta.Get(), L"/imgdesc/Top", 0);
    }
    if (delay < 20) delay = 20;
    outDelay = delay;

    // disposal=3: 合成前のキャンバスを保存
    if (disposal == 3 && anim.gifPrevCanvas)
    {
        ComPtr<IWICBitmapLock> srcLock, dstLock;
        WICRect lockRc = { 0, 0, (int)anim.gifCanvasW, (int)anim.gifCanvasH };
        if (SUCCEEDED(anim.gifCanvas->Lock(&lockRc, WICBitmapLockRead, srcLock.GetAddressOf())) &&
            SUCCEEDED(anim.gifPrevCanvas->Lock(&lockRc, WICBitmapLockWrite, dstLock.GetAddressOf())))
        {
            UINT srcSize = 0, dstSize = 0; BYTE* pSrc = nullptr; BYTE* pDst = nullptr;
            srcLock->GetDataPointer(&srcSize, &pSrc);
            dstLock->GetDataPointer(&dstSize, &pDst);
            if (pSrc && pDst) memcpy(pDst, pSrc, (std::min)(srcSize, dstSize));
        }
    }

    // フレームをPBGRA変換
    ComPtr<IWICFormatConverter> converter;
    if (FAILED(v.wicFactory->CreateFormatConverter(converter.GetAddressOf()))) return false;
    if (FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA,
        WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) return false;

    UINT frameW = 0, frameH = 0;
    converter->GetSize(&frameW, &frameH);
    if (!IsAnimSizeAllowed(frameW, frameH)) return false;
    UINT frameStride = frameW * 4;
    std::vector<BYTE> framePixels;
    try { framePixels.resize((size_t)frameStride * frameH); } catch (const std::bad_alloc&) { return false; }
    if (FAILED(converter->CopyPixels(nullptr, frameStride, (UINT)framePixels.size(), framePixels.data()))) return false;

    // キャンバスにフレームを合成
    {
        ComPtr<IWICBitmapLock> lock;
        WICRect lockRc = { 0, 0, (int)anim.gifCanvasW, (int)anim.gifCanvasH };
        if (FAILED(anim.gifCanvas->Lock(&lockRc, WICBitmapLockWrite, lock.GetAddressOf()))) return false;
        UINT canvasStride = 0; lock->GetStride(&canvasStride);
        UINT bufSize = 0; BYTE* pCanvas = nullptr;
        lock->GetDataPointer(&bufSize, &pCanvas);
        if (!pCanvas) return false;

        const BlitSize clip = ClipToCanvas(anim.gifCanvasW, anim.gifCanvasH, frameLeft, frameTop, frameW, frameH);
        for (UINT y = 0; y < clip.h; y++)
        {
            BYTE* dst = pCanvas + (size_t)(frameTop + y) * canvasStride + (size_t)frameLeft * 4;
            BYTE* src = framePixels.data() + (size_t)y * frameStride;
            const UINT copyW = clip.w;
            for (UINT x = 0; x < copyW; x++)
            {
                BYTE a = src[x * 4 + 3];
                if (a > 0) memcpy(dst + x * 4, src + x * 4, 4);
            }
        }
    }

    // キャンバスからD2Dビットマップ（CopyFromMemoryで再利用）
    {
        ComPtr<IWICBitmapLock> lock;
        WICRect lockRc = { 0, 0, (int)anim.gifCanvasW, (int)anim.gifCanvasH };
        if (FAILED(anim.gifCanvas->Lock(&lockRc, WICBitmapLockRead, lock.GetAddressOf()))) return false;
        UINT stride = 0; UINT bufSz = 0; BYTE* pBuf = nullptr;
        lock->GetStride(&stride);
        lock->GetDataPointer(&bufSz, &pBuf);

        bool reused = false;
        if (outBmp)
        {
            auto sz = outBmp->GetPixelSize();
            if (sz.width == anim.gifCanvasW && sz.height == anim.gifCanvasH)
                reused = SUCCEEDED(outBmp->CopyFromMemory(nullptr, pBuf, stride));
        }
        if (!reused)
        {
            outBmp.Reset();
            D2D1_BITMAP_PROPERTIES props = D2D1::BitmapProperties(
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
            if (FAILED(v.deviceContext->CreateBitmap(
                D2D1::SizeU(anim.gifCanvasW, anim.gifCanvasH), pBuf, stride, props, outBmp.GetAddressOf()))) return false;
        }
    }

    // disposal 処理
    if (disposal == 2)
    {
        ComPtr<IWICBitmapLock> lock;
        const BlitSize clip = ClipToCanvas(anim.gifCanvasW, anim.gifCanvasH, frameLeft, frameTop, frameW, frameH);
        WICRect lockRc = { (int)frameLeft, (int)frameTop, (int)clip.w, (int)clip.h };
        if (clip.w > 0 && clip.h > 0)
            if (SUCCEEDED(anim.gifCanvas->Lock(&lockRc, WICBitmapLockWrite, lock.GetAddressOf())))
            {
                UINT stride = 0; UINT bufSz = 0; BYTE* pBuf = nullptr;
                lock->GetStride(&stride); lock->GetDataPointer(&bufSz, &pBuf);
                if (pBuf) for (UINT y = 0; y < clip.h; y++) memset(pBuf + (size_t)y * stride, 0, (size_t)clip.w * 4);
            }
    }
    else if (disposal == 3 && anim.gifPrevCanvas)
    {
        ComPtr<IWICBitmapLock> srcLock, dstLock;
        WICRect lockRc = { 0, 0, (int)anim.gifCanvasW, (int)anim.gifCanvasH };
        if (SUCCEEDED(anim.gifPrevCanvas->Lock(&lockRc, WICBitmapLockRead, srcLock.GetAddressOf())) &&
            SUCCEEDED(anim.gifCanvas->Lock(&lockRc, WICBitmapLockWrite, dstLock.GetAddressOf())))
        {
            UINT srcSize = 0, dstSize = 0; BYTE* pSrc = nullptr; BYTE* pDst = nullptr;
            srcLock->GetDataPointer(&srcSize, &pSrc);
            dstLock->GetDataPointer(&dstSize, &pDst);
            if (pSrc && pDst) memcpy(pDst, pSrc, (std::min)(srcSize, dstSize));
        }
    }

    anim.gifCurrentFrame++;
    return true;
}

// === WebPストリーミング: 1フレームデコードしてD2Dビットマップを返す ===
static bool WebPDecodeNextFrame(AnimState& anim, ComPtr<ID2D1Bitmap>& outBmp, int& outDelay)
{
    auto* dec = GetWebPDecoder(anim);
    if (!dec) return false;

    if (!WebPAnimDecoderHasMoreFrames(dec))
    {
        // ループ: デコーダを再作成して先頭に戻す
        WebPAnimDecoderDelete(dec);
        WebPData webpData;
        webpData.bytes = anim.webpFileData.data();
        webpData.size = anim.webpFileData.size();
        WebPAnimDecoderOptions decOpts;
        WebPAnimDecoderOptionsInit(&decOpts);
        decOpts.color_mode = MODE_BGRA;
        dec = WebPAnimDecoderNew(&webpData, &decOpts);
        anim.webpDecoder = dec;
        anim.webpPrevTimestamp = 0;
        if (!dec) return false;
    }

    uint8_t* buf = nullptr;
    int timestamp = 0;
    if (!WebPAnimDecoderGetNext(dec, &buf, &timestamp)) return false;

    int delay = timestamp - anim.webpPrevTimestamp;
    if (delay < 20) delay = 20;
    outDelay = delay;
    anim.webpPrevTimestamp = timestamp;

    UINT stride = anim.webpCanvasW * 4;
    bool reused = false;
    if (outBmp)
    {
        auto sz = outBmp->GetPixelSize();
        if (sz.width == anim.webpCanvasW && sz.height == anim.webpCanvasH)
            reused = SUCCEEDED(outBmp->CopyFromMemory(nullptr, buf, stride));
    }
    if (!reused)
    {
        D2D1_BITMAP_PROPERTIES props = D2D1::BitmapProperties(
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        ComPtr<ID2D1Bitmap> bmp;
        if (SUCCEEDED(g_app.viewer.deviceContext->CreateBitmap(
            D2D1::SizeU(anim.webpCanvasW, anim.webpCanvasH),
            buf, stride, props, bmp.GetAddressOf())))
            outBmp = bmp;
        else
            return false;
    }
    return true;
}

// === ファイルをバイト配列として読み込む ===
static bool ReadFileToBytes(const std::wstring& path, std::vector<BYTE>& out)
{
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(hFile, &sz) || sz.QuadPart == 0 || sz.QuadPart > 512LL * 1024 * 1024) {
        CloseHandle(hFile); return false;
    }
    out.resize((size_t)sz.QuadPart);
    DWORD read;
    ReadFile(hFile, out.data(), (DWORD)out.size(), &read, nullptr);
    CloseHandle(hFile);
    return read == (DWORD)out.size();
}

// === WebPアニメーション読み込み（libwebp） ===
static bool TryLoadWebPAnimation(const std::wstring& path, AnimState& anim, ComPtr<ID2D1Bitmap>& outBmp)
{
    auto& v = g_app.viewer;

    // ファイルorメモリから読み込み
    std::wstring arcPath, entryPath;
    if (SplitArchivePath(path, arcPath, entryPath))
    {
        auto cached = StreamCacheGet(path);
        if (cached)
            anim.webpFileData.assign(cached->begin(), cached->end());
        else
        {
            std::vector<BYTE> buf;
            if (!ExtractToMemory(arcPath, entryPath, buf)) return false;
            anim.webpFileData = std::move(buf);
        }
    }
    else
    {
        if (!ReadFileToBytes(path, anim.webpFileData)) return false;
    }

    WebPData webpData;
    webpData.bytes = anim.webpFileData.data();
    webpData.size = anim.webpFileData.size();

    // アニメーションかチェック
    WebPDemuxer* demux = WebPDemux(&webpData);
    if (!demux) return false;
    UINT frameCount = WebPDemuxGetI(demux, WEBP_FF_FRAME_COUNT);
    anim.webpCanvasW = WebPDemuxGetI(demux, WEBP_FF_CANVAS_WIDTH);
    anim.webpCanvasH = WebPDemuxGetI(demux, WEBP_FF_CANVAS_HEIGHT);
    WebPDemuxDelete(demux);

    if (frameCount <= 1 || !IsAnimSizeAllowed(anim.webpCanvasW, anim.webpCanvasH)) { anim.webpFileData.clear(); return false; }

    // WebPAnimDecoder作成
    WebPAnimDecoderOptions decOpts;
    WebPAnimDecoderOptionsInit(&decOpts);
    decOpts.color_mode = MODE_BGRA;
    auto* dec = WebPAnimDecoderNew(&webpData, &decOpts);
    if (!dec) { anim.webpFileData.clear(); return false; }
    anim.webpDecoder = dec;
    anim.webpPrevTimestamp = 0;

    // 最初のフレームをデコード
    uint8_t* buf = nullptr;
    int timestamp = 0;
    if (!WebPAnimDecoderGetNext(dec, &buf, &timestamp))
    {
        WebPAnimDecoderDelete(dec);
        anim.webpDecoder = nullptr;
        anim.webpFileData.clear();
        return false;
    }

    UINT stride = anim.webpCanvasW * 4;
    D2D1_BITMAP_PROPERTIES props = D2D1::BitmapProperties(
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
    ComPtr<ID2D1Bitmap> bmp;
    if (FAILED(v.deviceContext->CreateBitmap(
        D2D1::SizeU(anim.webpCanvasW, anim.webpCanvasH), buf, stride, props, bmp.GetAddressOf())))
    {
        WebPAnimDecoderDelete(dec);
        anim.webpDecoder = nullptr;
        anim.webpFileData.clear();
        return false;
    }
    outBmp = bmp;
    anim.webpPrevTimestamp = timestamp;
    anim.nextDelay = (timestamp > 0) ? timestamp : 100;
    anim.elapsed = 0;
    anim.type = AnimState::WebP;
    return true;
}

// === GIFアニメーション読み込み（WICストリーミング） ===
static bool TryLoadGifAnimation(const std::wstring& path, AnimState& anim, ComPtr<ID2D1Bitmap>& outBmp)
{
    auto& v = g_app.viewer;
    if (!v.wicFactory || !v.deviceContext) return false;

    // 書庫内GIF対応: メモリからWICデコーダ作成
    std::wstring arcPath, entryPath;
    if (SplitArchivePath(path, arcPath, entryPath))
    {
        auto cached = StreamCacheGet(path);
        if (!cached)
        {
            std::vector<BYTE> buf;
            if (!ExtractToMemory(arcPath, entryPath, buf)) return false;
            cached = std::make_shared<const std::vector<BYTE>>(std::move(buf));
        }
        anim.gifData = cached;
    }
    else
    {
        // ファイルから直接デコードすると、表示中ずっと開いたままになり削除・改名できない
        std::vector<BYTE> buf;
        if (!ReadFileToBytes(path, buf)) return false;
        anim.gifData = std::make_shared<const std::vector<BYTE>>(std::move(buf));
    }

    // デコーダは後のフレームでも元データを読むため、anim が生きている間は gifData を保持する
    {
        ComPtr<IWICStream> stream;
        if (FAILED(v.wicFactory->CreateStream(stream.GetAddressOf()))) return false;
        if (FAILED(stream->InitializeFromMemory(const_cast<BYTE*>(anim.gifData->data()), (DWORD)anim.gifData->size()))) return false;
        if (FAILED(v.wicFactory->CreateDecoderFromStream(
            stream.Get(), nullptr, WICDecodeMetadataCacheOnLoad, anim.gifDecoder.GetAddressOf()))) return false;
    }

    anim.gifDecoder->GetFrameCount(&anim.gifFrameCount);
    if (anim.gifFrameCount <= 1) { anim.gifDecoder.Reset(); return false; }

    // キャンバスサイズ取得（GIFグローバルメタデータ）
    ComPtr<IWICMetadataQueryReader> globalMeta;
    anim.gifCanvasW = 0; anim.gifCanvasH = 0;
    if (SUCCEEDED(anim.gifDecoder->GetMetadataQueryReader(globalMeta.GetAddressOf())))
    {
        anim.gifCanvasW = GetMetadataUI2(globalMeta.Get(), L"/logscrdesc/Width", 0);
        anim.gifCanvasH = GetMetadataUI2(globalMeta.Get(), L"/logscrdesc/Height", 0);
    }
    if (anim.gifCanvasW == 0 || anim.gifCanvasH == 0)
    {
        // フォールバック: 最初のフレームサイズ
        ComPtr<IWICBitmapFrameDecode> f0;
        if (SUCCEEDED(anim.gifDecoder->GetFrame(0, f0.GetAddressOf())))
            f0->GetSize(&anim.gifCanvasW, &anim.gifCanvasH);
    }
    if (!IsAnimSizeAllowed(anim.gifCanvasW, anim.gifCanvasH)) { anim.gifDecoder.Reset(); return false; }

    // キャンバス作成
    v.wicFactory->CreateBitmap(anim.gifCanvasW, anim.gifCanvasH, GUID_WICPixelFormat32bppPBGRA,
        WICBitmapCacheOnLoad, anim.gifCanvas.GetAddressOf());
    v.wicFactory->CreateBitmap(anim.gifCanvasW, anim.gifCanvasH, GUID_WICPixelFormat32bppPBGRA,
        WICBitmapCacheOnLoad, anim.gifPrevCanvas.GetAddressOf());
    if (!anim.gifCanvas) { anim.gifDecoder.Reset(); return false; }

    anim.gifCurrentFrame = 0;
    anim.type = AnimState::Gif;

    // 最初のフレーム
    int delay = 100;
    if (!GifDecodeNextFrame(anim, outBmp, delay)) { anim.gifDecoder.Reset(); anim.gifCanvas.Reset(); return false; }
    anim.nextDelay = delay;
    anim.elapsed = 0;
    return true;
}

// === APNG（動く PNG） ===
// 動く PNG らしいか。ファイルは先頭 64KB だけ、書庫の中は展開済みのバイトで見る（普通の PNG のページで全部を読み直さない）
static bool LooksLikeApng(const std::wstring& path)
{
    std::wstring arcPath, entryPath;
    if (SplitArchivePath(path, arcPath, entryPath))
    {
        auto cached = StreamCacheGet(path);
        return cached && ApngIsAnimated(cached->data(), cached->size());
    }
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) return false;
    std::vector<BYTE> head(64 * 1024);
    DWORD read = 0;
    const BOOL ok = ReadFile(hFile, head.data(), (DWORD)head.size(), &read, nullptr);
    CloseHandle(hFile);
    return ok && ApngIsAnimated(head.data(), read);
}

// コマの PNG を WIC で読んで PBGRA（隙間なし）にする
static bool DecodeApngFramePixels(const ApngFrame& f, std::vector<BYTE>& out)
{
    auto& v = g_app.viewer;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICBitmapSource> converted;
    if (FAILED(v.wicFactory->CreateStream(stream.GetAddressOf()))) return false;
    if (FAILED(stream->InitializeFromMemory(const_cast<BYTE*>(f.png.data()), (DWORD)f.png.size()))) return false;
    if (FAILED(v.wicFactory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf()))) return false;
    if (FAILED(decoder->GetFrame(0, frame.GetAddressOf()))) return false;
    UINT w = 0, h = 0;
    frame->GetSize(&w, &h);
    if (w != f.w || h != f.h) return false;
    if (FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA, frame.Get(), converted.GetAddressOf()))) return false;
    out.resize((size_t)w * h * 4);
    return SUCCEEDED(converted->CopyPixels(nullptr, w * 4, (UINT)out.size(), out.data()));
}

// 次のコマを描く先に重ねて、D2D のビットマップにする
static bool ApngDecodeNextFrame(AnimState& anim, ComPtr<ID2D1Bitmap>& outBmp, int& outDelay)
{
    if (!anim.apng || anim.apng->frames.empty() || !g_app.viewer.deviceContext) return false;
    const ApngFile& file = *anim.apng;
    const UINT W = file.width, H = file.height;
    UINT i = anim.apngFrame % (UINT)file.frames.size();
    if (i == 0)
        std::fill(anim.apngCanvas.begin(), anim.apngCanvas.end(), (BYTE)0); // 最初に戻る時は空から
    else
    {
        // 前のコマの後始末
        const ApngFrame& p = file.frames[i - 1];
        if (p.dispose == 1 || (p.dispose == 2 && anim.apngPrev.size() != anim.apngCanvas.size()))
            ApngClear(anim.apngCanvas.data(), W, p.x, p.y, p.w, p.h);
        else if (p.dispose == 2)
            anim.apngCanvas = anim.apngPrev;
    }
    const ApngFrame& f = file.frames[i];
    if (f.dispose == 2 && i > 0) anim.apngPrev = anim.apngCanvas; // 1 コマ目の「前に戻す」は「消す」と同じ
    else anim.apngPrev.clear();

    std::vector<BYTE> pixels;
    if (DecodeApngFramePixels(f, pixels))
        ApngBlend(anim.apngCanvas.data(), W, pixels.data(), f.x, f.y, f.w, f.h, f.blend);
    outDelay = f.delayMs;
    anim.apngFrame = (i + 1) % (UINT)file.frames.size();

    const UINT stride = W * 4;
    if (outBmp)
    {
        const auto sz = outBmp->GetPixelSize();
        if (sz.width == W && sz.height == H && SUCCEEDED(outBmp->CopyFromMemory(nullptr, anim.apngCanvas.data(), stride)))
            return true;
    }
    const D2D1_BITMAP_PROPERTIES props = D2D1::BitmapProperties(
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
    ComPtr<ID2D1Bitmap> bmp;
    if (FAILED(g_app.viewer.deviceContext->CreateBitmap(D2D1::SizeU(W, H), anim.apngCanvas.data(), stride, props, bmp.GetAddressOf())))
        return false;
    outBmp = bmp;
    return true;
}

static bool TryLoadApngAnimation(const std::wstring& path, AnimState& anim, ComPtr<ID2D1Bitmap>& outBmp)
{
    if (!g_app.viewer.wicFactory || !g_app.viewer.deviceContext || !LooksLikeApng(path)) return false;
    std::vector<BYTE> bytes;
    std::wstring arcPath, entryPath;
    if (SplitArchivePath(path, arcPath, entryPath))
    {
        auto cached = StreamCacheGet(path);
        if (cached) bytes.assign(cached->begin(), cached->end());
        else if (!ExtractToMemory(arcPath, entryPath, bytes)) return false;
    }
    else if (!ReadFileToBytes(path, bytes)) return false;

    auto file = std::make_shared<ApngFile>(ParseApng(bytes.data(), bytes.size()));
    if (file->frames.size() < 2 || !IsAnimSizeAllowed(file->width, file->height)) return false;
    anim.apng = file;
    anim.apngCanvas.assign((size_t)file->width * file->height * 4, 0);
    anim.apngPrev.clear();
    anim.apngFrame = 0;
    int delay = 100;
    if (!ApngDecodeNextFrame(anim, outBmp, delay)) { AnimStateReset(anim); return false; }
    anim.type = AnimState::Apng;
    anim.nextDelay = delay;
    anim.elapsed = 0;
    return true;
}

// === アニメーション試行（WebP→GIF の順） ===
bool TryLoadAnimation(const std::wstring& path, AnimState& anim, ComPtr<ID2D1Bitmap>& outBmp)
{
    const wchar_t* ext = PathFindExtensionW(path.c_str());
    if (!ext) return false;
    if (_wcsicmp(ext, L".png") == 0) return TryLoadApngAnimation(path, anim, outBmp);
    if (_wcsicmp(ext, L".webp") == 0) return TryLoadWebPAnimation(path, anim, outBmp);
    if (_wcsicmp(ext, L".gif") == 0) return TryLoadGifAnimation(path, anim, outBmp);
    return false;
}

void ViewerStopAnimation()
{
    if (g_app.viewer.animTimer)
    {
        KillTimer(g_app.wnd.hwndViewer, kAnimTimerId);
        g_app.viewer.animTimer = 0;
    }
    g_app.viewer.isAnimating = false;
    AnimStateReset(g_app.viewer.anim1);
    AnimStateReset(g_app.viewer.anim2);

    // レガシー cleanup
    g_app.viewer.animFrames.clear();
    g_app.viewer.animDelays.clear();
    g_app.viewer.animCurrentFrame = 0;
}

void ViewerLoadImage(const std::wstring& path)
{
    if (!g_app.viewer.deviceContext) return;

    ViewerStopAnimation();
    g_app.viewer.bitmap.Reset();
    g_app.viewer.bitmap2.Reset();
    g_app.viewer.isSpreadActive = false;

    // アニメーション試行
    if (TryLoadAnimation(path, g_app.viewer.anim1, g_app.viewer.bitmap))
    {
        g_app.viewer.isAnimating = true;
        g_app.viewer.lastAnimTick = GetTickCount64();
        g_app.nav.currentPath = path;
        ViewerResetView();
        g_app.viewer.animTimer = SetTimer(g_app.wnd.hwndViewer, kAnimTimerId, 16, nullptr);
        InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
        return;
    }

    // 通常の静止画
    if (LoadBitmapCached(path, g_app.viewer.bitmap))
    {
        g_app.nav.currentPath = path;
        ViewerResetView();
        InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
    }
}

// --- 非同期デコード ---
// COM RAII ラッパー（スレッドごとに初期化/解放）
struct AsyncComInitGuard {
    bool initialized = false;
    AsyncComInitGuard() { initialized = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)); }
    ~AsyncComInitGuard() { if (initialized) CoUninitialize(); }
};
// 変数は関数の中に置く（使った時に初めて作る）。外に置くと、karikari で作る全部のスレッド（Windows の部品が作る物も）を
// 始まった時に MTA にしてしまい、STA が要る Windows の画面（パスワードなど）がスレッドを作り続けて固まる
static IWICImagingFactory* GetAsyncWicFactory()
{
    static thread_local AsyncComInitGuard tl_asyncComInit;
    static thread_local ComPtr<IWICImagingFactory> tl_asyncWicFactory;
    (void)tl_asyncComInit;
    if (!tl_asyncWicFactory)
    {
        CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                         IID_PPV_ARGS(tl_asyncWicFactory.GetAddressOf()));
    }
    return tl_asyncWicFactory.Get();
}

// g_asyncDecodeGeneration はファイル先頭で定義済み

int GetAsyncDecodeGeneration() { return g_asyncDecodeGeneration.load(); }
void InvalidateAsyncDecode() { ++g_asyncDecodeGeneration; }

void ViewerStartAnimationIfNeeded(const std::wstring& path1, const std::wstring& path2)
{
    auto isAnimExt = [](const std::wstring& p) {
        const wchar_t* ext = PathFindExtensionW(p.c_str());
        return ext && (_wcsicmp(ext, L".gif") == 0 || _wcsicmp(ext, L".webp") == 0 || _wcsicmp(ext, L".png") == 0);
    };
    bool a1 = false, a2 = false;
    if (isAnimExt(path1))
        a1 = TryLoadAnimation(path1, g_app.viewer.anim1, g_app.viewer.bitmap);
    if (!path2.empty() && isAnimExt(path2))
        a2 = TryLoadAnimation(path2, g_app.viewer.anim2, g_app.viewer.bitmap2);
    if (a1 || a2) {
        ++g_asyncDecodeGeneration; // アニメ開始後の古い非同期結果を無効化
        g_app.viewer.isAnimating = true;
        g_app.viewer.lastAnimTick = GetTickCount64();
        g_app.viewer.animTimer = SetTimer(g_app.wnd.hwndViewer, kAnimTimerId, 16, nullptr);
    }
}

bool IsConfirmedAnimation(const std::wstring& path)
{
    const wchar_t* ext = PathFindExtensionW(path.c_str());
    if (!ext || (_wcsicmp(ext, L".gif") != 0 && _wcsicmp(ext, L".webp") != 0))
        return false;
    UINT w = 0, h = 0, fc = 0;
    if (GetImageSize(path, w, h, true, &fc) && fc > 1) return true;
    return false;
}

// ソリッド書庫なら、表示するページから進行方向の数枚をまとめて展開する処理を始める（UI スレッドから呼ぶ）。
// 始めたら、表示側が待つべき時間（ExtractOptions::leadMs）を返す
static int StartSolidWindow(const std::wstring& path, int generation)
{
    constexpr int kWindowPages = 12;
    std::wstring arcPath, entryPath;
    if (!SplitArchivePath(path, arcPath, entryPath) || !IsSolidArchive(arcPath) || StreamCacheGet(path)) return 0;

    struct Ctx { std::wstring arc, target; std::vector<std::wstring> entries; int generation; };
    auto ctx = std::make_unique<Ctx>();
    ctx->arc = arcPath;
    ctx->target = entryPath;
    ctx->generation = generation;
    ctx->entries.push_back(entryPath);
    const auto& files = g_app.nav.viewableFiles;
    const int dir = (g_app.nav.lastNavDirection < 0) ? -1 : 1;
    auto add = [&](int idx) {
        if (idx < 0 || idx >= (int)files.size()) return false;
        std::wstring arc, entry;
        if (!IsImageFile(files[idx]) || !SplitArchivePath(files[idx], arc, entry)
            || _wcsicmp(arc.c_str(), arcPath.c_str()) != 0) return false;
        ctx->entries.push_back(entry);
        return true;
    };
    // 進行方向を優先し、端に近くて余れば反対側も取る（末尾へ飛んだ直後に戻る場合など）
    const int cur = g_app.nav.currentFileIndex;
    add(cur - dir); // 見開きの相手・引き返した場合
    for (int i = 1; i < kWindowPages && (int)ctx->entries.size() < kWindowPages; i++) add(cur + i * dir);
    for (int i = 2; i < kWindowPages && (int)ctx->entries.size() < kWindowPages; i++) add(cur - i * dir);

    if (TaskSubmit([](void* p) {
            std::unique_ptr<Ctx> c(static_cast<Ctx*>(p));
            const int gen = c->generation;
            ExtractWindow(c->arc, c->target, c->entries, [gen] { return gen != g_asyncDecodeGeneration.load(); });
        }, ctx.get()))
    {
        ctx.release();
        return 200;
    }
    return 0;
}

void ViewerLoadImageAsync(const std::wstring& path)
{
    // アニメーションGIF/WebPはストリーミングデコード（書庫内対応）
    {
        const wchar_t* ext = PathFindExtensionW(path.c_str());
        if (ext && (_wcsicmp(ext, L".gif") == 0 || _wcsicmp(ext, L".webp") == 0))
        {
            // サイズキャッシュでフレーム数を確認（cacheOnly=trueでI/Oなし）
            UINT tw = 0, th = 0, tfc = 0;
            bool sizeKnown = GetImageSize(path, tw, th, true, &tfc);

            // 確実にアニメーション（フレーム数>1）の場合のみ同期パスで試行
            // サイズ不明の場合は非同期デコードに任せる（メインスレッドで書庫展開しない）
            if (sizeKnown && tfc > 1)
            {
                ViewerStopAnimation();

                ComPtr<ID2D1Bitmap> animBmp;
                AnimState animState;
                if (TryLoadAnimation(path, animState, animBmp))
                {
                    ++g_asyncDecodeGeneration;
                    g_app.viewer.anim1 = std::move(animState);
                    g_app.viewer.bitmap = animBmp;
                    g_app.viewer.bitmap2.Reset();
                    g_app.viewer.isSpreadActive = false;
                    g_app.viewer.isAnimating = true;
                    g_app.viewer.lastAnimTick = GetTickCount64();
                    g_app.nav.currentPath = path;
                    ViewerResetView();
                    g_app.viewer.animTimer = SetTimer(g_app.wnd.hwndViewer, kAnimTimerId, 16, nullptr);
                    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
                    return;
                }
            }
            // 静止画 or サイズ不明: 通常の非同期デコードへフォールバック
        }
    }

    // キャッシュヒット時は即表示（先読みが終わって取っておいたものも使う）
    PrefetchPromoteHeld(path);
    auto cached = CacheGet(path);
    if (cached)
    {
        ++g_asyncDecodeGeneration; // 保留中の非同期デコード結果を無効化
        ViewerStopAnimation();
        g_app.viewer.bitmap = cached;
        g_app.viewer.bitmap2.Reset();
        g_app.viewer.isSpreadActive = false;
        g_app.nav.currentPath = path;
        ViewerResetView();
        InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
        // キャッシュヒットでもアニメGIF/WebPならアニメ開始
        ViewerStartAnimationIfNeeded(path);
        return;
    }

    // キャッシュミス: 前の画像を維持したままバックグラウンドでデコード
    int generation = ++g_asyncDecodeGeneration;
    std::wstring pathCopy = path;

    struct AsyncDecodeResult {
        int generation;
        ComPtr<IWICBitmap> wicBitmap;
        std::wstring path;
        int leadMs;
        bool allowFast = false; // 画面の大きさで速く読んでよい（拡大していない）
        bool reduced = false;
    };

    auto result = std::make_unique<AsyncDecodeResult>(AsyncDecodeResult{ generation, {}, pathCopy, StartSolidWindow(path, generation) });
    result->allowFast = g_app.viewer.scaleMode != Original && g_app.viewer.zoom <= 1.0f;
    PrefetchHoldForForeground(generation); // 表示するまで、先読みの GPU 転送を後に回す

    const bool submitted = TaskSubmit([](void* ctx) {
        // unique_ptr で所有権を再取得（スコープアウト時に自動delete）
        std::unique_ptr<AsyncDecodeResult> r((AsyncDecodeResult*)ctx);
        IWICImagingFactory* factory = GetAsyncWicFactory();
        if (!factory) { return; }

        // 世代チェック（新しいリクエストが来ていたらスキップ）
        if (r->generation != g_asyncDecodeGeneration.load()) { return; }

        HRESULT hr;
        int error = LoadFailed;
        std::wstring arcPath, entryPath;
        if (SplitArchivePath(r->path, arcPath, entryPath))
        {
            // 書庫内画像: 表示中のページなので、別のページへ移るまで待つ
            ExtractOptions options;
            options.foreground = true;
            options.leadMs = r->leadMs;
            const int gen = r->generation;
            options.cancelled = [gen] { return gen != g_asyncDecodeGeneration.load(); };
            std::shared_ptr<const std::vector<BYTE>> data;
            const ExtractStatus status = ExtractPage(arcPath, entryPath, data, options);
            if (status == ExtractStatus::Cancelled) return;
            error = (status == ExtractStatus::Encrypted) ? LoadEncrypted : LoadFailed;
            hr = (status == ExtractStatus::Ok)
                ? DecodeMemoryToWicBitmap(data->data(), data->size(), factory, r->wicBitmap.GetAddressOf(),
                                          r->allowFast ? &r->reduced : nullptr)
                : E_FAIL;
        }
        else
        {
            hr = DecodeToWicBitmap(r->path, factory, r->wicBitmap.GetAddressOf(), r->allowFast ? &r->reduced : nullptr);
        }

        if (r->generation != g_asyncDecodeGeneration.load()) return;
        if (FAILED(hr)) r->wicBitmap.Reset();

        // UIスレッドに通知（パスを構造体で渡す）
        auto* msg = new AsyncDecodeDoneMsg{ r->wicBitmap.Detach(), r->path, r->generation, error, r->reduced };
        if (!PostMessageW(g_app.wnd.hwndMain, WM_ASYNC_DECODE_DONE, 0, (LPARAM)msg)) {
            if (msg->wicBmp) msg->wicBmp->Release();
            delete msg;
        }
        // r はスコープアウト時に自動delete
    }, result.get());

    if (submitted) result.release(); // 所有権をスレッドプールに移転
    // 投入できなかった場合、result のデストラクタが自動的に delete する
}

// === 速く読んだページを、普段の細かさに差し替える ===
struct RefineDoneMsg { IWICBitmap* wic; std::wstring path; unsigned epoch; };

void ViewerRefine(const std::wstring& path)
{
    struct Job { std::wstring path; unsigned epoch; };
    auto* job = new Job{ path, CacheEpoch() };
    if (!TaskSubmit([](void* ctx) {
            std::unique_ptr<Job> j(static_cast<Job*>(ctx));
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); // 表示や操作を待たせない
            IWICImagingFactory* factory = GetAsyncWicFactory();
            ComPtr<IWICBitmap> wic;
            std::wstring arc, entry;
            if (factory && SplitArchivePath(j->path, arc, entry))
            {
                ExtractOptions options;
                std::shared_ptr<const std::vector<BYTE>> data;
                if (ExtractPage(arc, entry, data, options) == ExtractStatus::Ok && data)
                    DecodeMemoryToWicBitmap(data->data(), data->size(), factory, wic.GetAddressOf());
            }
            else if (factory)
                DecodeToWicBitmap(j->path, factory, wic.GetAddressOf());
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
            if (!wic) return;
            auto* m = new RefineDoneMsg{ wic.Detach(), j->path, j->epoch };
            if (!PostMessageW(g_app.wnd.hwndViewer, WM_REFINE_DONE, 0, (LPARAM)m)) { m->wic->Release(); delete m; }
        }, job))
        delete job;
}

static void OnRefineDone(HWND hwnd, RefineDoneMsg* m)
{
    std::unique_ptr<RefineDoneMsg> owner(m);
    ComPtr<IWICBitmap> wic;
    wic.Attach(m->wic);
    if (m->epoch != CacheEpoch() || !g_app.viewer.deviceContext) return; // 中身が変わったかもしれない
    ComPtr<ID2D1Bitmap> bmp;
    if (FAILED(WicBitmapToD2D(wic.Get(), g_app.viewer.deviceContext.Get(), bmp.GetAddressOf()))) return;
    const ComPtr<ID2D1Bitmap> old = CacheGet(m->path);
    CachePut(m->path, bmp);
    bool shown = false; // 表示中なら画面の絵も差し替える（倍率と位置はそのまま。元の大きさは同じ）
    if (old && g_app.viewer.bitmap.Get() == old.Get()) { g_app.viewer.bitmap = bmp; shown = true; }
    if (old && g_app.viewer.bitmap2.Get() == old.Get()) { g_app.viewer.bitmap2 = bmp; shown = true; }
    if (shown) InvalidateRect(hwnd, nullptr, FALSE);
}

void ViewerShowLoadError(const std::wstring& path, int error)
{
    ViewerStopAnimation();
    g_app.viewer.bitmap.Reset();
    g_app.viewer.bitmap2.Reset();
    g_app.viewer.isSpreadActive = false;
    g_app.viewer.pagesInView = 1; // 読めなかったページの次へ、飛ばさずに進めるように
    g_app.nav.currentPath = path;
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
    UpdateStatusBar(path, 0, 0, I18nGet(error == LoadEncrypted ? L"status.encrypted" : L"status.loadfailed"));
}

void ViewerShowMissing(const std::wstring& path)
{
    InvalidateAsyncDecode(); // 前の画像が遅れて届いても出さない
    ViewerStopAnimation();
    g_app.viewer.bitmap.Reset();
    g_app.viewer.bitmap2.Reset();
    g_app.viewer.isSpreadActive = false;
    g_app.viewer.pagesInView = 1;
    g_app.viewer.missingPath = path;
    g_app.nav.currentPath.clear();
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
    UpdatePageCounter(0, 0); // 前の書庫のページ番号を残さない
    UpdateStatusBar(path, 0, 0, I18nGet(L"status.notfound"));
}

void ViewerClearMissing()
{
    if (g_app.viewer.missingPath.empty()) return;
    g_app.viewer.missingPath.clear();
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
}

void ViewerLoadSpreadAsync(const std::wstring& path1, const std::wstring& path2)
{
    // 確実にアニメーション（サイズキャッシュでフレーム数>1確認済み）の場合のみ同期パスへ
    if (IsConfirmedAnimation(path1) || IsConfirmedAnimation(path2))
    {
        ViewerShowSpread(path1, path2);
        return;
    }

    // キャッシュヒット時は即座に見開き表示（先読みが終わって取っておいたものも使う）
    PrefetchPromoteHeld(path1);
    PrefetchPromoteHeld(path2);
    auto cached1 = CacheGet(path1);
    auto cached2 = CacheGet(path2);
    if (cached1 && cached2) {
        InvalidateAsyncDecode();
        ViewerStopAnimation();
        g_app.viewer.bitmap = cached1;
        g_app.viewer.bitmap2 = cached2;
        g_app.viewer.isSpreadActive = true;
        g_app.nav.currentPath = path1;
        ViewerResetView();
        InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
        // キャッシュヒットでもアニメ開始
        ViewerStartAnimationIfNeeded(path1, path2);
        return;
    }

    // 非同期デコード
    int generation = ++g_asyncDecodeGeneration;

    struct SpreadDecodeCtx {
        int generation;
        std::wstring path1, path2;
        int leadMs;
    };
    auto* ctx = new SpreadDecodeCtx{ generation, path1, path2, StartSolidWindow(path1, generation) };
    PrefetchHoldForForeground(generation); // 表示するまで、先読みの GPU 転送を後に回す

    const bool submitted = TaskSubmit([](void* param) {
        auto* c = (SpreadDecodeCtx*)param;
        std::unique_ptr<SpreadDecodeCtx> ctx(c);

        if (ctx->generation != g_asyncDecodeGeneration.load()) { return; }

        IWICImagingFactory* factory = GetAsyncWicFactory();
        if (!factory) { return; }

        ExtractOptions options;
        options.foreground = true;
        options.leadMs = ctx->leadMs;
        const int gen = ctx->generation;
        options.cancelled = [gen] { return gen != g_asyncDecodeGeneration.load(); };

        // 同じ書庫の2枚は1回の走査で取り出す（ソリッド書庫で2度展開しない）
        std::wstring arc1, ent1, arc2, ent2;
        const bool inArc1 = SplitArchivePath(ctx->path1, arc1, ent1);
        const bool inArc2 = SplitArchivePath(ctx->path2, arc2, ent2);
        if (inArc1 && inArc2 && _wcsicmp(arc1.c_str(), arc2.c_str()) == 0)
            ExtractBatch(arc1, { ent1, ent2 }, options);

        int error = LoadFailed;
        bool cancelled = false;
        auto load = [&](const std::wstring& path, bool inArc, const std::wstring& arc, const std::wstring& ent,
                        ComPtr<IWICBitmap>& out, bool isFirst) {
            if (!inArc) { DecodeToWicBitmap(path, factory, out.GetAddressOf()); return; }
            std::shared_ptr<const std::vector<BYTE>> data;
            const ExtractStatus status = ExtractPage(arc, ent, data, options);
            if (status == ExtractStatus::Cancelled) { cancelled = true; return; }
            if (status == ExtractStatus::Ok) DecodeMemoryToWicBitmap(data->data(), data->size(), factory, out.GetAddressOf());
            else if (isFirst && status == ExtractStatus::Encrypted) error = LoadEncrypted;
        };
        ComPtr<IWICBitmap> wic1, wic2;
        load(ctx->path1, inArc1, arc1, ent1, wic1, true);
        if (cancelled || ctx->generation != g_asyncDecodeGeneration.load()) { return; }
        load(ctx->path2, inArc2, arc2, ent2, wic2, false);
        if (cancelled || ctx->generation != g_asyncDecodeGeneration.load()) { return; }

        // 画像サイズキャッシュ
        UINT w, h;
        if (GetOriginalSize(wic1.Get(), w, h))
            CacheImageSize(ctx->path1, w, h);
        if (GetOriginalSize(wic2.Get(), w, h))
            CacheImageSize(ctx->path2, w, h);

        auto* msg = new AsyncSpreadDoneMsg{
            wic1 ? wic1.Detach() : nullptr,
            wic2 ? wic2.Detach() : nullptr,
            ctx->path1, ctx->path2, ctx->generation, error
        };
        if (!PostMessageW(g_app.wnd.hwndMain, WM_ASYNC_SPREAD_DONE, 0, (LPARAM)msg)) {
            if (msg->wicBmp1) msg->wicBmp1->Release();
            if (msg->wicBmp2) msg->wicBmp2->Release();
            delete msg;
        }
    }, ctx);

    if (!submitted) delete ctx;
}

// 単一画像をキャッシュ付きで取得するヘルパー
static bool LoadBitmapCached(const std::wstring& path, ComPtr<ID2D1Bitmap>& out)
{
    auto cached = CacheGet(path);
    if (cached) { out = cached; return true; }

    if (SUCCEEDED(DecodeImage(path, g_app.viewer.deviceContext.Get(), out.GetAddressOf())))
    {
        CachePut(path, out);
        return true;
    }
    return false;
}

void ViewerShowSpread(const std::wstring& path1, const std::wstring& path2)
{
    if (!g_app.viewer.deviceContext) return;

    ++g_asyncDecodeGeneration; // 保留中の非同期デコード結果を無効化
    ViewerStopAnimation();
    g_app.viewer.bitmap.Reset();
    g_app.viewer.bitmap2.Reset();
    g_app.viewer.isSpreadActive = false;

    bool a1 = TryLoadAnimation(path1, g_app.viewer.anim1, g_app.viewer.bitmap);
    if (!a1) LoadBitmapCached(path1, g_app.viewer.bitmap);

    bool a2 = TryLoadAnimation(path2, g_app.viewer.anim2, g_app.viewer.bitmap2);
    if (!a2) LoadBitmapCached(path2, g_app.viewer.bitmap2);

    if (g_app.viewer.bitmap && g_app.viewer.bitmap2)
    {
        g_app.viewer.isSpreadActive = true;
        g_app.nav.currentPath = path1;
    }
    else if (g_app.viewer.bitmap)
    {
        g_app.viewer.isSpreadActive = false;
        g_app.nav.currentPath = path1;
    }

    if (a1 || a2)
    {
        g_app.viewer.isAnimating = true;
        g_app.viewer.lastAnimTick = GetTickCount64();
        g_app.viewer.animTimer = SetTimer(g_app.wnd.hwndViewer, kAnimTimerId, 16, nullptr);
    }

    ViewerResetView();
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
}

// 画像サイズキャッシュ（プリフェッチスレッドからも書き込まれるため mutex 保護）
static std::mutex g_sizeCacheMutex;
struct ImageSizeInfo { UINT w, h, frameCount; };
static std::unordered_map<std::wstring, ImageSizeInfo> g_sizeCache;

// WIC で画像サイズだけ高速取得（キャッシュ付き）
// cacheOnly=true: キャッシュミス時にWICデコーダを開かずfalseを返す（UIブロック回避）
static bool GetImageSize(const std::wstring& path, UINT& w, UINT& h, bool cacheOnly = false, UINT* outFrameCount = nullptr)
{
    // キャッシュヒット（mutex保護）
    {
        std::lock_guard<std::mutex> lock(g_sizeCacheMutex);
        auto it = g_sizeCache.find(path);
        if (it != g_sizeCache.end())
        {
            w = it->second.w;
            h = it->second.h;
            if (outFrameCount) *outFrameCount = it->second.frameCount;
            return true;
        }
    }

    // キャッシュオンリーモード: WICデコーダを開かない（高速フォールバック）
    if (cacheOnly) return false;

    if (!g_app.viewer.wicFactory) return false;

    ComPtr<IWICBitmapDecoder> decoder;
    HRESULT hr;

    if (IsExtraImagePath(path))
    {
        // 書庫の中は展開済みの時だけ（ここで展開しない）
        std::wstring a, e;
        bool ok = false;
        if (SplitArchivePath(path, a, e)) { auto c = StreamCacheGet(path); ok = c && GetExtraImageSize(c->data(), c->size(), w, h); }
        else ok = GetExtraImageFileSize(path, w, h);
        if (!ok) return false;
        if (outFrameCount) *outFrameCount = 1;
        std::lock_guard<std::mutex> lock(g_sizeCacheMutex);
        g_sizeCache[path] = { w, h, 1 };
        return true;
    }

    // 書庫内パスの場合: StreamCacheからメモリデコードでサイズ取得
    std::wstring arcPath, entryPath;
    if (SplitArchivePath(path, arcPath, entryPath))
    {
        auto cached = StreamCacheGet(path);
        if (!cached) return false; // StreamCacheになければ諦める（プリフェッチ待ち）

        ComPtr<IWICStream> stream;
        hr = g_app.viewer.wicFactory->CreateStream(stream.GetAddressOf());
        if (FAILED(hr)) return false;
        hr = stream->InitializeFromMemory(const_cast<BYTE*>(cached->data()), (DWORD)cached->size());
        if (FAILED(hr)) return false;
        hr = g_app.viewer.wicFactory->CreateDecoderFromStream(
            stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf());
    }
    else
    {
        hr = g_app.viewer.wicFactory->CreateDecoderFromFilename(
            path.c_str(), nullptr, GENERIC_READ,
            WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf());
    }
    if (FAILED(hr)) return false;

    ComPtr<IWICBitmapFrameDecode> frame;
    hr = decoder->GetFrame(0, frame.GetAddressOf());
    if (FAILED(hr)) return false;

    if (FAILED(GetOrientedSize(frame.Get(), &w, &h))) return false;

    UINT frameCount = 0;
    decoder->GetFrameCount(&frameCount);
    if (outFrameCount) *outFrameCount = frameCount;

    // キャッシュに保存（mutex保護、超過時は半分削除）
    {
        std::lock_guard<std::mutex> lock(g_sizeCacheMutex);
        if (g_sizeCache.size() > 3000) {
            auto it = g_sizeCache.begin();
            for (int i = 0; i < 1500 && it != g_sizeCache.end(); i++)
                it = g_sizeCache.erase(it);
        }
        g_sizeCache[path] = { w, h, frameCount };
    }
    return true;
}

// プリフェッチスレッドから画像サイズキャッシュを先読みする
void PurgeImageSizes(const std::wstring& prefix)
{
    std::lock_guard<std::mutex> lock(g_sizeCacheMutex);
    for (auto it = g_sizeCache.begin(); it != g_sizeCache.end();)
    {
        if (_wcsnicmp(it->first.c_str(), prefix.c_str(), prefix.size()) == 0) it = g_sizeCache.erase(it);
        else ++it;
    }
}

bool GetCachedImageSize(const std::wstring& path, UINT& w, UINT& h) { return GetImageSize(path, w, h, true) && w > 0 && h > 0; }

void CacheImageSize(const std::wstring& path, UINT w, UINT h)
{
    std::lock_guard<std::mutex> lock(g_sizeCacheMutex);
    if (g_sizeCache.size() > 3000) {
        auto it = g_sizeCache.begin();
        for (int i = 0; i < 1500 && it != g_sizeCache.end(); i++)
            it = g_sizeCache.erase(it);
    }
    // 既存エントリのframeCountを保持（プリフェッチではframeCount不明）
    // デフォルト0 = 未取得。IsPortraitでframeCount > 1のみ判定するので0は影響なし
    auto existing = g_sizeCache.find(path);
    UINT fc = (existing != g_sizeCache.end()) ? existing->second.frameCount : 0;
    g_sizeCache[path] = { w, h, fc };
}

void PreloadImageSizes(const std::vector<std::wstring>& paths)
{
    const ULONGLONG deadline = GetTickCount64() + 1500;
    for (auto& path : paths)
    {
        // 既にサイズキャッシュにあればスキップ
        UINT w = 0, h = 0;
        if (GetImageSize(path, w, h, true)) continue;

        // 書庫内画像ならStreamCacheに先行展開。遅い書庫では待たせすぎないよう打ち切る
        std::wstring arcPath, entryPath;
        if (SplitArchivePath(path, arcPath, entryPath) && !StreamCacheGet(path))
        {
            ExtractOptions options;
            options.foreground = true;
            options.cancelled = [deadline] { return GetTickCount64() >= deadline; };
            std::shared_ptr<const std::vector<BYTE>> data;
            ExtractPage(arcPath, entryPath, data, options);
        }
        // サイズ取得（StreamCacheまたはファイルから）
        GetImageSize(path, w, h, false);
    }
}

// 縦向き判定（w/h <= spreadThreshold なら縦向き）
// cacheOnly=true: キャッシュミス時はtrue（縦向き扱い=見開き可能）を返す
// sizeKnown: サイズが実際に取得できたかどうかを返す（nullptrなら無視）
static bool IsPortrait(const std::wstring& path, bool cacheOnly = false, bool* sizeKnown = nullptr)
{
    UINT w = 0, h = 0, frameCount = 0;
    bool got = GetImageSize(path, w, h, cacheOnly, &frameCount);
    if (sizeKnown) *sizeKnown = got && w > 0 && h > 0;
    if (!got || w == 0 || h == 0) return true; // 取得失敗は縦向き扱い
    const auto& s = GetCachedSettings();
    return (float)w / h <= s.spreadThreshold;
}

// 見開き判定結果キャッシュ
static std::unordered_map<int, bool> g_spreadCache;
static std::mutex g_spreadCacheMutex;
void ClearSpreadCache()
{
    { std::lock_guard<std::mutex> lk(g_spreadCacheMutex); g_spreadCache.clear(); }
    ClearViewHistory();
}

// HDD・ネットワーク上のフォルダの画像（書庫の中は、元々展開済みの物しか読まない）。UI スレッドだけ
static bool IsSlowFileImage(const std::wstring& path)
{
    std::wstring arc, entry;
    return !SplitArchivePath(path, arc, entry) && IsSlowPath(path);
}

// 裏で大きさを調べたページ（調べても分からなかった物を、出し直しで二度調べない）
static std::unordered_set<std::wstring> g_sizeProbed;

bool SpreadSizesUnknown(int index, std::vector<std::wstring>& need)
{
    need.clear();
    if (g_app.viewer.viewMode != 0) return false; // 自動モードだけ大きさで決める
    {
        std::lock_guard<std::mutex> lk(g_spreadCacheMutex);
        if (g_spreadCache.count(index)) return false;
    }
    const int total = (int)g_app.nav.viewableFiles.size();
    if (index < 0 || index + 1 >= total) return false;
    if (index == 0 && GetCachedSettings().spreadFirstSingle) return false;
    const std::wstring& p1 = g_app.nav.viewableFiles[index];
    const std::wstring& p2 = g_app.nav.viewableFiles[index + 1];
    if (IsMediaFile(p1) || IsMediaFile(p2)) return false;
    for (const std::wstring* p : { &p1, &p2 })
    {
        UINT w = 0, h = 0;
        if (IsSlowFileImage(*p) && !GetImageSize(*p, w, h, true) && !g_sizeProbed.count(*p))
            need.push_back(*p);
    }
    if (g_sizeProbed.size() > 5000) g_sizeProbed.clear();
    for (auto& p : need) g_sizeProbed.insert(p);
    return !need.empty();
}

bool ShouldShowSpread(int index)
{
    // キャッシュヒット（スレッドセーフ）
    {
        std::lock_guard<std::mutex> lk(g_spreadCacheMutex);
        auto it = g_spreadCache.find(index);
        if (it != g_spreadCache.end()) return it->second;
    }

    if (g_app.viewer.viewMode == 1) return false; // 単独モード

    // 動画・音声は見開きの対象外
    {
        int n = (int)g_app.nav.viewableFiles.size();
        if (index >= 0 && index < n && IsMediaFile(g_app.nav.viewableFiles[index])) return false;
        if (index + 1 < n && IsMediaFile(g_app.nav.viewableFiles[index + 1])) return false;
    }

    if (g_app.viewer.viewMode == 2)
    {
        // 強制見開き: 次ファイルがあれば見開き
        return (index + 1) < (int)g_app.nav.viewableFiles.size();
    }

    // 自動モード
    int total = (int)g_app.nav.viewableFiles.size();
    const auto& s = GetCachedSettings();
    if (index == 0 && s.spreadFirstSingle) return false;  // 表紙は単独（設定依存）
    if (index + 1 >= total) return false; // 最後のページは単独

    const auto& currentPath = g_app.nav.viewableFiles[index];
    const auto& nextPath = g_app.nav.viewableFiles[index + 1];

    // メディアファイルは見開き不可
    if (IsMediaFile(currentPath) || IsMediaFile(nextPath)) return false;

    // 現在のページの縦横比チェック（サイズ不明ならWICヘッダ読みで取得）。
    // HDD・ネットワーク上の画像は読まない（止まった HDD を待たない。裏で調べてから出し直す: SpreadSizesUnknown）
    bool size1Known = false, size2Known = false;
    bool cur = IsPortrait(currentPath, IsSlowFileImage(currentPath), &size1Known);
    bool nxt = IsPortrait(nextPath, IsSlowFileImage(nextPath), &size2Known);

    // 横向きと確定した画像がある → 単独（キャッシュに記録）
    if (size1Known && !cur) { std::lock_guard<std::mutex> lk(g_spreadCacheMutex); g_spreadCache[index] = false; return false; }
    if (size2Known && !nxt) { std::lock_guard<std::mutex> lk(g_spreadCacheMutex); g_spreadCache[index] = false; return false; }

    // 両方のサイズが判明して両方縦向き → 見開き（キャッシュに記録）
    if (size1Known && size2Known) { std::lock_guard<std::mutex> lk(g_spreadCacheMutex); g_spreadCache[index] = true; return true; }

    // サイズ不明あり → 単独表示（安全側）。キャッシュには入れない
    // （プリフェッチでサイズが判明したら次回再判定される）
    return false;
}

int GetPagesPerView()
{
    return g_app.viewer.pagesInView;
}

int ViewerGetEffectiveZoomPercent()
{
    return (int)(g_app.viewer.zoom * 100.0f + 0.5f);
}

void ViewerSetScaleMode(ScaleMode mode)
{
    g_app.viewer.scaleMode = mode;
    g_app.viewer.zoom = 1.0f;
    g_app.viewer.scrollX = 0.0f;
    g_app.viewer.scrollY = 0.0f;
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
    UpdateZoomLabel();
}

void ViewerSetViewMode(int mode)
{
    g_app.viewer.viewMode = mode;
    ClearSpreadCache(); // モード変更時にキャッシュクリア
    if (g_app.nav.currentFileIndex >= 0)
        GoToFile(g_app.nav.currentFileIndex);
}

void ViewerToggleBinding()
{
    g_app.viewer.isRTL = !g_app.viewer.isRTL;
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
}

void ViewerZoomIn()
{
    // 25%刻み: 現在値を25%単位で切り上げ
    int cur = ViewerGetEffectiveZoomPercent();
    int next = ((cur / 25) + 1) * 25;
    if (next <= cur) next += 25;
    g_app.viewer.zoom = std::min(next / 100.0f, kZoomMax);
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
    UpdateZoomLabel();
}

void ViewerZoomOut()
{
    // 25%刻み: 現在値を25%単位で切り下げ
    int cur = ViewerGetEffectiveZoomPercent();
    int next = ((cur - 1) / 25) * 25;
    if (next < 25) next = 25;
    g_app.viewer.zoom = std::max(next / 100.0f, kZoomMin);
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
    UpdateZoomLabel();
}

void ViewerZoomSmooth(bool zoomIn)
{
    // なめらかズーム（ホイール用）: ×1.1 / ×0.9
    g_app.viewer.zoom *= zoomIn ? 1.1f : (1.0f / 1.1f);
    g_app.viewer.zoom = std::clamp(g_app.viewer.zoom, kZoomMin, kZoomMax);
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
    UpdateZoomLabel();
}

void ViewerRotateCW()
{
    if (g_app.viewer.isSpreadActive) return; // 2枚表示は回せない。見えない所で回って、次の1枚が急に横を向かないように
    g_app.viewer.rotation = (g_app.viewer.rotation + 90) % 360;
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
}

void ViewerRotateCCW()
{
    if (g_app.viewer.isSpreadActive) return;
    g_app.viewer.rotation = (g_app.viewer.rotation + 270) % 360;
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
}

void ViewerSetBitmap(ComPtr<ID2D1Bitmap> bmp, const std::wstring& path)
{
    ViewerStopAnimation();
    g_app.viewer.bitmap = bmp;
    g_app.viewer.bitmap2.Reset();
    g_app.viewer.isSpreadActive = false;
    g_app.viewer.pagesInView = 1;
    g_app.nav.currentPath = path;
    ViewerResetView();
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
}

// 新しいページを表示に置いた時（g_app.nav.currentPath を設定した後に呼ぶ）。
// 「ページを替えても拡大率を保つ」がオンで、前と同じ本（フォルダ・書庫）なら倍率を保ち、読み始めの端を表示する
static std::wstring g_viewBook;      // 前に表示したページの本
static bool g_alignToStart = false;  // 次の描画で、読み始めの端に合わせる

static std::wstring BookOf(const std::wstring& path)
{
    std::wstring arc, entry;
    if (SplitArchivePath(path, arc, entry)) return arc;
    return ParentPath(path);
}

void ViewerResetView()
{
    const std::wstring book = BookOf(g_app.nav.currentPath);
    const bool sameBook = !g_viewBook.empty() && _wcsicmp(book.c_str(), g_viewBook.c_str()) == 0;
    g_viewBook = book;
    // 回した向きは、同じ本の中では保つ（全部のページが横向きの本を続けて読めるように）。別の本では戻す
    if (!sameBook || !GetCachedSettings().keepRotation) g_app.viewer.rotation = 0;
    const bool keep = GetCachedSettings().keepZoom;
    g_alignToStart = keep;
    if (keep && sameBook) return; // 倍率と表示方法はそのまま
    const bool changed = g_app.viewer.zoom != 1.0f;
    g_app.viewer.zoom = 1.0f;
    g_app.viewer.scrollX = 0.0f;
    g_app.viewer.scrollY = 0.0f;
    if (changed) UpdateZoomLabel();
}

// 描く大きさ（w×h、DIP）が決まった所で呼ぶ。上端と、右綴じなら右端・左綴じなら左端に合わせる
static void AlignToReadingStart(D2D1_SIZE_F view, float w, float h)
{
    if (!g_alignToStart) return;
    g_alignToStart = false;
    g_app.viewer.scrollY = h > view.height ? (h - view.height) / 2.0f : 0.0f;
    g_app.viewer.scrollX = w > view.width ? (g_app.viewer.isRTL ? (view.width - w) : (w - view.width)) / 2.0f : 0.0f;
}
