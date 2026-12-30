#include "upscale.h"
#include "upscale_rule.h"
#include "archive.h"
#include "cache.h"
#include "decoder.h"
#include "filelist.h"
#include "i18n.h"
#include "settings.h"
#include "statusbar.h"
#include "task_pool.h"
#include "utils.h"
#include "viewer.h"
#include <atomic>
#include <list>
#include <memory>
#include <unordered_set>

static constexpr UINT kStartDelayMs = 120;       // 速くめくっている間は始めない
static constexpr UINT kIdleMs = 30000;
static constexpr size_t kMaxResultBytes = 320u * 1024 * 1024;
static constexpr int kAheadPages = 2;

// === DLL（裏の処理だけが使う。同時に動く処理は 1 つ） ===
using KaiStartFn = int (*)();
using KaiStopFn = void (*)();
using KaiUpscaleFn = int (*)(const unsigned char*, int, int, unsigned char*, int (*)(void*), void*);
static KaiStartFn g_kaiStart = nullptr;
static KaiStopFn g_kaiStop = nullptr;
static KaiUpscaleFn g_kaiUpscale = nullptr;

static bool EngineStart()
{
    if (!g_kaiUpscale)
    {
        wchar_t path[MAX_PATH];
        const DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
        if (!n || n >= MAX_PATH) return false;
        PathRemoveFileSpecW(path);
        if (!PathAppendW(path, L"karikari_ai.dll")) return false;
        HMODULE dll = LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!dll) return false;
        g_kaiStart = (KaiStartFn)GetProcAddress(dll, "KaiStart");
        g_kaiStop = (KaiStopFn)GetProcAddress(dll, "KaiStop");
        g_kaiUpscale = (KaiUpscaleFn)GetProcAddress(dll, "KaiUpscale");
        if (!g_kaiStart || !g_kaiStop || !g_kaiUpscale) { g_kaiUpscale = nullptr; return false; }
    }
    return g_kaiStart() == 0; // 動いていれば何もしない
}

// === 裏の処理 ===
enum class UpStatus { Ok, Cancelled, NotNeeded, Failed, NoEngine, Stopped };

struct UpJob {
    std::wstring path;
    bool ahead = false;       // まだ出していないページ。大きさを見て、要るかをここで決める
    int mode = 0;
    float viewW = 0, viewH = 0, dpiScale = 1;
    bool spread = false, enlarge = false;
    unsigned epoch = 0;
    HWND hwnd = nullptr;
    std::shared_ptr<std::atomic<bool>> cancel;
};
struct UpDone {
    UpStatus status = UpStatus::Failed;
    std::wstring path;
    unsigned epoch = 0;
    bool ahead = false;
    UINT w = 0, h = 0;
    std::vector<BYTE> bgra;
};

static int IsCancelled(void* ctx)
{
    return static_cast<UpJob*>(ctx)->cancel->load() || TaskIsShuttingDown();
}

