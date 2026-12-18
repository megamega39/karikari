#include "archive.h"
#include "file_utils.h"
#include "archive_utils.h"
#include "utils.h"
#include "task_pool.h"
#include "cache.h"
#include "stream_cache.h"
#include "viewer.h"
#include "pdf.h"
#include "lzh_names.h"
#include "epub.h"
#include "natural_sort.h"
#include <shlwapi.h>
#include <objbase.h>
#include <propidl.h>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <functional>
#include <memory>
#include <set>
#include <chrono>
#include <numeric>
#include <algorithm>

// === 7zip SDK ミニマル型定義 ===
typedef int Int32;
typedef unsigned int UInt32;
typedef long long Int64;
typedef unsigned long long UInt64;

// === 7zip COM インターフェース定義 ===
// GUID は 7zip SDK の Guid.txt に基づく

MIDL_INTERFACE("23170F69-40C1-278A-0000-000300010000")
ISequentialInStream : public IUnknown {
    STDMETHOD(Read)(void *data, UInt32 size, UInt32 *processedSize) PURE;
};

MIDL_INTERFACE("23170F69-40C1-278A-0000-000300030000")
IInStream : public ISequentialInStream {
    STDMETHOD(Seek)(Int64 offset, UInt32 seekOrigin, UInt64 *newPosition) PURE;
};

MIDL_INTERFACE("23170F69-40C1-278A-0000-000300020000")
ISequentialOutStream : public IUnknown {
    STDMETHOD(Write)(const void *data, UInt32 size, UInt32 *processedSize) PURE;
};

MIDL_INTERFACE("23170F69-40C1-278A-0000-000500100000")
IProgress : public IUnknown {
    STDMETHOD(SetTotal)(UInt64 total) PURE;
    STDMETHOD(SetCompleted)(const UInt64 *completeValue) PURE;
};

MIDL_INTERFACE("23170F69-40C1-278A-0000-000500200000")
IArchiveExtractCallback : public IProgress {
    STDMETHOD(GetStream)(UInt32 index, ISequentialOutStream **outStream, Int32 askExtractMode) PURE;
    STDMETHOD(PrepareOperation)(Int32 askExtractMode) PURE;
    STDMETHOD(SetOperationResult)(Int32 resultEOperationResult) PURE;
};

// 書庫を開く前の指定（ZIP の名前の文字コード "cp" など）
MIDL_INTERFACE("23170F69-40C1-278A-0000-000600030000")
ISetProperties : public IUnknown {
    STDMETHOD(SetProperties)(const wchar_t* const* names, const PROPVARIANT* values, UInt32 numProps) PURE;
};

MIDL_INTERFACE("23170F69-40C1-278A-0000-000600600000")
IInArchive : public IUnknown {
    STDMETHOD(Open)(IInStream *stream, const UInt64 *maxCheckStartPosition, void *openArchiveCallback) PURE;
    STDMETHOD(Close)() PURE;
    STDMETHOD(GetNumberOfItems)(UInt32 *numItems) PURE;
    STDMETHOD(GetProperty)(UInt32 index, PROPID propID, PROPVARIANT *value) PURE;
    STDMETHOD(Extract)(const UInt32 *indices, UInt32 numItems, Int32 testMode, IArchiveExtractCallback *extractCallback) PURE;
    STDMETHOD(GetArchiveProperty)(PROPID propID, PROPVARIANT *value) PURE;
    STDMETHOD(GetNumberOfProperties)(UInt32 *numProperties) PURE;
    STDMETHOD(GetPropertyInfo)(UInt32 index, BSTR *name, PROPID *propID, VARTYPE *varType) PURE;
    STDMETHOD(GetNumberOfArchiveProperties)(UInt32 *numProperties) PURE;
    STDMETHOD(GetArchivePropertyInfo)(UInt32 index, BSTR *name, PROPID *propID, VARTYPE *varType) PURE;
};

// === Handler GUID定義 ===
// 7zip SDK Guid.txt: Handler GUIDs = {23170F69-40C1-278A-1000-000110XX0000}
static const GUID CLSID_CFormatZip =
    { 0x23170F69, 0x40C1, 0x278A, {0x10,0x00,0x00,0x01,0x10,0x01,0x00,0x00} };
static const GUID CLSID_CFormat7z =
    { 0x23170F69, 0x40C1, 0x278A, {0x10,0x00,0x00,0x01,0x10,0x07,0x00,0x00} };
static const GUID CLSID_CFormatRar =
    { 0x23170F69, 0x40C1, 0x278A, {0x10,0x00,0x00,0x01,0x10,0x03,0x00,0x00} };
static const GUID CLSID_CFormatRar5 =
    { 0x23170F69, 0x40C1, 0x278A, {0x10,0x00,0x00,0x01,0x10,0xCC,0x00,0x00} };
static const GUID CLSID_CFormatTar =
    { 0x23170F69, 0x40C1, 0x278A, {0x10,0x00,0x00,0x01,0x10,0xEE,0x00,0x00} };
static const GUID CLSID_CFormatLzh =
    { 0x23170F69, 0x40C1, 0x278A, {0x10,0x00,0x00,0x01,0x10,0x06,0x00,0x00} };
// 圧縮しただけの入れ物（中身は 1 つ）
static const GUID CLSID_CFormatGZip =
    { 0x23170F69, 0x40C1, 0x278A, {0x10,0x00,0x00,0x01,0x10,0xEF,0x00,0x00} };
static const GUID CLSID_CFormatBZip2 =
    { 0x23170F69, 0x40C1, 0x278A, {0x10,0x00,0x00,0x01,0x10,0x02,0x00,0x00} };
static const GUID CLSID_CFormatXz =
    { 0x23170F69, 0x40C1, 0x278A, {0x10,0x00,0x00,0x01,0x10,0x0C,0x00,0x00} };

// IInArchive の IID — __uuidof(IInArchive) を使用

// プロパティID
static const PROPID kpidPath = 3;
static const PROPID kpidSize = 7;
static const PROPID kpidIsDir = 6;
static const PROPID kpidSolid = 13;
static const PROPID kpidEncrypted = 15;

// 7z.dll 関数ポインタ
typedef HRESULT (WINAPI *Func_CreateObject)(const GUID* clsID, const GUID* iid, void** outObject);
static HMODULE g_7zDll = nullptr;
static Func_CreateObject g_CreateObject = nullptr;

// === 書庫ハンドルキャッシュ ===
struct ArchiveEntry { UInt32 index; std::wstring path; ULONGLONG size; };

// 開いている書庫が、同じ名前の別ファイルに置き換えられていないかを見分ける
struct FileStamp { FILETIME writeTime = {}; ULONGLONG size = 0; };

struct CachedArchiveHandle {
    FileStamp stamp;
    ULONGLONG lastCheck = 0; // 最後に照合した時刻
    IInArchive* archive = nullptr;
    std::wstring path;
    std::unordered_map<std::wstring, UInt32> entryIndexMap;
    std::vector<ArchiveEntry> entryList;
    std::unordered_map<UInt32, ULONGLONG> sizes; // index → 展開後サイズ
    std::set<UInt32> encrypted;
    std::vector<ArchiveEntry> epubPages; // EPUB の時だけ: ページの画像を本来の順に（BuildEpubPages）
};

static constexpr int kMaxArchiveCache = 3;

static std::wstring NormalizePath(const std::wstring& p); // 前方宣言
// IsValidEntryPath は archive_utils.h で inline 定義済み

#include <sstream>

static std::list<CachedArchiveHandle> g_archiveCache; // LRU: front=最新
static std::timed_mutex g_archiveMutex;

// 現在アクティブなキャッシュへのポインタ（GetCachedArchive で設定）
static CachedArchiveHandle* g_currentHandle = nullptr;

// パス正規化（archive_utils.h に抽出済み）
static void NormalizePathInPlace(std::wstring& p) { NormalizeArchivePathInPlace(p); }
static std::wstring NormalizePath(const std::wstring& p) { return NormalizeArchivePath(p); }

// === 展開の優先度と中断 ===
// 書庫の操作は g_archiveMutex で直列化される。表示中のページ（前面）を、先読み等（背面）より先に通す。

static std::atomic<int> g_archiveSuspend{0}; // 削除・改名のための一時停止中（ArchiveSuspend）
static std::atomic<int> g_uiWaiting{0};      // UI スレッドがロックを待っている
static std::atomic<int> g_fgWaiting{0};      // 前面の要求がロックを待っている
static std::mutex g_fgTargetsMutex;
static std::multiset<std::wstring> g_fgTargets; // 前面の要求が待っているページ（正規化済みキー）

static bool IsMainThread();

static std::wstring TargetKey(const std::wstring& archivePath, const std::wstring& entryPath)
{
    return MakeArchiveEntryPath(NormalizePath(archivePath), NormalizePath(entryPath));
}

// このスレッドで実行中の展開
struct ExtractJob {
    bool foreground = false;
    const std::function<bool()>* cancelled = nullptr;
    std::set<std::wstring> pending; // これから取り出すページ（一括展開のみ）
    std::set<std::wstring> delivered; // 取り出してキャッシュに入れたページ（待つ側が気づくまでの間、中断しないため）
    bool aborted = false;
};
static thread_local ExtractJob* t_job = nullptr;

