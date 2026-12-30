#include "detach.h"
#include "app.h"
#include "window.h"
#include "settings.h"
#include "theme.h"
#include "window_place.h"
#include "viewer_toolbar.h"
#include "correction_dialog.h"

void MoveRightPaneTo(HWND parent); // window.cpp: 右側の部品の親を替える

static HWND g_float = nullptr;       // 切り離した窓（切り離していなければ nullptr）
static bool g_detachedAtClose = false; // 終了の時に切り離していたか（閉じる前に部品を戻すので、ここに覚える）
static RECT g_floatRect = {};        // 切り離した窓の位置（普通の大きさの時）。戻した後も、次に切り離す時に使う
static bool g_floatMax = false;

static constexpr wchar_t kFloatClass[] = L"KarikariViewerWindow";

HWND RightPaneParent() { return g_float ? g_float : g_app.wnd.hwndMain; }
bool IsViewerDetached() { return g_float != nullptr; }
bool IsAppRootWindow(HWND root) { return root && (root == g_app.wnd.hwndMain || (g_float && root == g_float)); }

HWND PopupOwner(HWND hwnd)
{
    if (!g_float || hwnd != g_app.wnd.hwndMain) return hwnd;
    const HWND front = GetForegroundWindow();
    return IsIconic(hwnd) || (front && GetAncestor(front, GA_ROOTOWNER) == g_float) ? g_float : hwnd;
}

static void RememberPlace()
{
    if (!g_float || g_app.isFullscreen) return; // 全画面の大きさは覚えない（先に全画面を解いてから呼ぶ）
    WINDOWPLACEMENT wp = { sizeof(wp) };
    if (!GetWindowPlacement(g_float, &wp)) return;
    g_floatRect = wp.rcNormalPosition;
    g_floatMax = wp.showCmd == SW_SHOWMAXIMIZED
        || (wp.showCmd == SW_SHOWMINIMIZED && (wp.flags & WPF_RESTORETOMAXIMIZED)); // 最大化から最小化している
}

static LRESULT CALLBACK FloatProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HWND main = g_app.wnd.hwndMain;
    switch (msg)
    {
    // 部品からの知らせ・色の問い合わせ・キーは、メインの窓の処理をそのまま使う
    case WM_COMMAND:
    case WM_NOTIFY:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLOREDIT:
    case WM_DRAWITEM:
    case WM_MEASUREITEM:
    case WM_KEYDOWN:
    case WM_APPCOMMAND:
        return main ? SendMessageW(main, msg, wParam, lParam) : 0;

    case WM_SIZE:
        if (wParam != SIZE_MINIMIZED && main && hwnd == g_float) LayoutChildren(main);
        return 0;

    case WM_ERASEBKGND:
        if (ThemeIsDark()) // メインの窓と同じ地の色（ツールバーの帯のすき間）
        {
            RECT rc;
            GetClientRect(hwnd, &rc);
            FillRect((HDC)wParam, &rc, ThemeBrush(ThemeRole::Bar));
            return 1;
        }
        break;

    case WM_GETMINMAXINFO:
    {
        const UINT dpi = GetDpiForWindow(hwnd);
        auto* mm = (MINMAXINFO*)lParam;
        mm->ptMinTrackSize.x = MulDiv(320, (int)dpi, 96);
        mm->ptMinTrackSize.y = MulDiv(240, (int)dpi, 96);
        return 0;
    }

    case WM_ENABLE: // この窓から開いた小窓の間は、メインも押せなくする（逆はメインの WM_ENABLE）
        if (main && hwnd == g_float) EnableWindow(main, wParam != 0);
        return 0;

    case WM_CLOSE: // 閉じると、ビューアーはメインの窓に戻る（アプリは終わらない）
        ToggleViewerDetach();
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static bool RegisterFloatClass()
{
    static bool done = false;
    if (done) return true;
    WNDCLASSEXW wc = { sizeof(wc) };
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = FloatProc;
    wc.hInstance = g_app.hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = (HICON)GetClassLongPtrW(g_app.wnd.hwndMain, GCLP_HICON);
    wc.hIconSm = (HICON)GetClassLongPtrW(g_app.wnd.hwndMain, GCLP_HICONSM);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); // メインの窓と同じ
    wc.lpszClassName = kFloatClass;
    done = RegisterClassExW(&wc) != 0;
    return done;
}

