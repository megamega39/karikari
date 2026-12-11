#include "thumb_disk.h"
#include "thumb_disk_policy.h"
#include "utils.h"
#include <wincodec.h>
#include <shlobj.h>
#include <wrl/client.h>
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>

using Microsoft::WRL::ComPtr;

static std::atomic<bool> g_enabled{ true };
static std::atomic<unsigned long long> g_capBytes{ 500ull * 1024 * 1024 };
static std::atomic<unsigned> g_savesSinceTrim{ 0 };
constexpr unsigned kSavesPerTrim = 100;

static std::mutex g_trimMutex;   // g_trimThread を守る
static std::thread g_trimThread;
static std::atomic<bool> g_trimRunning{ false };
static std::atomic<bool> g_stop{ false };

// 置き場所。設定がローミングの AppData にある時（インストール版）は、同期されないローカルの AppData に置く。
// ポータブル版は設定と同じ所
static const std::wstring& ThumbDir()
{
    static const std::wstring dir = []() -> std::wstring {
        const std::wstring data = GetDataDir();
        wchar_t roaming[MAX_PATH] = {}, local[MAX_PATH] = {};
        SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, roaming);
        SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, local);
        const size_t n = wcslen(roaming);
        if (n > 0 && local[0] && _wcsnicmp(data.c_str(), roaming, n) == 0)
            return std::wstring(local) + L"\\karikari\\thumbs";
        return data + L"\\thumbs";
    }();
    return dir;
}

static void EnsureThumbDir()
{
    const std::wstring& dir = ThumbDir();
    if (GetFileAttributesW(dir.c_str()) != INVALID_FILE_ATTRIBUTES) return;
    const size_t slash = dir.find_last_of(L'\\');
    if (slash != std::wstring::npos) CreateDirectoryW(dir.substr(0, slash).c_str(), nullptr);
    CreateDirectoryW(dir.c_str(), nullptr);
}

void ThumbDiskConfigure(bool enabled, int capMB)
{
    g_enabled.store(enabled, std::memory_order_relaxed);
    g_capBytes.store((unsigned long long)(capMB > 0 ? capMB : 1) * 1024 * 1024, std::memory_order_relaxed);
}

bool ThumbDiskEnabled() { return g_enabled.load(std::memory_order_relaxed); }

bool ThumbDiskLookup(const std::wstring& key, std::wstring& file)
{
    if (!ThumbDiskEnabled()) return false;
    file = ThumbDir() + L"\\" + ThumbDiskFileName(key);
    // 時刻を今にする（上限を超えた時、長く使っていない物から消すための目印）。開けなければ無い
    HANDLE h = CreateFileW(file.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    SetFileTime(h, nullptr, nullptr, &now);
    CloseHandle(h);
    return true;
}

static bool WriteJpeg(const std::wstring& path, HBITMAP hbmp, IWICImagingFactory* wic)
{
    BITMAP bm = {};
    if (!GetObjectW(hbmp, sizeof(bm), &bm) || bm.bmWidth <= 0 || bm.bmHeight == 0) return false;
    const UINT w = (UINT)bm.bmWidth, h = (UINT)std::abs(bm.bmHeight);
    const UINT stride = w * 4;
    // 元の向き（上から・下から）によらず、上から下の 32bit で取り出す
    std::vector<BYTE> pixels((size_t)stride * h);
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = (LONG)w;
    bmi.bmiHeader.biHeight = -(LONG)h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    HDC dc = GetDC(nullptr);
    const int rows = GetDIBits(dc, hbmp, 0, h, pixels.data(), &bmi, DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);
    if (rows != (int)h) return false;

    ComPtr<IWICBitmap> src;
    if (FAILED(wic->CreateBitmapFromMemory(w, h, GUID_WICPixelFormat32bppBGRA, stride, (UINT)pixels.size(),
                                           pixels.data(), src.GetAddressOf()))) return false;
    ComPtr<IWICFormatConverter> conv;
    if (FAILED(wic->CreateFormatConverter(conv.GetAddressOf())) ||
        FAILED(conv->Initialize(src.Get(), GUID_WICPixelFormat24bppBGR, WICBitmapDitherTypeNone, nullptr, 0.0,
                                WICBitmapPaletteTypeCustom))) return false;

    ComPtr<IWICStream> stream;
    if (FAILED(wic->CreateStream(stream.GetAddressOf())) ||
        FAILED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE))) return false;
    ComPtr<IWICBitmapEncoder> enc;
    if (FAILED(wic->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, enc.GetAddressOf())) ||
        FAILED(enc->Initialize(stream.Get(), WICBitmapEncoderNoCache))) return false;
    ComPtr<IWICBitmapFrameEncode> frame;
    ComPtr<IPropertyBag2> props;
    if (FAILED(enc->CreateNewFrame(frame.GetAddressOf(), props.GetAddressOf()))) return false;
    if (props)
    {
        PROPBAG2 opt = {};
        opt.pstrName = const_cast<LPOLESTR>(L"ImageQuality");
        VARIANT v;
        VariantInit(&v);
        v.vt = VT_R4;
        v.fltVal = 0.85f;
        props->Write(1, &opt, &v);
    }
    WICPixelFormatGUID fmt = GUID_WICPixelFormat24bppBGR;
    if (FAILED(frame->Initialize(props.Get())) || FAILED(frame->SetSize(w, h)) ||
        FAILED(frame->SetPixelFormat(&fmt)) || FAILED(frame->WriteSource(conv.Get(), nullptr)) ||
        FAILED(frame->Commit()) || FAILED(enc->Commit())) return false;
    return true;
}