static UpStatus RunJob(UpJob& job, UpDone& done)
{
    // スレッドごとに作る（WIC の決まり）
    static thread_local ComPtr<IWICImagingFactory> factory;
    if (!factory)
    {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))))
            return UpStatus::Failed;
    }
    ComPtr<IWICBitmap> wic;
    std::wstring arc, entry;
    if (SplitArchivePath(job.path, arc, entry))
    {
        ExtractOptions options;
        options.cancelled = [&job] { return IsCancelled(&job) != 0; };
        std::shared_ptr<const std::vector<BYTE>> data;
        const ExtractStatus s = ExtractPage(arc, entry, data, options);
        if (s == ExtractStatus::Cancelled) return UpStatus::Cancelled;
        if (s != ExtractStatus::Ok || !data) return UpStatus::Failed;
        DecodeMemoryToWicBitmap(data->data(), data->size(), factory.Get(), wic.GetAddressOf());
    }
    else DecodeToWicBitmap(job.path, factory.Get(), wic.GetAddressOf());
    if (!wic) return UpStatus::Failed;
    if (IsCancelled(&job)) return UpStatus::Cancelled;

    UINT w = 0, h = 0, ow = 0, oh = 0;
    wic->GetSize(&w, &h);
    if (!GetOriginalSize(wic.Get(), ow, oh)) { ow = w; oh = h; }
    if (job.ahead && !UpscaleWorth(ow, oh, UpscaleExpectedScale(job.mode, job.viewW, job.viewH, ow, oh,
                                                                job.spread, job.enlarge, job.dpiScale)))
        return UpStatus::NotNeeded;
    if (w != ow || h != oh || (unsigned long long)w * h > kUpscaleMaxPixels) return UpStatus::Failed; // 縮めて読んだ物は元が大きい

    std::vector<BYTE> bgr((size_t)w * h * 3);
    {
        ComPtr<IWICBitmapLock> lock;
        UINT stride = 0, size = 0;
        BYTE* p = nullptr;
        WICPixelFormatGUID fmt = {};
        if (FAILED(wic->GetPixelFormat(&fmt)) || (fmt != GUID_WICPixelFormat32bppPBGRA && fmt != GUID_WICPixelFormat32bppBGR)) return UpStatus::Failed;
        const bool alpha = fmt == GUID_WICPixelFormat32bppPBGRA;
        const WICRect all = { 0, 0, (INT)w, (INT)h };
        if (FAILED(wic->Lock(&all, WICBitmapLockRead, lock.GetAddressOf())) ||
            FAILED(lock->GetStride(&stride)) || FAILED(lock->GetDataPointer(&size, &p))) return UpStatus::Failed;
        for (UINT y = 0; y < h; y++)
        {
            const BYTE* s = p + (size_t)y * stride;
            BYTE* d = bgr.data() + (size_t)y * w * 3;
            for (UINT x = 0; x < w; x++, s += 4, d += 3)
            {
                if (alpha && s[3] != 255) return UpStatus::Failed; // 透ける所のある絵は、今まで通りに出す
                d[0] = s[0]; d[1] = s[1]; d[2] = s[2];
            }
        }
    }
    wic.Reset();

    if (!EngineStart()) return UpStatus::NoEngine;
    std::vector<BYTE> out((size_t)w * h * 4 * 3);
    const int r = g_kaiUpscale(bgr.data(), (int)w, (int)h, out.data(), IsCancelled, &job);
    if (r == -2) return UpStatus::Cancelled;
    if (r != 0) return UpStatus::Failed;

    done.w = w * 2;
    done.h = h * 2;
    done.bgra.resize((size_t)done.w * done.h * 4);
    const BYTE* s = out.data();
    BYTE* d = done.bgra.data();
    for (size_t i = (size_t)done.w * done.h; i; i--, s += 3, d += 4) { d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = 255; }
    return UpStatus::Ok;
}

static void PostDone(HWND hwnd, std::unique_ptr<UpDone> done)
{
    if (PostMessageW(hwnd, WM_UPSCALE_DONE, 0, (LPARAM)done.get())) done.release();
}

static void Work(void* ctx)
{
    std::unique_ptr<UpJob> job(static_cast<UpJob*>(ctx));
    auto done = std::make_unique<UpDone>();
    done->path = job->path;
    done->epoch = job->epoch;
    done->ahead = job->ahead;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); // 表示や操作を待たせない
    try { done->status = RunJob(*job, *done); }
    catch (const std::bad_alloc&) { done->status = UpStatus::Failed; done->bgra = {}; }
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
    PostDone(job->hwnd, std::move(done));
}

static void StopWork(void* ctx)
{
    if (g_kaiStop) g_kaiStop();
    auto done = std::make_unique<UpDone>();
    done->status = UpStatus::Stopped;
    PostDone((HWND)ctx, std::move(done));
}

