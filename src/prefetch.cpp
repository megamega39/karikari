#include "prefetch.h"
#include <deque>
#include "task_pool.h"
#include "decoder.h"
#include "orientation.h"
#include "settings.h"
#include <shlwapi.h>
#include "cache.h"
#include "cache_policy.h"
#include "stream_cache.h"
#include "archive.h"
#include "filelist.h"
#include "viewer.h"
#include <thread>
#include "image_extra.h"
#include <atomic>
#include <mutex>
#include <set>

// 世代番号方式: ページ切替のたびに世代を進める。始める前の古いものは取りやめ、
// 始めたものは、まだ範囲の中ならキャッシュに入れる。ワーカーを待たないのでページ送りが即座に応答。
static std::atomic<int> g_prefetchGeneration{0};
static std::atomic<bool> g_shuttingDown{false};

// COM RAII ラッパー（スレッドごとに初期化/解放）
struct ComInitGuard {
    bool initialized = false;
    ComInitGuard() { initialized = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)); }
    ~ComInitGuard() { if (initialized) CoUninitialize(); }
};

// スレッドローカル WICFactory + COM初期化
// 変数は関数の中に置く（使った時に初めて作る）。外に置くと、karikari で作る全部のスレッド（Windows の部品が作る物も）を
// 始まった時に MTA にしてしまい、STA が要る Windows の画面（パスワードなど）がスレッドを作り続けて固まる
static IWICImagingFactory* GetThreadWicFactory()
{
    static thread_local ComInitGuard tl_comInit;
    static thread_local ComPtr<IWICImagingFactory> tl_wicFactory;
    (void)tl_comInit; // COM 初期化を保証
    if (!tl_wicFactory)
    {
        CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                         IID_PPV_ARGS(tl_wicFactory.GetAddressOf()));
    }
    return tl_wicFactory.Get();
}

// GIF/WebPアニメーション（大ファイル）はプリフェッチ除外
static bool ShouldSkipPrefetch(const std::wstring& path)
{
    const wchar_t* ext = PathFindExtensionW(path.c_str());
    if (!ext) return false;
    if (_wcsicmp(ext, L".gif") == 0) return true;
    if (_wcsicmp(ext, L".webp") == 0)
    {
        std::wstring arcPath, entryPath;
        if (!SplitArchivePath(path, arcPath, entryPath))
        {
            WIN32_FILE_ATTRIBUTE_DATA fad;
            if (GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad))
            {
                ULONGLONG size = ((ULONGLONG)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
                if (size > 10 * 1024 * 1024) return true;
            }
        }
    }
    return false;
}

// 復号中のパス。同じページを二重に復号しない
class DecodingMark
{
    static std::mutex& Mutex() { static std::mutex m; return m; }
    static std::set<std::wstring>& Set() { static std::set<std::wstring> s; return s; }
    std::wstring path_;
    bool first_;
public:
    explicit DecodingMark(const std::wstring& path) : path_(path)
    {
        std::lock_guard<std::mutex> lock(Mutex());
        first_ = Set().insert(path_).second;
    }
    ~DecodingMark()
    {
        if (!first_) return;
        std::lock_guard<std::mutex> lock(Mutex());
        Set().erase(path_);
    }
    bool first() const { return first_; }
    DecodingMark(const DecodingMark&) = delete;
    DecodingMark& operator=(const DecodingMark&) = delete;
};