struct JobScope {
    explicit JobScope(ExtractJob& job) { t_job = &job; }
    ~JobScope() { t_job = nullptr; }
};

// 前面が待っているページを、この展開がすべて取り出す予定か
static bool ServesAllWaiters(const ExtractJob& job)
{
    std::lock_guard<std::mutex> lock(g_fgTargetsMutex);
    for (auto& t : g_fgTargets)
        if (!job.pending.count(t) && !job.delivered.count(t)) return false;
    return true;
}

// 展開・読み込みを途中でやめるか。7z のコールバックから頻繁に呼ばれる
static bool ExtractAborted()
{
    if (TaskIsShuttingDown()) return true;
    if (IsMainThread()) return false;
    bool abort = g_archiveSuspend.load() > 0;
    if (ExtractJob* job = t_job)
    {
        if (!abort && g_uiWaiting.load() > 0) abort = true;
        if (!abort && job->cancelled && *job->cancelled && (*job->cancelled)()) abort = true;
        if (!abort && !job->foreground && g_fgWaiting.load() > 0) abort = !ServesAllWaiters(*job);
        if (abort) job->aborted = true;
    }
    return abort;
}

static bool IsCancelled(const ExtractOptions& o)
{
    return TaskIsShuttingDown() || (o.cancelled && o.cancelled());
}

// 前面の要求として待っていることを示す
class ForegroundWait
{
    std::vector<std::wstring> keys_;
public:
    explicit ForegroundWait(std::vector<std::wstring> keys) : keys_(std::move(keys))
    {
        { std::lock_guard<std::mutex> lock(g_fgTargetsMutex); for (auto& k : keys_) g_fgTargets.insert(k); }
        ++g_fgWaiting;
    }
    ~ForegroundWait()
    {
        --g_fgWaiting;
        std::lock_guard<std::mutex> lock(g_fgTargetsMutex);
        for (auto& k : keys_) { auto it = g_fgTargets.find(k); if (it != g_fgTargets.end()) g_fgTargets.erase(it); }
    }
    ForegroundWait(const ForegroundWait&) = delete;
    ForegroundWait& operator=(const ForegroundWait&) = delete;
};

enum class LockResult { Locked, Ready, GiveUp };

// ロックを取る。
// 前面: 取り消されるまで待つ。待つ間に ready()（先読みで届いた等）になれば Ready
// 背面: 前面が待っている間は取らない。timeoutMs < 0 なら取り消されるまで待つ
static LockResult LockArchive(std::unique_lock<std::timed_mutex>& lock, const ExtractOptions& o, int timeoutMs,
                              const std::vector<std::wstring>& targets, const std::function<bool()>& ready)
{
    if (IsMainThread())
    {
        ++g_uiWaiting;
        lock.lock();
        --g_uiWaiting;
        return LockResult::Locked;
    }
    std::unique_ptr<ForegroundWait> wait;
    if (o.foreground) wait = std::make_unique<ForegroundWait>(targets);
    const ULONGLONG start = GetTickCount64();
    for (;;)
    {
        if (IsCancelled(o)) return LockResult::GiveUp;
        if (ready && ready()) return LockResult::Ready;
        const bool hold = g_archiveSuspend.load() > 0 || g_uiWaiting.load() > 0
                       || GetTickCount64() - start < (ULONGLONG)o.leadMs
                       || (!o.foreground && g_fgWaiting.load() > 0);
        if (hold) Sleep(10);
        else if (lock.try_lock_for(std::chrono::milliseconds(20))) return LockResult::Locked;
        if (!o.foreground && timeoutMs >= 0 && GetTickCount64() - start >= (ULONGLONG)timeoutMs) return LockResult::GiveUp;
    }
}

// === IInStream 実装 ===
class FileInStream : public IInStream {
    HANDLE hFile_;
    LONG refCount_ = 1;
public:
    FileInStream(HANDLE h) : hFile_(h) {}
    ~FileInStream() { if (hFile_ != INVALID_HANDLE_VALUE) CloseHandle(hFile_); }

