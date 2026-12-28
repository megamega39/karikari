#include "correction_view.h"
#include "correction_dialog.h"
#include "archive.h"
#include "archive_utils.h"
#include "viewer.h"
#include "viewer_toolbar.h"
#include <d2d1effects.h>

static CorrectionData g_data;
static bool g_dirty = false, g_peek = false, g_wantStats = false;

static std::wstring FilePath() { return GetDataDir() + L"\\corrections.json"; }

void CorrectionLoad()
{
    g_data = {};
    const std::wstring json = ReadFileToWString(FilePath());
    if (json.empty()) return;
    const bool complete = ParseCorrections(json, g_data);
    BackupIfUnparsed(FilePath(), json, !complete);
}

void CorrectionFlush()
{
    if (!g_dirty) return;
    g_dirty = false;
    WriteWStringToFile(FilePath(), SerializeCorrections(g_data));
}

bool CorrectionRenamePath(const std::wstring& oldPath, const std::wstring& newPath)
{
    if (!RenameCorrectionPaths(g_data, oldPath, newPath)) return false;
    g_dirty = true;
    CorrectionFlush();
    return true;
}

std::wstring CorrectionBookKey()
{
    if (g_app.nav.inArchiveMode) return ArchiveOfPlace(g_app.nav.currentArchive);
    const std::wstring& f = g_app.nav.shownFile;
    const size_t slash = f.find_last_of(L'\\');
    return slash == std::wstring::npos ? L"" : f.substr(0, slash);
}

static CorrectionState& StateFor(const std::wstring& key)
{
    BookCorrection* b = FindBookCorrection(g_data, key);
    return b ? b->state : g_data.common;
}

static void Changed()
{
    g_dirty = true;
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
    UpdateViewerToolbarState();
}

const CorrectionState& CorrectionCurrent() { return StateFor(CorrectionBookKey()); }

void CorrectionSet(const CorrectionState& state)
{
    StateFor(CorrectionBookKey()) = state;
    Changed();
}

bool CorrectionHasOwn() { return FindBookCorrection(g_data, CorrectionBookKey()) != nullptr; }

void CorrectionSetOwn(bool own)
{
    const std::wstring key = CorrectionBookKey();
    if (key.empty() || own == CorrectionHasOwn()) return;
    if (own) g_data.books.insert(g_data.books.begin(), { key, g_data.common });
    else g_data.books.erase(std::remove_if(g_data.books.begin(), g_data.books.end(),
        [&](const BookCorrection& b) { return _wcsicmp(b.path.c_str(), key.c_str()) == 0; }), g_data.books.end());
    if (g_data.books.size() > kMaxBookCorrections) g_data.books.resize(kMaxBookCorrections);
    Changed();
}

void CorrectionToggle()
{
    CorrectionState s = CorrectionCurrent();
    if (IsNeutralCorrection(s.params)) { ShowCorrectionDialog(); return; } // オンにしても何も変わらない
    s.enabled = !s.enabled;
    CorrectionSet(s);
    CorrectionFlush();
    CorrectionDialogSync();
}

const std::vector<CorrectionPreset>& CorrectionPresets() { return g_data.presets; }

void CorrectionSavePreset(const std::wstring& name, const CorrectionParams& params)
{
    auto it = std::find_if(g_data.presets.begin(), g_data.presets.end(), [&](const CorrectionPreset& p) { return p.name == name; });
    if (it != g_data.presets.end()) it->params = params;
    else g_data.presets.push_back({ name, params });
    g_dirty = true;
    CorrectionFlush();
}

void CorrectionDeletePreset(const std::wstring& name)
{
    g_data.presets.erase(std::remove_if(g_data.presets.begin(), g_data.presets.end(),
        [&](const CorrectionPreset& p) { return p.name == name; }), g_data.presets.end());
    g_dirty = true;
    CorrectionFlush();
}

void CorrectionPeekOriginal(bool on)
{
    if (g_peek == on) return;
    g_peek = on;
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
}

// === 描画 ===
// ページを画面と同じ大きさの面に描いてから、ページごとにエフェクトを通して画面へ出す。
// 回転・見開き・PDF の描き直し・動く画像は、面に描く所までが今まで通りなので、そのまま効く