// ワーカー本体（世代番号方式）
static void PrefetchWorker(int index, const std::wstring& path, int generation)
{
    if (generation != g_prefetchGeneration.load(std::memory_order_acquire)) return;
    if (ShouldSkipPrefetch(path)) return;
    if (CacheContains(path)) return;
    auto mark = std::make_shared<DecodingMark>(path); // 受け取られるまで持つ
    if (!mark->first()) return; // 別の先読みが復号している
    const unsigned epoch = CacheEpoch();

    IWICImagingFactory* factory = GetThreadWicFactory();
    if (!factory) return;

    std::shared_ptr<const std::vector<BYTE>> cachedStream;
    ComPtr<IWICBitmap> wicBmp;
    HRESULT hr;

    std::wstring arcPath, entryPath;
    if (SplitArchivePath(path, arcPath, entryPath))
    {
        ExtractOptions options;
        options.cancelled = [generation] { return generation != g_prefetchGeneration.load(); };
        if (ExtractPage(arcPath, entryPath, cachedStream, options) != ExtractStatus::Ok) return;

        hr = DecodeMemoryToWicBitmap(cachedStream->data(), cachedStream->size(), factory, wicBmp.GetAddressOf());
    }
    else
    {
        hr = DecodeToWicBitmap(path, factory, wicBmp.GetAddressOf());
    }

    if (FAILED(hr) || !wicBmp) return;

    // 画像サイズを常にキャッシュ（世代に関係なく）
    UINT w = 0, h = 0;
    if (GetOriginalSize(wicBmp.Get(), w, h))
        CacheImageSize(path, w, h);

    // ページを送った後でも、まだ範囲の中なら使う。中身が変わった可能性があるものは使わない
    if (epoch != CacheEpoch() || !CacheInWindow(path)) return;

    if (g_shuttingDown.load(std::memory_order_acquire)) return;
    auto* msg = new PrefetchDoneMsg{ wicBmp.Detach(), path, epoch, mark };
    if (!PostMessageW(g_app.wnd.hwndMain, WM_PREFETCH_DONE, 0, (LPARAM)msg)) {
        msg->wicBmp->Release();
        delete msg;
    }
}

void PrefetchCancel()
{
    // 世代を進めるだけ。ワーカーを待たない（高速）
    ++g_prefetchGeneration;
    CacheBumpEpoch(); // 実行中の復号の結果も使わない
}

// === 表示するページを最優先にする（UI スレッドだけが触る） ===
// 先読みの間だけ、このスレッドの優先度を少し下げる（スレッドプールなので抜ける時に戻す）
struct BackgroundPriority {
    BackgroundPriority() { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); }
    ~BackgroundPriority() { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL); }
    BackgroundPriority(const BackgroundPriority&) = delete;
    BackgroundPriority& operator=(const BackgroundPriority&) = delete;
};

static std::deque<PrefetchDoneMsg*> g_heldDone;   // 取っておいた先読みの結果
static int g_foregroundGeneration = -1;           // 読み込み中の表示するページ（非同期の世代）
static constexpr ULONGLONG kFlushSliceMs = 8;      // 1回に GPU へ送る時間の目安
static constexpr UINT kHoldTimeoutMs = 400;        // 表示が来なくても、この後には送る

static bool HoldingForForeground()
{
    return g_foregroundGeneration >= 0 && g_foregroundGeneration == GetAsyncDecodeGeneration();
}

static void ScheduleFlush()
{
    PostMessageW(g_app.wnd.hwndMain, WM_PREFETCH_FLUSH, 0, 0);
}

static void CALLBACK HoldTimeout(HWND, UINT, UINT_PTR id, DWORD)
{
    KillTimer(nullptr, id);
    g_foregroundGeneration = -1; // 表示が遅れても、先読みを止めたままにしない
    if (!g_heldDone.empty()) ScheduleFlush();
}

void PrefetchHoldForForeground(int asyncGeneration)
{
    g_foregroundGeneration = asyncGeneration;
    static UINT_PTR timer = 0;
    if (timer) KillTimer(nullptr, timer);
    timer = SetTimer(nullptr, 0, kHoldTimeoutMs, HoldTimeout);
}

void PrefetchForegroundDone(int asyncGeneration)
{
    if (asyncGeneration != g_foregroundGeneration) return; // 古い結果
    g_foregroundGeneration = -1;
    if (!g_heldDone.empty()) ScheduleFlush(); // 表示を描いた後に続ける
}

