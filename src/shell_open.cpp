#include "shell_open.h"
#include "app.h"
#include "detach.h"
#include "i18n.h"
#include "task_pool.h"
#include <commctrl.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <atomic>
#include <system_error>
#include <thread>

static std::atomic<bool> g_opening{ false }; // 待っている間の連打を無視する
static std::wstring g_openUrl;               // g_opening を立てた UI スレッドだけが書く

static std::wstring DefaultBrowserExe()
{
    wchar_t exe[1024] = {};
    DWORD n = _countof(exe);
    if (FAILED(AssocQueryStringW(ASSOCF_IS_PROTOCOL, ASSOCSTR_EXECUTABLE, L"https", L"open", exe, &n))) return {};
    return exe;
}

static std::wstring WindowExe(HWND hwnd)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return {};
    wchar_t exe[1024] = {};
    DWORD n = _countof(exe);
    const BOOL ok = QueryFullProcessImageNameW(h, 0, exe, &n);
    CloseHandle(h);
    return ok ? std::wstring(exe, n) : std::wstring();
}

// ブラウザの窓のうち、配布ページを表示しているもの（他の窓には触らない）
static HWND FindReleasePageWindow(const std::wstring& browserExe)
{
    struct Search { const std::wstring& exe; HWND found; } search{ browserExe, nullptr };
    EnumWindows([](HWND hwnd, LPARAM p) -> BOOL {
        auto& s = *reinterpret_cast<Search*>(p);
        if (!IsWindowVisible(hwnd)) return TRUE;
        wchar_t title[512] = {};
        GetWindowTextW(hwnd, title, _countof(title));
        if (!IsReleasePageTitle(title) || _wcsicmp(WindowExe(hwnd).c_str(), s.exe.c_str()) != 0) return TRUE;
        s.found = hwnd;
        return FALSE;
    }, (LPARAM)&search);
    return search.found;
}

static void BringToFront(HWND hwnd)
{
    if (IsIconic(hwnd)) ShowWindowAsync(hwnd, SW_RESTORE);
    if (!SetForegroundWindow(hwnd) || GetForegroundWindow() != hwnd) SwitchToThisWindow(hwnd, TRUE);
}

static bool IsOurWindowInFront()
{
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}

// 既定のブラウザを直接起動する。ShellExecute は成功を返しても起動が遅れ、窓が前に出ないことがある
static bool LaunchBrowser(const std::wstring& url)
{
    wchar_t command[2048] = {};
    DWORD n = _countof(command);
    if (FAILED(AssocQueryStringW(ASSOCF_IS_PROTOCOL, ASSOCSTR_COMMAND, L"https", L"open", command, &n))) return false;
    std::wstring line = BuildBrowserCommand(command, url);
    if (line.empty()) return false;

    STARTUPINFOW si = { sizeof(si) };
    PROCESS_INFORMATION pi = {};
    if (!CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return false;
    AllowSetForegroundWindow(pi.dwProcessId); // 前に出す権利は、操作を受けた側だけが渡せる
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

static bool LaunchByShell(const std::wstring& url)
{
    const HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    SHELLEXECUTEINFOW info = { sizeof(info) };
    info.fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    info.lpVerb = L"open";
    info.lpFile = url.c_str();
    info.nShow = SW_SHOWNORMAL;
    const bool ok = ShellExecuteExW(&info) != FALSE;
    if (SUCCEEDED(hr)) CoUninitialize();
    return ok;
}

// ブラウザが自分で前に出なかったときの補助。
// 利用者が他の窓へ移った後に割り込まないよう、このアプリが前にある間だけ行う
static void RaisePageWhileWaiting()
{
    const std::wstring exe = DefaultBrowserExe();
    const ULONGLONG limit = GetTickCount64() + 3000;
    while (!exe.empty() && GetTickCount64() < limit && !TaskIsShuttingDown())
    {
        Sleep(50);
        if (!IsOurWindowInFront()) return;
        if (HWND hwnd = FindReleasePageWindow(exe)) { BringToFront(hwnd); return; }
    }
}

void OpenReleasePage(const std::wstring& url)
{
    if (!IsReleaseUrl(url) || g_opening.exchange(true)) return;
    g_openUrl = url;
    const HWND main = g_app.wnd.hwndMain;
    const bool launched = LaunchBrowser(url);
    try {
        // 待つ処理で画面を止めないよう専用スレッドで行う（ShellExecute は STA が推奨で、メインは MTA のことがある）
        std::thread([url, main, launched] {
            if (!launched && !LaunchByShell(url) && !TaskIsShuttingDown()
                && PostMessageW(main, WM_OPEN_PAGE_FAILED, 0, 0))
                return; // 表示を閉じたときに g_opening を戻す
            RaisePageWhileWaiting();
            g_opening = false;
        }).detach();
    } catch (const std::system_error&) {
        if (launched) g_opening = false;
        else PostMessageW(main, WM_OPEN_PAGE_FAILED, 0, 0);
    }
}

static bool CopyTextToClipboard(HWND hwnd, const std::wstring& text)
{
    if (!OpenClipboard(hwnd)) return false;
    bool ok = false;
    const size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    if (HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes))
    {
        if (void* p = GlobalLock(mem))
        {
            memcpy(p, text.c_str(), bytes);
            GlobalUnlock(mem);
            EmptyClipboard();
            ok = SetClipboardData(CF_UNICODETEXT, mem) != nullptr;
        }
        if (!ok) GlobalFree(mem);
    }
    CloseClipboard();
    return ok;
}

void OnOpenPageFailed(HWND hwnd)
{
    constexpr int kCopy = 100;
    const std::wstring copy = I18nGet(L"notice.copyurl"), close = I18nGet(L"help.close");
    const TASKDIALOG_BUTTON buttons[] = { { kCopy, copy.c_str() }, { IDCANCEL, close.c_str() } };
    const std::wstring text = I18nGet(L"notice.openfail") + L"\n\n" + g_openUrl;

    TASKDIALOGCONFIG cfg = { sizeof(cfg) };
    cfg.hwndParent = GetLastActivePopup(PopupOwner(hwnd)); // ヘルプを開いていれば、その前に出す
    cfg.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_SIZE_TO_CONTENT;
    cfg.pszWindowTitle = L"karikari";
    cfg.pszMainIcon = TD_INFORMATION_ICON;
    cfg.pszContent = text.c_str();
    cfg.cButtons = _countof(buttons);
    cfg.pButtons = buttons;
    int pressed = 0;
    if (SUCCEEDED(TaskDialogIndirect(&cfg, &pressed, nullptr, nullptr)) && pressed == kCopy)
        CopyTextToClipboard(hwnd, g_openUrl);
    g_opening = false;
}