// === UI スレッドの側 ===
struct UpResult { std::wstring key; ComPtr<ID2D1Bitmap> bmp; size_t bytes; };
struct ShownPage { ComPtr<ID2D1Bitmap> base; std::wstring path; float scale = 0; };

static std::list<UpResult> g_results;            // 新しく使った順
static ShownPage g_shown[2];                     // 直前の描画で出ていたページ
static int g_shownCount = 0;
static std::unordered_set<std::wstring> g_skip;      // できなかった物。繰り返さない
static std::unordered_set<std::wstring> g_aheadSkip; // 今の表示の仕方では要らない、先のページ
static unsigned g_epoch = 0;
static bool g_busy = false, g_busyAhead = false, g_engineUsed = false;
static bool g_noEngine = false;                  // この PC では使えない。入れ直すまで試さない
static std::wstring g_busyKey;
static std::shared_ptr<std::atomic<bool>> g_cancel;
static int g_lastIndex = -1, g_direction = 1;
static struct { int mode = -1; UINT w = 0, h = 0; bool spread = false, enlarge = false; } g_aheadView;

// 動画・音声を出している間は何もしない（GPU を動画と取り合わない）
static bool Enabled() { return GetCachedSettings().aiUpscale && !g_noEngine && !g_app.nav.isMediaMode; }

static UpResult* FindResult(const std::wstring& key)
{
    for (auto it = g_results.begin(); it != g_results.end(); ++it)
        if (it->key == key) { g_results.splice(g_results.begin(), g_results, it); return &g_results.front(); }
    return nullptr;
}

static bool HasResult(const std::wstring& key) // 使った順を変えない
{
    for (auto& r : g_results) if (r.key == key) return true;
    return false;
}

// 絵のパス。キャッシュから追い出された後も、出ている間は覚えている
static std::wstring PathOf(ID2D1Bitmap* base)
{
    for (auto& s : g_shown) if (s.base.Get() == base && !s.path.empty()) return s.path;
    return CacheFindKey(base);
}

static bool IsPdfPage(const std::wstring& path)
{
    std::wstring arc, entry; // PDF は、拡大した時に元から描き直している
    return SplitArchivePath(path, arc, entry) && _wcsicmp(PathFindExtensionW(arc.c_str()), L".pdf") == 0;
}

static void CheckEpoch()
{
    if (g_epoch == CacheEpoch()) return; // 中身が変わったかもしれない
    g_epoch = CacheEpoch();
    g_results.clear();
    g_skip.clear();
    g_aheadSkip.clear();
}

ID2D1Bitmap* UpscaleFind(ID2D1Bitmap* base, float scale)
{
    if (!base || g_results.empty() || !Enabled() || g_app.viewer.isAnimating || scale <= kUpscaleMinScale) return nullptr;
    CheckEpoch();
    const std::wstring path = PathOf(base);
    UpResult* r = path.empty() ? nullptr : FindResult(ToLowerW(path));
    return r ? r->bmp.Get() : nullptr;
}

struct Want { std::wstring path, key; bool ahead; };

// 次に作る物を、要る順に並べる（出ているページ、次の 1〜2 ページ）
static std::vector<Want> BuildWants()
{
    std::vector<Want> v;
    if (!Enabled() || g_app.viewer.isAnimating || !g_shownCount) return v;
    auto add = [&](const std::wstring& path, bool ahead) {
        if (path.empty() || IsPdfPage(path)) return;
        std::wstring key = ToLowerW(path);
        if (g_skip.count(key) || (ahead && g_aheadSkip.count(key))) return;
        v.push_back({ path, std::move(key), ahead });
    };
    for (int i = 0; i < g_shownCount; i++)
    {
        const ShownPage& s = g_shown[i];
        const D2D1_SIZE_F size = s.base->GetSize(); // 縮めて読んだ物も、元の大きさ
        if (UpscaleWorth((unsigned)std::lround(size.width), (unsigned)std::lround(size.height), s.scale)) add(s.path, false);
    }
    const auto& files = g_app.nav.viewableFiles;
    const int index = g_app.nav.currentFileIndex;
    if (index < 0 || index >= (int)files.size()) return v;
    const int first = g_direction > 0 ? index + g_shownCount : index - 1;
    for (int n = 0; n < kAheadPages; n++)
    {
        const int i = first + n * g_direction;
        if (i < 0 || i >= (int)files.size()) break;
        if (IsImageFile(files[i]) && !IsConfirmedAnimation(files[i])) add(files[i], true);
    }
    return v;
}