struct PageSlot {
    ComPtr<ID2D1Bitmap> base; // 調べたページの絵
    std::wstring file;
    PageStats stats;
    ComPtr<ID2D1Effect> crop, blur, matrix, table;
    ComPtr<ID2D1Effect> soft, diff, luma, gain, sum; // シャープ
};
static PageSlot g_slots[2];
static ComPtr<ID2D1Bitmap1> g_layer;
static ComPtr<ID2D1Image> g_screen;      // 面に描いている間の、元の描き先
static ComPtr<ID2D1Bitmap> g_scopeBase;  // どの絵の時に本を決めたか
static std::wstring g_scope;             // 出ている絵の本。次の本を開いた後、絵が替わるまでは前の本のまま（一瞬違う補正にしない）
static int g_statsVersion = 0;
static bool g_broken = false;            // この環境では補正を描けない

void CorrectionWantStats(bool on)
{
    g_wantStats = on;
    if (on) InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
}

const PageStats* CorrectionPageStats(int& version)
{
    version = g_statsVersion;
    return g_app.viewer.bitmap && g_slots[0].stats.valid ? &g_slots[0].stats : nullptr;
}

static CorrectionState& PaintState() { return StateFor(g_scope); }

static bool Active()
{
    const CorrectionState& s = PaintState();
    return !g_broken && !g_peek && s.enabled && !IsNeutralCorrection(s.params);
}

// ページを間引いて縮めた絵を CPU に読み戻して調べる（混ぜずに間引くので、細い線の濃さが残る）
static PageStats ReadStats(ID2D1DeviceContext* dc, ID2D1Bitmap* bmp)
{
    const D2D1_SIZE_U full = bmp->GetPixelSize();
    if (!full.width || !full.height) return {};
    const float k = std::min(1.0f, 512.0f / std::max(full.width, full.height));
    const D2D1_SIZE_U size = { std::max(1u, (UINT32)(full.width * k)), std::max(1u, (UINT32)(full.height * k)) };
    const D2D1_PIXEL_FORMAT pf = { DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED };
    ComPtr<ID2D1Bitmap1> shrunk, readable;
    if (FAILED(dc->CreateBitmap(size, nullptr, 0, D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET, pf), shrunk.GetAddressOf())) ||
        FAILED(dc->CreateBitmap(size, nullptr, 0, D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_CPU_READ | D2D1_BITMAP_OPTIONS_CANNOT_DRAW, pf),
                                readable.GetAddressOf()))) return {};
    ComPtr<ID2D1Image> old;
    dc->GetTarget(old.GetAddressOf());
    const D2D1_UNIT_MODE unit = dc->GetUnitMode();
    dc->SetTarget(shrunk.Get());
    dc->SetUnitMode(D2D1_UNIT_MODE_PIXELS);
    dc->BeginDraw();
    dc->SetTransform(D2D1::Matrix3x2F::Identity());
    dc->Clear(D2D1::ColorF(D2D1::ColorF::Black));
    const D2D1_RECT_F dest = D2D1::RectF(0, 0, (float)size.width, (float)size.height);
    dc->DrawBitmap(bmp, &dest, 1.0f, D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR, nullptr);
    const HRESULT hr = dc->EndDraw();
    dc->SetUnitMode(unit);
    dc->SetTarget(old.Get());
    D2D1_MAPPED_RECT map = {};
    if (FAILED(hr) || FAILED(readable->CopyFromBitmap(nullptr, shrunk.Get(), nullptr)) ||
        FAILED(readable->Map(D2D1_MAP_OPTIONS_READ, &map))) return {};
    const PageStats s = AnalyzePage(map.bits, (int)size.width, (int)size.height, (int)map.pitch);
    readable->Unmap();
    return s;
}