    STDMETHOD(QueryInterface)(REFIID iid, void** ppv) override {
        if (iid == __uuidof(IUnknown) || iid == __uuidof(ISequentialInStream) || iid == __uuidof(IInStream)) {
            *ppv = static_cast<IInStream*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() override { return InterlockedIncrement(&refCount_); }
    STDMETHOD_(ULONG, Release)() override {
        LONG r = InterlockedDecrement(&refCount_);
        if (r == 0) delete this;
        return r;
    }
    STDMETHOD(Read)(void* data, UInt32 size, UInt32* processedSize) override {
        if (ExtractAborted()) { if (processedSize) *processedSize = 0; return E_ABORT; }
        DWORD read = 0;
        BOOL ok = ReadFile(hFile_, data, size, &read, nullptr);
        if (processedSize) *processedSize = read;
        return ok ? S_OK : HRESULT_FROM_WIN32(GetLastError());
    }
    STDMETHOD(Seek)(Int64 offset, UInt32 seekOrigin, UInt64* newPosition) override {
        LARGE_INTEGER li; li.QuadPart = offset;
        LARGE_INTEGER newPos;
        BOOL ok = SetFilePointerEx(hFile_, li, &newPos, seekOrigin);
        if (newPosition) *newPosition = newPos.QuadPart;
        return ok ? S_OK : HRESULT_FROM_WIN32(GetLastError());
    }
};

// === メモリ出力ストリーム ===
static constexpr size_t kMaxExtractBytes = 256ULL * 1024 * 1024; // 256MB メモリ展開上限（大ファイルはFileOutStreamでテンプ展開）

class MemoryOutStream : public ISequentialOutStream {
    LONG refCount_ = 1;
    std::vector<BYTE>& buf_;
public:
    MemoryOutStream(std::vector<BYTE>& b) : buf_(b) {}

    STDMETHOD(QueryInterface)(REFIID iid, void** ppv) override {
        if (iid == __uuidof(IUnknown) || iid == __uuidof(ISequentialOutStream)) {
            *ppv = static_cast<ISequentialOutStream*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() override { return InterlockedIncrement(&refCount_); }
    STDMETHOD_(ULONG, Release)() override {
        LONG r = InterlockedDecrement(&refCount_);
        if (r == 0) delete this;
        return r;
    }
    STDMETHOD(Write)(const void* data, UInt32 size, UInt32* processedSize) override {
        if (ExtractAborted()) { if (processedSize) *processedSize = 0; return E_ABORT; }
        if (buf_.size() + size > kMaxExtractBytes) {
            if (processedSize) *processedSize = 0;
            return E_OUTOFMEMORY; // ZIP爆弾等のOOM防止
        }
        auto* p = (const BYTE*)data;
        buf_.insert(buf_.end(), p, p + size);
        if (processedSize) *processedSize = size;
        return S_OK;
    }
};

// === IArchiveExtractCallback 実装 ===
class MemoryExtractCallback : public IArchiveExtractCallback {
    LONG refCount_ = 1;
    std::vector<BYTE>& buffer_;
public:
    MemoryExtractCallback(std::vector<BYTE>& buf) : buffer_(buf) { buffer_.clear(); }

    STDMETHOD(QueryInterface)(REFIID iid, void** ppv) override {
        if (iid == __uuidof(IUnknown) || iid == __uuidof(IProgress) || iid == __uuidof(IArchiveExtractCallback)) {
            *ppv = static_cast<IArchiveExtractCallback*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() override { return InterlockedIncrement(&refCount_); }
    STDMETHOD_(ULONG, Release)() override {
        LONG r = InterlockedDecrement(&refCount_);
        if (r == 0) delete this;
        return r;
    }
    STDMETHOD(SetTotal)(UInt64) override { return ExtractAborted() ? E_ABORT : S_OK; }
    STDMETHOD(SetCompleted)(const UInt64*) override { return ExtractAborted() ? E_ABORT : S_OK; }
    STDMETHOD(GetStream)(UInt32, ISequentialOutStream** outStream, Int32 askExtractMode) override {
        *outStream = nullptr;
        if (ExtractAborted()) return E_ABORT;
        if (askExtractMode != 0) return S_OK;
        *outStream = new MemoryOutStream(buffer_);
        return S_OK;
    }
    STDMETHOD(PrepareOperation)(Int32) override { return S_OK; }
    STDMETHOD(SetOperationResult)(Int32) override { return S_OK; }
};

// === バッチメモリ展開コールバック（複数エントリを1パスで展開） ===
class BatchMemoryExtractCallback : public IArchiveExtractCallback {
public:
    struct Item { std::wstring path, key; ULONGLONG size; };
private:
    LONG refCount_ = 1;
    std::unordered_map<UInt32, Item> items_;
    ExtractJob& job_;
    std::vector<BYTE> buffer_;
    const Item* current_ = nullptr;
public:
    BatchMemoryExtractCallback(std::unordered_map<UInt32, Item> items, ExtractJob& job)
        : items_(std::move(items)), job_(job) {}
    STDMETHOD(QueryInterface)(REFIID iid, void** ppv) override {
        if (iid == __uuidof(IUnknown) || iid == __uuidof(IProgress) || iid == __uuidof(IArchiveExtractCallback)) {
            *ppv = static_cast<IArchiveExtractCallback*>(this); AddRef(); return S_OK;
        }
        *ppv = nullptr; return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() override { return InterlockedIncrement(&refCount_); }
    STDMETHOD_(ULONG, Release)() override {
        LONG r = InterlockedDecrement(&refCount_);
        if (r == 0) delete this;
        return r;
    }
    STDMETHOD(SetTotal)(UInt64) override { return ExtractAborted() ? E_ABORT : S_OK; }
    STDMETHOD(SetCompleted)(const UInt64*) override { return ExtractAborted() ? E_ABORT : S_OK; }
    STDMETHOD(GetStream)(UInt32 index, ISequentialOutStream** outStream, Int32 askExtractMode) override {
        *outStream = nullptr;
        if (ExtractAborted()) return E_ABORT;
        if (askExtractMode != 0) return S_OK;
        current_ = nullptr;
        buffer_.clear();
        auto it = items_.find(index);
        if (it == items_.end()) return S_OK;
        current_ = &it->second;
        if (current_->size <= kMaxExtractBytes) buffer_.reserve((size_t)current_->size); // 偽のサイズに備える
        *outStream = new MemoryOutStream(buffer_);
        return S_OK;
    }
    STDMETHOD(PrepareOperation)(Int32) override { return S_OK; }
    // 1ページ終わるごとに格納する。途中で中断されても、終わった分は無駄にならない
    STDMETHOD(SetOperationResult)(Int32) override {
        if (current_)
        {
            if (!job_.aborted && !buffer_.empty())
            {
                StreamCachePut(current_->path, std::move(buffer_));
                if (StreamCacheGet(current_->path)) job_.delivered.insert(current_->key); // 大きすぎると入らない
            }
            job_.pending.erase(current_->key);
            current_ = nullptr;
        }
        buffer_ = {};
        return S_OK;
    }
};

// === ファイル出力ストリーム（大ファイルをテンプファイルに直接展開） ===
class FileOutStream : public ISequentialOutStream {
    LONG refCount_ = 1;
    HANDLE hFile_;
public:
    FileOutStream(HANDLE h) : hFile_(h) {}
    STDMETHOD(QueryInterface)(REFIID iid, void** ppv) override {
        if (iid == __uuidof(IUnknown) || iid == __uuidof(ISequentialOutStream)) {
            *ppv = static_cast<ISequentialOutStream*>(this); AddRef(); return S_OK;
        }
        *ppv = nullptr; return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() override { return InterlockedIncrement(&refCount_); }
    STDMETHOD_(ULONG, Release)() override {
        LONG r = InterlockedDecrement(&refCount_);
        if (r == 0) delete this;
        return r;
    }
    STDMETHOD(Write)(const void* data, UInt32 size, UInt32* processedSize) override {
        if (ExtractAborted()) { if (processedSize) *processedSize = 0; return E_ABORT; }
        DWORD written = 0;
        BOOL ok = WriteFile(hFile_, data, size, &written, nullptr);
        if (processedSize) *processedSize = written;
        return ok ? S_OK : E_FAIL;
    }
};

class FileExtractCallback : public IArchiveExtractCallback {
    LONG refCount_ = 1;
    HANDLE hFile_;
public:
    explicit FileExtractCallback(HANDLE h) : hFile_(h) {}
    STDMETHOD(QueryInterface)(REFIID iid, void** ppv) override {
        if (iid == __uuidof(IUnknown) || iid == __uuidof(IProgress) || iid == __uuidof(IArchiveExtractCallback)) {
            *ppv = static_cast<IArchiveExtractCallback*>(this); AddRef(); return S_OK;
        }
        *ppv = nullptr; return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() override { return InterlockedIncrement(&refCount_); }
    STDMETHOD_(ULONG, Release)() override {
        LONG r = InterlockedDecrement(&refCount_);
        if (r == 0) delete this;
        return r;
    }
    STDMETHOD(SetTotal)(UInt64) override { return ExtractAborted() ? E_ABORT : S_OK; }
    STDMETHOD(SetCompleted)(const UInt64*) override { return ExtractAborted() ? E_ABORT : S_OK; }
    STDMETHOD(GetStream)(UInt32, ISequentialOutStream** outStream, Int32 askExtractMode) override {
        *outStream = nullptr;
        if (ExtractAborted()) return E_ABORT;
        if (askExtractMode != 0) return S_OK;
        *outStream = new FileOutStream(hFile_);
        return S_OK;
    }
    STDMETHOD(PrepareOperation)(Int32) override { return S_OK; }
    STDMETHOD(SetOperationResult)(Int32) override { return S_OK; }
};

// パストラバーサル検証（archive_utils.h に抽出済み、先頭でinclude）

// === ヘルパー ===
// ファイル先頭のマジックバイトで RAR5 かどうか判定
static bool IsRar5File(const std::wstring& path)
{
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                               nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) return false;
    BYTE header[8] = {};
    DWORD read = 0;
    ReadFile(hFile, header, 8, &read, nullptr);
    CloseHandle(hFile);
    // RAR5 signature: "Rar!\x1A\x07\x01\x00"
    return read >= 8 &&
           header[0] == 0x52 && header[1] == 0x61 && header[2] == 0x72 && header[3] == 0x21 &&
           header[4] == 0x1A && header[5] == 0x07 && header[6] == 0x01 && header[7] == 0x00;
}

// この PC の本来の文字コード（古い書庫の名前の文字コード。日本語の Windows なら 932）。
// karikari は UTF-8 で動く（マニフェスト）ので、GetACP / GetOEMCP ではなく地域の設定から読む。取れなければ 0
static UINT SystemCodePage()
{
    static const UINT cp = [] {
        DWORD v = 0;
        if (!GetLocaleInfoEx(LOCALE_NAME_SYSTEM_DEFAULT, LOCALE_IDEFAULTCODEPAGE | LOCALE_RETURN_NUMBER,
                reinterpret_cast<LPWSTR>(&v), sizeof(v) / sizeof(WCHAR))) return 0u;
        return (UINT)v;
    }();
    return cp;
}

// LZH の名前を、ヘッダーから読んで本来の文字コードで文字にする（7z.dll の名前は UTF-8 で読まれて化けるため）。
// 項目の順に並ぶ。読めなければ空
static std::vector<std::wstring> LzhNamesOf(const std::wstring& file)
{
    std::vector<std::wstring> out;
    const UINT cp = SystemCodePage();
    if (!cp) return out;
    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_FLAG_RANDOM_ACCESS, nullptr);
    if (h == INVALID_HANDLE_VALUE) return out;
    std::vector<std::string> raw;
    const bool ok = ReadLzhNames([h](uint64_t pos, void* buf, size_t size) -> size_t {
        LARGE_INTEGER li; li.QuadPart = (LONGLONG)pos;
        DWORD got = 0;
        if (!SetFilePointerEx(h, li, nullptr, FILE_BEGIN) || !ReadFile(h, buf, (DWORD)size, &got, nullptr)) return 0;
        return got;
    }, raw);
    CloseHandle(h);
    if (!ok) return out;
    for (const std::string& s : raw)
    {
        std::wstring w;
        if (!s.empty())
        {
            // UTF-8 として正しく読めれば UTF-8（Unix の lha で作った物）、だめなら本来の文字コード（Shift_JIS など）
            UINT use = CP_UTF8;
            DWORD flags = MB_ERR_INVALID_CHARS;
            int n = MultiByteToWideChar(use, flags, s.data(), (int)s.size(), nullptr, 0);
            if (n <= 0) { use = cp; flags = 0; n = MultiByteToWideChar(use, flags, s.data(), (int)s.size(), nullptr, 0); }
            if (n <= 0) return {};
            w.resize(n);
            MultiByteToWideChar(use, flags, s.data(), (int)s.size(), w.data(), n);
        }
        while (!w.empty() && (w[0] == L'\\' || w[0] == L'/')) w.erase(0, 1);
        out.push_back(w);
    }
    return out;
}

// ZIP の、UTF-8 の印が無く UTF-8 としても読めない名前（古い日本の ZIP は Shift_JIS）の読み直し用。
// 7z.dll は印の無い名前を既定の文字コード＝UTF-8（karikari のマニフェスト）で読むので化ける。
// 本来の文字コードを指定してもう一度開き、項目の順に名前を返す。数が違う・開けなければ空。
// （初めから本来の文字コードで開くと、Mac などで作った「印なし・UTF-8」の ZIP が逆に化ける）
static std::vector<std::wstring> ZipNamesWithSystemCodePage(const std::wstring& file, UInt32 expected)
{
    std::vector<std::wstring> out;
    const UINT cp = SystemCodePage();
    if (!cp || cp == CP_UTF8 || !g_CreateObject) return out;
    const GUID iid = __uuidof(IInArchive);
    IInArchive* arc = nullptr;
    if (FAILED(g_CreateObject(&CLSID_CFormatZip, &iid, (void**)&arc)) || !arc) return out;
    ISetProperties* setProps = nullptr;
    if (FAILED(arc->QueryInterface(__uuidof(ISetProperties), (void**)&setProps)) || !setProps) { arc->Release(); return out; }
    const wchar_t* names[] = { L"cp" };
    PROPVARIANT value;
    PropVariantInit(&value);
    value.vt = VT_UI4;
    value.ulVal = cp;
    const HRESULT hrSet = setProps->SetProperties(names, &value, 1);
    setProps->Release();
    HANDLE hFile = FAILED(hrSet) ? INVALID_HANDLE_VALUE
        : CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                      nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) { arc->Release(); return out; }
    FileInStream* stream = new FileInStream(hFile);
    UInt64 maxCheck = 1 << 22;
    const HRESULT hr = arc->Open(stream, &maxCheck, nullptr);
    stream->Release();
    UInt32 n = 0;
    if (SUCCEEDED(hr) && SUCCEEDED(arc->GetNumberOfItems(&n)) && n == expected)
    {
        out.resize(n);
        for (UInt32 i = 0; i < n; i++)
        {
            PROPVARIANT prop;
            PropVariantInit(&prop);
            arc->GetProperty(i, kpidPath, &prop);
            if (prop.vt == VT_BSTR && prop.bstrVal) out[i] = prop.bstrVal;
            PropVariantClear(&prop);
        }
    }
    if (SUCCEEDED(hr)) arc->Close();
    arc->Release();
    return out;
}

static const GUID* GetFormatGUID(const std::wstring& path)
{
    const wchar_t* ext = PathFindExtensionW(path.c_str());
    if (!ext) return &CLSID_CFormatZip;
    if (_wcsicmp(ext, L".7z") == 0 || _wcsicmp(ext, L".cb7") == 0) return &CLSID_CFormat7z;
    if (_wcsicmp(ext, L".rar") == 0 || _wcsicmp(ext, L".cbr") == 0)
        return IsRar5File(path) ? &CLSID_CFormatRar5 : &CLSID_CFormatRar;
    if (_wcsicmp(ext, L".tar") == 0 || _wcsicmp(ext, L".cbt") == 0) return &CLSID_CFormatTar;
    if (_wcsicmp(ext, L".lzh") == 0 || _wcsicmp(ext, L".lha") == 0) return &CLSID_CFormatLzh;
    if (_wcsicmp(ext, L".gz") == 0 || _wcsicmp(ext, L".tgz") == 0) return &CLSID_CFormatGZip;
    if (_wcsicmp(ext, L".bz2") == 0 || _wcsicmp(ext, L".tbz2") == 0 || _wcsicmp(ext, L".tbz") == 0) return &CLSID_CFormatBZip2;
    if (_wcsicmp(ext, L".xz") == 0 || _wcsicmp(ext, L".txz") == 0) return &CLSID_CFormatXz;
    return &CLSID_CFormatZip; // zip, cbz
}

// LRU キャッシュ付き書庫オープン（最大3個保持）
// パスの実体が、開いたときと違うものになっているか。
// パスが無い（削除・改名された）場合は false。開いているハンドルで読み続けられる
// 中の書庫は、いちばん外の書庫で見る
static bool IsReplaced(const std::wstring& path, const FileStamp& stamp)
{
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesExW(OuterArchivePath(path).c_str(), GetFileExInfoStandard, &fad)) return false;
    const ULONGLONG size = ((ULONGLONG)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
    return size != stamp.size || CompareFileTime(&fad.ftLastWriteTime, &stamp.writeTime) != 0;
}

// === 書庫の中の書庫 ===
// 7z.dll はファイルを行き来しながら読むので、中の書庫は一時フォルダに1回取り出して、そのファイルを開く。
// 取り出した物は同じ書庫をまた開く時に使い回し、合計が上限を超えたら長く使っていない物から消す
static constexpr ULONGLONG kMaxNestedBytes = 8ULL * 1024 * 1024 * 1024;
static constexpr ULONGLONG kNestedFreeMargin = 512ULL * 1024 * 1024; // 取り出した後も、ディスクにこれだけは残す
static constexpr int kMaxNestedDepth = 3;                            // 外の書庫の中に、あと3段まで

struct NestedFile {
    std::wstring path; // 中の書庫のパス（外.zip|中.rar）
    std::wstring file; // 取り出したファイル
    ULONGLONG size = 0;
    ULONGLONG lastUse = 0;
    FileStamp stamp;   // いちばん外の書庫の日時と大きさ（取り出した時）
    HANDLE keep = INVALID_HANDLE_VALUE; // 閉じるとファイルが消えるハンドル（強制終了でも残さないため）
};
static std::list<NestedFile> g_nested;
static std::mutex g_nestedMutex; // g_nested を守る。取り出しそのものは g_archiveMutex の中で行う
static ArchiveOpenError g_nestedError = ArchiveOpenError::None; // 最後に開けなかった理由（g_archiveMutex を取って触る）

static std::wstring GetTempDir();
static IInArchive* GetCachedArchive(const std::wstring& archivePath, bool recheck = false);

static bool RemoveNestedFile(NestedFile& n)
{
    if (n.keep != INVALID_HANDLE_VALUE)
    {
        CloseHandle(n.keep); // これで消える（まだ開いている物があれば、それを閉じた時に）
        n.keep = INVALID_HANDLE_VALUE;
        return true;
    }
    return DeleteFileW(n.file.c_str()) || GetLastError() == ERROR_FILE_NOT_FOUND;
}

// 外の書庫が別のファイルになった: その書庫と中の書庫をすべて閉じ、取り出した物とキャッシュを捨てる（g_archiveMutex を取って呼ぶ）
static void DropReplacedArchive(const std::wstring& archivePath)
{
    const std::wstring outer = OuterArchivePath(archivePath);
    g_currentHandle = nullptr;
    for (auto it = g_archiveCache.begin(); it != g_archiveCache.end();)
    {
        if (_wcsicmp(OuterArchivePath(it->path).c_str(), outer.c_str()) != 0) { ++it; continue; }
        if (it->archive) { it->archive->Close(); it->archive->Release(); }
        it = g_archiveCache.erase(it);
    }
    {
        std::lock_guard<std::mutex> lock(g_nestedMutex);
        for (auto it = g_nested.begin(); it != g_nested.end();)
        {
            if (_wcsicmp(OuterArchivePath(it->path).c_str(), outer.c_str()) != 0) { ++it; continue; }
            if (!RemoveNestedFile(*it)) { PdfCloseAll(); RemoveNestedFile(*it); }
            it = g_nested.erase(it);
        }
    }
    const std::wstring prefix = outer + kArchiveSep;
    CachePurgePrefix(prefix);
    StreamCachePurgePrefix(prefix);
    PurgeImageSizes(prefix);
}

// dir に archivePath の need バイトを取り出せるように、長く使っていない物を消す（g_archiveMutex を取って呼ぶ）。
// 合計の上限か、ディスクの空きが足りない時に消す。それでも空きが足りなければ false
static bool TrimNestedFiles(const std::wstring& archivePath, ULONGLONG need, const std::wstring& dir)
{
    auto shortage = [&]() -> ULONGLONG { // ディスクの空きの足りない分
        ULARGE_INTEGER avail = {};
        if (!GetDiskFreeSpaceExW(dir.c_str(), &avail, nullptr, nullptr)) return 0;
        return avail.QuadPart < need + kNestedFreeMargin ? need + kNestedFreeMargin - avail.QuadPart : 0;
    };
    // 取り出し元の書庫（この後すぐ読む）と、消せなかった物は候補にしない
    auto removable = [&](const NestedFile& n) {
        const std::wstring inside = n.path + kArchiveSep;
        return n.lastUse != ULLONG_MAX && _wcsnicmp(archivePath.c_str(), inside.c_str(), inside.size()) != 0;
    };
    auto isOpen = [](const NestedFile& n) {
        return std::any_of(g_archiveCache.begin(), g_archiveCache.end(), [&n](const CachedArchiveHandle& h) {
            return _wcsicmp(h.path.c_str(), n.path.c_str()) == 0; });
    };

    std::lock_guard<std::mutex> lock(g_nestedMutex);
    ULONGLONG total = need, reclaim = 0;
    for (auto& n : g_nested)
    {
        total += n.size;
        if (removable(n)) reclaim += n.size;
    }
    if (shortage() > reclaim) return false; // 全部消しても足りないので、消さない

    for (;;)
    {
        const bool noSpace = shortage() > 0;
        if (!noSpace && total <= kMaxNestedBytes) return true;

        // 開いていない物から、長く使っていない順に。空きが足りない時だけ、開いたままの物も閉じて消す
        auto oldest = g_nested.end();
        bool oldestOpen = false;
        for (auto it = g_nested.begin(); it != g_nested.end(); ++it)
        {
            if (!removable(*it)) continue;
            const bool open = isOpen(*it);
            if (open && !noSpace) continue;
            if (oldest == g_nested.end() || (oldestOpen && !open) || (oldestOpen == open && it->lastUse < oldest->lastUse))
            {
                oldest = it;
                oldestOpen = open;
            }
        }
        if (oldest == g_nested.end()) return !noSpace;
        if (oldestOpen)
        {
            for (auto it = g_archiveCache.begin(); it != g_archiveCache.end();)
            {
                if (_wcsicmp(it->path.c_str(), oldest->path.c_str()) != 0) { ++it; continue; }
                if (g_currentHandle == &*it) g_currentHandle = nullptr;
                if (it->archive) { it->archive->Close(); it->archive->Release(); }
                it = g_archiveCache.erase(it);
            }
        }

        total -= oldest->size;
        bool removed = RemoveNestedFile(*oldest);
        if (!removed) { PdfCloseAll(); removed = RemoveNestedFile(*oldest); } // 開いたままの PDF
        if (removed) g_nested.erase(oldest);
        else oldest->lastUse = ULLONG_MAX, oldest->size = 0; // まだ消せない。もう候補にせず、終了時に消す
    }
}

bool IsArchiveReady(const std::wstring& archivePath)
{
    if (archivePath.find(kArchiveSep) == std::wstring::npos) return true;
    std::lock_guard<std::mutex> lock(g_nestedMutex);
    return std::any_of(g_nested.begin(), g_nested.end(), [&](const NestedFile& n) {
        return _wcsicmp(n.path.c_str(), archivePath.c_str()) == 0; });
}

// 書庫のパスから、実際に開くファイルを返す。中の書庫なら（まだなら）取り出す。できなければ空。
// g_archiveMutex を取って呼ぶ。別の書庫を開くので g_currentHandle が変わる
static std::wstring ResolveArchiveFile(const std::wstring& archivePath)
{
    if (archivePath.find(kArchiveSep) == std::wstring::npos) return archivePath;

    bool replaced = false;
    {
        std::lock_guard<std::mutex> lock(g_nestedMutex);
        for (auto& n : g_nested)
        {
            if (_wcsicmp(n.path.c_str(), archivePath.c_str()) != 0) continue;
            if (IsReplaced(n.path, n.stamp)) { replaced = true; break; }
            if (n.lastUse != ULLONG_MAX) n.lastUse = GetTickCount64();
            return n.file;
        }
    }
    if (replaced) DropReplacedArchive(archivePath);

    std::wstring parent, entry;
    if (!SplitNestedArchivePath(archivePath, parent, entry) || IsPdfFile(parent)) return L"";
    if (std::count(archivePath.begin(), archivePath.end(), kArchiveSep) > kMaxNestedDepth) return L"";

    IInArchive* archive = GetCachedArchive(parent);
    if (!archive || !g_currentHandle) return L"";
    const auto it = g_currentHandle->entryIndexMap.find(NormalizePath(entry));
    if (it == g_currentHandle->entryIndexMap.end()) return L"";
    const UInt32 index = it->second;
    if (g_currentHandle->encrypted.count(index)) { g_nestedError = ArchiveOpenError::Encrypted; return L""; }
    const auto known = g_currentHandle->sizes.find(index);

    NestedFile n;
    n.path = archivePath;
    n.size = known != g_currentHandle->sizes.end() ? known->second : 0;
    n.stamp = g_currentHandle->stamp;

    const std::wstring dir = GetTempDir();
    if (!TrimNestedFiles(archivePath, n.size, dir))
    {
        g_nestedError = ArchiveOpenError::NoSpace;
        return L"";
    }

    // 拡張子は形式の判定（PDF か、どの書庫か）に使う。書庫の拡張子なので、そのまま付けてよい
    static std::atomic<unsigned> s_serial{ 0 };
    const std::wstring ext = PathFindExtensionW(entry.c_str());
    HANDLE out = INVALID_HANDLE_VALUE;
    for (int attempt = 0; attempt < 100 && out == INVALID_HANDLE_VALUE; attempt++)
    {
        wchar_t name[64];
        swprintf_s(name, L"kn%08x%08x%04x", GetCurrentProcessId(), (unsigned)GetTickCount(), (unsigned)(++s_serial & 0xFFFF));
        n.file = dir + name + ext;
        out = CreateFileW(n.file.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, CREATE_NEW,
                          FILE_ATTRIBUTE_TEMPORARY, nullptr);
        if (out == INVALID_HANDLE_VALUE && GetLastError() != ERROR_FILE_EXISTS) return L"";
    }
    if (out == INVALID_HANDLE_VALUE) return L"";

    auto* cb = new FileExtractCallback(out);
    const HRESULT hr = archive->Extract(&index, 1, 0, cb);
    cb->Release();
    LARGE_INTEGER written = {};
    GetFileSizeEx(out, &written);
    CloseHandle(out);
    if (FAILED(hr) || ExtractAborted() || written.QuadPart == 0)
    {
        DeleteFileW(n.file.c_str());
        return L"";
    }
    n.size = (ULONGLONG)written.QuadPart;
    n.lastUse = GetTickCount64();
    // PDF の読み取りは、消す権利を持つハンドルがあると開けないので、終了時に名前で消す
    if (!IsPdfFile(n.file))
        n.keep = CreateFileW(n.file.c_str(), GENERIC_READ | DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                             nullptr, OPEN_EXISTING, FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    std::lock_guard<std::mutex> lock(g_nestedMutex);
    g_nested.push_back(n);
    return n.file;
}

static std::mutex g_solidMutex;
static std::set<std::wstring> g_solidArchives; // 開いたことのあるソリッド書庫

static constexpr ULONGLONG kReplaceCheckMs = 500; // 展開のたびに照合すると遅いため間隔を空ける

// === EPUB（中身は ZIP）のページの順番 ===
// 中の小さなファイル（container.xml・OPF・各ページの XHTML）を取り出して spine の順に画像を並べる（epub.h）。
// 読めなければ中の画像を名前の順に。開いた時に一度だけ作り、ハンドルに覚える
static constexpr ULONGLONG kEpubTextMax = 4ull * 1024 * 1024; // XML として読む大きさの上限

static bool ExtractEntryText(IInArchive* archive, const CachedArchiveHandle& handle, const std::wstring& path, std::string& out)
{
    out.clear();
    auto it = handle.entryIndexMap.find(NormalizePath(path));
    if (it == handle.entryIndexMap.end() || handle.encrypted.count(it->second)) return false;
    auto size = handle.sizes.find(it->second);
    if (size != handle.sizes.end() && size->second > kEpubTextMax) return false;
    std::vector<BYTE> buffer;
    const UInt32 index = it->second;
    MemoryExtractCallback* cb = new MemoryExtractCallback(buffer);
    const HRESULT hr = archive->Extract(&index, 1, 0, cb);
    cb->Release();
    if (FAILED(hr) || buffer.empty()) return false;
    out.assign(reinterpret_cast<const char*>(buffer.data()), buffer.size());
    return true;
}

static void BuildEpubPages(IInArchive* archive, CachedArchiveHandle& handle)
{
    handle.epubPages.clear();
    std::unordered_set<UInt32> used;
    auto addImage = [&](const std::wstring& path) {
        auto it = handle.entryIndexMap.find(NormalizePath(path));
        if (it == handle.entryIndexMap.end() || !used.insert(it->second).second) return; // 書庫に無い・2回目
        for (auto& e : handle.entryList)
            if (e.index == it->second) { if (IsImageFileCheck(e.path)) handle.epubPages.push_back(e); break; }
    };
    std::string text;
    if (ExtractEntryText(archive, handle, L"META-INF/container.xml", text))
    {
        const std::wstring opfPath = EpubRootfilePath(text);
        if (!opfPath.empty() && ExtractEntryText(archive, handle, opfPath, text))
        {
            for (auto& item : EpubSpineItems(text, opfPath))
            {
                if (ExtractAborted()) { handle.epubPages.clear(); return; }
                if (item.image) addImage(item.path);
                else if (ExtractEntryText(archive, handle, item.path, text))
                {
                    const std::wstring img = EpubFirstImage(text, item.path);
                    if (!img.empty()) addImage(img);
                }
            }
        }
    }
    if (!handle.epubPages.empty()) return;
    // 読めなかった: 中の画像を名前の順に（ふつうの書庫と同じ）
    for (auto& e : handle.entryList)
        if (IsImageFileCheck(e.path)) handle.epubPages.push_back(e);
    std::sort(handle.epubPages.begin(), handle.epubPages.end(),
              [](const ArchiveEntry& a, const ArchiveEntry& b) { return NaturalPathLess(a.path, b.path); });
}

// recheck: 間隔に関わらず照合する（書庫を開き直すとき）
static IInArchive* GetCachedArchive(const std::wstring& archivePath, bool recheck)
{
    // LRU キャッシュから探す
    for (auto it = g_archiveCache.begin(); it != g_archiveCache.end(); ++it)
    {
        if (_wcsicmp(it->path.c_str(), archivePath.c_str()) == 0)
        {
            const ULONGLONG now = GetTickCount64();
            if (recheck || now - it->lastCheck >= kReplaceCheckMs)
            {
                it->lastCheck = now;
                if (IsReplaced(it->path, it->stamp))
                {
                    DropReplacedArchive(archivePath); // 別のファイルになった → 古い中身を捨てて開き直す
                    break;
                }
            }
            // ヒット → 先頭に移動（LRU更新）
            g_archiveCache.splice(g_archiveCache.begin(), g_archiveCache, it);
            g_currentHandle = &g_archiveCache.front();
            return g_currentHandle->archive;
        }
    }

    // キャッシュミス → 新規オープン
    if (!g_CreateObject) return nullptr;

    const GUID iid = __uuidof(IInArchive);

    // 試行するフォーマットGUIDリスト: 拡張子判定を最初に、失敗したら全形式を試す
    const GUID* allFormats[] = {
        &CLSID_CFormatZip, &CLSID_CFormat7z, &CLSID_CFormatRar, &CLSID_CFormatRar5, &CLSID_CFormatTar, &CLSID_CFormatLzh,
        &CLSID_CFormatGZip, &CLSID_CFormatBZip2, &CLSID_CFormatXz
    };
    const std::wstring file = ResolveArchiveFile(archivePath); // 中の書庫なら、取り出したファイル
    if (file.empty()) return nullptr;
    const bool inner = file != archivePath;
    const GUID* primaryGuid = GetFormatGUID(file);

    IInArchive* archive = nullptr;
    const GUID* openedGuid = nullptr;
    FileStamp stamp;

    // まず拡張子から推定したフォーマットで試行
    auto tryOpen = [&](const GUID* guid) -> bool {
        IInArchive* arc = nullptr;
        HRESULT hr = g_CreateObject(guid, &iid, (void**)&arc);
        if (FAILED(hr) || !arc) return false;

        // 開いている間も削除・改名を許可する（書き換えは許可しない）
        HANDLE hFile = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                                   nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (hFile == INVALID_HANDLE_VALUE) { arc->Release(); return false; }

        BY_HANDLE_FILE_INFORMATION info = {};
        if (GetFileInformationByHandle(hFile, &info))
            stamp = { info.ftLastWriteTime, ((ULONGLONG)info.nFileSizeHigh << 32) | info.nFileSizeLow };

        FileInStream* stream = new FileInStream(hFile);
        UInt64 maxCheck = 1 << 22;
        hr = arc->Open(stream, &maxCheck, nullptr);
        stream->Release();

        if (SUCCEEDED(hr)) { archive = arc; openedGuid = guid; return true; }
        arc->Release();
        return false;
    };

    // 1. 拡張子判定のフォーマットで試行
    if (!tryOpen(primaryGuid))
    {
        // 2. 失敗 → 全フォーマットを順番に試行（拡張子判定と同じものはスキップ）
        for (auto* fmt : allFormats)
        {
            if (fmt == primaryGuid) continue; // 既に試した
            if (tryOpen(fmt)) break;
        }
    }

    if (!archive) return nullptr;
    if (inner)
    {
        // 置き換えは、いちばん外の書庫で見る
        std::lock_guard<std::mutex> lock(g_nestedMutex);
        for (auto& n : g_nested)
            if (_wcsicmp(n.path.c_str(), archivePath.c_str()) == 0) stamp = n.stamp;
    }

    // LRU 上限チェック → 最古を閉じる
    if ((int)g_archiveCache.size() >= kMaxArchiveCache)
    {
        auto& oldest = g_archiveCache.back();
        if (g_currentHandle == &oldest) g_currentHandle = nullptr;
        if (oldest.archive) { oldest.archive->Close(); oldest.archive->Release(); }
        g_archiveCache.pop_back();
    }

    // 先頭に追加
    g_archiveCache.emplace_front();
    auto& handle = g_archiveCache.front();
    handle.archive = archive;
    handle.path = archivePath;
    handle.stamp = stamp;
    handle.lastCheck = GetTickCount64();

    // 全エントリを列挙
    handle.entryIndexMap.clear();
    handle.entryList.clear();
    UInt32 numItems = 0;
    archive->GetNumberOfItems(&numItems);
    handle.entryList.reserve(numItems);
    // LZH の名前はこちらで読む。数が合わなければ 7z.dll の名前のまま
    std::vector<std::wstring> lzhNames;
    std::vector<std::wstring> zipSysNames; // ZIP の読み直した名前（UTF-8 で読めない名前がある時だけ作る）
    bool zipSysTried = false;
    if (openedGuid == &CLSID_CFormatLzh)
    {
        lzhNames = LzhNamesOf(file);
        if (lzhNames.size() != numItems) lzhNames.clear();
    }

    for (UInt32 i = 0; i < numItems; i++)
    {
        if (ExtractAborted())
        {
            // 不完全な一覧を残さない
            archive->Close();
            archive->Release();
            g_archiveCache.pop_front();
            g_currentHandle = nullptr;
            return nullptr;
        }
        PROPVARIANT prop;
        PropVariantInit(&prop);

        archive->GetProperty(i, kpidIsDir, &prop);
        bool isDir = (prop.vt == VT_BOOL && prop.boolVal != VARIANT_FALSE);
        PropVariantClear(&prop);
        if (isDir) continue;

        archive->GetProperty(i, kpidPath, &prop);
        std::wstring path;
        if (prop.vt == VT_BSTR && prop.bstrVal) path = prop.bstrVal;
        PropVariantClear(&prop);
        if (!lzhNames.empty() && !lzhNames[i].empty()) path = lzhNames[i];
        if (openedGuid == &CLSID_CFormatZip && path.find(L'\uFFFD') != std::wstring::npos)
        {
            if (!zipSysTried) { zipSysTried = true; zipSysNames = ZipNamesWithSystemCodePage(file, numItems); }
            if (!zipSysNames.empty() && !zipSysNames[i].empty()) path = zipSysNames[i];
        }
        if (path.empty() && (openedGuid == &CLSID_CFormatGZip || openedGuid == &CLSID_CFormatBZip2 || openedGuid == &CLSID_CFormatXz))
        {
            // 圧縮しただけの入れ物で中身の名前が無い時は、書庫の名前から作る（x.tar.gz → x.tar）
            const size_t cut = archivePath.find_last_of(std::wstring(L"\\") + kArchiveSep);
            path = StreamEntryName(cut == std::wstring::npos ? archivePath : archivePath.substr(cut + 1));
        }
        if (path.empty()) continue;
        if (!IsValidEntryPath(path)) continue; // パストラバーサル防止

        archive->GetProperty(i, kpidSize, &prop);
        ULONGLONG sz = 0;
        if (prop.vt == VT_UI8) sz = prop.uhVal.QuadPart;
        else if (prop.vt == VT_UI4) sz = prop.ulVal;
        PropVariantClear(&prop);

        archive->GetProperty(i, kpidEncrypted, &prop);
        if (prop.vt == VT_BOOL && prop.boolVal != VARIANT_FALSE) handle.encrypted.insert(i);
        PropVariantClear(&prop);

        handle.sizes[i] = sz;
        handle.entryIndexMap[NormalizePath(path)] = i;
        handle.entryList.push_back({ i, path, sz });
    }

    {
        PROPVARIANT prop;
        PropVariantInit(&prop);
        archive->GetArchiveProperty(kpidSolid, &prop);
        const bool solid = (prop.vt == VT_BOOL && prop.boolVal != VARIANT_FALSE);
        PropVariantClear(&prop);
        std::lock_guard<std::mutex> lock(g_solidMutex);
        if (solid) g_solidArchives.insert(NormalizePath(archivePath));
        else g_solidArchives.erase(NormalizePath(archivePath));
    }

    if (IsEpubFileCheck(archivePath)) BuildEpubPages(archive, handle);

    g_currentHandle = &handle;

    return archive;
}

bool IsSolidArchive(const std::wstring& archivePath)
{
    std::lock_guard<std::mutex> lock(g_solidMutex);
    return g_solidArchives.count(NormalizePath(archivePath)) != 0;
}

// === 公開関数 ===

bool InitArchive()
{
    if (g_7zDll) return true;

    wchar_t dllPath[MAX_PATH];
    GetModuleFileNameW(nullptr, dllPath, MAX_PATH);
    PathRemoveFileSpecW(dllPath);
    PathAppendW(dllPath, L"7z.dll");

    g_7zDll = LoadLibraryW(dllPath);
    if (!g_7zDll)
        g_7zDll = LoadLibraryW(L"C:\\Program Files\\7-Zip\\7z.dll");
    if (!g_7zDll) return false;

    g_CreateObject = (Func_CreateObject)GetProcAddress(g_7zDll, "CreateObject");
    return g_CreateObject != nullptr;
}

// g_archiveMutex を取得した状態で呼ぶ
static void CloseAllArchivesLocked()
{
    PdfCloseAll();
    g_currentHandle = nullptr;
    for (auto& h : g_archiveCache)
    {
        if (h.archive) { h.archive->Close(); h.archive->Release(); }
    }
    g_archiveCache.clear();
}

ArchiveSuspend::ArchiveSuspend(bool enable) : active_(enable)
{
    if (!active_) return;
    // 先に止める印を立てると、展開中のワーカーが中断して早くロックを手放す
    ++g_archiveSuspend;
    std::lock_guard<std::timed_mutex> lock(g_archiveMutex);
    CloseAllArchivesLocked();
}

void ArchiveSuspend::Release()
{
    if (!active_) return;
    active_ = false;
    --g_archiveSuspend;
}

void CloseArchive()
{
    {
        std::lock_guard<std::timed_mutex> lock(g_archiveMutex);
        CloseAllArchivesLocked();
    }
    if (g_7zDll) { FreeLibrary(g_7zDll); g_7zDll = nullptr; }
    g_CreateObject = nullptr;
}

// 旧版が残した書庫一覧のキャッシュ（arc_cache_*.dat）を裏で削除する。
// 効果がなく、増え続け、開いた書庫の名前も残るため廃止した
void DeleteLegacyEntryCaches()
{
    TaskSubmit([](void*) {
        const std::wstring dir = GetDataDir() + L"\\";
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileExW((dir + L"arc_cache_*.dat").c_str(), FindExInfoBasic, &fd,
                                    FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
        if (h == INVALID_HANDLE_VALUE) return;
        do
        {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && IsLegacyEntryCacheName(fd.cFileName))
                DeleteFileW((dir + fd.cFileName).c_str());
        } while (!TaskIsShuttingDown() && FindNextFileW(h, &fd)); // 終了時は中断し、残りは次回
        FindClose(h);
    }, nullptr);
}

bool IsArchiveFile(const std::wstring& path)
{
    return HasExtension(path, kArchiveExts);
}

static bool OpenArchiveLocked(const std::wstring& archivePath, std::vector<ArchiveEntryRef>& outEntries)
{
    if (IsPdfFile(archivePath))
    {
        const std::wstring file = ResolveArchiveFile(archivePath);
        std::vector<std::pair<std::wstring, ULONGLONG>> pages;
        if (file.empty() || PdfGetPages(file, pages) != PdfStatus::Ok) return false;
        for (auto& p : pages) outEntries.push_back({ p.first, p.second });
        return !outEntries.empty();
    }

    IInArchive* archive = GetCachedArchive(archivePath, true);
    if (!archive || !g_currentHandle) return false;

    outEntries.clear();
    // EPUB はページの画像だけを本来の順に（ふつうの書庫は全部を格納順に。並べ替えは一覧の側）
    const auto& list = IsEpubFileCheck(archivePath) ? g_currentHandle->epubPages : g_currentHandle->entryList;
    outEntries.reserve(list.size());
    for (auto& e : list)
        outEntries.push_back({ e.path, e.size });

    return !outEntries.empty();
}

bool OpenArchiveAndGetEntries(const std::wstring& archivePath,
                              std::vector<ArchiveEntryRef>& outEntries,
                              const std::function<bool()>& cancelled, ArchiveOpenError* error)
{
    outEntries.clear();
    if (error) *error = ArchiveOpenError::None;
    if (ExtractAborted()) return false;
    if (archivePath.find(kArchiveSep) == std::wstring::npos)
    {
        std::lock_guard<std::timed_mutex> lock(g_archiveMutex);
        if (ExtractAborted()) return false; // ロックを待つ間に止められた
        return OpenArchiveLocked(archivePath, outEntries);
    }

    // 中の書庫。取り出しに時間がかかるので、要らなくなったらやめ、画面の処理が書庫を待っていれば譲ってやり直す
    ExtractOptions options;
    options.foreground = true;
    options.cancelled = cancelled;
    for (;;)
    {
        std::unique_lock<std::timed_mutex> lock(g_archiveMutex, std::defer_lock);
        if (LockArchive(lock, options, -1, { TargetKey(archivePath, L"") }, nullptr) != LockResult::Locked) return false;
        ExtractJob job;
        job.foreground = true;
        job.cancelled = &options.cancelled;
        JobScope scope(job);
        g_nestedError = ArchiveOpenError::None;
        const bool ok = OpenArchiveLocked(archivePath, outEntries);
        if (error) *error = g_nestedError;
        if (ok || !job.aborted) return ok;
        outEntries.clear();
        if (IsCancelled(options)) return false;
    }
}

static DWORD g_mainThreadId = GetCurrentThreadId();
static bool IsMainThread() { return GetCurrentThreadId() == g_mainThreadId; }

// ロックを取得した状態で1ページ展開する
static ExtractStatus ExtractOneLocked(const std::wstring& archivePath, const std::wstring& entryPath,
                                      std::vector<BYTE>& buffer, ExtractJob& job)
{
    JobScope scope(job);
    buffer.clear();

    if (IsPdfFile(archivePath))
    {
        const std::wstring file = ResolveArchiveFile(archivePath);
        if (job.aborted) return ExtractStatus::Cancelled;
        if (file.empty()) return ExtractStatus::Failed;
        switch (PdfRenderPage(file, entryPath, buffer))
        {
        case PdfStatus::Ok:        return ExtractStatus::Ok;
        case PdfStatus::Encrypted: return ExtractStatus::Encrypted;
        default:                   return ExtractStatus::Failed;
        }
    }

    IInArchive* archive = GetCachedArchive(archivePath);
    if (job.aborted) return ExtractStatus::Cancelled; // 開く途中で譲った
    if (!archive || !g_currentHandle) return ExtractStatus::Failed;

    auto it = g_currentHandle->entryIndexMap.find(NormalizePath(entryPath));
    if (it == g_currentHandle->entryIndexMap.end()) return ExtractStatus::Failed;
    const UInt32 index = it->second;
    const bool encrypted = g_currentHandle->encrypted.count(index) != 0;

    // 既知サイズで事前確保（再アロケーション削減）
    auto size = g_currentHandle->sizes.find(index);
    if (size != g_currentHandle->sizes.end() && size->second <= kMaxExtractBytes)
        buffer.reserve((size_t)size->second);

    MemoryExtractCallback* cb = new MemoryExtractCallback(buffer);
    HRESULT hr = archive->Extract(&index, 1, 0, cb);
    cb->Release();

    if (job.aborted) { buffer.clear(); return ExtractStatus::Cancelled; }
    if (SUCCEEDED(hr) && !buffer.empty()) return ExtractStatus::Ok;
    return encrypted ? ExtractStatus::Encrypted : ExtractStatus::Failed;
}

ExtractStatus ExtractPage(const std::wstring& archivePath, const std::wstring& entryPath,
                          std::shared_ptr<const std::vector<BYTE>>& out, const ExtractOptions& options)
{
    const std::wstring fullPath = archivePath + kArchiveSep + entryPath;
    const std::vector<std::wstring> targets{ TargetKey(archivePath, entryPath) };
    const std::function<bool()> ready = [&] { out = StreamCacheGet(fullPath); return out != nullptr; };

    for (int attempt = 0;; attempt++)
    {
        if (!IsMainThread() && IsCancelled(options)) return ExtractStatus::Cancelled;
        if (ready()) return ExtractStatus::Ok;

        std::unique_lock<std::timed_mutex> lock(g_archiveMutex, std::defer_lock);
        switch (LockArchive(lock, options, 2000, targets, ready))
        {
        case LockResult::Ready:  return ExtractStatus::Ok;
        case LockResult::GiveUp: return ExtractStatus::Cancelled;
        case LockResult::Locked: break;
        }
        if (ready()) return ExtractStatus::Ok; // 待っている間に先読みで届いた

        ExtractJob job;
        job.foreground = options.foreground;
        job.cancelled = &options.cancelled;
        std::vector<BYTE> buffer;
        const ExtractStatus status = ExtractOneLocked(archivePath, entryPath, buffer, job);
        lock.unlock();

        if (status == ExtractStatus::Ok)
        {
            // 大きすぎるものはキャッシュに入らないので、自分で保持して返す
            auto data = std::make_shared<const std::vector<BYTE>>(std::move(buffer));
            StreamCachePutShared(fullPath, data);
            out = std::move(data);
            return ExtractStatus::Ok;
        }
        if (status != ExtractStatus::Cancelled) return status;
        // 譲るために中断された。前面は取り消されるまで、背面は数回だけやり直す
        if (!options.foreground && attempt >= 2) return ExtractStatus::Cancelled;
    }
}

bool RenderPdfRegion(const std::wstring& pdfPath, const std::wstring& entryPath,
                     float x, float y, float w, float h, UINT outW, UINT outH, std::vector<BYTE>& out)
{
    out.clear();
    if (!IsPdfFile(pdfPath)) return false;
    const ExtractOptions options;
    std::unique_lock<std::timed_mutex> lock(g_archiveMutex, std::defer_lock);
    if (LockArchive(lock, options, 2000, {}, nullptr) != LockResult::Locked) return false;
    if (g_archiveSuspend.load() > 0 || TaskIsShuttingDown()) return false; // 削除・改名の最中、終了処理中
    PdfRect region;
    region.x = x; region.y = y; region.w = w; region.h = h;
    const std::wstring file = ResolveArchiveFile(pdfPath);
    return !file.empty() && PdfRenderRegion(file, entryPath, region, outW, outH, out) == PdfStatus::Ok;
}

bool ExtractToMemory(const std::wstring& archivePath, const std::wstring& entryPath, std::vector<BYTE>& buffer)
{
    const ExtractOptions options;
    for (int attempt = 0; attempt < 3; attempt++)
    {
        std::unique_lock<std::timed_mutex> lock(g_archiveMutex, std::defer_lock);
        if (LockArchive(lock, options, 2000, {}, nullptr) != LockResult::Locked) break;
        ExtractJob job;
        const ExtractStatus status = ExtractOneLocked(archivePath, entryPath, buffer, job);
        if (status == ExtractStatus::Ok) return true;
        if (status != ExtractStatus::Cancelled || TaskIsShuttingDown()) break;
    }
    buffer.clear();
    return false;
}

// === バッチ展開（1回のロックで複数ページ。終わった順に StreamCache へ格納） ===
// ロックを取得した状態で呼ぶ
static ExtractStatus ExtractBatchOnce(const std::wstring& archivePath, const std::vector<std::wstring>& entryPaths, ExtractJob& job)
{
    JobScope scope(job);
    if (IsPdfFile(archivePath))
    {
        // PDF は1ページずつ描く。ページの合間に中断を確かめ、終わった分から入れる
        const std::wstring file = ResolveArchiveFile(archivePath);
        if (job.aborted) return ExtractStatus::Cancelled;
        if (file.empty()) return ExtractStatus::Failed;
        for (auto& entry : entryPaths)
        {
            const std::wstring fullPath = archivePath + kArchiveSep + entry;
            if (StreamCacheGet(fullPath)) continue;
            job.pending.insert(TargetKey(archivePath, entry));
        }
        for (auto& entry : entryPaths)
        {
            const std::wstring fullPath = archivePath + kArchiveSep + entry;
            const std::wstring key = TargetKey(archivePath, entry);
            if (!job.pending.count(key)) continue;
            if (ExtractAborted()) return ExtractStatus::Cancelled;
            std::vector<BYTE> buffer;
            if (PdfRenderPage(file, entry, buffer) == PdfStatus::Ok && !job.aborted)
            {
                StreamCachePut(fullPath, std::move(buffer));
                if (StreamCacheGet(fullPath)) job.delivered.insert(key);
            }
            job.pending.erase(key);
        }
        return job.aborted ? ExtractStatus::Cancelled : ExtractStatus::Ok;
    }
    IInArchive* archive = GetCachedArchive(archivePath);
    if (job.aborted) return ExtractStatus::Cancelled;
    if (!archive || !g_currentHandle) return ExtractStatus::Failed;

    std::unordered_map<UInt32, BatchMemoryExtractCallback::Item> items;
    std::vector<UInt32> indices;
    for (auto& entry : entryPaths)
    {
        const std::wstring fullPath = archivePath + kArchiveSep + entry;
        if (StreamCacheGet(fullPath)) continue; // 展開済み
        auto it = g_currentHandle->entryIndexMap.find(NormalizePath(entry));
        if (it == g_currentHandle->entryIndexMap.end()) continue;
        auto size = g_currentHandle->sizes.find(it->second);
        const std::wstring key = TargetKey(archivePath, entry);
        if (!items.emplace(it->second, BatchMemoryExtractCallback::Item{ fullPath, key,
                size != g_currentHandle->sizes.end() ? size->second : 0 }).second) continue;
        indices.push_back(it->second);
        job.pending.insert(key);
    }
    if (indices.empty()) return ExtractStatus::Ok;

    // 7z.dll は昇順のインデックスを期待する（ソリッド書庫は1回の走査で済む）
    std::sort(indices.begin(), indices.end());

    auto* cb = new BatchMemoryExtractCallback(std::move(items), job);
    archive->Extract(indices.data(), (UInt32)indices.size(), 0, cb);
    cb->Release();
    return job.aborted ? ExtractStatus::Cancelled : ExtractStatus::Ok;
}

void ExtractBatch(const std::wstring& archivePath, const std::vector<std::wstring>& entryPaths, const ExtractOptions& options)
{
    std::vector<std::wstring> targets;
    for (auto& e : entryPaths) targets.push_back(TargetKey(archivePath, e));
    const std::function<bool()> ready = [&] {
        for (auto& e : entryPaths)
            if (!StreamCacheGet(archivePath + kArchiveSep + e)) return false;
        return true;
    };
    for (;;)
    {
        if (IsCancelled(options) || ready()) return;
        std::unique_lock<std::timed_mutex> lock(g_archiveMutex, std::defer_lock);
        if (LockArchive(lock, options, -1, targets, ready) != LockResult::Locked) return;
        ExtractJob job;
        job.foreground = options.foreground;
        // 先読みは、始めたら取り消しでは止めない（ページを送っても、次に見るページを含むことが多い）。
        // 前面が別のページを待っているときだけ譲る
        if (options.foreground) job.cancelled = &options.cancelled;
        if (ExtractBatchOnce(archivePath, entryPaths, job) != ExtractStatus::Cancelled) return;
    }
}

static std::atomic<int> g_windowSerial{0};

void ExtractWindow(const std::wstring& archivePath, const std::wstring& target,
                   const std::vector<std::wstring>& entries, const std::function<bool()>& cancelled)
{
    ExtractOptions options;
    options.foreground = true;
    options.cancelled = cancelled;
    const int serial = ++g_windowSerial;
    const std::wstring fullPath = archivePath + kArchiveSep + target;
    std::unique_lock<std::timed_mutex> lock(g_archiveMutex, std::defer_lock);
    const LockResult r = LockArchive(lock, options, -1, { TargetKey(archivePath, target) },
                                     [&] { return StreamCacheGet(fullPath) != nullptr; });
    if (r == LockResult::GiveUp) return;
    if (r == LockResult::Ready)
    {
        // target は別の展開で届いた。先のページは、より新しい要求が来ていなければ背面として続ける
        ExtractOptions background;
        background.cancelled = [serial] { return serial != g_windowSerial.load(); };
        if (LockArchive(lock, background, -1, {}, nullptr) != LockResult::Locked) return;
    }
    ExtractJob job; // 展開中は背面扱い。取り消しでは止めない（先のページを次に見ることが多い）
    ExtractBatchOnce(archivePath, entries, job);
}

// === ハイブリッド展開 ===
static constexpr ULONGLONG kMemoryThreshold = 2 * 1024 * 1024; // 2MB
static std::vector<std::wstring> g_tempFiles;
static std::mutex g_tempFilesMutex;

static std::wstring GetTempDir()
{
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    std::wstring dir = std::wstring(tmp) + L"karikari_media\\";
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}

bool ExtractSmart(const std::wstring& archivePath,
                  const std::wstring& entryPath,
                  ULONGLONG fileSize,
                  std::vector<BYTE>& buffer,
                  std::wstring& tempPath)
{
    buffer.clear();
    tempPath.clear();

    if (fileSize < kMemoryThreshold)
    {
        // 小ファイル → メモリ展開
        return ExtractToMemory(archivePath, entryPath, buffer);
    }

    // 大ファイル → 7zからテンポラリファイルに直接展開（メモリ節約）
    // 拡張子サニタイズ（英数字+ドットのみ、最大10文字）
    std::wstring ext;
    auto dotPos = entryPath.rfind(L'.');
    if (dotPos != std::wstring::npos)
    {
        std::wstring rawExt = entryPath.substr(dotPos);
        if (rawExt.size() <= 10)
        {
            bool safe = true;
            for (auto c : rawExt)
                if (!iswalnum(c) && c != L'.') { safe = false; break; }
            if (safe) ext = rawExt;
        }
    }

    // 拡張子付き一意名を直接生成（TOCTOU回避: GetTempFileName + MoveFile の代わり）
    std::wstring finalPath;
    HANDLE hFile = INVALID_HANDLE_VALUE;
    for (int attempt = 0; attempt < 100; attempt++) {
        wchar_t name[MAX_PATH];
        swprintf_s(name, L"%skk%08x%s", GetTempDir().c_str(), GetTickCount() + attempt, ext.c_str());
        finalPath = name;
        hFile = CreateFileW(finalPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
        if (hFile != INVALID_HANDLE_VALUE) break;
    }
    if (hFile == INVALID_HANDLE_VALUE)
    {
        // テンプ作成失敗 → メモリ展開にフォールバック
        return ExtractToMemory(archivePath, entryPath, buffer);
    }

    // 7zから直接ファイルに展開
    bool ok = false;
    {
        std::unique_lock<std::timed_mutex> lock(g_archiveMutex, std::defer_lock);
        if (LockArchive(lock, {}, 5000, {}, nullptr) != LockResult::Locked) { CloseHandle(hFile); DeleteFileW(finalPath.c_str()); return false; }

        IInArchive* archive = GetCachedArchive(archivePath);
        if (archive && g_currentHandle)
        {
            std::wstring key = entryPath;
            NormalizePathInPlace(key);
            auto it = g_currentHandle->entryIndexMap.find(key);
            if (it != g_currentHandle->entryIndexMap.end())
            {
                UInt32 idx = it->second;
                auto* cb = new FileExtractCallback(hFile);
                ok = SUCCEEDED(archive->Extract(&idx, 1, 0, cb));
                cb->Release();
            }
        }
    }
    CloseHandle(hFile);

    if (ok)
    {
        { std::lock_guard<std::mutex> lk(g_tempFilesMutex); g_tempFiles.push_back(finalPath); }
        tempPath = finalPath;
        return true;
    }

    DeleteFileW(finalPath.c_str());
    return false;
}

void CleanupTempFiles()
{
    {
        // 取り出した中の書庫。開いたままだと消せないので先に閉じる（読み込みが終わらない時は待たない）
        std::unique_lock<std::timed_mutex> archives(g_archiveMutex, std::chrono::milliseconds(500));
        if (archives.owns_lock()) CloseAllArchivesLocked();
        std::lock_guard<std::mutex> nested(g_nestedMutex);
        for (auto& n : g_nested) RemoveNestedFile(n);
        g_nested.clear();
    }
    std::lock_guard<std::mutex> lock(g_tempFilesMutex);
    for (auto& f : g_tempFiles)
        DeleteFileW(f.c_str());
    g_tempFiles.clear();

    // テンポラリディレクトリも削除試行（空なら成功）
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    std::wstring dir = std::wstring(tmp) + L"karikari_media";
    RemoveDirectoryW(dir.c_str());
}

std::wstring UpgradeArchivePath(const std::wstring& path)
{
    return UpgradeLegacyArchivePath(path, [](const std::wstring& head) {
        if (!IsArchiveFile(head)) return false;
        const DWORD attr = GetFileAttributesW(head.c_str());
        return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
    });
}

bool SplitArchivePath(const std::wstring& fullPath,
                      std::wstring& archivePath,
                      std::wstring& entryPath)
{
    // ファイルシステムアクセスなし: 拡張子で書庫と判定。書庫の中の書庫なら、いちばん内側の書庫で分ける
    return SplitNestedArchivePath(fullPath, archivePath, entryPath);
}