static void StartNext(HWND hwnd)
{
    if (g_busy) return; // 終わったらもう一度ここへ来る
    CheckEpoch();
    for (Want& want : BuildWants())
    {
        if (HasResult(want.key)) continue;
        auto job = std::make_unique<UpJob>();
        job->path = want.path;
        job->ahead = want.ahead;
        job->mode = g_aheadView.mode;
        job->viewW = (float)g_aheadView.w;
        job->viewH = (float)g_aheadView.h;
        job->spread = g_aheadView.spread;
        job->enlarge = g_aheadView.enlarge;
        float dx = 96, dy = 96;
        if (g_app.viewer.deviceContext) g_app.viewer.deviceContext->GetDpi(&dx, &dy);
        job->dpiScale = dx / 96.0f;
        job->epoch = g_epoch;
        job->hwnd = hwnd;
        job->cancel = g_cancel = std::make_shared<std::atomic<bool>>(false);
        if (!TaskSubmit(Work, job.get())) return;
        job.release();
        g_busy = g_engineUsed = true;
        g_busyKey = want.key;
        g_busyAhead = want.ahead;
        return;
    }
}

void UpscaleAfterPaint(HWND viewer, const UpscalePage* pages, int count)
{
    if (!Enabled()) { for (auto& s : g_shown) s = ShownPage{}; g_shownCount = 0; return; }
    CheckEpoch();
    ShownPage now[2];
    count = std::min(count, 2);
    for (int i = 0; i < count; i++) now[i] = { pages[i].base, PathOf(pages[i].base), pages[i].scale };
    for (int i = 0; i < 2; i++) g_shown[i] = std::move(now[i]);
    g_shownCount = count;

    const int index = g_app.nav.currentFileIndex;
    if (index != g_lastIndex)
    {
        g_direction = index < g_lastIndex ? -1 : 1;
        g_lastIndex = index;
    }
    const UINT vw = g_app.viewer.cachedViewW.load(), vh = g_app.viewer.cachedViewH.load();
    const bool enlarge = GetCachedSettings().enlargeSmallImages, spread = count == 2;
    if (g_aheadView.mode != (int)g_app.viewer.scaleMode || g_aheadView.w != vw || g_aheadView.h != vh ||
        g_aheadView.spread != spread || g_aheadView.enlarge != enlarge)
    {
        g_aheadView = { (int)g_app.viewer.scaleMode, vw, vh, spread, enlarge };
        g_aheadSkip.clear();
    }

    bool want = false, busyWanted = false, shownWaits = false;
    for (const Want& w : BuildWants())
    {
        if (g_busy && w.key == g_busyKey) { busyWanted = true; if (!w.ahead) g_busyAhead = false; continue; }
        if (HasResult(w.key)) continue;
        want = true;
        if (!w.ahead) shownWaits = true;
    }
    if (g_busy && g_cancel && (!busyWanted || (g_busyAhead && shownWaits))) *g_cancel = true; // 出ているページを先に
    if (want && !g_busy) SetTimer(viewer, kUpscaleTimerId, kStartDelayMs, nullptr);
}

