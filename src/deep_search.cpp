#include "deep_search.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <thread>

namespace {

// 1 回の検索。スレッドと画面で共有する（画面が先に忘れても、スレッドが終わるまで残る）
struct Job {
    HWND notify = nullptr;
    int serial = 0;
    std::atomic<bool> stop{ false };
    std::mutex mtx;
    std::vector<DeepHit> pending;
    bool posted = false; // WM_DEEP_SEARCH_RESULTS を送って、まだ受け取られていない
};

std::shared_ptr<Job> g_job;
int g_serial = 0;
bool g_running = false;

void PostResults(const std::shared_ptr<Job>& job, std::vector<DeepHit>& local)
{
    if (local.empty()) return;
    bool post = false;
    {
        std::lock_guard<std::mutex> lock(job->mtx);
        for (auto& h : local) job->pending.push_back(std::move(h));
        if (!job->posted) { job->posted = true; post = true; }
    }
    local.clear();
    if (post) PostMessageW(job->notify, WM_DEEP_SEARCH_RESULTS, 0, 0);
}

void Worker(std::shared_ptr<Job> job, std::wstring root, std::vector<std::wstring> terms)
{
    std::vector<std::wstring> stack{ root };
    std::vector<DeepHit> local;
    std::vector<std::wstring> subdirs;
    ULONGLONG lastPost = GetTickCount64();
    while (!stack.empty() && !job->stop)
    {
        const std::wstring dir = std::move(stack.back());
        stack.pop_back();
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileExW(SearchJoinPath(dir, L"*").c_str(), FindExInfoBasic, &fd,
            FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
        if (h == INVALID_HANDLE_VALUE) continue; // 入れないフォルダは飛ばす
        subdirs.clear();
        do
        {
            const wchar_t* n = fd.cFileName;
            if (n[0] == L'.' && (n[1] == 0 || (n[1] == L'.' && n[2] == 0))) continue;
            const DWORD attr = fd.dwFileAttributes;
            if (attr & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) continue;
            const bool isDir = (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
            if (isDir && (attr & FILE_ATTRIBUTE_REPARSE_POINT)) continue; // ジャンクション・リンクはたどらない（輪になる）
            const std::wstring name = n;
            const SearchKind kind = SearchKindOf(name, isDir);
            std::wstring full = SearchJoinPath(dir, name);
            if (kind != SearchKind::None && SearchNameMatches(SearchLower(name), terms))
                local.push_back({ full, kind });
            if (isDir) subdirs.push_back(std::move(full));
        } while (!job->stop && FindNextFileW(h, &fd));
        FindClose(h);
        for (auto it = subdirs.rbegin(); it != subdirs.rend(); ++it) stack.push_back(std::move(*it)); // 名前の順にたどる
        const ULONGLONG now = GetTickCount64();
        if (local.size() >= 200 || (!local.empty() && now - lastPost >= 150))
        {
            PostResults(job, local);
            lastPost = now;
        }
    }
    PostResults(job, local);
    PostMessageW(job->notify, WM_DEEP_SEARCH_DONE, 0, job->serial);
}

} // namespace

void DeepSearchStart(HWND notify, const std::wstring& root, const std::vector<std::wstring>& terms)
{
    DeepSearchStop();
    auto job = std::make_shared<Job>();
    job->notify = notify;
    job->serial = ++g_serial;
    g_job = job;
    g_running = true;
    std::thread(Worker, job, root, terms).detach(); // 応答しないドライブでも、止める・終了するのを待たされないよう待たない
}

void DeepSearchStop()
{
    if (g_job) g_job->stop = true;
    g_job.reset();
    g_running = false;
}

bool DeepSearchRunning() { return g_running; }

bool DeepSearchFinished(LPARAM serial)
{
    if (!g_job || (int)serial != g_job->serial) return false;
    g_running = false; // 終わりの知らせを受けた
    return true;
}

std::vector<DeepHit> DeepSearchTake()
{
    std::vector<DeepHit> hits;
    if (!g_job) return hits;
    std::lock_guard<std::mutex> lock(g_job->mtx);
    hits.swap(g_job->pending);
    g_job->posted = false;
    return hits;
}