void PrefetchQueueDone(PrefetchDoneMsg* msg)
{
    if (!msg) return;
    g_heldDone.push_back(msg);
    if (!HoldingForForeground()) PrefetchFlushDone();
}

void PrefetchPromoteHeld(const std::wstring& path)
{
    for (auto it = g_heldDone.begin(); it != g_heldDone.end(); ++it)
    {
        if (_wcsicmp((*it)->path.c_str(), path.c_str()) != 0) continue;
        std::unique_ptr<PrefetchDoneMsg> m(*it);
        g_heldDone.erase(it);
        ComPtr<IWICBitmap> wic;
        wic.Attach(m->wicBmp);
        ComPtr<ID2D1Bitmap> bmp;
        if (wic && g_app.viewer.deviceContext && m->epoch == CacheEpoch() &&
            SUCCEEDED(WicBitmapToD2D(wic.Get(), g_app.viewer.deviceContext.Get(), bmp.GetAddressOf())))
            CachePut(m->path, bmp); // 表示するページなので、必ず入れる
        return;
    }
}

void PrefetchFlushDone()
{
    const ULONGLONG start = GetTickCount64();
    while (!g_heldDone.empty() && !HoldingForForeground())
    {
        PrefetchDoneMsg* m = g_heldDone.front();
        g_heldDone.pop_front();
        StorePrefetched(m);
        if (GetTickCount64() - start >= kFlushSliceMs && !g_heldDone.empty())
        {
            ScheduleFlush(); // 残りは後で（キー操作や描画を待たせない）
            return;
        }
    }
}

void PrefetchShutdown()
{
    g_shuttingDown.store(true, std::memory_order_release);
    ++g_prefetchGeneration;
    for (auto* m : g_heldDone) { if (m->wicBmp) m->wicBmp->Release(); delete m; }
    g_heldDone.clear();
}

void StorePrefetched(PrefetchDoneMsg* msg)
{
    std::unique_ptr<PrefetchDoneMsg> owner(msg);
    ComPtr<IWICBitmap> wic;
    wic.Attach(msg->wicBmp);
    UINT w = 0, h = 0;
    if (!wic || !g_app.viewer.deviceContext || msg->path.empty() || msg->epoch != CacheEpoch()) return;
    if (FAILED(wic->GetSize(&w, &h)) || !CacheAccepts(msg->path, (size_t)w * h * 4)) return; // 転送する前に確かめる
    ComPtr<ID2D1Bitmap> bmp;
    if (SUCCEEDED(WicBitmapToD2D(wic.Get(), g_app.viewer.deviceContext.Get(), bmp.GetAddressOf())))
        CachePutPrefetched(msg->path, bmp);
}

static bool g_prefetchSettingsChanged = false;

void PrefetchResetSettings()
{
    g_prefetchSettingsChanged = true;
}

static int PrefetchCount()
{
    static int value = 0;
    if (value <= 0 || g_prefetchSettingsChanged)
    {
        g_prefetchSettingsChanged = false;
        value = std::max(1, GetCachedSettings().prefetchCount);
    }
    return value;
}

// order（残したい順）のうち、キャッシュに収まるところまで。大きさが未知のものは、復号してから判断する
static std::vector<int> TakeWithinBudget(const std::vector<int>& order, int must)
{
    const size_t max = CacheMaxBytes();
    size_t sum = 0;
    std::vector<int> taken;
    for (size_t i = 0; i < order.size(); i++)
    {
        const std::wstring& path = g_app.nav.viewableFiles[order[i]];
        UINT w = 0, h = 0;
        if (GetCachedImageSize(path, w, h)) sum += EstimateDecodedBytes(w, h);
        if (sum > max && (int)i > must) break;
        if (i > 0 && !CacheContains(path)) taken.push_back(order[i]);
    }
    return taken;
}

extern std::atomic<int> g_scrollSpeed; // nav.cppで定義