// 初めて切り離す時の位置: 今ビューアーがある場所に、同じ大きさで（少しずらして、切り離したと分かるように）
static RECT FirstPlace()
{
    HWND main = g_app.wnd.hwndMain;
    RECT client = {};
    HWND ref = g_app.wnd.hwndViewer && IsWindowVisible(g_app.wnd.hwndViewer) ? g_app.wnd.hwndViewer : main;
    GetWindowRect(ref, &client);
    if (client.right - client.left < 320 || client.bottom - client.top < 240)
    {
        GetWindowRect(main, &client);
        client.left = (client.left + client.right) / 2;
    }
    RECT r = client;
    AdjustWindowRectExForDpi(&r, WS_OVERLAPPEDWINDOW, FALSE, 0, GetDpiForWindow(main));
    const int shift = MulDiv(32, (int)GetDpiForWindow(main), 96);
    OffsetRect(&r, shift, shift);
    return r;
}

static void Detach(bool useSaved)
{
    HWND main = g_app.wnd.hwndMain;
    if (!main || g_float || !RegisterFloatClass()) return;
    if (g_app.isFullscreen) ToggleFullscreen(main); // 窓の全画面を解いてから

    RECT r = (useSaved && !IsRectEmpty(&g_floatRect)) ? g_floatRect : FirstPlace();
    r = FitWindowToScreens(r, GetWorkAreas()); // 外したモニターの位置なら、見える所へ
    // 持ち主は付けない。付けると、メインを最小化した時に Windows が一緒に隠す
    HWND f = CreateWindowExW(0, kFloatClass, L"karikari", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        r.left, r.top, r.right - r.left, r.bottom - r.top, nullptr, nullptr, g_app.hInstance, nullptr);
    if (!f) return;
    g_float = f;
    if (ThemeIsDark()) ThemeApplyTitleBar(f);
    MoveRightPaneTo(f);
    CorrectionDialogFollowViewer();
    ViewerDetachSyncTitle();
    ShowWindow(f, (useSaved && g_floatMax) ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL);
    LayoutChildren(main);
    RedrawWindow(main, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN); // ビューアーがあった所の古い絵を消す
    UpdateViewerToolbarState(); // 切り離す・戻すのボタンの絵
}

static void Attach(bool closing)
{
    HWND main = g_app.wnd.hwndMain;
    if (!g_float || !main) return;
    if (g_app.isFullscreen) ToggleFullscreen(main); // 切り離した窓の全画面を解いてから
    RememberPlace();
    HWND f = g_float;
    MoveRightPaneTo(main); // 窓を壊す前に部品を戻す（一緒に壊れないように）
    CorrectionDialogFollowViewer();
    g_float = nullptr;
    if (!closing)
    {
        if (IsIconic(main)) ShowWindow(main, SW_RESTORE); // ビューアーが見えなくならないように
        if (GetForegroundWindow() == f) SetForegroundWindow(main); // 壊した後、ほかのアプリが前に出ないように
    }
    LayoutChildren(main);
    RedrawWindow(main, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    DestroyWindow(f);
    UpdateViewerToolbarState();
}

void ToggleViewerDetach()
{
    if (g_float) Attach(false);
    else Detach(true);
}

void ViewerDetachToggleToolbar()
{
    AppSettings s;
    LoadSettings(s);
    s.detachedToolbarAlways = !s.detachedToolbarAlways;
    SaveSettings(s);
    InvalidateSettingsCache();
    if (g_float) LayoutChildren(g_app.wnd.hwndMain);
}

void ViewerDetachRestore(const AppSettings& s)
{
    g_floatRect = s.detachedRect;
    g_floatMax = s.detachedMaximized;
    if (s.detachedViewer) Detach(true);
}

void ViewerDetachOnAppClose()
{
    g_detachedAtClose = g_float != nullptr;
    if (g_float) Attach(true);
}

void ViewerDetachFillSettings(AppSettings& s)
{
    if (g_float) { g_detachedAtClose = true; RememberPlace(); }
    s.detachedViewer = g_detachedAtClose;
    if (!IsRectEmpty(&g_floatRect))
    {
        s.detachedRect = g_floatRect;
        s.detachedMaximized = g_floatMax;
    }
}

void ViewerDetachEnable(bool enable)
{
    if (g_float) EnableWindow(g_float, enable);
}

void ViewerDetachSyncTitle()
{
    if (!g_float || !g_app.wnd.hwndMain) return;
    wchar_t title[1024] = {};
    GetWindowTextW(g_app.wnd.hwndMain, title, _countof(title));
    SetWindowTextW(g_float, title);
}

void ViewerDetachApplyTheme()
{
    if (!g_float) return;
    ThemeApplyTitleBar(g_float);
    RedrawWindow(g_float, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}