bool CorrectionPrepare(ID2D1DeviceContext* dc)
{
    if (!g_app.viewer.bitmap) return false;
    if (g_scopeBase != g_app.viewer.bitmap)
    {
        g_scopeBase = g_app.viewer.bitmap;
        const std::wstring key = CorrectionBookKey();
        if (key != g_scope)
        {
            g_scope = key;
            PostMessageW(g_app.wnd.hwndViewer, WM_CORRECTION_SCOPE, 0, 0); // ボタンの見た目と窓の値を、この本に合わせる
        }
    }
    const bool active = Active();
    const CorrectionParams& p = PaintState().params;
    if (g_wantStats || (active && (p.autoLevel > 0 || p.paper > 0)))
    {
        const bool spread = g_app.viewer.isSpreadActive && g_app.viewer.bitmap2;
        for (int i = 0; i < (spread ? 2 : 1); i++)
        {
            PageSlot& s = g_slots[i];
            const ComPtr<ID2D1Bitmap>& bmp = i ? g_app.viewer.bitmap2 : g_app.viewer.bitmap;
            const std::wstring& file = i ? g_app.nav.shownFile2 : g_app.nav.shownFile;
            if (s.base == bmp && s.stats.valid) continue;
            // 動く画像はコマごとに調べ直さない（コマで明るさが変わってちらつく）
            if (!(g_app.viewer.isAnimating && s.stats.valid && s.file == file))
            {
                s.stats = ReadStats(dc, bmp.Get());
                g_statsVersion++;
            }
            s.base = bmp;
            s.file = file;
        }
        if (!spread) g_slots[1].base.Reset();
    }
    return active;
}

static bool MakeEffect(ID2D1DeviceContext* dc, REFCLSID id, ComPtr<ID2D1Effect>& e)
{
    if (e) return true;
    if (FAILED(dc->CreateEffect(id, e.ReleaseAndGetAddressOf()))) return false;
    e->SetValue(D2D1_PROPERTY_PRECISION, D2D1_BUFFER_PRECISION_16BPC_FLOAT); // 途中で階調を落とさない。使えなければ初期のまま
    return true;
}

static bool MakeEffects(ID2D1DeviceContext* dc, PageSlot& s)
{
    if (!MakeEffect(dc, CLSID_D2D1Crop, s.crop) || !MakeEffect(dc, CLSID_D2D1GaussianBlur, s.blur) ||
        !MakeEffect(dc, CLSID_D2D1ColorMatrix, s.matrix) || !MakeEffect(dc, CLSID_D2D1TableTransfer, s.table) ||
        !MakeEffect(dc, CLSID_D2D1GaussianBlur, s.soft) || !MakeEffect(dc, CLSID_D2D1ArithmeticComposite, s.diff) ||
        !MakeEffect(dc, CLSID_D2D1ColorMatrix, s.luma) || !MakeEffect(dc, CLSID_D2D1TableTransfer, s.gain) ||
        !MakeEffect(dc, CLSID_D2D1ArithmeticComposite, s.sum)) return false;
    for (auto& b : { s.blur, s.soft }) b->SetValue(D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, D2D1_BORDER_MODE_HARD); // 端で外の黒を混ぜない
    s.diff->SetValue(D2D1_ARITHMETICCOMPOSITE_PROP_COEFFICIENTS, D2D1::Vector4F(0, 0.5f, -0.5f, 0.5f));
    // 差は明るさだけにする（色のにじみを出さない）。不透明度は 1 に決める
    s.luma->SetValue(D2D1_COLORMATRIX_PROP_ALPHA_MODE, D2D1_COLORMATRIX_ALPHA_MODE_STRAIGHT);
    s.luma->SetValue(D2D1_COLORMATRIX_PROP_COLOR_MATRIX, D2D1::Matrix5x4F(
        0.299f, 0.299f, 0.299f, 0,  0.587f, 0.587f, 0.587f, 0,  0.114f, 0.114f, 0.114f, 0,  0, 0, 0, 0,  0, 0, 0, 1));
    s.sum->SetValue(D2D1_ARITHMETICCOMPOSITE_PROP_COEFFICIENTS, D2D1::Vector4F(0, 1, 2, -1));
    s.sum->SetValue(D2D1_ARITHMETICCOMPOSITE_PROP_CLAMP_OUTPUT, TRUE);
    return true;
}