void ThumbDiskSave(const std::wstring& key, HBITMAP hbmp, IWICImagingFactory* factory)
{
    if (!ThumbDiskEnabled() || !hbmp || !factory) return;
    EnsureThumbDir();
    const std::wstring file = ThumbDir() + L"\\" + ThumbDiskFileName(key);
    // 一時名に書いてから置き換える（同じ物を同時に書いても、途中までの絵が残らない）
    const std::wstring tmp = file + L"." + std::to_wstring(GetCurrentThreadId()) + L".tmp";
    const bool ok = WriteJpeg(tmp, hbmp, factory); // 戻った時にはファイルは閉じている
    if (ok &&MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING))
    {
        if (g_savesSinceTrim.fetch_add(1, std::memory_order_relaxed) + 1 >= kSavesPerTrim)
        {
            g_savesSinceTrim.store(0, std::memory_order_relaxed);
            ThumbDiskTrimAsync();
        }
    }
    else
        DeleteFileW(tmp.c_str());
}

static unsigned long long ToU64(FILETIME ft) { return ((unsigned long long)ft.dwHighDateTime << 32) | ft.dwLowDateTime; }

// 置き場の中を見る。onFile(name, bytes, lastWrite) を呼ぶ
template <typename F>
static void ForEachThumbFile(F onFile)
{
    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileExW((ThumbDir() + L"\\*").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch,
                                    nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (hFind == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        const unsigned long long bytes = ((unsigned long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        if (!onFile(std::wstring(fd.cFileName), bytes, ToU64(fd.ftLastWriteTime))) break;
    } while (FindNextFileW(hFind, &fd));
    FindClose(hFind);
}

static bool IsJpgName(const std::wstring& name)
{
    return name.size() > 4 && _wcsicmp(name.c_str() + name.size() - 4, L".jpg") == 0;
}

static void TrimNow()
{
    FILETIME nowFt;
    GetSystemTimeAsFileTime(&nowFt);
    const unsigned long long now = ToU64(nowFt);
    constexpr unsigned long long kHour = 36000000000ull; // 100ns 単位
    std::vector<ThumbDiskEntry> entries;
    std::vector<std::wstring> staleTmp;
    ForEachThumbFile([&](const std::wstring& name, unsigned long long bytes, unsigned long long t) {
        if (IsJpgName(name)) entries.push_back({ name, bytes, t });
        else if (now > t && now - t > kHour) staleTmp.push_back(name); // 強制終了で残った書きかけ
        return !g_stop.load(std::memory_order_relaxed);
    });
    for (const auto& n : staleTmp) DeleteFileW((ThumbDir() + L"\\" + n).c_str());
    for (const auto& n : PickFilesToTrim(std::move(entries), g_capBytes.load(std::memory_order_relaxed)))
    {
        if (g_stop.load(std::memory_order_relaxed)) break;
        DeleteFileW((ThumbDir() + L"\\" + n).c_str());
    }
}

void ThumbDiskTrimAsync()
{
    if (g_stop.load() || g_trimRunning.exchange(true)) return; // 片付け中なら頼まない
    std::lock_guard<std::mutex> lock(g_trimMutex);
    if (g_trimThread.joinable()) g_trimThread.join(); // 前の回は終わっている（g_trimRunning が false だった）
    g_trimThread = std::thread([] {
        TrimNow();
        g_trimRunning.store(false);
    });
}

unsigned long long ThumbDiskUsage()
{
    unsigned long long total = 0;
    ForEachThumbFile([&](const std::wstring& name, unsigned long long bytes, unsigned long long) {
        if (IsJpgName(name)) total += bytes;
        return true;
    });
    return total;
}

void ThumbDiskClear()
{
    std::vector<std::wstring> names;
    ForEachThumbFile([&](const std::wstring& name, unsigned long long, unsigned long long) {
        names.push_back(name);
        return true;
    });
    for (const auto& n : names) DeleteFileW((ThumbDir() + L"\\" + n).c_str()); // 書きかけで使用中の物は残る
}

void ThumbDiskShutdown(DWORD timeoutMs)
{
    g_stop.store(true);
    std::lock_guard<std::mutex> lock(g_trimMutex);
    if (!g_trimThread.joinable()) return;
    if (WaitForSingleObject(g_trimThread.native_handle(), timeoutMs) == WAIT_OBJECT_0)
        g_trimThread.join();
    else
        g_trimThread.detach(); // 消している途中で終わっても困らない
}