bool UpscaleOnTimer(HWND viewer, WPARAM id)
{
    if (id == kUpscaleTimerId)
    {
        KillTimer(viewer, kUpscaleTimerId);
        StartNext(viewer);
        return true;
    }
    if (id != kUpscaleIdleTimerId) return false;
    if (Enabled()) { KillTimer(viewer, kUpscaleIdleTimerId); return true; }
    if (g_busy) return true; // 次の回に
    KillTimer(viewer, kUpscaleIdleTimerId);
    g_results.clear();
    if (g_engineUsed && TaskSubmit(StopWork, viewer)) { g_busy = true; g_engineUsed = false; g_busyKey.clear(); }
    return true;
}

void UpscaleOnDone(HWND viewer, LPARAM lParam)
{
    std::unique_ptr<UpDone> done(reinterpret_cast<UpDone*>(lParam));
    g_busy = false;
    g_cancel.reset();
    const std::wstring key = ToLowerW(done->path);
    CheckEpoch();
    switch (done->status)
    {
    case UpStatus::Ok:
    {
        if (done->epoch != g_epoch || !Enabled() || !g_app.viewer.deviceContext) break;
        ComPtr<ID2D1Bitmap> bmp;
        const auto props = D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        if (FAILED(g_app.viewer.deviceContext->CreateBitmap(D2D1::SizeU(done->w, done->h), done->bgra.data(), done->w * 4,
                                                            props, bmp.GetAddressOf()))) { g_skip.insert(key); break; }
        g_results.push_front({ key, bmp, done->bgra.size() });
        size_t total = 0;
        for (auto& r : g_results) total += r.bytes;
        while (total > kMaxResultBytes && g_results.size() > 4) { total -= g_results.back().bytes; g_results.pop_back(); }
        for (int i = 0; i < g_shownCount; i++)
            if (ToLowerW(g_shown[i].path) == key) InvalidateRect(viewer, nullptr, FALSE);
        break;
    }
    case UpStatus::NotNeeded: g_aheadSkip.insert(key); break;
    case UpStatus::Failed: g_skip.insert(key); break;
    case UpStatus::NoEngine:
        g_noEngine = true;
        UpdateStatusBar(g_app.nav.currentPath, 0, 0, I18nGet(L"status.ainotavailable"));
        return;
    case UpStatus::Cancelled:
    case UpStatus::Stopped: break;
    }
    StartNext(viewer);
}

void UpscaleSettingChanged()
{
    HWND viewer = g_app.wnd.hwndViewer;
    if (!GetCachedSettings().aiUpscale)
    {
        g_noEngine = false; // 入れ直した時にもう一度試す
        if (g_busy && g_cancel) *g_cancel = true;
        // すぐ戻して見比べられるように、少しの間は取っておく
        if (g_engineUsed) SetTimer(viewer, kUpscaleIdleTimerId, kIdleMs, nullptr);
    }
    else if (Enabled()) KillTimer(viewer, kUpscaleIdleTimerId);
    InvalidateRect(viewer, nullptr, FALSE);
}

void UpscaleMediaOpened()
{
    HWND viewer = g_app.wnd.hwndViewer;
    KillTimer(viewer, kUpscaleTimerId);
    if (g_busy && g_cancel) *g_cancel = true;
    if (g_engineUsed) SetTimer(viewer, kUpscaleIdleTimerId, kIdleMs, nullptr); // すぐ画像に戻れば、そのまま使う
}

void UpscaleToggle()
{
    AppSettings s;
    LoadSettings(s);
    s.aiUpscale = !s.aiUpscale;
    SaveSettings(s);
    InvalidateSettingsCache();
    UpscaleSettingChanged();
}

void UpscaleDeviceLost()
{
    g_results.clear();
    for (auto& s : g_shown) s = ShownPage{};
    g_shownCount = 0;
}

void UpscaleShutdown()
{
    UpscaleDeviceLost();
    if (g_kaiStop) g_kaiStop(); // DLL が外れる時に GPU の後片付けをさせない
}