bool CorrectionBegin(ID2D1DeviceContext* dc)
{
    for (auto& s : g_slots) if (!MakeEffects(dc, s)) { g_broken = true; return false; }
    dc->GetTarget(g_screen.ReleaseAndGetAddressOf());
    ComPtr<ID2D1Bitmap> screen;
    if (!g_screen || FAILED(g_screen.As(&screen))) { g_screen.Reset(); return false; }
    const D2D1_SIZE_U size = screen->GetPixelSize();
    if (!g_layer || g_layer->GetPixelSize().width != size.width || g_layer->GetPixelSize().height != size.height)
    {
        float dx, dy;
        dc->GetDpi(&dx, &dy);
        g_layer.Reset();
        const auto props = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), dx, dy);
        if (FAILED(dc->CreateBitmap(size, nullptr, 0, props, g_layer.GetAddressOf()))) { g_screen.Reset(); return false; }
    }
    dc->SetTarget(g_layer.Get());
    // 黒で塗ると、ページの端の半端な画素に黒が混ざり、明暗の反転で明るい線になる。透明のまま補正して画面の黒に重ねる
    dc->Clear(D2D1::ColorF(0, 0, 0, 0));
    return true;
}

static void SetTable(ID2D1Effect* e, const float* r, const float* g, const float* b)
{
    e->SetValue(D2D1_TABLETRANSFER_PROP_RED_TABLE, (const BYTE*)r, 256 * sizeof(float));
    e->SetValue(D2D1_TABLETRANSFER_PROP_GREEN_TABLE, (const BYTE*)g, 256 * sizeof(float));
    e->SetValue(D2D1_TABLETRANSFER_PROP_BLUE_TABLE, (const BYTE*)b, 256 * sizeof(float));
    e->SetValue(D2D1_TABLETRANSFER_PROP_ALPHA_DISABLE, TRUE);
}

void CorrectionEnd(ID2D1DeviceContext* dc, const CorrectionPage* pages, int count)
{
    dc->SetTarget(g_screen.Get());
    g_screen.Reset();
    const CorrectionParams& p = PaintState().params;
    for (int i = 0; i < count && i < 2; i++)
    {
        PageSlot& s = g_slots[i];
        PageStats stats;
        for (const auto& o : g_slots) if (o.base.Get() == pages[i].base) stats = o.stats; // 描く順は左右なので、絵で探す
        // 端は一番近い画素に。見開きの境で隣どうしが同じ所になり、すき間も重なりも出ない
        const D2D1_RECT_F& r = pages[i].rect;
        s.crop->SetInput(0, g_layer.Get());
        s.crop->SetValue(D2D1_CROP_PROP_RECT, D2D1::Vector4F(std::round(r.left), std::round(r.top), std::round(r.right), std::round(r.bottom)));
        ID2D1Effect* last = s.crop.Get();
        if (p.blur > 0)
        {
            s.blur->SetInputEffect(0, last);
            s.blur->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, p.blur / 10.0f);
            last = s.blur.Get();
        }
        const ColorMix mix = BuildColorMix(p, stats);
        D2D1_MATRIX_5X4_F m = {};
        for (int in = 0; in < 3; in++) for (int out = 0; out < 3; out++) m.m[in][out] = mix.m[out][in]; // 行 = 入力
        m.m[3][3] = 1;
        s.matrix->SetInputEffect(0, last);
        s.matrix->SetValue(D2D1_COLORMATRIX_PROP_COLOR_MATRIX, m);
        const ToneTables t = BuildToneTables(p, stats);
        s.table->SetInputEffect(0, s.matrix.Get());
        SetTable(s.table.Get(), t.t[0], t.t[1], t.t[2]);
        last = s.table.Get();
        if (p.sharpen > 0)
        {
            s.soft->SetInputEffect(0, last);
            s.soft->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, p.sharpRadius / 10.0f);
            s.diff->SetInputEffect(0, last);
            s.diff->SetInputEffect(1, s.soft.Get());
            s.luma->SetInputEffect(0, s.diff.Get());
            const std::vector<float> g = BuildSharpenTable(p.sharpen, p.sharpThreshold);
            s.gain->SetInputEffect(0, s.luma.Get());
            SetTable(s.gain.Get(), g.data(), g.data(), g.data());
            s.sum->SetInputEffect(0, last);
            s.sum->SetInputEffect(1, s.gain.Get());
            last = s.sum.Get();
        }
        dc->DrawImage(last, D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
    }
}

void CorrectionDrawFailed()
{
    g_broken = true;
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
}

void CorrectionDeviceLost()
{
    for (auto& s : g_slots) s = PageSlot{};
    g_layer.Reset();
    g_screen.Reset();
    g_scopeBase.Reset();
    g_broken = false;
}