// WICヘッダからサイズだけ取得してCacheImageSizeに入れる
static void GetSizeFromWicStream(const BYTE* data, size_t size, const std::wstring& path)
{
    if (IsExtraImageData(data, size))
    {
        UINT w = 0, h = 0;
        if (GetExtraImageSize(data, size, w, h)) CacheImageSize(path, w, h);
        return;
    }
    IWICImagingFactory* factory = GetThreadWicFactory();
    if (!factory) return;
    ComPtr<IWICStream> stream;
    if (FAILED(factory->CreateStream(stream.GetAddressOf()))) return;
    if (FAILED(stream->InitializeFromMemory(const_cast<BYTE*>(data), (DWORD)size))) return;
    ComPtr<IWICBitmapDecoder> decoder;
    if (FAILED(factory->CreateDecoderFromStream(stream.Get(), nullptr,
        WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf()))) return;
    ComPtr<IWICBitmapFrameDecode> frame;
    if (FAILED(decoder->GetFrame(0, frame.GetAddressOf()))) return;
    UINT w = 0, h = 0;
    if (SUCCEEDED(GetOrientedSize(frame.Get(), &w, &h)) && w > 0 && h > 0)
        CacheImageSize(path, w, h);
}

// 見開き判定用サイズ優先プリフェッチ（軽量：ヘッダだけ読んでサイズキャッシュに入れる）
static void PrefetchSizesForSpread(int currentIndex, int direction, int gen,
                                    const std::vector<std::wstring>& files)
{
    int total = (int)files.size();
    // 現在ページ周辺の数ページ分のサイズを優先取得
    for (int offset = 0; offset <= 6; offset++)
    {
        int idx = currentIndex + offset * direction;
        if (idx < 0 || idx >= total) continue;
        if (gen != g_prefetchGeneration.load()) break;

        const std::wstring& path = files[idx];

        // 書庫内: StreamCacheになければ個別展開→サイズ取得
        std::wstring arcPath, entryPath;
        if (SplitArchivePath(path, arcPath, entryPath))
        {
            auto cached = StreamCacheGet(path);
            // ソリッド書庫の個別展開は毎回先頭からになる。一括の先読みに任せる
            if (!cached && !IsSolidArchive(arcPath))
            {
                ExtractOptions options;
                options.cancelled = [gen] { return gen != g_prefetchGeneration.load(); };
                ExtractPage(arcPath, entryPath, cached, options);
            }
            if (cached)
                GetSizeFromWicStream(cached->data(), cached->size(), path);
        }
        else
        {
            // 通常ファイル: WICヘッダから直接サイズ取得
            IWICImagingFactory* factory = GetThreadWicFactory();
            UINT sw = 0, sh = 0;
            if (IsExtraImagePath(path))
            {
                if (GetExtraImageFileSize(path, sw, sh)) CacheImageSize(path, sw, sh);
            }
            else if (factory)
            {
                ComPtr<IWICBitmapDecoder> decoder;
                if (SUCCEEDED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                    WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf())))
                {
                    ComPtr<IWICBitmapFrameDecode> frame;
                    if (SUCCEEDED(decoder->GetFrame(0, frame.GetAddressOf())))
                    {
                        UINT w = 0, h = 0;
                        if (SUCCEEDED(GetOrientedSize(frame.Get(), &w, &h)) && w > 0 && h > 0)
                            CacheImageSize(path, w, h);
                    }
                }
            }
        }
    }
}

static bool g_firstPrefetchAfterOpen = false;

void PrefetchSetFirstLoad() { g_firstPrefetchAfterOpen = true; }

