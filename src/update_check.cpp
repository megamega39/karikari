#include "update_check.h"
#include "app.h"
#include "menubar.h"
#include "settings.h"
#include "i18n.h"
#include "shell_open.h"
#include "task_pool.h"
#include "utils.h"
#include <winhttp.h>
#include <map>
#include <mutex>

#pragma comment(lib, "winhttp.lib")

static std::string FetchLatestJson(DWORD timeoutMs)
{
    struct Handle {
        HINTERNET h;
        ~Handle() { if (h) WinHttpCloseHandle(h); }
    };
    constexpr size_t kMaxBodySize = 65536;

    Handle session{ WinHttpOpen(L"karikari-updater/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0) };
    if (!session.h) return {};
    const int t = (int)timeoutMs;
    WinHttpSetTimeouts(session.h, t, t, t, t);

    Handle connect{ WinHttpConnect(session.h, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0) };
    if (!connect.h) return {};
    Handle request{ WinHttpOpenRequest(connect.h, L"GET", L"/repos/megamega39/karikari/releases/latest",
                                       nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                       WINHTTP_FLAG_SECURE) };
    if (!request.h) return {};
    if (!WinHttpSendRequest(request.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request.h, nullptr))
        return {};

    std::string body;
    char buf[4096];
    DWORD n = 0;
    while (!TaskIsShuttingDown() && WinHttpReadData(request.h, buf, sizeof(buf), &n) && n > 0)
    {
        body.append(buf, n);
        if (body.size() > kMaxBodySize) return {};
    }
    return body;
}

// 簡易JSON解析: "tag_name": "v1.0.1"
static std::wstring ExtractField(const std::string& json, const char* field)
{
    const std::string key = std::string("\"") + field + "\"";
    size_t pos = json.find(key);
    if (pos == std::string::npos) return L"";
    pos = json.find('"', pos + key.size());
    if (pos == std::string::npos) return L"";
    const size_t end = json.find('"', pos + 1);
    if (end == std::string::npos) return L"";
    return std::wstring(json.begin() + pos + 1, json.begin() + end);
}

UpdateResult FetchLatestRelease(DWORD timeoutMs)
{
    const std::string json = FetchLatestJson(timeoutMs);
    UpdateResult r;
    r.version = ExtractField(json, "tag_name");
    r.url = ExtractField(json, "html_url");
    r.ok = IsVersionTag(r.version);
    return r;
}

// 結果はメッセージに載せず、ここに置く（届く前に窓が閉じると、載せた結果を解放できないため）
static std::mutex g_resultMutex;
static std::map<HWND, UpdateResult> g_results;

UpdateResult TakeUpdateResult(HWND hwnd)
{
    std::lock_guard<std::mutex> lock(g_resultMutex);
    UpdateResult r;
    auto it = g_results.find(hwnd);
    if (it != g_results.end()) { r = std::move(it->second); g_results.erase(it); }
    return r;
}

void StartUpdateCheck(HWND hwnd, UINT msg, DWORD timeoutMs)
{
    struct Request { HWND hwnd; UINT msg; DWORD timeoutMs; };
    auto* req = new Request{ hwnd, msg, timeoutMs };
    const bool submitted = TaskSubmit([](void* p) {
        const std::unique_ptr<Request> q(static_cast<Request*>(p));
        UpdateResult r = FetchLatestRelease(q->timeoutMs);
        {
            std::lock_guard<std::mutex> lock(g_resultMutex);
            g_results[q->hwnd] = std::move(r);
        }
        if (!PostMessageW(q->hwnd, q->msg, 0, 0)) TakeUpdateResult(q->hwnd);
    }, req);
    if (!submitted) { delete req; PostMessageW(hwnd, msg, 0, 0); }
}

// === 起動時の確認 ===

static int Today()
{
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    const ULONGLONG t = ((ULONGLONG)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    return (int)(t / 864000000000ULL);
}

void ApplyUpdateNotice(HWND hwnd)
{
    const AppSettings& s = GetCachedSettings();
    const bool show = !IsPackagedApp() && s.checkUpdate && IsNewerVersion(s.latestVersion, KARIKARI_VERSION);
    SetMenuUpdateNotice(hwnd, show ? StripVersionPrefix(s.latestVersion) : std::wstring());
}

void ScheduleStartupUpdateCheck(HWND hwnd)
{
    ApplyUpdateNotice(hwnd); // 前回までに見つけた分
    const AppSettings& s = GetCachedSettings();
    if (!IsPackagedApp() && s.checkUpdate && IsUpdateCheckDue(s.lastUpdateCheckDay, Today()))
        SetTimer(hwnd, kUpdateCheckTimer, 3000, nullptr); // 起動の邪魔をしない
}

void OnUpdateCheckTimer(HWND hwnd)
{
    KillTimer(hwnd, kUpdateCheckTimer);
    if (GetCachedSettings().checkUpdate)
        StartUpdateCheck(hwnd, WM_UPDATE_CHECKED, 2000); // 終了時に待つ時間（3秒）より短く
}

void OnStartupUpdateChecked(HWND hwnd)
{
    const UpdateResult r = TakeUpdateResult(hwnd);
    if (!r.ok) return; // 何も知らせず、次の起動でもう一度確認する
    AppSettings s;
    LoadSettings(s);
    s.lastUpdateCheckDay = Today();
    s.latestVersion = r.version;
    // 新しい版を初めて見つけた時は、小窓で知らせる（メニューバーの文字だけでは気づきにくい）。
    // 同じ版は二度知らせない。全画面で読んでいる時は邪魔をせず、次の起動で知らせる
    const bool popup = s.checkUpdate && IsNewerVersion(r.version, KARIKARI_VERSION)
        && r.version != s.notifiedVersion && !g_app.isFullscreen;
    if (popup) s.notifiedVersion = r.version;
    SaveSettings(s);
    ApplyUpdateNotice(hwnd);
    if (popup)
    {
        wchar_t text[512];
        swprintf_s(text, I18nGet(L"update.popup").c_str(), StripVersionPrefix(r.version).c_str());
        if (MessageBoxW(hwnd, text, L"karikari", MB_YESNO | MB_ICONINFORMATION) == IDYES)
            OpenReleasePage(r.url);
    }
}
