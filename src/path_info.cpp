#include "path_info.h"
#include "archive.h"
#include "bookshelf.h"
#include "favorites.h"
#include "stars.h"
#include "correction_view.h"
#include "file_utils.h"
#include "filelist.h"
#include "media.h"
#include "task_pool.h"
#include "utils.h"
#include <deque>
#include <mutex>
#include <shlwapi.h>
#include <winioctl.h>
#include <cwctype>
#include <unordered_set>

namespace {
struct Cached { PathInfo info; ULONGLONG tick; };

// UI スレッドだけで使う
std::unordered_map<std::wstring, Cached> g_cache;
std::unordered_set<std::wstring> g_pending;

// 裏の処理と共有
std::mutex g_mutex;
std::deque<std::wstring> g_queue;
std::vector<std::pair<std::wstring, PathInfo>> g_results;
bool g_running = false;

constexpr ULONGLONG kRecheckMs = 60 * 1000;
}

static bool IsRemote(const std::wstring& path)
{
    if (path.size() >= 2 && path[0] == L'\\' && path[1] == L'\\') return true;
    if (path.size() < 2 || path[1] != L':') return false;
    const wchar_t root[] = { path[0], L':', L'\\', 0 };
    return GetDriveTypeW(root) == DRIVE_REMOTE;
}

bool IsSeekPenaltyDrive(const std::wstring& path)
{
    static std::unordered_map<std::wstring, bool> known;
    std::wstring key;
    if (path.size() >= 2 && path[1] == L':')
        key = path.substr(0, 2); // ドライブ文字から決める（GetVolumePathNameW はディスクに触ることがある）
    else
    {
        wchar_t root[MAX_PATH] = {};
        if (!GetVolumePathNameW(path.c_str(), root, MAX_PATH) || wcslen(root) < 2 || root[1] != L':') return false;
        key.assign(root, 2);
    }
    key[0] = towupper(key[0]);
    if (auto it = known.find(key); it != known.end()) return it->second;
    bool seek = false;
    const std::wstring dev = L"\\\\.\\" + key;
    HANDLE h = CreateFileW(dev.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h != INVALID_HANDLE_VALUE)
    {
        STORAGE_PROPERTY_QUERY q = {};
        q.PropertyId = StorageDeviceSeekPenaltyProperty;
        q.QueryType = PropertyStandardQuery;
        DEVICE_SEEK_PENALTY_DESCRIPTOR d = {};
        DWORD got = 0;
        if (DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof(q), &d, sizeof(d), &got, nullptr) && got >= sizeof(d))
            seek = d.IncursSeekPenalty != FALSE;
        CloseHandle(h);
    }
    known[key] = seek;
    return seek;
}

// \\server\share または X:\ まで
static std::wstring RootOf(const std::wstring& path)
{
    if (path.size() < 2 || path[0] != L'\\' || path[1] != L'\\') return path.substr(0, 2) + L"\\";
    size_t p = path.find(L'\\', 2);
    if (p != std::wstring::npos) p = path.find(L'\\', p + 1);
    return path.substr(0, p);
}

static PathInfo Query(const std::wstring& path)
{
    PathInfo info;
    info.known = true;
    WIN32_FILE_ATTRIBUTE_DATA fad = {};
    info.exists = GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad) != FALSE;
    if (!info.exists) return info;
    info.isDir = (fad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    info.lastWrite = fad.ftLastWriteTime;
    info.size = ((ULONGLONG)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
    return info;
}

// 応答しない相手を待つスレッドを増やさないよう、1つの処理で順に調べる
static void Worker(void*)
{
    std::unordered_map<std::wstring, bool> roots; // 届くかどうか（届かなければ、その中は調べない）
    int sinceNotify = 0;
    for (;;)
    {
        std::wstring path;
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            if (g_queue.empty() || TaskIsShuttingDown()) { g_running = false; break; }
            path = std::move(g_queue.front());
            g_queue.pop_front();
        }
        const std::wstring root = RootOf(path);
        auto it = roots.find(root);
        if (it == roots.end())
            it = roots.emplace(root, GetFileAttributesW(root.c_str()) != INVALID_FILE_ATTRIBUTES).first;
        PathInfo info;
        if (it->second) info = Query(path);
        else { info.known = true; info.exists = false; }
        std::lock_guard<std::mutex> lock(g_mutex);
        g_results.emplace_back(std::move(path), info);
        if (++sinceNotify >= 64 || g_queue.empty())
        {
            sinceNotify = 0;
            PostMessageW(g_app.wnd.hwndMain, WM_PATH_INFO, 0, 0);
        }
    }
}

bool IsSlowPath(const std::wstring& path)
{
    return IsRemote(path) || IsSeekPenaltyDrive(path);
}

PathInfo GetPathInfo(const std::wstring& path, bool waitLocal)
{
    const bool remote = IsRemote(path);
    if (!remote && (waitLocal || !IsSeekPenaltyDrive(path))) return Query(path);

    const std::wstring key = ToLowerW(path);
    auto it = g_cache.find(key);
    const bool fresh = it != g_cache.end() && GetTickCount64() - it->second.tick < kRecheckMs;
    if (!fresh && g_pending.insert(key).second)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_queue.push_back(path);
        if (!g_running)
        {
            g_running = TaskSubmit(Worker, nullptr);
            if (!g_running) g_queue.clear();
        }
    }
    if (it != g_cache.end()) return it->second.info;

    PathInfo guess; // 名前から推測する
    guess.isDir = !IsArchiveFile(path) && !IsImageFile(path) && !IsMediaFile(path);
    return guess;
}

std::vector<std::wstring> TakePathInfoResults()
{
    std::vector<std::pair<std::wstring, PathInfo>> results;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        results.swap(g_results);
    }
    std::vector<std::wstring> paths;
    for (auto& r : results)
    {
        const std::wstring key = ToLowerW(r.first);
        g_pending.erase(key);
        auto old = g_cache.find(key);
        const bool changed = old == g_cache.end() || old->second.info.exists != r.second.exists
            || old->second.info.isDir != r.second.isDir || old->second.info.size != r.second.size
            || CompareFileTime(&old->second.info.lastWrite, &r.second.lastWrite) != 0;
        g_cache[key] = { r.second, GetTickCount64() };
        if (changed) paths.push_back(r.first);
    }
    return paths;
}

void OnPathRenamed(const std::wstring& oldPath, const std::wstring& newPath)
{
    const bool fav = FavoritesRename(oldPath, newPath);
    const bool shelf = BookshelfRenamePath(oldPath, newPath);
    const bool star = StarsRenamePath(oldPath, newPath);
    CorrectionRenamePath(oldPath, newPath);
    // 名前の編集の処理中にツリーを作り直すと、編集中の項目が消えてしまうので後で行う
    if (fav || shelf || star) PostMessageW(g_app.wnd.hwndMain, WM_LIBRARY_CHANGED, 0, 0);
}