void PrefetchStart(int currentIndex, int direction)
{
    // 世代を進める（前のワーカーはそのまま走り続けるがUI通知はしない）
    int gen = ++g_prefetchGeneration;

    int total = (int)g_app.nav.viewableFiles.size();
    if (total == 0) return;

    // 見開き判定用サイズ優先プリフェッチ（バックグラウンド）
    {
        struct SizeCtx { int idx; int dir; int gen; std::vector<std::wstring> files; };
        auto* ctx = new SizeCtx{ currentIndex, direction, gen, g_app.nav.viewableFiles };
        const bool submitted = TaskSubmit([](void* p) {
            auto* c = (SizeCtx*)p;
            ComInitGuard com;
            PrefetchSizesForSpread(c->idx, c->dir, c->gen, c->files);
            delete c;
        }, ctx);
        if (!submitted) delete ctx;
    }

    const int baseCount = PrefetchCount();
    int count = baseCount;
    if (g_firstPrefetchAfterOpen) {
        count = 6; // 初回は少量（表紙デコードとの競合を軽減）
        g_firstPrefetchAfterOpen = false;
    } else {
        if (g_app.nav.inArchiveMode) count = count * 3 / 2;
        if (g_scrollSpeed > 0) count = count * 2; // 高速スクロール時は2倍
    }
    int fwdCount = std::max(1, (count * 3 + 3) / 4);
    int revCount = count - fwdCount;

    // アイドル時の分までを範囲にする
    const int normal = g_app.nav.inArchiveMode ? baseCount * 3 / 2 : baseCount;
    const int idleFwd = std::max(1, (normal * 3 + 3) / 4) + normal;
    const int must = g_app.viewer.pagesInView == 2 ? 3 : 1; // 次の画面の分は必ず入れる
    const std::vector<int> window = PrefetchOrder(currentIndex, direction, total, std::max(fwdCount, idleFwd), revCount);
    std::vector<std::wstring> keys;
    for (int i : window) keys.push_back(g_app.nav.viewableFiles[i]);
    CacheSetWindow(keys, must);

    const std::vector<int> indices = TakeWithinBudget(PrefetchOrder(currentIndex, direction, total, fwdCount, revCount), must);

    // 書庫内画像をバッチ展開
    struct WorkItem { int idx; std::wstring path; int generation; };

    std::wstring batchArcPath;
    std::vector<std::wstring> batchEntries;
    std::vector<int> batchIndices;
    std::vector<int> fileIndices;

    for (int idx : indices)
    {
        std::wstring path = g_app.nav.viewableFiles[idx];
        std::wstring arcPath, entryPath;
        if (SplitArchivePath(path, arcPath, entryPath))
        {
            if (batchArcPath.empty()) batchArcPath = arcPath;
            if (_wcsicmp(batchArcPath.c_str(), arcPath.c_str()) == 0)
            {
                batchEntries.push_back(entryPath);
                batchIndices.push_back(idx);
                continue;
            }
        }
        fileIndices.push_back(idx);
    }

    // 書庫バッチ展開+デコードをバックグラウンドで実行
    if (!batchEntries.empty()) {
        // ワーカーに渡すコンテキスト
        struct BatchPrefetchCtx {
            int generation;
            std::wstring arcPath;
            std::vector<std::wstring> entries;
            std::vector<int> indices;
            std::vector<std::wstring> paths; // viewableFilesのフルパスコピー
        };

        // パスをUIスレッドでコピー
        std::vector<std::wstring> batchPaths;
        for (int idx : batchIndices)
            batchPaths.push_back(g_app.nav.viewableFiles[idx]);

        auto* ctx = new BatchPrefetchCtx{ gen, batchArcPath,
                                           std::move(batchEntries),
                                           std::move(batchIndices),
                                           std::move(batchPaths) };

        const bool submitted = TaskSubmit([](void* p) {
            std::unique_ptr<BatchPrefetchCtx> ctx(static_cast<BatchPrefetchCtx*>(p));

            if (ctx->generation != g_prefetchGeneration.load()) return;

            // 一括展開（終わった順に StreamCache へ入る）。順番待ちの間に別のページへ移ったら取りやめる
            ExtractOptions options;
            const int gen = ctx->generation;
            options.cancelled = [gen] { return gen != g_prefetchGeneration.load(); };
            ExtractBatch(ctx->arcPath, ctx->entries, options);

            // 近い順に、最大4つで分けてデコード（StreamCacheヒット→デコードのみ）
            struct Shared { BatchPrefetchCtx ctx; std::atomic<size_t> next{ 0 }; };
            auto shared = std::make_shared<Shared>();
            shared->ctx = std::move(*ctx);
            auto work = [](const std::shared_ptr<Shared>& s) {
                const BackgroundPriority low; // 表示するページの読み込みに CPU を譲る
                for (size_t i; (i = s->next++) < s->ctx.indices.size();) {
                    if (s->ctx.generation != g_prefetchGeneration.load()) break;
                    PrefetchWorker(s->ctx.indices[i], s->ctx.paths[i], s->ctx.generation);
                }
            };
            static const int cores = (int)std::thread::hardware_concurrency();
            const int lanes = std::min({ 4, std::max(1, cores - 1), (int)shared->ctx.indices.size() });
            for (int i = 1; i < lanes; i++) {
                auto* p2 = new std::shared_ptr<Shared>(shared);
                static auto run = work;
                if (!TaskSubmit([](void* q) {
                        std::unique_ptr<std::shared_ptr<Shared>> held(static_cast<std::shared_ptr<Shared>*>(q));
                        run(*held);
                    }, p2))
                    delete p2;
            }
            work(shared);
        }, ctx);

        if (!submitted) delete ctx;
    }

    // 通常ファイル
    for (int idx : fileIndices)
    {
        if (gen != g_prefetchGeneration.load()) break;
        std::wstring path = g_app.nav.viewableFiles[idx];

        auto* item = new WorkItem{ idx, path, gen };
        const bool submitted = TaskSubmit([](void* ctx) {
            auto* wi = (WorkItem*)ctx;
            const BackgroundPriority low; // 表示するページの読み込みに CPU を譲る
            PrefetchWorker(wi->idx, wi->path, wi->generation);
            delete wi;
        }, item);
        if (!submitted) delete item;
    }
}

void PrefetchIdleStart(int currentIndex, int direction)
{
    // 通常プリフェッチの範囲の「続き」から追加先読み（世代は進めない）
    int gen = g_prefetchGeneration.load();
    int total = (int)g_app.nav.viewableFiles.size();
    if (total == 0) return;

    int normalCount = PrefetchCount();
    if (g_app.nav.inArchiveMode) normalCount = normalCount * 3 / 2;
    int normalFwd = std::max(1, (normalCount * 3 + 3) / 4);

    // アイドル追加分: 通常前方範囲の続きから同枚数ぶん
    int idleCount = normalCount;
    int startOffset = normalFwd + 1;

    struct WorkItem { int idx; std::wstring path; int generation; };

    // ソリッド書庫は1枚ずつだと毎回先頭から展開し直すため、アイドル時の追加先読みはしない
    {
        std::wstring arcPath, entryPath;
        if (currentIndex >= 0 && currentIndex < total
            && SplitArchivePath(g_app.nav.viewableFiles[currentIndex], arcPath, entryPath) && IsSolidArchive(arcPath))
            return;
    }

    // 範囲の順に見て、収まるところまで。通常の先読みの分は済んでいるか、実行中
    const int must = g_app.viewer.pagesInView == 2 ? 3 : 1;
    const std::vector<int> order = PrefetchOrder(currentIndex, direction, total, startOffset + idleCount - 1, normalCount - normalFwd);
    for (int idx : TakeWithinBudget(order, must))
    {
        if (gen != g_prefetchGeneration.load()) break;

        std::wstring path = g_app.nav.viewableFiles[idx];
        auto* item = new WorkItem{ idx, path, gen };
        const bool submitted = TaskSubmit([](void* ctx) {
            auto* wi = (WorkItem*)ctx;
            const BackgroundPriority low; // 表示するページの読み込みに CPU を譲る
            PrefetchWorker(wi->idx, wi->path, wi->generation);
            delete wi;
        }, item);
        if (!submitted) delete item;
    }
}
