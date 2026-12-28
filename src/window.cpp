#include "window.h"
#include "archive_utils.h"
#include "icon_font.h"
#include "theme.h"
#include "path_info.h"
#include "file_utils.h"
#include "viewer.h"
#include "viewer_toolbar.h"
#include "command.h"
#include <windowsx.h>
#include "shelfview.h"
#include "context_menu.h"
#include "hover_preview.h"
#include "bookshelf.h"
#include "navbar.h"
#include "addressbar.h"
#include "statusbar.h"
#include "splitter.h"
#include "tree.h"
#include "filelist.h"
#include "nav.h"
#include "nav_utils.h"
#include "ui_visibility.h"
#include "startup_check.h"
#include "update_check.h"
#include "shell_open.h"
#include "window_place.h"
#include "settings.h"
#include "history.h"
#include "stars.h"
#include "rating_logic.h"
#include "archive.h"
#include "prefetch.h"
#include "cache.h"
#include "decoder.h"
#include "utils.h"
#include "media.h"
#include "favorites.h"
#include "i18n.h"
#include "fswatcher.h"
#include <shlwapi.h>
#include <shlobj.h>
#include <shellapi.h>
#include <uxtheme.h>
#include "stream_cache.h"
#include "slideshow.h"
#include "deep_search.h"
#include <atomic>
#include <tuple>
#include <unordered_set>
#include "edit_menu.h"
#include "detach.h"

// グローバルUIフォント
HFONT g_uiFont = nullptr;
HFONT g_uiFontBold = nullptr;

// 基準レイアウト定数（96dpi）
// パス復元用グローバル（CreateMainWindow → WM_RESTORE_LAST_PATH で共有）
std::wstring g_restorePath;
int g_restoreIndex = -1;

// ツリー選択デバウンス用
static constexpr UINT_PTR kTreeNavTimer = 98;
static constexpr UINT_PTR kTreeFilterTimer = 0x5446; // ツリーのフィルター（打ち終わりを待つ）
static constexpr UINT_PTR kToolbarPeekTimer = 0x5450; // ツールバーを重ねている間、カーソルが帯にあるか見る

// 設定 autoHideViewerToolbar: ビューアーのツールバーを画像の上に重ね、カーソルが帯に入った時だけ出す
static bool g_tbOverlay = false; // 今の配置で重ねている
static bool g_tbPeek = false;    // 今出している
static RECT g_tbBand = {};       // 帯（メインの窓のクライアント座標）
static HWND g_tbBandWnd = nullptr; // 重ねている時の帯の背景（ツールバーの後ろ・画像の手前）

// 設定 simpleHideSideNav: シンプルモードでサイドバーが無い時、小さなツールバーを画像の上に重ね、窓の一番上に寄せた時だけ出す
static bool g_navOverlay = false; // 今の配置で重ねている
static bool g_navPeek = false;    // 今出している
static RECT g_navBand = {};       // 出している時の列の場所（メインの窓のクライアント座標）
static RECT g_navTrigger = {};    // 寄せると出す細い帯（窓の一番上）
static constexpr int kNavTriggerH_96 = 6;

// 帯の背景はメインの窓の背景と同じ色（ダークはバーの色、ライトは窓の既定の色）
static LRESULT CALLBACK ToolbarBandProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_ERASEBKGND)
    {
        RECT rc;
        GetClientRect(hwnd, &rc);
        HBRUSH br = ThemeIsDark() ? ThemeBrush(ThemeRole::Bar)
            : (HBRUSH)GetClassLongPtrW(GetParent(hwnd), GCLP_HBRBACKGROUND);
        FillRect((HDC)wParam, &rc, br ? br : GetSysColorBrush(COLOR_BTNFACE));
        return 1;
    }
    if (msg == WM_PAINT)
    {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static HWND ToolbarBandWindow(HWND parent)
{
    if (g_tbBandWnd) return g_tbBandWnd;
    WNDCLASSW wc = {};
    wc.lpfnWndProc = ToolbarBandProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"KarikariToolbarBand";
    RegisterClassW(&wc); // 2回目は失敗するが、登録済みなので構わない
    g_tbBandWnd = CreateWindowExW(0, wc.lpszClassName, L"", WS_CHILD | WS_CLIPSIBLINGS,
        0, 0, 0, 0, parent, nullptr, wc.hInstance, nullptr);
    return g_tbBandWnd;
}

// 重ねた小さなツールバー（シンプルモード）を、画像より手前に出す・隠す
static void ShowOverlaySideNav(bool show)
{
    for (HWND w : { g_app.wnd.hwndSideNav, g_app.wnd.hwndSideNavRight })
    {
        if (!w) continue;
        if (show) SetWindowPos(w, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        else ShowWindow(w, SW_HIDE);
    }
}

// 右側の部品（ビューアー・そのツールバーと帯・動画・サムネイルの並び）の親を替える（ビューアーの切り離し。detach.cpp）。
// ツールバーの知らせの送り先は作った時の親（メイン）のままなので、ボタンの処理は変わらない
void MoveRightPaneTo(HWND parent)
{
    HWND wins[] = { g_app.wnd.hwndViewer, g_app.wnd.hwndMediaPlayer, ShelfViewWindow(),
                    g_tbBandWnd, g_app.wnd.hwndViewerTbLeft, g_app.wnd.hwndViewerTbRight };
    for (HWND w : wins)
        if (w && GetParent(w) != parent) SetParent(w, parent);
}

// 重ねたツールバーを出す（帯の背景・ツールバーの順に手前へ）・隠す
static void ShowOverlayToolbar(bool show)
{
    HWND wins[] = { g_tbBandWnd, g_app.wnd.hwndViewerTbLeft, g_app.wnd.hwndViewerTbRight };
    for (HWND w : wins)
    {
        if (!w) continue;
        if (show) SetWindowPos(w, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        else ShowWindow(w, SW_HIDE);
    }
}
static std::wstring g_pendingTreePath;
HTREEITEM g_treeRClickItem = nullptr; // 右クリックしたツリーアイテム
bool g_treeEditAllowed = false; // プログラムからのラベル編集のみ許可

static constexpr int kNavBarH_96 = 52;
static constexpr int kAddrBarH_96 = 28;
static constexpr int kSplitterW_96 = 2;      // ツリーとファイル一覧の間
static constexpr int kMainSplitterW_96 = 3;  // サイドバーとビューアーの間（掴みやすく 3）
static constexpr int kViewerToolbarH_96 = 36;
static constexpr int kMinPanelSize_96 = 100;

static int DpiScale(int value, UINT dpi) { return MulDiv(value, dpi, 96); }

// アドレスバーだけ隠している時に、ナビバーの下に引く境界線の場所（引かない時は空）。WM_ERASEBKGND で塗る
static RECT g_topLine = {};

static void SetTopLine(HWND hwnd, const RECT& rc)
{
    if (EqualRect(&rc, &g_topLine)) return;
    if (!IsRectEmpty(&g_topLine)) InvalidateRect(hwnd, &g_topLine, TRUE);
    g_topLine = rc;
    if (!IsRectEmpty(&g_topLine)) InvalidateRect(hwnd, &g_topLine, TRUE);
}

// 履歴の一覧の列幅: 時刻の列は最も長い形（月/日 時:分）が入る幅を今の文字の大きさで測り、名前の列は残り
static void FitHistoryColumns(HWND hList)
{
    RECT rc;
    GetClientRect(hList, &rc);
    int timeColW = (int)SendMessageW(hList, LVM_GETSTRINGWIDTHW, 0, (LPARAM)L"00/00 00:00");
    timeColW = (timeColW > 0) ? timeColW + 16 : 80;
    LVCOLUMNW lvc = {};
    lvc.mask = LVCF_WIDTH;
    lvc.cx = std::max(50, (int)rc.right - timeColW);
    SendMessageW(hList, LVM_SETCOLUMNW, 0, (LPARAM)&lvc);
    lvc.cx = timeColW;
    SendMessageW(hList, LVM_SETCOLUMNW, 1, (LPARAM)&lvc);
}

void ApplyFontSize(int fontSize)
{
    int size = -(fontSize + 3); // fontSize=9 → -12
    if (g_uiFont) DeleteObject(g_uiFont);
    if (g_uiFontBold) DeleteObject(g_uiFontBold);
    g_uiFont = CreateFontW(size, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Yu Gothic UI");
    g_uiFontBold = CreateFontW(size, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Yu Gothic UI");

    // 全UIウィンドウにWM_SETFONT送信（アイコンフォントは対象外）
    auto set = [](HWND h, HFONT f) { if (h) SendMessageW(h, WM_SETFONT, (WPARAM)f, TRUE); };
    set(g_app.wnd.hwndTree, g_uiFont);
    set(g_app.wnd.hwndList, g_uiFont);
    set(g_app.wnd.hwndStatusBar, g_uiFont);
    set(g_app.wnd.hwndFilterBox, g_uiFont);
    set(g_app.wnd.hwndTreeFilter, g_uiFont);
    set(g_app.wnd.hwndHistoryList, g_uiFont);
    set(g_app.wnd.hwndHistoryFilter, g_uiFont);
    set(g_app.wnd.hwndHistoryToolbar, g_uiFont);
    set(g_app.wnd.hwndFolderLabel, g_uiFont);
    set(g_app.wnd.hwndBookshelfToolbar, g_uiFont);
    set(g_app.wnd.hwndTreeSortBtn, g_uiFont);
    set(g_app.wnd.hwndBookshelfSortBtn, g_uiFont);
    set(g_app.wnd.hwndTreeSortDirBtn, g_uiFont);
    set(g_app.wnd.hwndBookshelfSortDirBtn, g_uiFont);
    if (g_app.wnd.hwndMain && g_app.wnd.hwndTree) LayoutChildren(g_app.wnd.hwndMain); // 見出しの幅が変わる
}

// === ツリーの「一番上へ・一番下へ」 ===
static HWND g_treeScrollTip = nullptr;
static std::wstring g_sortLabel; // 並べる項目の名前（省かない全文）

// 押した後、キー操作の対象を押す前の場所へ戻す（ページ送りのキーがそのまま使えるように）
static LRESULT CALLBACK TreeScrollBtnProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    static HWND s_prevFocus = nullptr;
    switch (msg)
    {
    case WM_SETFOCUS:
        if ((HWND)wParam != hwnd) s_prevFocus = (HWND)wParam;
        break;
    case WM_LBUTTONUP:
    {
        const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        if (GetFocus() == hwnd)
            SetFocus(IsWindow(s_prevFocus) && IsWindowVisible(s_prevFocus) ? s_prevFocus : g_app.wnd.hwndMain);
        return r;
    }
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, TreeScrollBtnProc, id);
        break;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static void UpdateTreeScrollTips(UINT msg) // TTM_ADDTOOLW / TTM_UPDATETIPTEXTW
{
    auto& w = g_app.wnd;
    if (w.hwndTreeDeepBtn)
    {
        // 深い絞り込みのトグル: 名前と割り当てたキー
        static std::wstring deepTip;
        deepTip = I18nGet(L"ui.search");
        for (auto& kb : GetKeyBindings())
            if (kb.action == L"search" && !kb.keys.empty()) { deepTip += L" (" + KeyBindingToString(kb) + L")"; break; }
        TOOLINFOW ti = {};
        ti.cbSize = sizeof(ti);
        ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
        ti.hwnd = w.hwndMain;
        ti.uId = (UINT_PTR)w.hwndTreeDeepBtn;
        ti.lpszText = const_cast<wchar_t*>(deepTip.c_str());
        SendMessageW(g_treeScrollTip, msg, 0, (LPARAM)&ti);
    }
    static const wchar_t* const keys[] = { L"ui.treetop", L"ui.treereveal", L"ui.treebottom" };
    auto& s = g_sortLabel;
    for (int i = 0; i < 10; i++)
    {
        TOOLINFOW ti = {};
        ti.cbSize = sizeof(ti);
        ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
        ti.hwnd = w.hwndMain;
        const std::wstring* text = nullptr;
        if (i < 6)
        {
            ti.uId = (UINT_PTR)(i < 3 ? w.hwndTreeScrollBtn[i] : w.hwndBookshelfScrollBtn[i - 3]);
            text = &I18nGet(keys[i % 3]);
        }
        else if (i < 8)
        {
            ti.uId = (UINT_PTR)(i == 6 ? w.hwndTreeSortDirBtn : w.hwndBookshelfSortDirBtn);
            text = &I18nGet(GetTreeSortDescending() ? L"sort.desc" : L"sort.asc");
        }
        else // 項目の名前（末尾を省いて表示していることがある）
        {
            ti.uId = (UINT_PTR)(i == 8 ? w.hwndTreeSortBtn : w.hwndBookshelfSortBtn);
            text = &s;
        }
        ti.lpszText = const_cast<wchar_t*>(text->c_str());
        SendMessageW(g_treeScrollTip, msg, 0, (LPARAM)&ti);
    }
}

static void CreateTreeScrollButtons(HWND main, HINSTANCE hInst)
{
    static HFONT font = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, IconFontName());
    auto& w = g_app.wnd;
    auto make = [&](HWND parent, int i, DWORD visible) {
        static const wchar_t* const icons[] = { L"\uE898", L"\uEA3A", L"\uE896" };
        static const UINT ids[] = { IDM_TREE_TOP, IDM_TREE_REVEAL, IDM_TREE_BOTTOM };
        HWND h = CreateWindowExW(0, L"BUTTON", icons[i], WS_CHILD | visible | BS_PUSHBUTTON | BS_FLAT,
            0, 0, kTreeScrollBtnW, 22, parent, (HMENU)(UINT_PTR)ids[i], hInst, nullptr);
        SendMessageW(h, WM_SETFONT, (WPARAM)font, TRUE);
        SetWindowSubclass(h, TreeScrollBtnProc, 0x5453, 0);
        return h;
    };
    for (int i = 0; i < 3; i++)
    {
        w.hwndTreeScrollBtn[i] = make(main, i, 0);
        w.hwndBookshelfScrollBtn[i] = make(w.hwndBookshelfToolbar, i, WS_VISIBLE);
    }
    // 昇順・降順（記号だけ。書体は並べる項目のボタンと同じ）
    auto makeDir = [&](HWND parent, DWORD visible) {
        HWND h = CreateWindowExW(0, L"BUTTON", L"\u25B2", WS_CHILD | visible | BS_PUSHBUTTON | BS_FLAT,
            0, 0, kTreeSortDirW, 22, parent, (HMENU)(UINT_PTR)IDM_TREE_SORT_DIR, hInst, nullptr);
        SendMessageW(h, WM_SETFONT, SendMessageW(w.hwndTreeSortBtn, WM_GETFONT, 0, 0), TRUE);
        SetWindowSubclass(h, TreeScrollBtnProc, 0x5453, 0);
        return h;
    };
    w.hwndTreeSortDirBtn = makeDir(main, 0);
    // 深い絞り込みのトグル（押された見た目のままにするため、チェックを自分で付け外しする押しボタン）
    w.hwndTreeDeepBtn = CreateWindowExW(0, L"BUTTON", L"\uE721", WS_CHILD | BS_CHECKBOX | BS_PUSHLIKE,
        0, 0, kTreeScrollBtnW, 22, main, (HMENU)(UINT_PTR)IDM_NAV_SEARCH, hInst, nullptr);
    SendMessageW(w.hwndTreeDeepBtn, WM_SETFONT, (WPARAM)font, TRUE);
    SetWindowSubclass(w.hwndTreeDeepBtn, TreeScrollBtnProc, 0x5453, 0);
    w.hwndTreeHeaderPad = CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 17, 24, main, nullptr, hInst, nullptr);
    w.hwndBookshelfSortDirBtn = makeDir(w.hwndBookshelfToolbar, WS_VISIBLE);

    g_treeScrollTip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, main, nullptr, hInst, nullptr);
    if (g_treeScrollTip) UpdateTreeScrollTips(TTM_ADDTOOLW);
}

static void ApplyThemeToChildren()
{
    auto& w = g_app.wnd;
    ApplyNavBarTheme();
    ApplyViewerToolbarTheme();
    ApplyAddressBarTheme();
    ThemeApplyStatusBar(w.hwndStatusBar);
    ApplyFileListTheme();
    ThemeApplyTree(w.hwndTree);
    ThemeApplyList(w.hwndHistoryList, nullptr, RGB(235, 244, 255));
    ThemeApplyEdit(w.hwndFilterBox);
    ThemeApplyEdit(w.hwndTreeFilter);
    ThemeApplyEdit(w.hwndHistoryFilter);
    ThemeApplyControl(w.hwndTreeSortBtn);
    ThemeApplyControl(w.hwndBookshelfSortBtn);
    ThemeApplyControl(w.hwndTreeSortDirBtn);
    ThemeApplyControl(w.hwndTreeDeepBtn);
    ThemeApplyControl(w.hwndBookshelfSortDirBtn);
    for (HWND h : w.hwndTreeScrollBtn) ThemeApplyControl(h);
    for (HWND h : w.hwndBookshelfScrollBtn) ThemeApplyControl(h);
    ThemeApplyTooltip(g_treeScrollTip);
    ThemeApplyControl(GetDlgItem(w.hwndBookshelfToolbar, IDM_BOOKSHELF_CLEAR)); // 全削除
    ThemeApplyControl(FindWindowExW(w.hwndHistoryToolbar, nullptr, L"BUTTON", nullptr));
}

// ツリーの絞り込み欄: 深い絞り込み（検索ボタン）の間は、Enter で探し、Esc で止める
static LRESULT CALLBACK TreeFilterKeyProc(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR)
{
    switch (msg)
    {
    case WM_KEYDOWN:
        if (IsTreeDeepSearch() && wp == VK_RETURN) { StartTreeDeepSearch(WindowText(h)); return 0; }
        if (IsTreeDeepSearch() && wp == VK_ESCAPE)
        {
            // 探している途中なら止める（見つけた分は残す）。止まっていれば欄を空にして元のツリーに戻す。空ならメイン窓へ
            if (DeepSearchRunning()) StopTreeDeepSearch();
            else if (GetWindowTextLengthW(h) > 0) { SetWindowTextW(h, L""); SetTreeFilter(L""); }
            else SetFocus(g_app.wnd.hwndMain);
            return 0;
        }
        break;
    case WM_CHAR:
        if (IsTreeDeepSearch() && (wp == L'\r' || wp == 0x1B)) return 0; // 鳴らさない
        break;
    case WM_SETFOCUS:
        RefreshTreeFilterCue(); // 選んでいるフォルダが変わっていれば、案内の範囲を合わせる
        break;
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, TreeFilterKeyProc, id);
        break;
    }
    return DefSubclassProc(h, msg, wp, lp);
}

void ApplyThemeToMainWindow()
{
    HWND hwnd = g_app.wnd.hwndMain;
    if (!hwnd) return;
    ThemeApplyTitleBar(hwnd);
    ViewerDetachApplyTheme();
    ApplyThemeToChildren();
    RebuildGridForTheme(); // サムネイルの余白の色を作り直す
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

void UpdateSortButtonLabels()
{
    TreeSortMode mode = GetTreeSortMode();
    bool desc = GetTreeSortDescending();
    switch (mode) {
    case SortByName: g_sortLabel = I18nGet(L"list.name"); break;
    case SortByDate: g_sortLabel = I18nGet(L"list.date"); break;
    case SortBySize: g_sortLabel = I18nGet(L"list.size"); break;
    case SortByType: g_sortLabel = I18nGet(L"list.type"); break;
    }
    const wchar_t* arrow = desc ? L"\u25BC" : L"\u25B2"; // ▼ ▲
    for (HWND h : { g_app.wnd.hwndTreeSortDirBtn, g_app.wnd.hwndBookshelfSortDirBtn })
        if (h) SetWindowTextW(h, arrow);
    if (g_treeScrollTip) UpdateTreeScrollTips(TTM_UPDATETIPTEXTW);
    if (g_app.wnd.hwndMain && g_app.wnd.hwndTree) LayoutChildren(g_app.wnd.hwndMain); // 名前の長さで幅が変わる
}

void RebuildUI()
{
    // ナビバーツールチップを更新
    UpdateNavbarTooltips();

    // ラベルテキストを現在の言語に更新
    if (g_app.wnd.hwndFolderLabel)
        SetWindowTextW(g_app.wnd.hwndFolderLabel, I18nGet(L"ui.folder").c_str());
    if (g_app.wnd.hwndAddressLabel)
        SetWindowTextW(g_app.wnd.hwndAddressLabel, I18nGet(L"ui.address").c_str());

    // 本棚ツールバーの子コントロールテキスト更新
    if (g_app.wnd.hwndBookshelfToolbar)
    {
        HWND hChild = GetWindow(g_app.wnd.hwndBookshelfToolbar, GW_CHILD);
        int idx = 0;
        while (hChild)
        {
            wchar_t cls[64] = {};
            GetClassNameW(hChild, cls, 64);
            if (_wcsicmp(cls, L"STATIC") == 0 && idx == 1) // 2番目のSTATIC = ラベル
                SetWindowTextW(hChild, I18nGet(L"ui.bookshelf").c_str());
            else if (_wcsicmp(cls, L"BUTTON") == 0)
            {
                UINT id = (UINT)GetWindowLongPtrW(hChild, GWLP_ID);
                if (id == IDM_BOOKSHELF_CLEAR)
                    SetWindowTextW(hChild, I18nGet(L"ui.clearall").c_str());
            }
            if (_wcsicmp(cls, L"STATIC") == 0) idx++;
            hChild = GetWindow(hChild, GW_HWNDNEXT);
        }
    }

    // 履歴ツールバーの子コントロールテキスト更新
    if (g_app.wnd.hwndHistoryToolbar)
    {
        HWND hChild = GetWindow(g_app.wnd.hwndHistoryToolbar, GW_CHILD);
        int idx = 0;
        while (hChild)
        {
            wchar_t cls[64] = {};
            GetClassNameW(hChild, cls, 64);
            if (_wcsicmp(cls, L"STATIC") == 0 && idx == 1) // 2番目のSTATIC = ラベル
                SetWindowTextW(hChild, I18nGet(GetTreeMode() == 3 ? L"ui.stars" : L"ui.history").c_str());
            else if (_wcsicmp(cls, L"BUTTON") == 0)
            {
                UINT id = (UINT)GetWindowLongPtrW(hChild, GWLP_ID);
                if (id == 1500) // 履歴全削除ボタンID
                    SetWindowTextW(hChild, I18nGet(L"ui.clearall").c_str());
            }
            if (_wcsicmp(cls, L"STATIC") == 0) idx++;
            hChild = GetWindow(hChild, GW_HWNDNEXT);
        }
    }

    // フィルターのキューバナー更新
    if (g_app.wnd.hwndFilterBox)
        SendMessageW(g_app.wnd.hwndFilterBox, EM_SETCUEBANNER, TRUE, (LPARAM)I18nGet(L"ui.filter").c_str());
    if (g_app.wnd.hwndHistoryFilter)
        SendMessageW(g_app.wnd.hwndHistoryFilter, EM_SETCUEBANNER, TRUE, (LPARAM)I18nGet(L"ui.filter").c_str());
    if (g_app.wnd.hwndTreeFilter)
        SendMessageW(g_app.wnd.hwndTreeFilter, EM_SETCUEBANNER, TRUE, (LPARAM)TreeFilterCue().c_str());

    // ツリー再構築（展開状態とスクロール位置を保持）
    RefreshTree();

    // ファイルリストのカラムヘッダーを言語に合わせて更新
    if (g_app.wnd.hwndList)
    {
        LVCOLUMNW lvc = {};
        lvc.mask = LVCF_TEXT;
        // NOTE: (LPWSTR) cast は安全 — LVM_SETCOLUMNW は pszText を読み取りのみで使用する。
        // I18nGet() の戻り値(const wstring&)はstatic mapの参照なのでSendMessage呼び出し中有効。
        lvc.pszText = (LPWSTR)I18nGet(L"list.name").c_str();
        SendMessageW(g_app.wnd.hwndList, LVM_SETCOLUMNW, 0, (LPARAM)&lvc);
        lvc.pszText = (LPWSTR)I18nGet(L"list.size").c_str();
        SendMessageW(g_app.wnd.hwndList, LVM_SETCOLUMNW, 1, (LPARAM)&lvc);
        lvc.pszText = (LPWSTR)I18nGet(L"list.type").c_str();
        SendMessageW(g_app.wnd.hwndList, LVM_SETCOLUMNW, 2, (LPARAM)&lvc);
        lvc.pszText = (LPWSTR)I18nGet(L"list.date").c_str();
        SendMessageW(g_app.wnd.hwndList, LVM_SETCOLUMNW, 3, (LPARAM)&lvc);
    }

    // ソートボタンラベル更新
    UpdateSortButtonLabels();
    if (g_treeScrollTip) UpdateTreeScrollTips(TTM_UPDATETIPTEXTW);
    if (g_app.wnd.hwndMain) LayoutChildren(g_app.wnd.hwndMain); // 見出しの幅が変わる

    // ファイルリスト再描画（種類テキスト等の更新）
    UpdateList({});

    // レイアウト更新
    LayoutChildren(g_app.wnd.hwndMain);

    // 全体再描画
    InvalidateRect(g_app.wnd.hwndMain, nullptr, TRUE);
}

// === 部品の表示/非表示 ===
// 個別に ShowWindow せず、状態を変えて LayoutChildren を呼ぶ。規則は ui_visibility.h

static UiVisibility CurrentUiVisibility()
{
    UiState s;
    s.fullscreen = g_app.isFullscreen;
    s.simple = g_app.simpleMode;
    s.simpleViewerToolbar = g_app.simpleViewerToolbar;
    s.sidebar = g_app.showSidebar;
    s.bars = g_app.showBars;
    s.navBar = g_app.showNavBar;
    s.addressBar = g_app.showAddressBar;
    s.statusBar = g_app.showStatusBar;
    s.treeMode = GetTreeMode();
    // 動画の間は重ねない（mpv の窓の上には重ねない。ビューアーのツールバーと同じ）
    s.simpleHideSideNav = GetCachedSettings().simpleHideSideNav && !g_app.nav.isMediaMode;
    s.detached = IsViewerDetached();
    UiVisibility v = ComputeUiVisibility(s);
    // 切り離した窓で動画を見ている時は、ビューアーのツールバーを出さない（動画は下の操作の帯で足りる。ユーザーの希望）
    if (s.detached && g_app.nav.isMediaMode) v.viewerToolbar = false;
    return v;
}

// 今回の配置で動いた・表示された部品。最後にまとめて描き直す
static std::vector<HWND> g_placedChildren;

// 部品を配置する。MoveWindow は今の画素を新しい位置へ写すため、まとめて動かす途中で
// 隣と重なると、隣の絵ごと写って残像になる。写さずに、後で描き直す
void PlaceChild(HWND h, int x, int y, int w, int height)
{
    if (!h) return;
    if (w < 0) w = 0;
    if (height < 0) height = 0;
    RECT r;
    GetWindowRect(h, &r);
    MapWindowPoints(nullptr, GetParent(h), (LPPOINT)&r, 2);
    if (r.left == x && r.top == y && r.right - r.left == w && r.bottom - r.top == height) return;
    SetWindowPos(h, nullptr, x, y, w, height, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS);
    g_placedChildren.push_back(h);
}

// 枠（スクロールバー）と子（一覧の見出しなど）も含めて描き直す
static void RepaintPlacedChildren()
{
    std::vector<HWND> moved;
    moved.swap(g_placedChildren);
    for (HWND h : moved)
        RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

static void SetShown(HWND h, bool show)
{
    if (!h) return;
    const bool now = (GetWindowLongW(h, GWL_STYLE) & WS_VISIBLE) != 0;
    if (now == show) return;
    ShowWindow(h, show ? SW_SHOWNA : SW_HIDE);
    if (show) g_placedChildren.push_back(h);
}

static int g_treeButtons[2] = {}; // 出すボタンの数。通常・本棚（配置のときに決める）
// ツリーのフィルター欄の位置（見出しの行の中。配置のときに決める）。幅が 24 未満なら隠す
static int g_treeFilterX = 0, g_treeFilterW = 0;
constexpr int kTreeFilterMinW = 80; // 一番上へ・一番下へのボタンより先に、欄にこれだけ残す

// 本棚・履歴の見出しの部品
struct HeaderParts { HWND icon = nullptr, label = nullptr, clear = nullptr; };
static HeaderParts g_shelfParts, g_histParts;
static HeaderLayout g_shelfHeader = {}, g_histHeader = {};

static int LabelTextWidth(HWND hwnd)
{
    if (!hwnd) return 0;
    wchar_t text[128] = {};
    GetWindowTextW(hwnd, text, _countof(text));
    HDC hdc = GetDC(hwnd);
    HFONT font = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
    HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
    SIZE size = {};
    GetTextExtentPoint32W(hdc, text, lstrlenW(text), &size);
    if (old) SelectObject(hdc, old);
    ReleaseDC(hwnd, hdc);
    return size.cx;
}

static int g_sortNameW = kTreeSortNameMin; // 並べる項目のボタンの幅（配置のときに決める）

static int SortTextWidth(const std::wstring& text)
{
    HWND hwnd = g_app.wnd.hwndTreeSortBtn;
    HDC hdc = GetDC(hwnd);
    HFONT font = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
    HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
    SIZE size = {};
    GetTextExtentPoint32W(hdc, text.c_str(), (int)text.size(), &size);
    if (old) SelectObject(hdc, old);
    ReleaseDC(hwnd, hdc);
    return size.cx;
}

// 収まらない名前は、末尾を「…」にして出す
static void ShowSortLabel()
{
    std::wstring text = g_sortLabel;
    const int room = g_sortNameW - 10;
    if (SortTextWidth(text) > room)
    {
        while (!text.empty() && SortTextWidth(text + L"\u2026") > room) text.pop_back();
        while (!text.empty() && text.back() == L' ') text.pop_back();
        if (!text.empty()) text += L'\u2026';
    }
    for (HWND h : { g_app.wnd.hwndTreeSortBtn, g_app.wnd.hwndBookshelfSortBtn })
        if (h && WindowText(h) != text) SetWindowTextW(h, text.c_str());
}

static void PlaceHeaderParts(const HeaderParts& p, const HeaderLayout& h, int y, int height)
{
    if (h.label) PlaceChild(p.label, kHeaderIconRight, y, h.clearX - kHeaderGap - kHeaderIconRight, height);
    if (h.clear) PlaceChild(p.clear, h.clearX, y, h.clearW, height);
    SetShown(p.icon, h.icon);
    SetShown(p.label, h.label);
    SetShown(p.clear, h.clear);
}

// show=false: 隠すべきものだけ隠す（配置の前）/ true: 出すべきものを出す（配置の後）
static void ApplyUiVisibility(bool show)
{
    const UiVisibility v = CurrentUiVisibility();
    auto& w = g_app.wnd;
    auto set = [show](HWND h, bool want) { if (want == show) SetShown(h, want); };
    set(w.hwndNavBar, v.navBar);
    set(w.hwndNavBarRight, v.navBar);
    set(w.hwndSideNav, v.sideNav && (!g_navOverlay || g_navPeek));
    set(w.hwndSideNavRight, v.sideNav && (!g_navOverlay || g_navPeek));
    set(w.hwndStatusBar, v.statusBar);
    set(w.hwndViewerTbLeft, v.viewerToolbar && (!g_tbOverlay || g_tbPeek));
    set(w.hwndViewerTbRight, v.viewerToolbar && (!g_tbOverlay || g_tbPeek));
    set(w.hwndMainSplitter, v.mainSplitter);
    set(w.hwndSidebarSplitter, v.sidebar);
    set(w.hwndFilterBox, v.sidebar);
    set(w.hwndFilterPad, v.sidebar);
    set(w.hwndList, v.sidebar);
    set(w.hwndTree, v.tree);
    set(w.hwndTreeFilter, v.tree && g_treeFilterW >= 24);
    set(w.hwndTreeDeepBtn, v.tree && v.folderHeader && g_treeFilterW >= 24); // 深い絞り込みは通常モードだけ
    set(w.hwndFolderLabel, v.folderHeader);
    set(w.hwndTreeSortBtn, v.folderHeader);
    set(w.hwndTreeSortDirBtn, v.folderHeader);
    set(w.hwndTreeHeaderPad, v.folderHeader);
    for (int i = 0; i < 3; i++)
    {
        set(w.hwndTreeScrollBtn[i], v.folderHeader && TreeButtonSlot(g_treeButtons[0], i) >= 0);
        set(w.hwndBookshelfScrollBtn[i], TreeButtonSlot(g_treeButtons[1], i) >= 0); // 本棚の見出しの子
    }
    set(w.hwndBookshelfToolbar, v.bookshelfHeader);
    set(w.hwndHistoryToolbar, v.history);
    set(w.hwndHistoryList, v.history);
    if (v.addressBar == show) SetAddressBarVisible(v.addressBar);
}

// WM_SETREDRAW(TRUE) は、隠してあるウィンドウも表示状態にしてしまう。その直後に隠し直す
static LRESULT CALLBACK RedrawGuardProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, RedrawGuardProc, id);
    const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
    if (msg == WM_SETREDRAW && wParam)
    {
        const UiVisibility v = CurrentUiVisibility();
        const bool want = (hwnd == g_app.wnd.hwndTree) ? v.tree
                        : (hwnd == g_app.wnd.hwndHistoryList) ? v.history : v.sidebar;
        if (!want) ShowWindow(hwnd, SW_HIDE);
    }
    return r;
}

void AttachRedrawGuard(HWND hwnd)
{
    if (hwnd) SetWindowSubclass(hwnd, RedrawGuardProc, 0x5244, 0);
}

// 直近の配置で実際に使った仕切り位置。保存値（g_app.*SplitPos）は、狭いウィンドウに
// 合わせて縮めない（広げたときに元へ戻せるように）
static int g_layoutMainSplit = 0, g_layoutSidebarSplit = 0, g_layoutMainY = 0;

void LayoutChildren(HWND hwndParent)
{
    RECT rc;
    GetClientRect(hwndParent, &rc);
    int clientW = rc.right;
    int clientH = rc.bottom;
    if (clientW <= 0 || clientH <= 0) return; // 最小化時はスキップ

    // DPI スケール値をキャッシュ（DPI変更時のみ再計算）
    static UINT cachedDpi = 0;
    static int kNavBarH = 0, kAddrBarH = 0, kSplitterW = 0, kMainSplitterW = 0, kViewerToolbarH = 0, kMinPanelSize = 0;
    UINT dpi = GetDpiForWindow(hwndParent);
    if (dpi != cachedDpi)
    {
        cachedDpi = dpi;
        kAddrBarH = DpiScale(kAddrBarH_96, dpi);
        kSplitterW = DpiScale(kSplitterW_96, dpi);
        kMainSplitterW = DpiScale(kMainSplitterW_96, dpi);
        kViewerToolbarH = DpiScale(kViewerToolbarH_96, dpi);
        kMinPanelSize = DpiScale(kMinPanelSize_96, dpi);
    }
    kNavBarH = DpiScale(ScaleNavBar(kNavBarH_96, GetCachedSettings().navBarScale), dpi); // 設定のボタンの大きさ（%）に合わせる

    {
        const int w = IsViewerDetached() ? clientW : ClampSplit(g_app.mainSplitPos, clientW, kMinPanelSize, kMainSplitterW);
        const int hw = w - GetSystemMetrics(SM_CXVSCROLL); // ボタンは、ツリーのスクロールバーの上に出さない
        g_sortNameW = TreeSortNameW(SortTextWidth(g_sortLabel), hw);
        auto labelW = [](HWND h) { return std::max(28, LabelTextWidth(h) + 4); };
        auto clearW = [](HWND h) { return std::max(48, LabelTextWidth(h) + 10); };
        g_shelfHeader = ComputeHeader(hw, labelW(g_shelfParts.label), clearW(g_shelfParts.clear), g_sortNameW + kTreeSortDirW + kTreeFilterMinW, true);
        g_histHeader = ComputeHeader(w, labelW(g_histParts.label), clearW(g_histParts.clear), 60, false); // 60: フィルターに残す幅
        const int folderTextW = std::max(28, LabelTextWidth(g_app.wnd.hwndFolderLabel) + 8);
        g_treeButtons[0] = TreeButtonsFit(hw - g_sortNameW - kTreeSortDirW - folderTextW - kTreeFilterMinW);
        g_treeButtons[1] = g_shelfHeader.buttons;
        // フィルター欄: 見出しの文字の右から、一番上へ…のボタンの左まで
        const bool shelf = GetTreeMode() == 1;
        g_treeFilterX = shelf ? g_shelfHeader.used : folderTextW;
        const int right = hw - g_sortNameW - kTreeSortDirW - g_treeButtons[shelf ? 1 : 0] * kTreeScrollBtnW - 2
                          - (shelf ? 0 : kTreeScrollBtnW); // 通常モードは欄の右に深い絞り込みのトグル
        g_treeFilterW = std::max(0, right - g_treeFilterX);
    }
    // ツールバーを画像に重ねるか（動画は帯を取る。mpv の窓の上には重ねない）
    // 切り離した窓では、設定に関係なく重ねる（画像を窓いっぱいに出し、窓の一番上に寄せた時だけツールバーを出す）
    g_tbOverlay = CurrentUiVisibility().viewerToolbar && (GetCachedSettings().autoHideViewerToolbar || IsViewerDetached())
                  && !g_app.nav.isMediaMode;
    g_navOverlay = CurrentUiVisibility().sideNavOverlay;
    if (!g_tbOverlay) g_tbPeek = false;
    if (!g_navOverlay) g_navPeek = false;
    if (g_tbOverlay || g_navOverlay) SetTimer(hwndParent, kToolbarPeekTimer, 100, nullptr);
    else KillTimer(hwndParent, kToolbarPeekTimer);
    ApplyUiVisibility(false);
    ViewerPageGaugeChanged(); // サイドバーを出した・設定を切った時に、出していたページゲージを消す

    // 全画面時: ビューアー/メディアプレーヤーを全面配置（切り離している時は、メインは普通に並べ、
    // 切り離した窓の中は下の右側の配置で全面になる。ツールバーは全画面では出さない）
    if (g_app.isFullscreen && !IsViewerDetached())
    {
        SetTopLine(hwndParent, {});
        if (HWND shelf = ShelfViewWindow()) ShowWindow(shelf, SW_HIDE);
        if (g_app.nav.isMediaMode)
        {
            if (g_app.wnd.hwndViewer) ShowWindow(g_app.wnd.hwndViewer, SW_HIDE);
            if (g_app.wnd.hwndMediaPlayer)
            {
                ShowWindow(g_app.wnd.hwndMediaPlayer, SW_SHOW);
                MoveWindow(g_app.wnd.hwndMediaPlayer, 0, 0, clientW, clientH, TRUE);
            }
        }
        else
        {
            if (g_app.wnd.hwndMediaPlayer) ShowWindow(g_app.wnd.hwndMediaPlayer, SW_HIDE);
            if (g_app.wnd.hwndViewer)
            {
                ShowWindow(g_app.wnd.hwndViewer, SW_SHOW);
                MoveWindow(g_app.wnd.hwndViewer, 0, 0, clientW, clientH, TRUE);
            }
        }
        return;
    }

    const UiVisibility vis = CurrentUiVisibility();
    int y = 0;

    // ナビバー（非表示なら高さ加算もしない）
    if (g_app.wnd.hwndNavBar && vis.navBar)
    {
        int rightW = 0;
        if (g_app.wnd.hwndNavBarRight)
        {
            // 右ツールバーの幅を実測（セパレータ有無やボタン数に依存しない）
            int btnCount = (int)SendMessageW(g_app.wnd.hwndNavBarRight, TB_BUTTONCOUNT, 0, 0);
            if (btnCount > 0)
            {
                RECT rc = {};
                if (SendMessageW(g_app.wnd.hwndNavBarRight, TB_GETITEMRECT, btnCount - 1, (LPARAM)&rc))
                    rightW = rc.right + 4;
            }
            PlaceChild(g_app.wnd.hwndNavBarRight, clientW - rightW, y, rightW, kNavBarH);
        }
        PlaceChild(g_app.wnd.hwndNavBar, 0, y, clientW - rightW, kNavBarH);
        y += kNavBarH;
    }

    // アドレスバー
    if (g_app.wnd.hwndAddressLabel)
    {
        if (vis.addressBar)
        {
            LayoutAddressBar(0, y, clientW, kAddrBarH);
            y += kAddrBarH;
        }
    }

    // アドレスバーだけ隠している時は、ナビバーと下の見出し・ツールバーが同じ地の色でつながるので境界線を引く
    if (vis.navBar && !vis.addressBar)
    {
        const int lineH = std::max(1, DpiScale(1, dpi));
        SetTopLine(hwndParent, { 0, y, clientW, y + lineH });
        y += lineH;
    }
    else
        SetTopLine(hwndParent, {});

    // シンプルモードの小さなツールバーは、ツリーが無い時は窓の一番上の段に置く（ある時は左の列の上）
    const bool sideNavTop = vis.sideNav && !vis.sidebar;
    const int sideNavTopY = y;
    if (sideNavTop && !g_navOverlay) y += kSideNavH; // 重ねる時は段を取らず、画像を上まで広げる
    g_navBand = { 0, sideNavTopY, clientW, sideNavTopY + kSideNavH };
    g_navTrigger = { 0, sideNavTopY, clientW, sideNavTopY + DpiScale(kNavTriggerH_96, dpi) };

    // ステータスバー
    int statusBarH = 0;
    if (g_app.wnd.hwndStatusBar)
    {
        if (vis.statusBar)
        {
            RECT before, sbrc;
            GetWindowRect(g_app.wnd.hwndStatusBar, &before);
            SendMessageW(g_app.wnd.hwndStatusBar, WM_SIZE, 0, 0); // 自分で下端へ移動する
            GetWindowRect(g_app.wnd.hwndStatusBar, &sbrc);
            if (!EqualRect(&before, &sbrc)) g_placedChildren.push_back(g_app.wnd.hwndStatusBar);
            statusBarH = sbrc.bottom - sbrc.top;
        }
    }

    // メイン領域
    int mainH = clientH - y - statusBarH;
    if (mainH < 0) mainH = 0;
    int mainY = y;
    // シンプルモードの小さなツールバーの分、左の列だけ下げる（右のビューアーはそのまま）
    const int sideNavH = vis.sideNav && !sideNavTop ? kSideNavH : 0;
    const int sideY = mainY + sideNavH;
    const int sideH = std::max(0, mainH - sideNavH);

    // サイドバーの配置は隠れている間も行う（出した瞬間に古い大きさが見えないように）
    const int mainSplit = ClampSplit(g_app.mainSplitPos, clientW, kMinPanelSize, kMainSplitterW);
    const int sidebarSplit = ClampSplit(g_app.sidebarSplitPos, sideH, kMinPanelSize, kSplitterW);
    g_layoutMainSplit = mainSplit;
    g_layoutSidebarSplit = sidebarSplit;
    g_layoutMainY = sideY; // 仕切りのドラッグは左の列の上端から測る

    const int leftW = IsViewerDetached() ? clientW : mainSplit; // 切り離している時は、サイドバーが窓の幅いっぱい
    const int rightX = vis.sidebar ? leftW + kMainSplitterW : 0; // 非表示ならビューアーを全幅に
    const int rightW = clientW - rightX;
    // 右側（ビューアー・ツールバー・動画・サムネイルの並び）を置く場所。切り離している時は、その窓の中全体
    int paneX = rightX, paneY = mainY, paneW = rightW, paneH = mainH;
    if (HWND pane = RightPaneParent(); pane != hwndParent)
    {
        RECT pr = {};
        GetClientRect(pane, &pr);
        paneX = 0; paneY = 0; paneW = pr.right; paneH = pr.bottom;
    }

    // メインスプリッター（垂直バー）
    if (g_app.wnd.hwndMainSplitter)
        PlaceChild(g_app.wnd.hwndMainSplitter, leftW, mainY, kMainSplitterW, mainH);

    // --- 左サイドバー ---
    if (g_app.wnd.hwndSideNav && g_app.wnd.hwndSideNavRight)
    {
        // 左の組は左端、右の組（ツールバー・S・設定・ヘルプ）は右端。入りきらなければ ？ → 設定 の順に隠す
        auto barW = [](HWND tb) { SIZE sz = {}; SendMessageW(tb, TB_GETMAXSIZE, 0, (LPARAM)&sz); return (int)sz.cx; };
        HWND right = g_app.wnd.hwndSideNavRight;
        SendMessageW(right, TB_HIDEBUTTON, IDM_NAV_HELP, FALSE);
        SendMessageW(right, TB_HIDEBUTTON, IDM_NAV_SETTINGS, FALSE);
        const int areaW = sideNavTop ? clientW : leftW; // 置く幅（窓の一番上なら窓の幅）
        const int barY = sideNavTop ? sideNavTopY : mainY;
        const int leftBarW = barW(g_app.wnd.hwndSideNav);
        int rightBarW = barW(right);
        for (UINT cmd : { IDM_NAV_HELP, IDM_NAV_SETTINGS })
        {
            if (leftBarW + rightBarW <= areaW) break;
            SendMessageW(right, TB_HIDEBUTTON, cmd, TRUE);
            rightBarW = barW(right);
        }
        rightBarW = std::min(rightBarW, areaW);
        PlaceChild(g_app.wnd.hwndSideNav, 0, barY, areaW - rightBarW, kSideNavH); // 間の空きも左の窓の地で埋める
        PlaceChild(right, areaW - rightBarW, barY, rightBarW, kSideNavH);
        if (g_navOverlay && g_navPeek) ShowOverlaySideNav(true); // 画像より手前に
    }
    constexpr int headerH = 24; // 全モード統一（通常/本棚/履歴）
    const bool shelfMode = (GetTreeMode() == 1);

    int treeH = sidebarSplit - headerH;
    if (treeH < 0) treeH = 0;
    int listY = sidebarSplit + kSplitterW;
    int listH = sideH - listY;

    {
        ShowSortLabel();
        const int headerW = leftW - GetSystemMetrics(SM_CXVSCROLL);
        int sortBtnW = g_sortNameW + kTreeSortDirW;
        int sortBtnH = 22;
        int sortBtnPad = (headerH - sortBtnH) / 2; // 垂直中央
        if (!shelfMode)
        {
            if (g_app.wnd.hwndFolderLabel)
                PlaceChild(g_app.wnd.hwndFolderLabel, 0, sideY,
                           headerW - sortBtnW - g_treeButtons[0] * kTreeScrollBtnW, headerH);
            for (int i = 0; i < 3; i++)
            {
                const int slot = TreeButtonSlot(g_treeButtons[0], i);
                if (slot >= 0)
                    PlaceChild(g_app.wnd.hwndTreeScrollBtn[i], headerW - sortBtnW - kTreeScrollBtnW * (g_treeButtons[0] - slot),
                               sideY + sortBtnPad, kTreeScrollBtnW, sortBtnH);
            }
            if (g_app.wnd.hwndTreeSortBtn)
                PlaceChild(g_app.wnd.hwndTreeSortBtn, headerW - sortBtnW, sideY + sortBtnPad, g_sortNameW, sortBtnH);
            PlaceChild(g_app.wnd.hwndTreeHeaderPad, headerW, sideY, leftW - headerW, headerH);
            PlaceChild(g_app.wnd.hwndTreeSortDirBtn, headerW - kTreeSortDirW, sideY + sortBtnPad, kTreeSortDirW, sortBtnH);
        }
        else
        {
            PlaceChild(g_app.wnd.hwndBookshelfToolbar, 0, sideY, leftW, headerH);
            PlaceHeaderParts(g_shelfParts, g_shelfHeader, sortBtnPad, sortBtnH);
            for (int i = 0; i < 3; i++)
            {
                const int slot = TreeButtonSlot(g_treeButtons[1], i);
                if (slot >= 0)
                    PlaceChild(g_app.wnd.hwndBookshelfScrollBtn[i], headerW - sortBtnW - kTreeScrollBtnW * (g_treeButtons[1] - slot),
                               sortBtnPad, kTreeScrollBtnW, sortBtnH);
            }
            if (g_app.wnd.hwndBookshelfSortBtn)
                PlaceChild(g_app.wnd.hwndBookshelfSortBtn, headerW - sortBtnW, sortBtnPad, g_sortNameW, sortBtnH);
            PlaceChild(g_app.wnd.hwndBookshelfSortDirBtn, headerW - kTreeSortDirW, sortBtnPad, kTreeSortDirW, sortBtnH);
        }
    }

    // ツリーのフィルター（見出しの行の中）。履歴モードは履歴の見出しに欄があるので出さない
    if (g_app.wnd.hwndTreeFilter)
        PlaceChild(g_app.wnd.hwndTreeFilter, g_treeFilterX, sideY + 1, g_treeFilterW, headerH - 2);
    if (g_app.wnd.hwndTreeDeepBtn && GetTreeMode() != 1)
    {
        const int btnH = 22;
        PlaceChild(g_app.wnd.hwndTreeDeepBtn, g_treeFilterX + g_treeFilterW + 1, sideY + (headerH - btnH) / 2, kTreeScrollBtnW, btnH);
    }

    if (g_app.wnd.hwndTree)
        PlaceChild(g_app.wnd.hwndTree, 0, sideY + headerH, leftW, treeH);

    if (g_app.wnd.hwndSidebarSplitter)
        PlaceChild(g_app.wnd.hwndSidebarSplitter, 0, sideY + headerH + treeH, leftW, kSplitterW);

    int filterH = 24;
    int sbW = GetSystemMetrics(SM_CXVSCROLL);
    if (g_app.wnd.hwndFilterBox)
        PlaceChild(g_app.wnd.hwndFilterBox, 0, sideY + listY, leftW - sbW, filterH);
    // フィルター右横のパッド（スクロールバー幅分の灰色背景）
    if (g_app.wnd.hwndFilterPad)
        PlaceChild(g_app.wnd.hwndFilterPad, leftW - sbW, sideY + listY, sbW, filterH);

    if (g_app.wnd.hwndList)
    {
        PlaceChild(g_app.wnd.hwndList, 0, sideY + listY + filterH, leftW, listH - filterH);
        // グリッドモード: リサイズ時にアイコンを再配置
        SendMessageW(g_app.wnd.hwndList, LVM_ARRANGE, LVA_DEFAULT, 0);
    }

    // 履歴モード: ツリー部分を履歴ツールバー+履歴ListViewに置き換え（ファイルリストは残す）
    if (g_app.wnd.hwndHistoryToolbar)
    {
        int htbH = headerH;
        // ツリー領域（folderLabel + tree）を使う
        int histAreaH = headerH + treeH;
        PlaceChild(g_app.wnd.hwndHistoryToolbar, 0, sideY, leftW, htbH);
        if (g_app.wnd.hwndHistoryFilter)
        {
            PlaceHeaderParts(g_histParts, g_histHeader, 1, 22);
            // 右端はスクロールバーの列の手前で揃える（ツリーの見出しのボタンと同じ）
            const int filterX = g_histHeader.used + 2;
            PlaceChild(g_app.wnd.hwndHistoryFilter, filterX, 1, std::max(0, leftW - sbW - filterX), 22);
        }
        if (g_app.wnd.hwndHistoryList)
        {
            int histListH = histAreaH - htbH;
            if (histListH < 50) histListH = 50;
            PlaceChild(g_app.wnd.hwndHistoryList, 0, sideY + htbH, leftW, histListH);
            FitHistoryColumns(g_app.wnd.hwndHistoryList);
        }
    }

    // --- 右: ツールバー（左右2分割） ---
    auto GetToolbarWidth = [](HWND tb) -> int {
        int count = (int)SendMessageW(tb, TB_BUTTONCOUNT, 0, 0);
        if (count <= 0) return 200;
        RECT rc = {};
        if (!SendMessageW(tb, TB_GETITEMRECT, count - 1, (LPARAM)&rc))
            return 200;
        return rc.right + 4;
    };

    // ツールバーはボタンを上詰めで並べるので、ボタンが帯の上下の中央に来るように窓を下げて置く
    auto PlaceViewerToolbar = [&](HWND tb, int x, int w) {
        int y = paneY, h = kViewerToolbarH;
        RECT rc = {};
        if (SendMessageW(tb, TB_GETITEMRECT, 0, (LPARAM)&rc))
        {
            const int offset = kViewerToolbarH / 2 - (rc.top + rc.bottom) / 2;
            if (offset > 0) { y += offset; h -= 2 * offset; }
        }
        PlaceChild(tb, x, y, w, h);
    };
    if (vis.viewerToolbar)
    {
        FitViewerToolbar(paneW); // 幅を測る前に、入りきらない組を隠す
        if (g_app.wnd.hwndViewerTbLeft)
        {
            int lbW = GetToolbarWidth(g_app.wnd.hwndViewerTbLeft);
            PlaceViewerToolbar(g_app.wnd.hwndViewerTbLeft, paneX, lbW);
        }
        if (g_app.wnd.hwndViewerTbRight)
        {
            int rbW = GetToolbarWidth(g_app.wnd.hwndViewerTbRight);
            PlaceViewerToolbar(g_app.wnd.hwndViewerTbRight, paneX + paneW - rbW, rbW);
        }
        g_tbBand = { paneX, paneY, paneX + paneW, paneY + kViewerToolbarH };
        if (g_tbOverlay)
        {
            if (HWND band = ToolbarBandWindow(RightPaneParent()))
                MoveWindow(band, paneX, paneY, paneW, kViewerToolbarH, FALSE);
            if (g_tbPeek) ShowOverlayToolbar(true); // 画像より手前に
        }
    }
    if (!g_tbOverlay && g_tbBandWnd) ShowWindow(g_tbBandWnd, SW_HIDE);

    int viewerToolbarOffset = (vis.viewerToolbar && !g_tbOverlay) ? kViewerToolbarH : 0;
    int contentY = paneY + viewerToolbarOffset;
    int contentH = paneH - viewerToolbarOffset;

    if (g_app.nav.isMediaMode)
    {
        // メディアモード: ビューアー非表示、メディアプレーヤー表示（ツールバーの下）
        if (HWND shelf = ShelfViewWindow()) ShowWindow(shelf, SW_HIDE);
        if (g_app.wnd.hwndViewer) ShowWindow(g_app.wnd.hwndViewer, SW_HIDE);
        if (g_app.wnd.hwndMediaPlayer)
        {
            ShowWindow(g_app.wnd.hwndMediaPlayer, SW_SHOW);
            MoveWindow(g_app.wnd.hwndMediaPlayer, paneX, contentY, paneW, contentH, TRUE);
        }
    }
    else if (ShelfViewShouldShow() && !g_app.isFullscreen) // 全画面では並びを出さず、ビューアーを出す（切り離した窓の全画面）
    {
        // 本棚画面: ビューアーの場所に表紙（通常モードではフォルダの中身）を並べる
        if (g_app.wnd.hwndMediaPlayer) ShowWindow(g_app.wnd.hwndMediaPlayer, SW_HIDE);
        if (g_app.wnd.hwndViewer) ShowWindow(g_app.wnd.hwndViewer, SW_HIDE);
        if (HWND shelf = ShelfViewWindow())
        {
            MoveWindow(shelf, paneX, contentY, paneW, contentH, TRUE);
            ShowWindow(shelf, SW_SHOW);
        }
    }
    else
    {
        // 画像モード
        if (HWND shelf = ShelfViewWindow()) ShowWindow(shelf, SW_HIDE);
        if (g_app.wnd.hwndMediaPlayer) ShowWindow(g_app.wnd.hwndMediaPlayer, SW_HIDE);
        if (g_app.wnd.hwndViewer)
        {
            ShowWindow(g_app.wnd.hwndViewer, SW_SHOW);
            MoveWindow(g_app.wnd.hwndViewer, paneX, contentY, paneW, contentH, TRUE);
            // ワーカースレッド用にビューサイズをキャッシュ（GetClientRect代替）
            g_app.viewer.cachedViewW.store(paneW, std::memory_order_relaxed);
            g_app.viewer.cachedViewH.store(contentH, std::memory_order_relaxed);
        }
    }
    UpdateStarButton(); // ★・本棚の並びを出している間は★を押せない（出し入れ・モードの切り替えはここを通る）
    LayoutViewerToolbarLabels();
    ApplyUiVisibility(true);
    RepaintPlacedChildren();
}

// ツールバーを重ねている間: カーソルが帯（の上の karikari の窓）にあれば出し、外れたら隠す。
// ボタンを押している間・メニューを開いている間は隠さない
static void UpdateToolbarPeek(HWND hwnd)
{
    POINT pt;
    GetCursorPos(&pt);
    const HWND under = WindowFromPoint(pt);
    POINT cp = pt;
    ScreenToClient(hwnd, &cp);
    const bool inWindow = under && GetAncestor(under, GA_ROOT) == hwnd;
    // ボタンを押している間・メニューを開いている間は隠さない
    auto busy = [hwnd] {
        const HWND cap = GetCapture();
        GUITHREADINFO gi = { sizeof(gi) };
        return (cap && GetAncestor(cap, GA_ROOT) == hwnd)
            || (GetGUIThreadInfo(GetCurrentThreadId(), &gi) && (gi.flags & GUI_INMENUMODE));
    };

    // シンプルモードの小さなツールバー: 窓の一番上の細い帯で出し、出ている間は列の上にあれば出したまま
    bool navWant = false;
    if (g_navOverlay)
    {
        navWant = inWindow && (PtInRect(&g_navTrigger, cp) || (g_navPeek && PtInRect(&g_navBand, cp)));
        if (!navWant && g_navPeek && busy()) navWant = true;
    }
    if (navWant != g_navPeek)
    {
        g_navPeek = navWant;
        ShowOverlaySideNav(navWant);
    }

    bool want = false;
    if (g_tbOverlay)
    {
        // 帯はビューアーのある窓（切り離していればその窓）の座標。小さなツールバーを出している間、その下に重なる所では出さない
        HWND pane = RightPaneParent();
        POINT tp = pt;
        ScreenToClient(pane, &tp);
        const bool inPane = under && GetAncestor(under, GA_ROOT) == pane;
        want = inPane && PtInRect(&g_tbBand, tp) && !(pane == hwnd && g_navPeek && PtInRect(&g_navBand, cp));
        if (!want && g_tbPeek && busy()) want = true;
    }
    if (want == g_tbPeek) return;
    g_tbPeek = want;
    ShowOverlayToolbar(want);
}

// 日付グループ判定
static std::wstring GetDateGroup(const FILETIME& ft)
{
    SYSTEMTIME stNow, stEntry;
    GetLocalTime(&stNow);
    FILETIME ftLocal;
    FileTimeToLocalFileTime(&ft, &ftLocal);
    FileTimeToSystemTime(&ftLocal, &stEntry);

    // 日数差を計算
    SYSTEMTIME st0 = stNow; st0.wHour = st0.wMinute = st0.wSecond = st0.wMilliseconds = 0;
    FILETIME ft0; SystemTimeToFileTime(&st0, &ft0);
    ULARGE_INTEGER ulNow, ulEntry;
    ulNow.LowPart = ft0.dwLowDateTime; ulNow.HighPart = ft0.dwHighDateTime;
    ulEntry.LowPart = ftLocal.dwLowDateTime; ulEntry.HighPart = ftLocal.dwHighDateTime;

    if (ulEntry.QuadPart >= ulNow.QuadPart) return L"today";
    INT64 diffDays = (ulNow.QuadPart - ulEntry.QuadPart) / (10000000ULL * 60 * 60 * 24);
    if (diffDays < 1) return L"today";
    if (diffDays < 2) return L"yesterday";
    if (diffDays < 7) return L"thisweek";
    if (diffDays < 14) return L"lastweek";
    return L"older";
}

// 時刻フォーマット
static std::wstring FormatAccessTime(const FILETIME& ft)
{
    FILETIME ftLocal;
    SYSTEMTIME st;
    FileTimeToLocalFileTime(&ft, &ftLocal);
    FileTimeToSystemTime(&ftLocal, &st);

    wchar_t buf[32];
    SYSTEMTIME stNow; GetLocalTime(&stNow);
    if (st.wYear == stNow.wYear && st.wMonth == stNow.wMonth && st.wDay == stNow.wDay)
        swprintf_s(buf, _countof(buf), L"%02d:%02d", st.wHour, st.wMinute);
    else
        swprintf_s(buf, _countof(buf), L"%02d/%02d %02d:%02d", st.wMonth, st.wDay, st.wHour, st.wMinute);
    return buf;
}

std::wstring g_historyFilterText;
std::wstring g_starsFilterText; // ★の一覧の絞り込み（履歴とは別に覚える）
static std::vector<std::wstring> g_historyRows; // 行（lParam）→ パス。名前は別の場所のファイルと重なる
static std::unordered_set<LPARAM> g_starsMissingRows; // ★の一覧で、見つからない★の行（lParam）。薄く出す
static bool g_historySelecting = false; // 作り直した後に選択を戻している間（開かない）

static std::wstring HistoryRowPath(LPARAM row);

// 履歴の行の選択を変える。履歴の一覧は選択＝開くなので、その間は開かない
static void SetHistoryRowSelected(HWND hList, int index, bool selected)
{
    g_historySelecting = true;
    LVITEMW st = {};
    st.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
    st.state = selected ? (LVIS_SELECTED | LVIS_FOCUSED) : 0;
    SendMessageW(hList, LVM_SETITEMSTATE, index, (LPARAM)&st);
    g_historySelecting = false;
}

// 今開いている書庫・動画の行を選んだ状態にする（無ければ何もしない）
static void SelectOpenHistoryRow(HWND hList, bool scrollIntoView)
{
    const std::wstring open = g_app.nav.inArchiveMode ? ArchiveOfPlace(g_app.nav.currentArchive) : g_app.nav.shownFile;
    const int count = (int)SendMessageW(hList, LVM_GETITEMCOUNT, 0, 0);
    for (int i = 0; !open.empty() && i < count; i++)
    {
        LVITEMW lvi = {};
        lvi.iItem = i; lvi.mask = LVIF_PARAM;
        SendMessageW(hList, LVM_GETITEMW, 0, (LPARAM)&lvi);
        if (_wcsicmp(HistoryRowPath(lvi.lParam).c_str(), open.c_str()) != 0) continue;
        SetHistoryRowSelected(hList, i, true);
        if (scrollIntoView) SendMessageW(hList, LVM_ENSUREVISIBLE, i, FALSE);
        return;
    }
}

void SelectOpenHistoryRowIfShown()
{
    if (IsListTreeMode(GetTreeMode()) && g_app.wnd.hwndHistoryList)
        SelectOpenHistoryRow(g_app.wnd.hwndHistoryList, true);
}

static std::wstring HistoryRowPath(LPARAM row)
{
    return (row >= 0 && row < (LPARAM)g_historyRows.size()) ? g_historyRows[row] : std::wstring();
}

// 左の一覧の見出し（絵と名前）を、履歴か★かに合わせる
static void ApplyListHeaderMode()
{
    const bool stars = GetTreeMode() == 3;
    const wchar_t* icon = stars ? L"\uE735" : L"\uE81C";
    const std::wstring label = I18nGet(stars ? L"ui.stars" : L"ui.history");
    if (g_histParts.icon && WindowText(g_histParts.icon) != icon) SetWindowTextW(g_histParts.icon, icon);
    if (g_histParts.label && WindowText(g_histParts.label) != label) SetWindowTextW(g_histParts.label, label.c_str());
}

// ★の一覧の見出し（グループ）の番号: 未分類が 0、カテゴリーは並びの番号 + 1
static int StarGroupId(const std::wstring& catId)
{
    const auto& cats = StarsGetCategories();
    for (int i = 0; i < (int)cats.size(); i++)
        if (cats[i].id == catId) return i + 1;
    return 0;
}

// 見出しの番号からカテゴリーの id（未分類・無い番号は空）
static std::wstring StarCategoryOfGroup(int groupId)
{
    const auto& cats = StarsGetCategories();
    return (groupId >= 1 && groupId <= (int)cats.size()) ? cats[groupId - 1].id : L"";
}

// ★のファイルが見つからないか（書庫の中なら書庫で見る）。ネットワーク・HDD は裏で調べ、分かるまでは「ある」
static bool StarMissing(const std::wstring& path)
{
    const PathInfo info = GetPathInfo(OuterArchivePath(path));
    return info.known && !info.exists;
}

std::vector<std::wstring> MissingStarPaths()
{
    std::vector<std::wstring> paths;
    for (const StarEntry& e : StarsGetAll())
        if (StarMissing(e.path)) paths.push_back(e.path);
    return paths;
}

void RemoveMissingStars(HWND hwnd)
{
    const std::vector<std::wstring> paths = MissingStarPaths();
    if (paths.empty()) return;
    wchar_t text[256];
    swprintf_s(text, I18nGet(L"dlg.removemissingstars").c_str(), (int)paths.size());
    if (MessageBoxW(hwnd, text, I18nGet(L"dlg.confirm").c_str(), MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    StarsRemoveMany(paths);
    OnStarsChanged();
}

// ★の一覧を左に出す。カテゴリーの見出しごとに、未分類 → カテゴリーの並び順。中は★を付けた順。2列目は付けた日時
static void BuildStarsList(HWND hList)
{
    SendMessageW(hList, LVM_ENABLEGROUPVIEW, TRUE, 0);
    {
        const std::wstring uncategorized = I18nGet(L"stars.uncategorized");
        auto addGroup = [hList](int id, const std::wstring& name) {
            LVGROUP lvg = {};
            lvg.cbSize = sizeof(lvg);
            lvg.mask = LVGF_HEADER | LVGF_GROUPID;
            lvg.pszHeader = (LPWSTR)name.c_str();
            lvg.iGroupId = id;
            SendMessageW(hList, LVM_INSERTGROUP, (WPARAM)-1, (LPARAM)&lvg);
        };
        addGroup(0, uncategorized);
        const auto& cats = StarsGetCategories();
        for (int i = 0; i < (int)cats.size(); i++) addGroup(i + 1, cats[i].name);
    }
    const std::wstring lowerFilter = ToLowerW(g_starsFilterText);
    int idx = 0;
    for (const StarEntry* p : StarsInDisplayOrder())
    {
        const StarEntry& entry = *p;
        if (!lowerFilter.empty() && ToLowerW(entry.name).find(lowerFilter) == std::wstring::npos) continue;
        LVITEMW lvi = {};
        lvi.mask = LVIF_TEXT | LVIF_IMAGE | LVIF_PARAM | LVIF_GROUPID;
        lvi.iGroupId = StarGroupId(entry.cat);
        lvi.iItem = idx;
        lvi.pszText = (LPWSTR)entry.name.c_str();
        lvi.iImage = GetFileIconIndex(entry.name, false);
        lvi.lParam = (LPARAM)g_historyRows.size();
        g_historyRows.push_back(entry.path);
        if (StarMissing(entry.path)) g_starsMissingRows.insert(lvi.lParam);
        const int insertedIdx = (int)SendMessageW(hList, LVM_INSERTITEMW, 0, (LPARAM)&lvi);
        if (insertedIdx >= 0)
        {
            const std::wstring timeStr = FormatAccessTime(entry.accessTime);
            LVITEMW lvi2 = {};
            lvi2.iSubItem = 1;
            lvi2.pszText = (LPWSTR)timeStr.c_str();
            SendMessageW(hList, LVM_SETITEMTEXTW, insertedIdx, (LPARAM)&lvi2);
        }
        idx++;
    }

    // 空のカテゴリーは見出しが出ないので、字の無い仮の行を置く（ドラッグ中だけ「ここへドラッグして移す」）。パスは空 = 開かない
    if (lowerFilter.empty())
    {
        const auto& cats = StarsGetCategories();
        for (int i = 0; i < (int)cats.size(); i++)
        {
            const bool empty = std::none_of(StarsGetAll().begin(), StarsGetAll().end(),
                [&](const StarEntry& e) { return e.cat == cats[i].id; });
            if (!empty) continue;
            LVITEMW lvi = {};
            lvi.mask = LVIF_TEXT | LVIF_IMAGE | LVIF_PARAM | LVIF_GROUPID;
            lvi.iImage = I_IMAGENONE; // 絵も出さない
            lvi.iGroupId = i + 1;
            lvi.iItem = idx++;
            lvi.pszText = (LPWSTR)L"";
            lvi.lParam = (LPARAM)g_historyRows.size();
            g_historyRows.push_back(L"");
            SendMessageW(hList, LVM_INSERTITEMW, 0, (LPARAM)&lvi);
        }
    }
}

// ★の一覧のドラッグ（行を別のカテゴリーへ移す・カテゴリーの見出しをつかんで並べ替える）
struct StarDrag {
    bool pressed = false;  // 行か見出しの上で左ボタンを押している
    bool dragging = false; // 動かしてドラッグになった
    int item = -1;         // 押した行
    POINT start = {};
    std::wstring path;
    int target = -1;       // 落とす先のグループ（-1 = 無し）
    // 見出しをつかんだ時
    std::wstring cat;      // つかんだカテゴリー（空 = 行のドラッグ）
    std::wstring before;   // このカテゴリーの前に入る（空 = 最後）
    int lineY = -1;        // 入る場所の線の位置（-1 = 入れられない）
};
static StarDrag g_starDrag;

// 一覧の中のグループの四角（part は LVGGR_GROUP か LVGGR_HEADER）。出ていないグループなら false
static bool StarGroupRect(HWND hList, int group, int part, RECT& rc)
{
    rc = {};
    rc.top = part;
    return SendMessageW(hList, LVM_GETGROUPRECT, group, (LPARAM)&rc) && rc.bottom > rc.top;
}

// 点の下にある見出しのカテゴリー（未分類・見出し以外は空）
static std::wstring StarHeaderAt(HWND hList, POINT pt)
{
    for (int g = 1; g <= (int)StarsGetCategories().size(); g++)
    {
        RECT rc;
        if (StarGroupRect(hList, g, LVGGR_HEADER, rc) && PtInRect(&rc, pt)) return StarCategoryOfGroup(g);
    }
    return L"";
}

// つかんだカテゴリーが入る場所を決める。グループの上半分ならその前、下半分なら後。未分類の上は先頭のカテゴリーの前
static void FindStarCategoryDrop(HWND hList, POINT pt)
{
    g_starDrag.before.clear();
    g_starDrag.lineY = -1;
    RECT client;
    GetClientRect(hList, &client);
    if (!PtInRect(&client, pt)) return;
    for (int g = 1; g <= (int)StarsGetCategories().size(); g++)
    {
        RECT rc;
        if (!StarGroupRect(hList, g, LVGGR_GROUP, rc)) continue; // 絞り込みで出ていない
        if (pt.y < (rc.top + rc.bottom) / 2)
        {
            g_starDrag.before = StarCategoryOfGroup(g);
            g_starDrag.lineY = std::max<int>(rc.top, 0);
            return;
        }
        g_starDrag.before = StarCategoryOfGroup(g + 1); // この後（次が無ければ空 = 最後）
        g_starDrag.lineY = std::max<int>(rc.bottom, 0);
    }
}

// 入る場所の線。一覧を描いた後に重ねる
static void PaintStarDropLine(HWND hList)
{
    if (!g_starDrag.dragging || g_starDrag.cat.empty() || g_starDrag.lineY < 0) return;
    RECT client;
    GetClientRect(hList, &client);
    const int thick = std::max(2, MulDiv(3, (int)GetDpiForWindow(hList), 96));
    const int top = std::clamp(g_starDrag.lineY - thick / 2, 0, std::max(0, (int)client.bottom - thick));
    const RECT line = { client.left, top, client.right, top + thick };
    HDC hdc = GetDC(hList);
    HBRUSH brush = CreateSolidBrush(ThemeIsDark() ? ThemeColor(ThemeRole::Link) : GetSysColor(COLOR_HIGHLIGHT));
    FillRect(hdc, &line, brush);
    DeleteObject(brush);
    ReleaseDC(hList, hdc);
}

// 一覧の中の点の下のグループ（見出し・行・その間）。無ければ -1
static int StarGroupAt(HWND hList, POINT pt)
{
    RECT client;
    GetClientRect(hList, &client);
    if (!PtInRect(&client, pt)) return -1;
    for (int g = 0; g <= (int)StarsGetCategories().size(); g++)
    {
        RECT rc = {};
        rc.top = LVGGR_GROUP;
        if (SendMessageW(hList, LVM_GETGROUPRECT, g, (LPARAM)&rc) && PtInRect(&rc, pt)) return g;
    }
    return -1;
}

// 落とす先のグループの行に目印を付ける（-1 で全部外す）
static void MarkStarDropGroup(HWND hList, int group)
{
    LVITEMW mark = {};
    mark.stateMask = LVIS_DROPHILITED;
    SendMessageW(hList, LVM_SETITEMSTATE, (WPARAM)-1, (LPARAM)&mark);
    if (group < 0) return;
    const int count = (int)SendMessageW(hList, LVM_GETITEMCOUNT, 0, 0);
    for (int i = 0; i < count; i++)
    {
        LVITEMW lvi = {};
        lvi.iItem = i; lvi.mask = LVIF_GROUPID;
        if (!SendMessageW(hList, LVM_GETITEMW, 0, (LPARAM)&lvi) || lvi.iGroupId != group) continue;
        mark.state = LVIS_DROPHILITED;
        SendMessageW(hList, LVM_SETITEMSTATE, i, (LPARAM)&mark);
    }
}

// 空のカテゴリーの仮の行の字を、ドラッグ中だけ出す（普段は字の無い行）
static void ShowStarDropHints(HWND hList, bool show)
{
    const std::wstring text = show ? I18nGet(L"stars.dropHere") : L"";
    const int count = (int)SendMessageW(hList, LVM_GETITEMCOUNT, 0, 0);
    for (int i = 0; i < count; i++)
    {
        LVITEMW lvi = {};
        lvi.iItem = i; lvi.mask = LVIF_PARAM;
        if (!SendMessageW(hList, LVM_GETITEMW, 0, (LPARAM)&lvi) || !HistoryRowPath(lvi.lParam).empty()) continue;
        LVITEMW t = {};
        t.pszText = (LPWSTR)text.c_str();
        SendMessageW(hList, LVM_SETITEMTEXTW, i, (LPARAM)&t);
    }
}

static void EndStarDrag(HWND hList)
{
    const bool wasDragging = g_starDrag.dragging;
    g_starDrag = {};
    if (wasDragging)
    {
        MarkStarDropGroup(hList, -1);
        ShowStarDropHints(hList, false);
        InvalidateRect(hList, nullptr, FALSE); // 入る場所の線を消す
    }
    if (GetCapture() == hList) ReleaseCapture();
}

bool CancelStarDrag()
{
    if (!g_starDrag.pressed) return false;
    EndStarDrag(g_app.wnd.hwndHistoryList);
    return true;
}

// サブクラスから呼ぶ。処理したら true
static bool HandleStarDragMessage(HWND hList, UINT msg, LPARAM lParam)
{
    const POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    switch (msg)
    {
    case WM_LBUTTONDOWN:
    {
        if (GetTreeMode() != 3) return false;
        LVHITTESTINFO ht = {};
        ht.pt = pt;
        const int idx = (int)SendMessageW(hList, LVM_HITTEST, 0, (LPARAM)&ht);
        if (idx < 0)
        {
            const std::wstring cat = StarHeaderAt(hList, pt);
            if (cat.empty()) return false;
            SetFocus(hList);
            g_starDrag = {};
            g_starDrag.pressed = true;
            g_starDrag.start = pt;
            g_starDrag.cat = cat;
            SetCapture(hList);
            return true;
        }
        LVITEMW lvi = {};
        lvi.iItem = idx; lvi.mask = LVIF_PARAM;
        SendMessageW(hList, LVM_GETITEMW, 0, (LPARAM)&lvi);
        const std::wstring path = HistoryRowPath(lvi.lParam);
        SetFocus(hList);
        if (path.empty()) return true; // 仮の行: 選ばない（開くものが無い）
        // 押しただけでは選ばない（選ぶ＝開くので、ドラッグしようとしただけで開いてしまう）。離した時に開く
        g_starDrag = {};
        g_starDrag.pressed = true;
        g_starDrag.item = idx;
        g_starDrag.start = pt;
        g_starDrag.path = path;
        SetCapture(hList);
        return true;
    }
    case WM_MOUSEMOVE:
    {
        if (!g_starDrag.pressed) return false;
        if (!g_starDrag.dragging)
        {
            if (abs(pt.x - g_starDrag.start.x) < GetSystemMetrics(SM_CXDRAG) &&
                abs(pt.y - g_starDrag.start.y) < GetSystemMetrics(SM_CYDRAG)) return true;
            g_starDrag.dragging = true;
            KillTimer(GetParent(hList), kHoverTimerId);
            HideHoverPreview();
            if (g_starDrag.cat.empty()) ShowStarDropHints(hList, true);
            else MarkStarDropGroup(hList, StarGroupId(g_starDrag.cat)); // つかんでいるカテゴリー
        }
        // 上下の端ではスクロール
        RECT client;
        GetClientRect(hList, &client);
        const int edge = GetSystemMetrics(SM_CYMENU);
        if (pt.y < client.top + edge) SendMessageW(hList, LVM_SCROLL, 0, -edge / 2);
        else if (pt.y > client.bottom - edge) SendMessageW(hList, LVM_SCROLL, 0, edge / 2);
        if (!g_starDrag.cat.empty())
        {
            const int oldY = g_starDrag.lineY;
            FindStarCategoryDrop(hList, pt);
            if (g_starDrag.lineY != oldY) InvalidateRect(hList, nullptr, FALSE);
            SetCursor(LoadCursorW(nullptr, g_starDrag.lineY >= 0 ? IDC_ARROW : IDC_NO));
            return true;
        }
        const int target = StarGroupAt(hList, pt);
        if (target != g_starDrag.target)
        {
            g_starDrag.target = target;
            MarkStarDropGroup(hList, target);
        }
        SetCursor(LoadCursorW(nullptr, target >= 0 ? IDC_ARROW : IDC_NO));
        return true;
    }
    case WM_LBUTTONUP:
    {
        if (!g_starDrag.pressed) return false;
        const StarDrag d = g_starDrag;
        EndStarDrag(hList);
        if (!d.cat.empty())
        {
            // 見出し: 動かさずに離したら何もしない
            if (d.dragging && d.lineY >= 0 && StarsMoveCategory(d.cat, d.before)) OnStarsChanged();
            return true;
        }
        if (!d.dragging)
        {
            // 動かさずに離した: 普通のクリック（選ぶと開く）
            LVITEMW st = {};
            st.stateMask = st.state = LVIS_SELECTED | LVIS_FOCUSED;
            SendMessageW(hList, LVM_SETITEMSTATE, d.item, (LPARAM)&st);
            return true;
        }
        if (d.target >= 0)
        {
            const std::wstring cat = StarCategoryOfGroup(d.target);
            if (StarsHas(d.path) && StarsCategoryOf(d.path) != cat)
            {
                StarsMoveTo(d.path, cat);
                OnStarsChanged();
            }
        }
        return true;
    }
    case WM_CAPTURECHANGED:
        if (g_starDrag.pressed && (HWND)lParam != hList) EndStarDrag(hList);
        return false;
    }
    return false;
}

void BuildHistoryList()
{
    HWND hList = g_app.wnd.hwndHistoryList;
    if (!hList) return;

    ApplyListHeaderMode();
    SendMessageW(hList, WM_SETREDRAW, FALSE, 0);
    SendMessageW(hList, LVM_DELETEALLITEMS, 0, 0);
    g_historyRows.clear();
    g_starsMissingRows.clear();
    // グループ削除
    SendMessageW(hList, LVM_REMOVEALLGROUPS, 0, 0);

    if (GetTreeMode() == 3)
    {
        BuildStarsList(hList);
        FitHistoryColumns(hList);
        SelectOpenHistoryRow(hList, true);
        SendMessageW(hList, WM_SETREDRAW, TRUE, 0);
        InvalidateRect(hList, nullptr, TRUE);
        return;
    }
    SendMessageW(hList, LVM_ENABLEGROUPVIEW, TRUE, 0);

    // グループ作成
    struct { int id; const wchar_t* name; } groups[] = {
        { 0, I18nGet(L"group.today").c_str() }, { 1, I18nGet(L"group.yesterday").c_str() }, { 2, I18nGet(L"group.thisweek").c_str() }, { 3, I18nGet(L"group.lastweek").c_str() }, { 4, I18nGet(L"group.older").c_str() }
    };
    for (auto& g : groups)
    {
        LVGROUP lvg = {};
        lvg.cbSize = sizeof(lvg);
        lvg.mask = LVGF_HEADER | LVGF_GROUPID;
        lvg.pszHeader = (LPWSTR)g.name;
        lvg.iGroupId = g.id;
        SendMessageW(hList, LVM_INSERTGROUP, (WPARAM)-1, (LPARAM)&lvg);
    }

    auto& hist = HistoryGetAll();
    int idx = 0;
    for (auto& entry : hist)
    {
        // フィルター
        if (!g_historyFilterText.empty())
        {
            std::wstring lowerName = ToLowerW(entry.name);
            std::wstring lowerFilter = ToLowerW(g_historyFilterText);
            if (lowerName.find(lowerFilter) == std::wstring::npos) continue;
        }

        // 日付グループ
        std::wstring group = GetDateGroup(entry.accessTime);
        int groupId = (group == L"today") ? 0 : (group == L"yesterday") ? 1 :
                      (group == L"thisweek") ? 2 : (group == L"lastweek") ? 3 : 4;

        // アイコン
        int icon = GetFileIconIndex(entry.name, false);

        // 列0: ファイル名
        LVITEMW lvi = {};
        lvi.mask = LVIF_TEXT | LVIF_GROUPID | LVIF_IMAGE | LVIF_PARAM;
        lvi.iItem = idx;
        lvi.pszText = (LPWSTR)entry.name.c_str();
        lvi.iGroupId = groupId;
        lvi.iImage = icon;
        lvi.lParam = (LPARAM)g_historyRows.size();
        g_historyRows.push_back(entry.path);
        int insertedIdx = (int)SendMessageW(hList, LVM_INSERTITEMW, 0, (LPARAM)&lvi);

        // 列1: 時刻（挿入された実際のインデックスを使用）
        if (insertedIdx >= 0)
        {
            std::wstring timeStr = FormatAccessTime(entry.accessTime);
            LVITEMW lvi2 = {};
            lvi2.iSubItem = 1;
            lvi2.pszText = (LPWSTR)timeStr.c_str();
            SendMessageW(hList, LVM_SETITEMTEXTW, insertedIdx, (LPARAM)&lvi2);
        }
        idx++;
    }

    FitHistoryColumns(hList);
    SelectOpenHistoryRow(hList, true); // 作り直すと選択が消えるため
    if (IsHistoryPlace(ShelfViewPlace())) ShelfViewRefresh(); // 履歴を消した時、右の並びも合わせる

    SendMessageW(hList, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hList, nullptr, TRUE);
}

void RemoveHistoryRow(const std::wstring& path)
{
    HWND hList = g_app.wnd.hwndHistoryList;
    // 作り直すと先頭に戻るので、縦の位置（グループ表示ではピクセル）を控えて戻す
    const int oldPos = hList ? GetScrollPos(hList, SB_VERT) : 0;
    HistoryRemoveEntry(path);
    HistorySave();
    BuildHistoryList();
    if (hList)
    {
        const int dy = oldPos - GetScrollPos(hList, SB_VERT);
        if (dy) SendMessageW(hList, LVM_SCROLL, 0, dy);
    }
}


// 棚の本をファイル一覧の項目にする。サイズと日時は本棚のために裏で調べたもの（まだなら空で、調べ終わったら入れ直す）
static std::vector<FileItem> ShelfFileItems(const std::wstring& catId)
{
    std::vector<FileItem> items;
    for (auto& cat : BookshelfGetCategories())
    {
        if (cat.id != catId) continue;
        for (auto& item : cat.items)
        {
            const PathInfo info = GetPathInfo(item.path);
            FileItem fi;
            fi.name = item.name;
            fi.fullPath = item.path;
            fi.isDirectory = info.isDir;
            fi.fileSize = info.isDir ? 0 : info.size;
            fi.lastWriteTime = info.lastWrite;
            items.push_back(std::move(fi));
        }
        break;
    }
    return items;
}

// 本棚画面の階層を出す。catId が空なら棚の一覧（開いている本はそのまま裏に残す）。
// 棚なら、ビューアーを空にして、棚の本をファイル一覧と本棚画面（表紙の並び）に出す
void ShowShelfLevel(const std::wstring& catId, bool updateHistory)
{
    HWND hwnd = g_app.wnd.hwndMain;
    if (updateHistory) NavRecordPlace(L"SHELF:" + catId); // 本を開いた後に ← で戻れるように
    if (catId.empty())
    {
        UpdateAddressBar(I18nGet(L"ui.bookshelf").c_str());
        ExitMediaMode(); // 動画を出したままだと、棚の一覧がその下に隠れる
        ShelfViewOpen(hwnd, L"");
        LayoutChildren(hwnd);
        return;
    }
    ExitMediaMode();
    ViewerStopAnimation();
    g_app.viewer.bitmap.Reset();
    g_app.viewer.bitmap2.Reset();
    g_app.viewer.isSpreadActive = false;
    g_app.nav.currentPath.clear();
    ClearShownFile();
    g_app.nav.listIsFolder = false;
    g_app.nav.inArchiveMode = false;
    g_app.nav.currentArchive.clear();
    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);

    for (auto& cat : BookshelfGetCategories())
        if (cat.id == catId) { UpdateAddressBar(cat.name); break; }
    SetListItems(ShelfFileItems(catId), true);
    PopulateListView();
    ShelfViewOpen(hwnd, catId);
    LayoutChildren(hwnd);
}

// ★画面: 右に★の付いた物のサムネイルを並べる（開いている物は裏にそのまま残す。棚の一覧と同じ）
void ShowStarsScreen(bool updateHistory)
{
    HWND hwnd = g_app.wnd.hwndMain;
    if (updateHistory) NavRecordPlace(L"STARS:"); // 開いた後に ← で戻れるように
    ExitMediaMode(); // 動画を出したままだと、並びがその下に隠れる
    UpdateAddressBar(I18nGet(L"ui.stars").c_str());
    ShelfViewOpenStars(hwnd);
    LayoutChildren(hwnd);
}

void ShowHistoryScreen(bool updateHistory)
{
    HWND hwnd = g_app.wnd.hwndMain;
    if (updateHistory) NavRecordPlace(L"HISTORY:"); // 開いた後に ← で戻れるように
    ExitMediaMode(); // 動画を出したままだと、並びがその下に隠れる
    UpdateAddressBar(I18nGet(L"ui.history").c_str());
    ShelfViewOpenHistory(hwnd);
    LayoutChildren(hwnd);
}

// ★の一覧を出していれば作り直す（スクロールの位置は保つ）
static void RebuildStarsListKeepScroll()
{
    if (GetTreeMode() != 3) return;
    HWND hList = g_app.wnd.hwndHistoryList;
    const int oldPos = hList ? GetScrollPos(hList, SB_VERT) : 0; // グループ表示ではピクセル
    BuildHistoryList();
    if (!hList) return;
    const int dy = oldPos - GetScrollPos(hList, SB_VERT);
    if (dy) SendMessageW(hList, LVM_SCROLL, 0, dy);
}

// ★を付けた・外した後に、★のボタン・左の一覧・右の並びを合わせる
void OnStarsChanged()
{
    UpdateStarButton();
    RebuildStarsListKeepScroll();
    if (IsStarsPlace(ShelfViewPlace())) ShelfViewRefresh(); // ★の並びを出している時だけ（本棚画面には触らない）
}

static void HandleNotify(HWND hwnd, LPNMHDR pnm)
{
    // 履歴ListView選択変更
    if (pnm->hwndFrom == g_app.wnd.hwndHistoryList && pnm->code == LVN_ITEMCHANGED)
    {
        if (g_historySelecting) return; // 開いているものの選択を戻しただけ
        auto* pnmv = (LPNMLISTVIEW)pnm;
        if ((pnmv->uNewState & LVIS_SELECTED) && !(pnmv->uOldState & LVIS_SELECTED))
        {
            const std::wstring path = HistoryRowPath(pnmv->lParam); // 移動中に一覧が作り直されるため控える
            if (!path.empty()) NavigateTo(path);
        }
        return;
    }

    // ナビバー ツールチップ
    // ツールチップ共通ヘルパー: アクション名からショートカットキー文字列を取得
    auto TipWithKey = [](const std::wstring& label, const wchar_t* actionName) -> std::wstring {
        for (auto& kb : GetKeyBindings()) {
            if (kb.action == actionName && !kb.keys.empty()) {
                return label + L" (" + KeyBindingToString(kb) + L")";
            }
        }
        return label;
    };

    if ((pnm->hwndFrom == g_app.wnd.hwndNavBar || pnm->hwndFrom == g_app.wnd.hwndNavBarRight ||
         pnm->hwndFrom == g_app.wnd.hwndSideNav || pnm->hwndFrom == g_app.wnd.hwndSideNavRight)
        && pnm->code == TBN_GETINFOTIPW)
    {
        auto* tip = (LPNMTBGETINFOTIPW)pnm;
        std::wstring s;
        switch (tip->iItem)
        {
        case IDM_NAV_BACK:      s = TipWithKey(I18nGet(L"nav.back"), L"nav_back"); break;
        case IDM_NAV_FORWARD:   s = TipWithKey(I18nGet(L"nav.forward"), L"nav_forward"); break;
        case IDM_NAV_UP:        s = TipWithKey(I18nGet(L"nav.up"), L"nav_up"); break;
        case IDM_NAV_REFRESH:   s = TipWithKey(I18nGet(L"nav.refresh"), L"refresh"); break;
        case IDM_NAV_BOOKSHELF: s = TipWithKey(I18nGet(L"ui.bookshelf"), L"bookshelf"); break;
        case IDM_NAV_HISTORY:   s = TipWithKey(I18nGet(L"ui.history"), L"history"); break;
        case IDM_NAV_STARS:     s = TipWithKey(I18nGet(L"ui.stars"), L"stars"); break;
        case IDM_NAV_LIST:     s = TipWithKey(I18nGet(L"nav.list"), L"list_view"); break;
        case IDM_NAV_GRID:      s = TipWithKey(I18nGet(L"nav.grid"), L"grid_view"); break;
        case IDM_NAV_HOVER:     s = TipWithKey(I18nGet(L"nav.hover"), L"hover_preview"); break;
        case IDM_NAV_SETTINGS:  s = TipWithKey(I18nGet(L"ui.settings"), L"settings"); break;
        case IDM_NAV_HELP:      s = TipWithKey(I18nGet(L"ui.help"), L"help"); break;
        case IDM_NAV_TOGGLE_BARS: s = TipWithKey(I18nGet(L"nav.toggle_bars"), L"toggle_bars"); break;
        case IDM_NAV_TOGGLE_SIDEBAR: s = TipWithKey(I18nGet(L"nav.toggle_sidebar"), L"toggle_sidebar"); break;
        case IDM_NAV_SIMPLE_MODE: s = TipWithKey(I18nGet(L"menu.simple_mode"), L"simple_mode"); break;
        case IDM_NAV_SIMPLE_VIEWER_TB: s = TipWithKey(I18nGet(L"nav.simple_viewertb"), L"simple_viewer_toolbar"); break;
        }
        if (!s.empty() && tip->pszText && tip->cchTextMax > 0)
            wcsncpy_s(tip->pszText, tip->cchTextMax, s.c_str(), _TRUNCATE);
        return;
    }

    // 自動ページ送りのボタンの右クリック: 間隔を選ぶ
    if (pnm->hwndFrom == g_app.wnd.hwndViewerTbRight && pnm->code == NM_RCLICK
        && ((LPNMMOUSE)pnm)->dwItemSpec == IDM_VIEW_SLIDESHOW)
    {
        POINT pt;
        GetCursorPos(&pt);
        SlideshowShowIntervalMenu(pt);
        return;
    }

    // ビューアーツールバー ツールチップ
    if ((pnm->hwndFrom == g_app.wnd.hwndViewerTbLeft || pnm->hwndFrom == g_app.wnd.hwndViewerTbRight) && pnm->code == TBN_GETINFOTIPW)
    {
        auto* tip = (LPNMTBGETINFOTIPW)pnm;
        std::wstring s;
        switch (tip->iItem)
        {
        case IDM_VIEW_FIRST:      s = TipWithKey(I18nGet(L"kb.first_page"), L"first_page"); break;
        case IDM_VIEW_PREV:       s = TipWithKey(I18nGet(L"kb.prev_page"), L"prev_page"); break;
        case IDM_VIEW_NEXT:       s = TipWithKey(I18nGet(L"kb.next_page"), L"next_page"); break;
        case IDM_VIEW_LAST:       s = TipWithKey(I18nGet(L"kb.last_page"), L"last_page"); break;
        case IDM_VIEW_FIT_WINDOW: s = TipWithKey(I18nGet(L"kb.fit_window"), L"fit_window"); break;
        case IDM_VIEW_FIT_WIDTH:  s = TipWithKey(I18nGet(L"kb.fit_width"), L"fit_width"); break;
        case IDM_VIEW_FIT_HEIGHT: s = TipWithKey(I18nGet(L"kb.fit_height"), L"fit_height"); break;
        case IDM_VIEW_ORIGINAL:   s = TipWithKey(I18nGet(L"kb.original"), L"original_size"); break;
        case IDM_VIEW_ZOOMIN:     s = TipWithKey(I18nGet(L"kb.zoom_in"), L"zoom_in"); break;
        case IDM_VIEW_ZOOMOUT:    s = TipWithKey(I18nGet(L"kb.zoom_out"), L"zoom_out"); break;
        case IDM_VIEW_AUTO:       s = TipWithKey(I18nGet(L"kb.view_auto"), L"view_auto"); break;
        case IDM_VIEW_SINGLE:     s = TipWithKey(I18nGet(L"kb.view_single"), L"view_single"); break;
        case IDM_VIEW_SPREAD:     s = TipWithKey(I18nGet(L"kb.view_spread"), L"view_spread"); break;
        case IDM_VIEW_BINDING:    s = TipWithKey(I18nGet(L"kb.binding"), L"toggle_binding"); break;
        case IDM_VIEW_ROTATE_CW:  s = TipWithKey(I18nGet(L"kb.rotate"), L"rotate_cw"); break;
        case IDM_VIEW_KEEP_ZOOM:  s = TipWithKey(I18nGet(L"settings.keepzoom"), L"keep_zoom"); break;
        case IDM_VIEW_ENLARGE:    s = TipWithKey(I18nGet(L"settings.enlarge"), L"toggle_enlarge"); break;
        case IDM_VIEW_ARCHIVE_LIST: s = TipWithKey(I18nGet(L"settings.archivelist"), L"toggle_archive_list"); break;
        case IDM_VIEW_CLICK_ZONES: s = TipWithKey(I18nGet(L"settings.clickzones"), L"toggle_click_zones"); break;
        case IDM_VIEW_SLIDESHOW:  s = TipWithKey(I18nGet(L"kb.slideshow"), L"slideshow") + L" \u2014 " + I18nGet(L"slideshow.tip"); break;
        case IDM_VIEW_STAR:       s = TipWithKey(I18nGet(L"viewer.star"), L"star_toggle"); break;
        case IDM_VIEW_DETACH:     s = TipWithKey(I18nGet(IsViewerDetached() ? L"viewer.attach" : L"viewer.detach"), L"detach_viewer"); break;
        }
        if (!s.empty())
            wcsncpy_s(tip->pszText, tip->cchTextMax, s.c_str(), _TRUNCATE);
        return;
    }
    if (pnm->hwndFrom == g_app.wnd.hwndNavBar)
    {
        if (pnm->code == TBN_DROPDOWN)
        {
            auto pnmtb = (LPNMTOOLBARW)pnm;
            POINT pt; GetCursorPos(&pt);
            HMENU hMenu = CreatePopupMenu();

            if (pnmtb->iItem == IDM_NAV_BACK)
            {
                // 戻る履歴ドロップダウン
                auto& back = g_app.nav.historyBack;
                back.erase(std::remove_if(back.begin(), back.end(), [](const std::wstring& p) {
                    return NavPlaceGone(p); }), back.end()); // 消えた棚・フォルダ
                int count = std::min((int)back.size(), 20);
                for (int i = 0; i < count; i++)
                {
                    int idx = (int)back.size() - 1 - i;
                    const std::wstring name = NavPlaceName(back[idx]);
                    AppendMenuW(hMenu, MF_STRING, IDM_HIST_DROPDOWN_BACK + i, EscapeMenuText(name).c_str());
                }

                if (count > 0)
                {
                    UINT cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
                    if (cmd >= IDM_HIST_DROPDOWN_BACK && cmd < IDM_HIST_DROPDOWN_BACK + count)
                    {
                        int idx = (int)back.size() - 1 - (cmd - IDM_HIST_DROPDOWN_BACK);
                        std::wstring path = back[idx];
                        for (int j = (int)back.size() - 1; j > idx; j--)
                        {
                            g_app.nav.historyForward.push_back(back[j]);
                            back.pop_back();
                        }
                        if (const std::wstring here = NavHerePlace(); !here.empty())
                            g_app.nav.historyForward.push_back(here);
                        back.pop_back();
                        NavigateTo(path, { false, true });
                    }
                }
            }
            else if (pnmtb->iItem == IDM_NAV_FORWARD)
            {
                // 進む履歴ドロップダウン
                auto& fwd = g_app.nav.historyForward;
                fwd.erase(std::remove_if(fwd.begin(), fwd.end(), [](const std::wstring& p) {
                    return NavPlaceGone(p); }), fwd.end()); // 消えた棚・フォルダ
                int count = std::min((int)fwd.size(), 20);
                for (int i = 0; i < count; i++)
                {
                    int idx = (int)fwd.size() - 1 - i;
                    const std::wstring name = NavPlaceName(fwd[idx]);
                    AppendMenuW(hMenu, MF_STRING, IDM_HIST_DROPDOWN_FWD + i, EscapeMenuText(name).c_str());
                }

                if (count > 0)
                {
                    UINT cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
                    if (cmd >= IDM_HIST_DROPDOWN_FWD && cmd < IDM_HIST_DROPDOWN_FWD + count)
                    {
                        int idx = (int)fwd.size() - 1 - (cmd - IDM_HIST_DROPDOWN_FWD);
                        std::wstring path = fwd[idx];
                        if (const std::wstring here = NavHerePlace(); !here.empty())
                            g_app.nav.historyBack.push_back(here);
                        for (int j = (int)fwd.size() - 1; j > idx; j--)
                        {
                            g_app.nav.historyBack.push_back(fwd[j]);
                            fwd.pop_back();
                        }
                        fwd.pop_back();
                        NavigateTo(path, { false, true });
                    }
                }
            }
            DestroyMenu(hMenu);
            return;
        }
    }
    else if (pnm->hwndFrom == g_app.wnd.hwndTree)
    {
        if (pnm->code == TVN_ITEMEXPANDINGW)
        {
            auto pnmtv = (LPNMTREEVIEWW)pnm;
            if (pnmtv->action == TVE_EXPAND)
            {
                ExpandTreeNodeAsync(pnmtv->itemNew.hItem); // HDD・ネットワーク上なら裏で読む
                // 展開後、展開したアイテムが見えるようにする（スクロール位置は変えない）
            }
        }
        else if (pnm->code == TVN_SELCHANGEDW)
        {
            if (GetTreeMode() == 0) OnTreeSelectionForDeep(); // 深い絞り込みの案内（探す範囲）を選んだ行に合わせる
            if (!g_app.isRevealing)
            {
                auto pnmtv = (LPNMTREEVIEWW)pnm;
                std::wstring path = GetTreeItemPath(pnmtv->itemNew.hItem);

                // 本棚モード: CAT/ITEM タグ処理
                if (GetTreeMode() == 1 && !path.empty())
                {
                    if (path == L"BOOKSHELF_ROOT")
                    {
                        ShowShelfLevel(L""); // 棚の一覧
                    }
                    else if (path.size() > 4 && path.substr(0, 4) == L"CAT:")
                    {
                        ShowShelfLevel(path.substr(4));
                    }
                    else if (path.size() > 5 && path.substr(0, 5) == L"ITEM:")
                    {
                        std::wstring itemPath = path.substr(5);
                        NavigateTo(itemPath);
                    }
                    else
                    {
                        // ITEM:の子ノード（展開されたサブフォルダ/書庫）: 通常パスでナビゲート
                        NavigateTo(path);
                    }
                }
                // 通常モード: デバウンス
                else if (!path.empty())
                {
                    // お気に入り子ノード: ツリー展開を抑止（leeyez_kai準拠）
                    if (GetTreeMode() == 0 && IsFavoritesChild(pnmtv->itemNew.hItem))
                    {
                        NavigateTo(path, { true, false });
                    }
                    else
                    {
                        g_pendingTreePath = path;
                        SetTimer(g_app.wnd.hwndMain, kTreeNavTimer, 200, nullptr);
                    }
                }
            }
        }
        else if (pnm->code == NM_CLICK && GetTreeMode() == 0 && !ShelfViewIsOpen())
        {
            // 選んであるフォルダをもう一度押した時: そのフォルダの中身の並びに戻る。選択が変わらないので TVN_SELCHANGED は来ない
            POINT pt; GetCursorPos(&pt);
            ScreenToClient(g_app.wnd.hwndTree, &pt);
            TVHITTESTINFO ht = {}; ht.pt = pt;
            HTREEITEM hit = (HTREEITEM)SendMessageW(g_app.wnd.hwndTree, TVM_HITTEST, 0, (LPARAM)&ht);
            if (hit && (ht.flags & TVHT_ONITEM) && hit == TreeView_GetSelection(g_app.wnd.hwndTree))
            {
                const std::wstring tag = GetTreeItemPath(hit);
                // ツリーの項目はフォルダか書庫だけなので、ディスクに触らずに形で決める（止まった HDD を待たない）。
                // 無いフォルダは NavigateTo の側で何も起こらない
                const bool isPath = tag.size() >= 2 && (tag[1] == L':' || (tag[0] == L'\\' && tag[1] == L'\\'));
                if (isPath && !IsArchiveFile(tag))
                {
                    if (!g_app.nav.inArchiveMode && _wcsicmp(tag.c_str(), g_app.nav.currentFolder.c_str()) == 0)
                    {
                        ShelfViewOpenFolder(hwnd, tag);
                        // 見ていたファイルや、見つからなかったファイルの名前を残さない
                        ViewerClearMissing();
                        UpdateAddressBar(tag);
                        SetMainTitle(tag);
                    }
                    else
                        NavigateTo(tag);
                }
                else if (isPath)
                {
                    // 書庫: 開いていない（「見つかりません」の後など）なら開く。無ければ NavigateTo が知らせる。
                    // 開いている書庫は、消えた・動いた時だけ知らせる（有れば開き直さない。HDD・ネットワーク上は止まらないよう見ない）
                    const bool isOpen = g_app.nav.inArchiveMode && _wcsicmp(tag.c_str(), g_app.nav.currentArchive.c_str()) == 0;
                    if (!isOpen || (!IsSlowPath(tag) && GetFileAttributesW(tag.c_str()) == INVALID_FILE_ATTRIBUTES))
                        NavigateTo(tag);
                }
            }
        }
        else if (pnm->code == NM_CLICK && GetTreeMode() == 1 && !ShelfViewIsOpen())
        {
            // 選んである棚か「本棚」をもう一度押した時（本を開いている時）: 表紙の並びに戻る。選択が変わらないので TVN_SELCHANGED は来ない
            POINT pt; GetCursorPos(&pt);
            ScreenToClient(g_app.wnd.hwndTree, &pt);
            TVHITTESTINFO ht = {}; ht.pt = pt;
            HTREEITEM hit = (HTREEITEM)SendMessageW(g_app.wnd.hwndTree, TVM_HITTEST, 0, (LPARAM)&ht);
            if (hit && (ht.flags & TVHT_ONITEM) && hit == TreeView_GetSelection(g_app.wnd.hwndTree))
            {
                const std::wstring tag = GetTreeItemPath(hit);
                if (tag == L"BOOKSHELF_ROOT") ShowShelfLevel(L"");
                else if (tag.size() > 4 && tag.compare(0, 4, L"CAT:") == 0) ShowShelfLevel(tag.substr(4));
            }
        }
        else if (pnm->code == TVN_DELETEITEMW)
        {
            auto pnmtv = (LPNMTREEVIEWW)pnm;
            delete[] (wchar_t*)pnmtv->itemOld.lParam;
        }
        else if (pnm->code == NM_RCLICK)
        {
            // ツリー右クリック
            POINT pt; GetCursorPos(&pt);
            POINT clientPt = pt;
            ScreenToClient(g_app.wnd.hwndTree, &clientPt);
            TVHITTESTINFO ht = {}; ht.pt = clientPt;
            HTREEITEM hItem = (HTREEITEM)SendMessageW(g_app.wnd.hwndTree, TVM_HITTEST, 0, (LPARAM)&ht);
            g_treeRClickItem = hItem; // 右クリックしたアイテムを記憶
            if (hItem)
            {
                std::wstring treePath = GetTreeItemPath(hItem);
                // 本棚モード
                if (GetTreeMode() == 1 && treePath.size() > 5 && treePath.substr(0, 5) == L"ITEM:")
                {
                    treePath = treePath.substr(5);
                    ShowFileContextMenu(hwnd, treePath, pt, ShelfIdOfTreeItem(hItem));
                }
                else if (GetTreeMode() == 1 && treePath.size() > 4 && treePath.substr(0, 4) == L"CAT:")
                {
                    // カテゴリ右クリック: 本棚削除/名前変更メニュー
                    HMENU hMenu = CreatePopupMenu();
                    AppendMenuW(hMenu, MF_STRING, 1, I18nGet(L"ctx.deleteshelf").c_str());
                    AppendMenuW(hMenu, MF_STRING, 2, I18nGet(L"ui.renamethis").c_str());
                    UINT cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
                    DestroyMenu(hMenu);
                    if (cmd == 1)
                    {
                        const std::wstring catId = treePath.substr(4);
                        std::wstring name;
                        for (auto& cat : BookshelfGetCategories())
                            if (cat.id == catId) name = cat.name;
                        const std::wstring text = L"\"" + name + L"\"\n\n" + I18nGet(L"dlg.shelfdelete");
                        if (MessageBoxW(hwnd, text.c_str(), I18nGet(L"dlg.confirm").c_str(), MB_YESNO | MB_ICONQUESTION) == IDYES)
                        {
                            BookshelfRemoveCategory(catId);
                            ShowBookshelfTree();
                        }
                    }
                    else if (cmd == 2)
                    {
                        // インラインラベル編集を開始（右クリックしたノードを直接編集）
                        g_treeEditAllowed = true;
                        SendMessageW(g_app.wnd.hwndTree, TVM_EDITLABEL, 0, (LPARAM)g_treeRClickItem);
                    }
                }
                else if (GetTreeMode() == 1 && treePath == L"BOOKSHELF_ROOT")
                {
                    // ルートは何もしない
                }
                else if (!treePath.empty())
                {
                    ShowFileContextMenu(hwnd, treePath, pt, ShelfIdOfTreeItem(hItem));
                }
            }
        }
        else if (pnm->code == TVN_BEGINLABELEDITW)
        {
            // プログラムから明示的に開始した場合のみ許可（ダブルクリック/スロークリック編集を防止）
            if (!g_treeEditAllowed)
            {
                SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, TRUE); // 編集拒否
                return;
            }
            g_treeEditAllowed = false;
            auto pdi = (LPNMTVDISPINFOW)pnm;
            std::wstring tag = GetTreeItemPath(pdi->item.hItem);
            // 星の棚の名前は変えない（数を付けて出しているため）
            if (GetTreeMode() == 1 && tag.compare(0, 4, L"CAT:") == 0 && RatingOfShelfId(tag.substr(4)))
            {
                SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, TRUE);
                return;
            }
            // 本棚カテゴリ: 編集許可
            if (GetTreeMode() == 1 && tag.size() > 4 && tag.substr(0, 4) == L"CAT:")
            {
                SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, FALSE);
            }
            // 本棚ITEM:ノード: 実ファイル/フォルダのリネーム許可
            else if (GetTreeMode() == 1 && tag.size() > 5 && tag.substr(0, 5) == L"ITEM:")
            {
                std::wstring realPath = tag.substr(5);
                if (!PathIsRootW(realPath.c_str()))
                {
                    SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, FALSE);
                    HWND hEdit = (HWND)SendMessageW(g_app.wnd.hwndTree, TVM_GETEDITCONTROL, 0, 0);
                    if (hEdit)
                    {
                        std::wstring name = realPath;
                        auto sl = name.find_last_of(L'\\');
                        if (sl != std::wstring::npos) name = name.substr(sl + 1);
                        auto dot = name.find_last_of(L'.');
                        if (dot != std::wstring::npos)
                            PostMessageW(hEdit, EM_SETSEL, 0, (LPARAM)dot);
                    }
                }
                else
                    SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, TRUE);
            }
            // 通常ファイル/フォルダ: 特殊フォルダ・ドライブ以外は編集許可
            else if (!tag.empty() && !PathIsRootW(tag.c_str()) && tag != L"BOOKSHELF_ROOT"
                && !(tag.size() > 4 && tag.substr(0, 4) == L"CAT:"))
            {
                // 特殊フォルダチェック
                bool isSpecial = false;
                static const KNOWNFOLDERID specialFolders[] = {
                    FOLDERID_Desktop, FOLDERID_Downloads, FOLDERID_Documents,
                    FOLDERID_Pictures, FOLDERID_Videos, FOLDERID_Music
                };
                for (auto& fid : specialFolders)
                {
                    wchar_t* knownPath = nullptr;
                    if (SUCCEEDED(SHGetKnownFolderPath(fid, 0, nullptr, &knownPath)))
                    {
                        if (_wcsicmp(tag.c_str(), knownPath) == 0) isSpecial = true;
                        CoTaskMemFree(knownPath);
                        if (isSpecial) break;
                    }
                }
                SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, isSpecial ? TRUE : FALSE);
                if (!isSpecial)
                {
                    // 編集開始時に拡張子前まで選択
                    HWND hEdit = (HWND)SendMessageW(g_app.wnd.hwndTree, TVM_GETEDITCONTROL, 0, 0);
                    if (hEdit)
                    {
                        std::wstring name = tag;
                        auto sl = name.find_last_of(L'\\');
                        if (sl != std::wstring::npos) name = name.substr(sl + 1);
                        auto dot = name.find_last_of(L'.');
                        if (dot != std::wstring::npos)
                            PostMessageW(hEdit, EM_SETSEL, 0, (LPARAM)dot);
                    }
                }
            }
            else
            {
                SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, TRUE); // 編集拒否
            }
        }
        else if (pnm->code == TVN_ENDLABELEDITW)
        {
            auto pdi = (LPNMTVDISPINFOW)pnm;
            if (pdi->item.pszText && pdi->item.pszText[0] != L'\0')
            {
                std::wstring tag = GetTreeItemPath(pdi->item.hItem);
                // 本棚カテゴリのリネーム
                if (tag.size() > 4 && tag.substr(0, 4) == L"CAT:")
                {
                    std::wstring catId = tag.substr(4);
                    BookshelfRenameCategory(catId, pdi->item.pszText);
                    SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, TRUE);
                    if (GetTreeMode() == 1) ShowBookshelfTree();
                }
                // 本棚ITEM:ノードのリネーム（実ファイル/フォルダ）
                else if (tag.size() > 5 && tag.substr(0, 5) == L"ITEM:")
                {
                    std::wstring realPath = tag.substr(5);
                    std::wstring parentDir = realPath;
                    auto lastSlash = parentDir.find_last_of(L'\\');
                    if (lastSlash != std::wstring::npos)
                        parentDir = parentDir.substr(0, lastSlash + 1);
                    std::wstring newPath = parentDir + pdi->item.pszText;

                    // 書庫ファイルのロック解放
                    ArchiveSuspend suspend(IsArchiveFile(realPath));
                    if (IsShowingFile(realPath))
                    {
                        ViewerStopAnimation();
                        g_app.viewer.bitmap.Reset();
                        g_app.viewer.bitmap2.Reset();
                        ExitMediaMode();
                    }

                    const bool moved = MoveFileW(realPath.c_str(), newPath.c_str()) != FALSE;
                    suspend.Release();
                    if (moved)
                    {
                        // ツリーのlParamを新パスに更新
                        std::wstring newTag = L"ITEM:" + newPath;
                        wchar_t* newStr = new wchar_t[newTag.size() + 1];
                        wcscpy_s(newStr, newTag.size() + 1, newTag.c_str());
                        TVITEMW tvi = {};
                        tvi.mask = TVIF_PARAM;
                        tvi.hItem = pdi->item.hItem;
                        SendMessageW(g_app.wnd.hwndTree, TVM_GETITEMW, 0, (LPARAM)&tvi);
                        delete[] (wchar_t*)tvi.lParam;
                        tvi.lParam = (LPARAM)newStr;
                        SendMessageW(g_app.wnd.hwndTree, TVM_SETITEMW, 0, (LPARAM)&tvi);
                        // 本棚データも更新
                        OnPathRenamed(realPath, newPath);
                        SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, TRUE);
                        ReloadFolder(realPath, newPath);
                        if (GetTreeMode() == 1) ShowBookshelfTree();
                    }
                    else
                        SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, FALSE);
                }
                // 通常ファイル/フォルダのリネーム
                else if (!tag.empty() && !PathIsRootW(tag.c_str()))
                {
                    std::wstring parentDir = tag;
                    auto lastSlash = parentDir.find_last_of(L'\\');
                    if (lastSlash != std::wstring::npos)
                        parentDir = parentDir.substr(0, lastSlash + 1);
                    std::wstring newPath = parentDir + pdi->item.pszText;

                    // 書庫ファイルのロック解放
                    ArchiveSuspend suspend(IsArchiveFile(tag));
                    // 表示中のファイルのロック解放
                    if (IsShowingFile(tag))
                    {
                        ViewerStopAnimation();
                        g_app.viewer.bitmap.Reset();
                        g_app.viewer.bitmap2.Reset();
                        ExitMediaMode();
                    }

                    const bool moved = MoveFileW(tag.c_str(), newPath.c_str()) != FALSE;
                    suspend.Release();
                    if (moved)
                    {
                        // ツリーのlParamを新パスに更新
                        wchar_t* newStr = new wchar_t[newPath.size() + 1];
                        wcscpy_s(newStr, newPath.size() + 1, newPath.c_str());
                        TVITEMW tvi = {};
                        tvi.mask = TVIF_PARAM;
                        tvi.hItem = pdi->item.hItem;
                        SendMessageW(g_app.wnd.hwndTree, TVM_GETITEMW, 0, (LPARAM)&tvi);
                        delete[] (wchar_t*)tvi.lParam;
                        tvi.lParam = (LPARAM)newStr;
                        SendMessageW(g_app.wnd.hwndTree, TVM_SETITEMW, 0, (LPARAM)&tvi);

                        SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, TRUE);
                        OnPathRenamed(tag, newPath);
                        // ファイルリスト・ツリー更新
                        ReloadFolder(tag, newPath);
                        RefreshTree();
                    }
                    else
                    {
                        SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, FALSE);
                    }
                }
            }
        }
    }
    else if (pnm->hwndFrom == g_app.wnd.hwndList)
    {
        if (pnm->code == LVN_GETDISPINFOW)
        {
            // 仮想リスト: 要求されたアイテムのデータを返す
            auto* pdi = (NMLVDISPINFOW*)pnm;
            int idx = pdi->item.iItem;
            if (idx >= 0 && idx < (int)g_app.nav.fileItems.size())
            {
                auto& item = g_app.nav.fileItems[idx];

                if (pdi->item.mask & LVIF_TEXT)
                {
                    // スレッドローカル static バッファで文字列を返す
                    static std::wstring s_sizeBuf, s_typeBuf, s_dateBuf;
                    switch (pdi->item.iSubItem)
                    {
                    case 0: pdi->item.pszText = (LPWSTR)item.name.c_str(); break;
                    case 1:
                        s_sizeBuf = item.isDirectory ? L"" : FormatFileSize(item.fileSize);
                        pdi->item.pszText = (LPWSTR)s_sizeBuf.c_str();
                        break;
                    case 2:
                        s_typeBuf = GetFileType(item.name, item.isDirectory);
                        pdi->item.pszText = (LPWSTR)s_typeBuf.c_str();
                        break;
                    case 3:
                        s_dateBuf = FormatFileTime(item.lastWriteTime);
                        pdi->item.pszText = (LPWSTR)s_dateBuf.c_str();
                        break;
                    }
                }
                if (pdi->item.mask & LVIF_IMAGE)
                {
                    int thumbIdx = GetThumbnailIndex(idx);
                    if (thumbIdx >= 0)
                        pdi->item.iImage = thumbIdx; // グリッドモード: サムネイルImageListのインデックス
                    else
                        pdi->item.iImage = GetFileIconIndex(item.name, item.isDirectory); // リストモード: システムImageList
                }
            }
            return;
        }
        else if (pnm->code == LVN_ITEMCHANGED)
        {
            // シングルクリック（選択変更）→ 画像ならプレビュー表示
            if (g_app.suppressListNotify) return;

            auto pnmlv = (LPNMLISTVIEW)pnm;
            if ((pnmlv->uNewState & LVIS_SELECTED) && !(pnmlv->uOldState & LVIS_SELECTED))
            {
                int sel = pnmlv->iItem;
                if (sel >= 0 && sel < (int)g_app.nav.fileItems.size())
                {
                    auto& item = g_app.nav.fileItems[sel];
                    if (!item.isDirectory && (IsImageFile(item.name) || IsMediaFile(item.name)))
                    {
                        g_app.suppressListNotify = true;
                        for (int i = 0; i < (int)g_app.nav.viewableFiles.size(); i++)
                        {
                            if (_wcsicmp(g_app.nav.viewableFiles[i].c_str(), item.fullPath.c_str()) == 0)
                            {
                                GoToFile(i);
                                break;
                            }
                        }
                        g_app.suppressListNotify = false;
                    }
                }
            }
        }
        else if (pnm->code == NM_DBLCLK)
        {
            // ダブルクリック: フォルダ/書庫ならナビゲート
            int sel = (int)SendMessageW(g_app.wnd.hwndList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
            if (sel >= 0 && sel < (int)g_app.nav.fileItems.size())
            {
                auto& item = g_app.nav.fileItems[sel];
                if (item.isDirectory || IsArchiveFile(item.name))
                {
                    std::wstring navPath = item.fullPath;
                    NavigateTo(navPath);
                }
            }
        }
        else if (pnm->code == LVN_COLUMNCLICK)
        {
            auto pnmlv = (LPNMLISTVIEW)pnm;
            SortFileList(pnmlv->iSubItem);
        }
        // LVN_ENDLABELEDITW は LVS_OWNERDATA では不要（F2でダイアログ名前変更）
        else if (pnm->code == NM_RCLICK)
        {
            // ファイルリスト右クリック
            int sel = (int)SendMessageW(g_app.wnd.hwndList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
            if (sel >= 0 && sel < (int)g_app.nav.fileItems.size())
            {
                POINT pt; GetCursorPos(&pt);
                ShowFileContextMenu(hwnd, g_app.nav.fileItems[sel].fullPath, pt);
            }
        }
    }
}

void SetMainTitle(const std::wstring& path)
{
    std::wstring title = L"karikari - " + ArchivePathForDisplay(path);
    SetWindowTextW(g_app.wnd.hwndMain, title.c_str());
    ViewerDetachSyncTitle();
}

void ToggleFullscreen(HWND hwnd)
{
    // ビューアーを切り離している時は、その窓を全画面にする（メインの窓はそのまま。配置はメインの窓から行う）
    HWND main = g_app.wnd.hwndMain;
    if (IsViewerDetached()) hwnd = RightPaneParent();
    // 全画面に入る前にシンプルモード状態を記憶（表示の切り替えは下の LayoutChildren が行う）
    static bool s_wasSimpleMode = false;
    if (!g_app.isFullscreen && g_app.simpleMode && !IsViewerDetached())
    {
        s_wasSimpleMode = true;
        g_app.simpleMode = false;
    }

    if (!g_app.isFullscreen)
    {
        // 全画面へ
        g_app.savedStyle = GetWindowLongW(hwnd, GWL_STYLE);
        g_app.savedExStyle = GetWindowLongW(hwnd, GWL_EXSTYLE);
        GetWindowRect(hwnd, &g_app.savedRect);

        // モニター情報取得
        HMONITOR hMon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi = {}; mi.cbSize = sizeof(mi);
        GetMonitorInfoW(hMon, &mi);

        // 大きさを変えると WM_SIZE で配置されるので、先に状態を変えておく
        g_app.isFullscreen = true;
        LayoutChildren(main);
        SetWindowLongW(hwnd, GWL_STYLE, g_app.savedStyle & ~(WS_CAPTION | WS_THICKFRAME));
        SetWindowPos(hwnd, HWND_TOP,
                     mi.rcMonitor.left, mi.rcMonitor.top,
                     mi.rcMonitor.right - mi.rcMonitor.left,
                     mi.rcMonitor.bottom - mi.rcMonitor.top,
                     SWP_FRAMECHANGED);

    }
    else
    {
        // 全画面解除（先に状態を戻す。シンプルモードだった場合はそれも戻す）
        g_app.isFullscreen = false;
        if (s_wasSimpleMode) g_app.simpleMode = true;
        SetWindowLongW(hwnd, GWL_STYLE, g_app.savedStyle);
        SetWindowLongW(hwnd, GWL_EXSTYLE, g_app.savedExStyle);
        SetWindowPos(hwnd, nullptr,
                     g_app.savedRect.left, g_app.savedRect.top,
                     g_app.savedRect.right - g_app.savedRect.left,
                     g_app.savedRect.bottom - g_app.savedRect.top,
                     SWP_FRAMECHANGED | SWP_NOZORDER);

        s_wasSimpleMode = false;
    }
    LayoutChildren(main);
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        HINSTANCE hInst = ((LPCREATESTRUCT)lParam)->hInstance;

        CreateNavBar(hwnd, hInst);
        CreateNavBarRight(hwnd, hInst);
        CreateSideNavBar(hwnd, hInst);
        // 本棚・履歴・ホバーボタンをチェック可能に（モード中ハイライト）
        for (UINT cmd : { IDM_NAV_HOVER, IDM_NAV_BOOKSHELF, IDM_NAV_HISTORY, IDM_NAV_STARS })
        {
            TBBUTTONINFOW tbi = {};
            tbi.cbSize = sizeof(tbi);
            tbi.dwMask = TBIF_STYLE;
            SendMessageW(g_app.wnd.hwndNavBar, TB_GETBUTTONINFOW, cmd, (LPARAM)&tbi);
            tbi.fsStyle |= BTNS_CHECK;
            SendMessageW(g_app.wnd.hwndNavBar, TB_SETBUTTONINFOW, cmd, (LPARAM)&tbi);
        }
        CreateAddressBar(hwnd, hInst);
        CreateStatusBar(hwnd, hInst);

        // 「フォルダ」ラベル（TreeViewの上）
        g_app.wnd.hwndFolderLabel = CreateWindowExW(
            0, L"STATIC", I18nGet(L"ui.folder").c_str(),
            WS_CHILD | SS_CENTERIMAGE,
            0, 0, 100, 20,
            hwnd, nullptr, hInst, nullptr);
        {
            static HFONT hLabelFont = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            SendMessageW(g_app.wnd.hwndFolderLabel, WM_SETFONT, (WPARAM)hLabelFont, TRUE);
            ThemeAttachHeaderLabel(g_app.wnd.hwndFolderLabel);
        }

        // ツリーソートボタン（フォルダラベル右端に配置、ソート名表示）
        g_app.wnd.hwndTreeSortBtn = CreateWindowExW(
            0, L"BUTTON", L"",
            WS_CHILD | BS_PUSHBUTTON | BS_FLAT,
            0, 0, 80, 22,
            hwnd, (HMENU)(UINT_PTR)IDM_TREE_SORT, hInst, nullptr);
        if (g_uiFont)
            SendMessageW(g_app.wnd.hwndTreeSortBtn, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        // 本棚ツールバー（本棚モード時のみ表示: アイコン+ラベル+全削除+ソート）
        {
            static HFONT hShelfFont = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_app.wnd.hwndBookshelfToolbar = CreateWindowExW(0, L"STATIC", L"",
                WS_CHILD | SS_NOTIFY, 0, 0, 100, 28, hwnd, nullptr, hInst, nullptr);

            HWND hIcon = CreateWindowExW(0, L"STATIC", L"\uE82D",
                WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE, 4, 1, kHeaderIconRight - 4, 22, g_app.wnd.hwndBookshelfToolbar, nullptr, hInst, nullptr);
            static HFONT hIconFont = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, IconFontName());
            SendMessageW(hIcon, WM_SETFONT, (WPARAM)(hIconFont ? hIconFont : hShelfFont), TRUE);

            HWND hLabel = CreateWindowExW(0, L"STATIC", I18nGet(L"ui.bookshelf").c_str(),
                WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE, 26, 1, 40, 22, g_app.wnd.hwndBookshelfToolbar, nullptr, hInst, nullptr);
            g_shelfParts.icon = hIcon;
            g_shelfParts.label = hLabel;
            SendMessageW(hLabel, WM_SETFONT, (WPARAM)hShelfFont, TRUE);

            HWND hClear = CreateWindowExW(0, L"BUTTON", I18nGet(L"ui.clearall").c_str(),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 70, 3, 52, 22, g_app.wnd.hwndBookshelfToolbar,
                (HMENU)(UINT_PTR)IDM_BOOKSHELF_CLEAR, hInst, nullptr);
            g_shelfParts.clear = hClear;
            SendMessageW(hClear, WM_SETFONT, (WPARAM)hShelfFont, TRUE);

            g_app.wnd.hwndBookshelfSortBtn = CreateWindowExW(0, L"BUTTON", L"",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_FLAT, 0, 0, 80, 22, g_app.wnd.hwndBookshelfToolbar,
                (HMENU)(UINT_PTR)IDM_BOOKSHELF_SORT, hInst, nullptr);
            SendMessageW(g_app.wnd.hwndBookshelfSortBtn, WM_SETFONT, (WPARAM)(g_uiFont ? g_uiFont : hShelfFont), TRUE);

            // STATICの子ボタンのWM_COMMANDをメインウィンドウに転送
            SetWindowSubclass(g_app.wnd.hwndBookshelfToolbar, [](HWND h, UINT msg, WPARAM wp, LPARAM lp,
                UINT_PTR, DWORD_PTR) -> LRESULT {
                if (msg == WM_COMMAND)
                    return SendMessageW(GetParent(h), WM_COMMAND, wp, lp);
                if (ThemeIsDark() && (msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORBTN))
                    return ThemeCtlColor(msg, (HDC)wp);
                return DefSubclassProc(h, msg, wp, lp);
            }, 0, 0);
        }

        CreateTreeScrollButtons(hwnd, hInst);

        // サイドバー: TreeView + ListView
        g_app.wnd.hwndTree = CreateWindowExW(
            0, WC_TREEVIEWW, nullptr,
            WS_CHILD
            | TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT | TVS_SHOWSELALWAYS | TVS_EDITLABELS, // 横は入りきらない時だけスクロールバーを出す
            0, 0, 100, 100,
            hwnd, (HMENU)(UINT_PTR)IDC_TREEVIEW, hInst, nullptr);

        ThemeAttachScrollReserve(g_app.wnd.hwndTree); // スクロールバーが要らない時も帯を残す

        // TreeViewサブクラス: ショートカットキーを親に転送（ListViewサブクラスと同様）
        SetWindowSubclass(g_app.wnd.hwndTree, [](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
            UINT_PTR, DWORD_PTR) -> LRESULT {
            if (msg == WM_KEYDOWN)
            {
                switch (wParam)
                {
                case VK_LEFT: case VK_RIGHT:  // ページ送り → 親に転送
                case VK_HOME: case VK_END:    // 最初/最後 → 親に転送
                case VK_RETURN:               // 展開/折畳み → 親に転送
                case VK_F2: case VK_F5: case VK_F11: case VK_F1:
                case VK_DELETE: case VK_ESCAPE: case VK_SPACE:
                    SendMessageW(GetParent(hwnd), WM_KEYDOWN, wParam, lParam);
                    return 0;
                }
                // 英字キー（W, B, C等のショートカット）も転送
                if (wParam >= 'A' && wParam <= 'Z')
                {
                    SendMessageW(GetParent(hwnd), WM_KEYDOWN, wParam, lParam);
                    return 0;
                }
                if (wParam >= '0' && wParam <= '9')
                {
                    SendMessageW(GetParent(hwnd), WM_KEYDOWN, wParam, lParam);
                    return 0;
                }
                // VK_UP/VK_DOWN はTreeViewデフォルト動作（ツリーナビゲーション）に任せる
            }
            // WM_CHARのビープ音を抑制（Enter等の制御文字）
            if (msg == WM_CHAR && (wParam == L'\r' || wParam == L'\n' || wParam == L'\t' || wParam == L'\x1b'))
                return 0;
            // ホバープレビュー: ツリー上の書庫ファイルにマウスを乗せるとプレビュー
            if (msg == WM_MOUSEMOVE && g_app.hoverPreviewEnabled)
            {
                TVHITTESTINFO ht = {};
                ht.pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
                HTREEITEM hItem = (HTREEITEM)SendMessageW(hwnd, TVM_HITTEST, 0, (LPARAM)&ht);
                static HTREEITEM s_lastHoverItem = nullptr;
                if (hItem != s_lastHoverItem)
                {
                    s_lastHoverItem = hItem;
                    KillTimer(GetParent(hwnd), kHoverTimerId);
                    HideHoverPreview();
                    if (hItem && (ht.flags & TVHT_ONITEM))
                    {
                        std::wstring path = GetTreeItemPath(hItem);
                        // 本棚モードのITEM:タグからパスを抽出
                        if (path.size() > 5 && path.substr(0, 5) == L"ITEM:")
                            path = path.substr(5);
                        if (!path.empty() && IsArchiveFile(path))
                        {
                            g_hoverPath = path;
                            SetTimer(GetParent(hwnd), kHoverTimerId, kHoverDelayMs, nullptr);
                        }
                    }
                    TRACKMOUSEEVENT tme = {}; tme.cbSize = sizeof(tme);
                    tme.dwFlags = TME_LEAVE; tme.hwndTrack = hwnd;
                    TrackMouseEvent(&tme);
                }
            }
            if (msg == WM_MOUSELEAVE)
            {
                KillTimer(GetParent(hwnd), kHoverTimerId);
                HideHoverPreview();
            }
            // 長い名前の項目を選ぶと、ツリーは全体を見せようと勝手に横へずれる。横は自分でスクロールした時だけ動かす
            switch (msg)
            {
            case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: case WM_KEYDOWN:
            case TVM_SELECTITEM: case TVM_ENSUREVISIBLE: case TVM_EXPAND:
            {
                const int x = GetScrollPos(hwnd, SB_HORZ);
                const LRESULT result = DefSubclassProc(hwnd, msg, wParam, lParam);
                if (GetScrollPos(hwnd, SB_HORZ) != x)
                    SendMessageW(hwnd, WM_HSCROLL, MAKEWPARAM(SB_THUMBPOSITION, x), 0);
                return result;
            }
            }
            return DefSubclassProc(hwnd, msg, wParam, lParam);
        }, 0, 0);

        g_app.wnd.hwndList = CreateWindowExW(
            0, WC_LISTVIEWW, nullptr,
            WS_CHILD
            | LVS_REPORT | LVS_OWNERDATA | LVS_SHOWSELALWAYS,
            0, 0, 100, 100,
            hwnd, (HMENU)(UINT_PTR)IDC_LISTVIEW, hInst, nullptr);

        // Explorer テーマ適用（Windows Vista+ モダンスタイル）— ListViewのみ
        SetWindowTheme(g_app.wnd.hwndList, L"Explorer", nullptr);
        ThemeAttachScrollReserve(g_app.wnd.hwndList); // スクロールバーが要らない時も帯を残す

        // ListView フルロウ選択
        SendMessageW(g_app.wnd.hwndList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                     LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_HEADERDRAGDROP);

        // 背景色を薄い水色に設定（leeyez_kai準拠 #EBF4FF）
        SendMessageW(g_app.wnd.hwndList, LVM_SETBKCOLOR, 0, (LPARAM)ThemeListBackground());
        SendMessageW(g_app.wnd.hwndList, LVM_SETTEXTBKCOLOR, 0, (LPARAM)ThemeListBackground());

        // ListViewサブクラス: 上下キーを無効化（ページ送りは左右キーのみ）
        SetWindowSubclass(g_app.wnd.hwndList, [](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
            UINT_PTR, DWORD_PTR) -> LRESULT {
            if (msg == WM_KEYDOWN)
            {
                switch (wParam)
                {
                case VK_UP: case VK_DOWN:
                    // 上下キーはツリーにフォーカスを移す（ツリーの表示順で移動）
                    SetFocus(g_app.wnd.hwndTree);
                    return 0;
                case VK_LEFT: case VK_RIGHT:
                case VK_HOME: case VK_END:
                case VK_RETURN:
                case VK_F2: case VK_F5: case VK_F11: case VK_F1:
                case VK_DELETE: case VK_ESCAPE: case VK_SPACE:
                    SendMessageW(GetParent(hwnd), WM_KEYDOWN, wParam, lParam);
                    return 0;
                }
                if (wParam >= 'A' && wParam <= 'Z')
                { SendMessageW(GetParent(hwnd), WM_KEYDOWN, wParam, lParam); return 0; }
                if (wParam >= '0' && wParam <= '9')
                { SendMessageW(GetParent(hwnd), WM_KEYDOWN, wParam, lParam); return 0; }
            }
            // WM_CHARのビープ音を抑制（Enter等の制御文字）
            if (msg == WM_CHAR && (wParam == L'\r' || wParam == L'\n' || wParam == L'\t' || wParam == L'\x1b'))
                return 0;
            // ホバープレビュー: マウス移動でアイテム検出
            if (msg == WM_MOUSEMOVE && g_app.hoverPreviewEnabled)
            {
                LVHITTESTINFO ht = {};
                ht.pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
                int idx = (int)SendMessageW(hwnd, LVM_HITTEST, 0, (LPARAM)&ht);
                if (idx != g_hoverItemIndex)
                {
                    g_hoverItemIndex = idx;
                    KillTimer(GetParent(hwnd), kHoverTimerId);
                    HideHoverPreview();
                    if (idx >= 0 && idx < (int)g_app.nav.fileItems.size())
                    {
                        auto& item = g_app.nav.fileItems[idx];
                        if (IsImageFile(item.name) || IsArchiveFile(item.name))
                        {
                            g_hoverPath = item.fullPath;
                            SetTimer(GetParent(hwnd), kHoverTimerId, kHoverDelayMs, nullptr);
                        }
                    }
                    TRACKMOUSEEVENT tme = {}; tme.cbSize = sizeof(tme);
                    tme.dwFlags = TME_LEAVE; tme.hwndTrack = hwnd;
                    TrackMouseEvent(&tme);
                }
            }
            if (msg == WM_MOUSELEAVE)
            {
                g_hoverItemIndex = -1;
                KillTimer(GetParent(hwnd), kHoverTimerId);
                HideHoverPreview();
            }
            return DefSubclassProc(hwnd, msg, wParam, lParam);
        }, 0, 0);

        // フィルターボックス
        g_app.wnd.hwndFilterBox = CreateWindowExW(
            0, L"EDIT", L"",
            WS_CHILD | ES_AUTOHSCROLL, // 枠は ThemeAttachFilter が描く（WS_BORDER があると二重になる）
            0, 0, 100, 24,
            hwnd, nullptr, hInst, nullptr);
        {
            static HFONT hFilterFont = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            SendMessageW(g_app.wnd.hwndFilterBox, WM_SETFONT, (WPARAM)hFilterFont, TRUE);
            ThemeAttachFilter(g_app.wnd.hwndFilterBox);
            AttachEditMenu(g_app.wnd.hwndFilterBox); // 右クリックのメニューを 6 つの項目だけに
            SendMessageW(g_app.wnd.hwndFilterBox, EM_SETCUEBANNER, TRUE, (LPARAM)I18nGet(L"ui.filter").c_str());
        }
        // フィルター右横パッド（スクロールバー幅分の灰色背景）
        g_app.wnd.hwndFilterPad = CreateWindowExW(
            0, L"STATIC", L"",
            WS_CHILD,
            0, 0, 20, 24,
            hwnd, nullptr, hInst, nullptr);

        // ツリーのフィルター（ファイル一覧の欄と同じ作り）
        g_app.wnd.hwndTreeFilter = CreateWindowExW(
            0, L"EDIT", L"",
            WS_CHILD | ES_AUTOHSCROLL,
            0, 0, 100, 24,
            hwnd, nullptr, hInst, nullptr);
        SendMessageW(g_app.wnd.hwndTreeFilter, WM_SETFONT, SendMessageW(g_app.wnd.hwndFilterBox, WM_GETFONT, 0, 0), TRUE);
        ThemeAttachFilter(g_app.wnd.hwndTreeFilter);
        AttachEditMenu(g_app.wnd.hwndTreeFilter);
        SendMessageW(g_app.wnd.hwndTreeFilter, EM_SETCUEBANNER, TRUE, (LPARAM)I18nGet(L"ui.filter").c_str());
        // 深い絞り込み（検索ボタン）の間は、Enter で探し、Esc で止める
        SetWindowSubclass(g_app.wnd.hwndTreeFilter, TreeFilterKeyProc, 0x5444, 0);
        // 欄は見出しの行（フォルダの文字・本棚の見出し）の上に重ねる。見出しが欄を塗りつぶさないように、
        // 欄を前面に出し、見出しは重なった兄弟を避けて描くようにする
        SetWindowPos(g_app.wnd.hwndTreeFilter, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        // 深い絞り込みのトグルも見出しの上に重なるので、同じく前面に出す（出さないと見出しが描き直された時に塗りつぶされて消える）
        if (g_app.wnd.hwndTreeDeepBtn)
            SetWindowPos(g_app.wnd.hwndTreeDeepBtn, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        for (HWND h : { g_app.wnd.hwndFolderLabel, g_app.wnd.hwndBookshelfToolbar })
            if (h) SetWindowLongPtrW(h, GWL_STYLE, GetWindowLongPtrW(h, GWL_STYLE) | WS_CLIPSIBLINGS);

        // ListViewカラム
        LVCOLUMNW lvc = {};
        lvc.mask = LVCF_TEXT | LVCF_WIDTH;
        lvc.cx = 200;
        lvc.pszText = (LPWSTR)I18nGet(L"list.name").c_str();
        SendMessageW(g_app.wnd.hwndList, LVM_INSERTCOLUMNW, 0, (LPARAM)&lvc);
        lvc.cx = 80;
        lvc.pszText = (LPWSTR)I18nGet(L"list.size").c_str();
        SendMessageW(g_app.wnd.hwndList, LVM_INSERTCOLUMNW, 1, (LPARAM)&lvc);
        lvc.cx = 90;
        lvc.pszText = (LPWSTR)I18nGet(L"list.type").c_str();
        SendMessageW(g_app.wnd.hwndList, LVM_INSERTCOLUMNW, 2, (LPARAM)&lvc);
        lvc.cx = 130;
        lvc.pszText = (LPWSTR)I18nGet(L"list.date").c_str();
        SendMessageW(g_app.wnd.hwndList, LVM_INSERTCOLUMNW, 3, (LPARAM)&lvc);

        // 保存された列順序・幅を復元
        {
            AppSettings colSettings;
            if (LoadSettings(colSettings))
            {
                if (colSettings.columnOrder.size() == 4)
                    ListView_SetColumnOrderArray(g_app.wnd.hwndList, 4, colSettings.columnOrder.data());
                if (colSettings.columnWidths.size() == 4)
                    for (int i = 0; i < 4; i++)
                        ListView_SetColumnWidth(g_app.wnd.hwndList, i, colSettings.columnWidths[i]);
            }
        }

        // 履歴ツールバー（初期非表示）
        {
            static HFONT hHistFont = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_app.wnd.hwndHistoryToolbar = CreateWindowExW(0, L"STATIC", L"",
                WS_CHILD | SS_NOTIFY, 0, 0, 100, 28, hwnd, nullptr, hInst, nullptr);

            HWND hIcon = CreateWindowExW(0, L"STATIC", L"\uE81C",
                WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE, 4, 1, kHeaderIconRight - 4, 22, g_app.wnd.hwndHistoryToolbar, nullptr, hInst, nullptr);
            static HFONT hIconFont = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, IconFontName());
            SendMessageW(hIcon, WM_SETFONT, (WPARAM)(hIconFont ? hIconFont : hHistFont), TRUE);

            HWND hLabel = CreateWindowExW(0, L"STATIC", I18nGet(L"ui.history").c_str(),
                WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE, 26, 1, 40, 22, g_app.wnd.hwndHistoryToolbar, nullptr, hInst, nullptr);
            g_histParts.icon = hIcon;
            g_histParts.label = hLabel;
            SendMessageW(hLabel, WM_SETFONT, (WPARAM)hHistFont, TRUE);

            HWND hClear = CreateWindowExW(0, L"BUTTON", I18nGet(L"ui.clearall").c_str(),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 70, 3, 52, 22, g_app.wnd.hwndHistoryToolbar, (HMENU)1500, hInst, nullptr);
            g_histParts.clear = hClear;
            SendMessageW(hClear, WM_SETFONT, (WPARAM)hHistFont, TRUE);

            // ファイル一覧のフィルター欄と同じ作り（平らな枠、文字は上下の中央、右端に ×）
            g_app.wnd.hwndHistoryFilter = CreateWindowExW(0, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 128, 1, 100, 22, g_app.wnd.hwndHistoryToolbar, nullptr, hInst, nullptr);
            SendMessageW(g_app.wnd.hwndHistoryFilter, WM_SETFONT, (WPARAM)hHistFont, TRUE);
            ThemeAttachFilter(g_app.wnd.hwndHistoryFilter);
            AttachEditMenu(g_app.wnd.hwndHistoryFilter);
            SendMessageW(g_app.wnd.hwndHistoryFilter, EM_SETCUEBANNER, TRUE, (LPARAM)I18nGet(L"ui.filter").c_str());

            // STATICの子コントロールのWM_COMMANDをメインウィンドウに転送
            SetWindowSubclass(g_app.wnd.hwndHistoryToolbar, [](HWND h, UINT msg, WPARAM wp, LPARAM lp,
                UINT_PTR, DWORD_PTR) -> LRESULT {
                if (msg == WM_COMMAND)
                    return SendMessageW(GetParent(h), WM_COMMAND, wp, lp);
                if (ThemeIsDark() && (msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORBTN))
                    return ThemeCtlColor(msg, (HDC)wp);
                return DefSubclassProc(h, msg, wp, lp);
            }, 0, 0);
        }

        // 履歴ListView（初期非表示）
        g_app.wnd.hwndHistoryList = CreateWindowExW(0, WC_LISTVIEWW, L"",
            WS_CHILD | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOCOLUMNHEADER,
            0, 0, 100, 100, hwnd, nullptr, hInst, nullptr);
        {
            SendMessageW(g_app.wnd.hwndHistoryList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
            // 背景色
            SendMessageW(g_app.wnd.hwndHistoryList, LVM_SETBKCOLOR, 0, (LPARAM)ThemeListBackground());
            SendMessageW(g_app.wnd.hwndHistoryList, LVM_SETTEXTBKCOLOR, 0, (LPARAM)ThemeListBackground());
            // 2列（ヘッダ非表示）: 名前（左寄せ） + 時刻（右寄せ）
            LVCOLUMNW lvc = {};
            lvc.mask = LVCF_WIDTH | LVCF_FMT;
            lvc.fmt = LVCFMT_LEFT;
            lvc.cx = 300;
            SendMessageW(g_app.wnd.hwndHistoryList, LVM_INSERTCOLUMNW, 0, (LPARAM)&lvc);
            lvc.fmt = LVCFMT_RIGHT;
            lvc.cx = 60;
            SendMessageW(g_app.wnd.hwndHistoryList, LVM_INSERTCOLUMNW, 1, (LPARAM)&lvc);
            // グループ有効化
            SendMessageW(g_app.wnd.hwndHistoryList, LVM_ENABLEGROUPVIEW, TRUE, 0);
            // スクロールバーが要らない時も帯を残す。中身の幅が有無で変わらないので、時刻の列が隠れない
            ThemeAttachScrollReserve(g_app.wnd.hwndHistoryList);
            // システムイメージリスト
            SHFILEINFOW sfi = {};
            HIMAGELIST hSysImg = (HIMAGELIST)SHGetFileInfoW(L"C:\\", 0, &sfi, sizeof(sfi), SHGFI_SYSICONINDEX | SHGFI_SMALLICON);
            if (hSysImg) SendMessageW(g_app.wnd.hwndHistoryList, LVM_SETIMAGELIST, LVSIL_SMALL, (LPARAM)hSysImg);

            // 履歴リストにホバープレビュー用サブクラス
            SetWindowSubclass(g_app.wnd.hwndHistoryList, [](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
                UINT_PTR, DWORD_PTR) -> LRESULT {
                // キー入力を親に転送（ページ送り等のショートカット用）
                if (msg == WM_KEYDOWN)
                {
                    switch (wParam)
                    {
                    case VK_LEFT: case VK_RIGHT:
                    case VK_HOME: case VK_END:
                    case VK_RETURN:
                    case VK_F2: case VK_F5: case VK_F11: case VK_F1:
                    case VK_DELETE: case VK_ESCAPE: case VK_SPACE:
                        SendMessageW(GetParent(hwnd), WM_KEYDOWN, wParam, lParam);
                        return 0;
                    }
                    if (wParam >= 'A' && wParam <= 'Z')
                    { SendMessageW(GetParent(hwnd), WM_KEYDOWN, wParam, lParam); return 0; }
                    if (wParam >= '0' && wParam <= '9')
                    { SendMessageW(GetParent(hwnd), WM_KEYDOWN, wParam, lParam); return 0; }
                }
                if (msg == WM_CHAR && (wParam == L'\r' || wParam == L'\n' || wParam == L'\t' || wParam == L'\x1b'))
                    return 0;
                // ★の一覧: 行をドラッグして別のカテゴリーへ移す・見出しをドラッグしてカテゴリーを並べ替える
                if (HandleStarDragMessage(hwnd, msg, lParam)) return 0;
                if (msg == WM_PAINT)
                {
                    const LRESULT painted = DefSubclassProc(hwnd, msg, wParam, lParam);
                    PaintStarDropLine(hwnd);
                    return painted;
                }
                // 右クリック: 標準の動きだと行が選ばれ、選択＝開くなので開いてしまう。選択は変えずにメニューだけ出す
                if (msg == WM_RBUTTONDOWN || msg == WM_RBUTTONDBLCLK)
                {
                    LVHITTESTINFO ht = {};
                    ht.pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                    const int idx = (int)SendMessageW(hwnd, LVM_HITTEST, 0, (LPARAM)&ht);
                    if (idx >= 0)
                    {
                        LVITEMW lvi = {};
                        lvi.iItem = idx; lvi.mask = LVIF_PARAM;
                        SendMessageW(hwnd, LVM_GETITEMW, 0, (LPARAM)&lvi);
                        const std::wstring path = HistoryRowPath(lvi.lParam);
                        if (!path.empty())
                        {
                            KillTimer(GetParent(hwnd), kHoverTimerId);
                            HideHoverPreview();
                            POINT pt = ht.pt;
                            ClientToScreen(hwnd, &pt);
                            // メニューを出している間、どの行かわかるように目印を付ける（選ぶと開くので選ばない）。
                            // 開いている行の選択の色と紛れないよう、その間は選択を外しておく
                            const int sel = (int)SendMessageW(hwnd, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
                            if (sel >= 0 && sel != idx) SetHistoryRowSelected(hwnd, sel, false);
                            LVITEMW mark = {};
                            mark.stateMask = mark.state = LVIS_DROPHILITED;
                            SendMessageW(hwnd, LVM_SETITEMSTATE, idx, (LPARAM)&mark);
                            UpdateWindow(hwnd);
                            ShowFileContextMenu(GetParent(hwnd), path, pt, L"", true);
                            mark.state = 0; // 削除で作り直していても、全部の行から外す
                            SendMessageW(hwnd, LVM_SETITEMSTATE, (WPARAM)-1, (LPARAM)&mark);
                            // 選択を戻す（削除で作り直した時は戻してあるので何もしない）。スクロールはしない
                            if (SendMessageW(hwnd, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED) < 0)
                                SelectOpenHistoryRow(hwnd, false);
                        }
                        else if (GetTreeMode() == 3)
                        {
                            // 空のカテゴリーの仮の行: そのカテゴリーの見出しと同じメニュー
                            lvi.mask = LVIF_GROUPID;
                            SendMessageW(hwnd, LVM_GETITEMW, 0, (LPARAM)&lvi);
                            POINT pt = ht.pt;
                            ClientToScreen(hwnd, &pt);
                            ShowStarCategoryMenu(GetParent(hwnd), StarCategoryOfGroup(lvi.iGroupId), pt);
                        }
                    }
                    else if (GetTreeMode() == 3)
                    {
                        // ★の一覧の見出し・空き: 新しいカテゴリー。カテゴリーの見出しなら名前の変更・削除も
                        const std::wstring catId = StarHeaderAt(hwnd, ht.pt);
                        POINT pt = ht.pt;
                        ClientToScreen(hwnd, &pt);
                        KillTimer(GetParent(hwnd), kHoverTimerId);
                        HideHoverPreview();
                        ShowStarCategoryMenu(GetParent(hwnd), catId, pt);
                    }
                    return 0;
                }
                if (msg == WM_RBUTTONUP) return 0; // 対の WM_CONTEXTMENU を出さない
                if (msg == WM_MOUSEMOVE && g_app.hoverPreviewEnabled)
                {
                    LVHITTESTINFO ht = {};
                    ht.pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
                    int idx = (int)SendMessageW(hwnd, LVM_HITTEST, 0, (LPARAM)&ht);
                    static int s_lastHistHoverIdx = -1;
                    if (idx != s_lastHistHoverIdx)
                    {
                        s_lastHistHoverIdx = idx;
                        KillTimer(GetParent(hwnd), kHoverTimerId);
                        HideHoverPreview();
                        if (idx >= 0)
                        {
                            LVITEMW lvi = {};
                            lvi.iItem = idx; lvi.mask = LVIF_PARAM;
                            std::wstring path;
                            if (SendMessageW(hwnd, LVM_GETITEMW, 0, (LPARAM)&lvi)) path = HistoryRowPath(lvi.lParam);
                            if (!path.empty())
                            {
                                g_hoverPath = path;
                                SetTimer(GetParent(hwnd), kHoverTimerId, kHoverDelayMs, nullptr);
                            }
                        }
                        TRACKMOUSEEVENT tme = {}; tme.cbSize = sizeof(tme);
                        tme.dwFlags = TME_LEAVE; tme.hwndTrack = hwnd;
                        TrackMouseEvent(&tme);
                    }
                }
                if (msg == WM_MOUSELEAVE)
                {
                    KillTimer(GetParent(hwnd), kHoverTimerId);
                    HideHoverPreview();
                }
                return DefSubclassProc(hwnd, msg, wParam, lParam);
            }, 0, 0);
        }

        // スプリッター
        g_app.wnd.hwndMainSplitter = CreateSplitter(hwnd, hInst, true, IDC_MAIN_SPLITTER);
        g_app.wnd.hwndSidebarSplitter = CreateSplitter(hwnd, hInst, false, IDC_SIDEBAR_SPLITTER);

        // ビューアーツールバー + ビューアー
        CreateViewerToolbars(hwnd, hInst);
        CreateViewer(hwnd, hInst);

        // メディアプレーヤー（初期非表示）
        // MediaPlayer は遅延初期化（MediaPlay 初回呼び出し時に作成）

        // フォント・サムネイル・プレビューサイズを設定値で初期化
        {
            AppSettings initSettings;
            LoadSettings(initSettings);
            ApplyFontSize(initSettings.fontSize);
            ApplyThumbnailSize(initSettings.thumbnailSize);
            ApplyPreviewSize(initSettings.previewSize);
        }

        InitListView();
        // ツリーソート設定 + ビューアー設定を復元
        {
            AppSettings s;
            LoadSettings(s);
            TreeSortMode mode = SortByName;
            if (s.treeSortMode == L"Date") mode = SortByDate;
            else if (s.treeSortMode == L"Size") mode = SortBySize;
            else if (s.treeSortMode == L"Type") mode = SortByType;
            SetTreeSortMode(mode, s.treeSortDescending);
            UpdateSortButtonLabels();

            g_app.viewer.viewMode = s.viewMode;
            g_app.viewer.isRTL = s.isRTL;
            ApplyPageButtonOrder(s.reversePageButtons);
            if (s.scaleMode >= 0 && s.scaleMode <= 3)
                g_app.viewer.scaleMode = (ScaleMode)s.scaleMode;
        }
        AttachRedrawGuard(g_app.wnd.hwndTree);
        AttachRedrawGuard(g_app.wnd.hwndList);
        AttachRedrawGuard(g_app.wnd.hwndHistoryList);
        InitFolderTree();
        if (ThemeIsDark()) // ライトは何もしない（標準のまま）
        {
            ThemeApplyTitleBar(hwnd);
            ApplyThemeToChildren();
        }
        LayoutChildren(hwnd);

        return 0;
    }

    case WM_ERASEBKGND:
    {
        LRESULT r = 1;
        if (ThemeIsDark())
        {
            RECT rc;
            GetClientRect(hwnd, &rc);
            FillRect((HDC)wParam, &rc, ThemeBrush(ThemeRole::Bar));
        }
        else
            r = DefWindowProcW(hwnd, msg, wParam, lParam);
        if (!IsRectEmpty(&g_topLine)) FillRect((HDC)wParam, &g_topLine, ThemeBrush(ThemeRole::Border)); // ナビバーの下の境界線
        return r;
    }

    case WM_SETTINGCHANGE: // ハイコントラストの切り替え
        if (ThemeRefresh()) ApplyThemeToMainWindow();
        break;

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORBTN:
        if (ThemeIsDark()) return ThemeCtlColor(msg, (HDC)wParam);
        break;

    case WM_SIZE:
        LayoutChildren(hwnd);
        return 0;

    case WM_KEYDOWN:
        HandleKeyDown(hwnd, wParam);
        return 0;

    case WM_APPCOMMAND:
        if (HandleAppCommand(hwnd, lParam)) return TRUE;
        break; // 未割り当ては OS に渡す（音量など）

    case WM_INPUT_DBLCLICK:
        HandleDoubleClick();
        return 0;

    case WM_CHAR:
        // メインウィンドウでの未処理WM_CHARのビープ音を抑制
        return 0;

    case WM_CTLCOLORSTATIC:
    {
        HWND hCtrl = (HWND)lParam;
        if (ThemeIsDark())
        {
            // スクロールバーの上の空き（フィルターの右横・ツリーの見出しの右端）は、下のスクロールバーとつなげる
            if (hCtrl == g_app.wnd.hwndFilterPad || hCtrl == g_app.wnd.hwndTreeHeaderPad)
                return (LRESULT)ThemeScrollTrackBrush();
            return ThemeCtlColor(msg, (HDC)wParam);
        }
        // フォルダラベル、本棚・履歴の見出し、フィルターパッドはデフォルト（灰色）
        if (hCtrl == g_app.wnd.hwndFolderLabel ||
            hCtrl == g_app.wnd.hwndTreeHeaderPad ||
            hCtrl == g_app.wnd.hwndFilterPad ||
            hCtrl == g_app.wnd.hwndBookshelfToolbar ||
            hCtrl == g_app.wnd.hwndHistoryToolbar ||
            (g_app.wnd.hwndBookshelfToolbar && GetParent(hCtrl) == g_app.wnd.hwndBookshelfToolbar))
            break;
        // その他のSTATIC（アドレスバー等）は白背景
        {
            HDC hdc = (HDC)wParam;
            SetBkColor(hdc, GetSysColor(COLOR_WINDOW));
            SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));
            static HBRUSH hWhiteBrush = CreateSolidBrush(GetSysColor(COLOR_WINDOW));
            return (LRESULT)hWhiteBrush;
        }
    }

    case WM_COMMAND:
        // フィルターボックスのテキスト変更
        if (HIWORD(wParam) == EN_CHANGE && (HWND)lParam == g_app.wnd.hwndFilterBox)
        {
            wchar_t buf[256] = {};
            GetWindowTextW(g_app.wnd.hwndFilterBox, buf, 255);
            SetFileListFilter(buf);
            return 0;
        }
        // ツリーのフィルター: 打ち終わるのを少し待ってから絞り込む
        if (HIWORD(wParam) == EN_CHANGE && (HWND)lParam == g_app.wnd.hwndTreeFilter)
        {
            SetTimer(hwnd, kTreeFilterTimer, 250, nullptr);
            return 0;
        }
        // 履歴フィルター
        if (HIWORD(wParam) == EN_CHANGE && (HWND)lParam == g_app.wnd.hwndHistoryFilter)
        {
            wchar_t buf[256] = {};
            GetWindowTextW(g_app.wnd.hwndHistoryFilter, buf, 255);
            (GetTreeMode() == 3 ? g_starsFilterText : g_historyFilterText) = buf;
            BuildHistoryList();
            return 0;
        }
        // 履歴「全削除」ボタン（★の一覧では★を全部外す）
        if (LOWORD(wParam) == 1500 && GetTreeMode() == 3)
        {
            if (!StarsGetAll().empty() &&
                MessageBoxW(hwnd, I18nGet(L"dlg.starsclear").c_str(), I18nGet(L"dlg.confirm").c_str(), MB_YESNO | MB_ICONQUESTION) == IDYES)
            {
                StarsClear();
                OnStarsChanged();
            }
            return 0;
        }
        if (LOWORD(wParam) == 1500)
        {
            if (MessageBoxW(hwnd, I18nGet(L"dlg.historyclear").c_str(), I18nGet(L"dlg.confirm").c_str(), MB_YESNO | MB_ICONQUESTION) == IDYES)
            {
                HistoryClear();
                BuildHistoryList();
            }
            return 0;
        }
        HandleCommand(hwnd, LOWORD(wParam));
        return 0;

    case WM_NOTIFY:
    {
        LPNMHDR pnm = (LPNMHDR)lParam;
        if (LRESULT r = 0; ShelfViewNotify(pnm, r)) return r;
        // 本棚モードの一番上の「本棚」は、いつも開いたまま
        if (pnm->hwndFrom == g_app.wnd.hwndTree && pnm->code == TVN_ITEMEXPANDINGW && GetTreeMode() == 1)
        {
            auto pnmtv = (LPNMTREEVIEWW)pnm;
            if ((pnmtv->action & 0xF) != TVE_EXPAND && GetTreeItemPath(pnmtv->itemNew.hItem) == L"BOOKSHELF_ROOT") return TRUE;
        }
        // ★の一覧の空のカテゴリーの仮の行（ここへドラッグ）と、見つからない★は薄い字
        if (pnm->code == NM_CUSTOMDRAW && pnm->hwndFrom == g_app.wnd.hwndHistoryList && GetTreeMode() == 3)
        {
            auto* cd = (NMLVCUSTOMDRAW*)pnm;
            if (cd->dwItemType != LVCDI_GROUP)
            {
                if (cd->nmcd.dwDrawStage == CDDS_PREPAINT && !ThemeIsDark()) return CDRF_NOTIFYITEMDRAW;
                if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT &&
                    (HistoryRowPath(cd->nmcd.lItemlParam).empty() || g_starsMissingRows.count(cd->nmcd.lItemlParam)) &&
                    // 選んだ行・目印の行は選択の色のまま（ダークの選択の色付けは ThemeListDraw）
                    !(ListView_GetItemState(pnm->hwndFrom, cd->nmcd.dwItemSpec, LVIS_SELECTED | LVIS_DROPHILITED) & (LVIS_SELECTED | LVIS_DROPHILITED)))
                {
                    cd->clrText = ThemeIsDark() ? ThemeColor(ThemeRole::DimText) : GetSysColor(COLOR_GRAYTEXT);
                    return CDRF_NEWFONT;
                }
            }
        }
        if (ThemeIsDark() && pnm->code == NM_CUSTOMDRAW)
        {
            if (pnm->hwndFrom == g_app.wnd.hwndTree) return ThemeTreeDraw((NMTVCUSTOMDRAW*)pnm);
            if (pnm->hwndFrom == g_app.wnd.hwndList || pnm->hwndFrom == g_app.wnd.hwndHistoryList)
                return ThemeListDraw((NMLVCUSTOMDRAW*)pnm);
        }
        if (ThemeIsDark() && pnm->code == NM_CUSTOMDRAW &&
            (pnm->hwndFrom == g_app.wnd.hwndNavBar || pnm->hwndFrom == g_app.wnd.hwndNavBarRight ||
             pnm->hwndFrom == g_app.wnd.hwndViewerTbLeft || pnm->hwndFrom == g_app.wnd.hwndViewerTbRight ||
             pnm->hwndFrom == g_app.wnd.hwndSideNav || pnm->hwndFrom == g_app.wnd.hwndSideNavRight))
            return ThemeToolbarDraw((NMTBCUSTOMDRAW*)pnm);
        // TBN_DROPDOWNはTBDDRET_DEFAULTを返す必要がある
        if (pnm->hwndFrom == g_app.wnd.hwndNavBar && pnm->code == TBN_DROPDOWN)
        {
            HandleNotify(hwnd, pnm);
            return TBDDRET_DEFAULT;
        }
        // TVN_BEGINLABELEDIT / TVN_ENDLABELEDIT は戻り値が必要
        if (pnm->hwndFrom == g_app.wnd.hwndTree &&
            (pnm->code == TVN_BEGINLABELEDITW || pnm->code == TVN_ENDLABELEDITW))
        {
            HandleNotify(hwnd, pnm);
            return GetWindowLongPtrW(hwnd, DWLP_MSGRESULT);
        }
        HandleNotify(hwnd, pnm);
        return 0;
    }

    case WM_PREFETCH_DONE:
    {
        // 現在のメッセージ + キューに溜まった同種メッセージをバッチ処理
        // （GPU転送を連続実行して効率化）
        // 受け取ったものを取っておき、表示するページを読み込み中でなければ、短い時間ずつ GPU へ送る
        MSG pendingMsg;
        while (PeekMessageW(&pendingMsg, hwnd, WM_PREFETCH_DONE, WM_PREFETCH_DONE, PM_REMOVE))
            PrefetchQueueDone(reinterpret_cast<PrefetchDoneMsg*>(pendingMsg.lParam));
        PrefetchQueueDone(reinterpret_cast<PrefetchDoneMsg*>(lParam));
        return 0;
    }

    case WM_PREFETCH_FLUSH:
    {
        MSG dup; // 重なった続きの知らせは1つにまとめる
        while (PeekMessageW(&dup, hwnd, WM_PREFETCH_FLUSH, WM_PREFETCH_FLUSH, PM_REMOVE)) {}
        PrefetchFlushDone();
        return 0;
    }

    case WM_ASYNC_DECODE_DONE:
    {
        auto* msg = (AsyncDecodeDoneMsg*)lParam;
        if (!msg) return 0;
        PrefetchForegroundDone(msg->generation); // 取っておいた先読みは、描いた後に送る

        if (msg->generation != GetAsyncDecodeGeneration()) {
            if (msg->wicBmp) msg->wicBmp->Release();
            delete msg;
            return 0;
        }

        if (msg->wicBmp && g_app.viewer.deviceContext)
        {
            ComPtr<ID2D1Bitmap> d2dBmp;
            if (SUCCEEDED(WicBitmapToD2D(msg->wicBmp, g_app.viewer.deviceContext.Get(), d2dBmp.GetAddressOf())))
            {
                CachePut(msg->path, d2dBmp);
                ViewerStopAnimation();
                g_app.viewer.bitmap = d2dBmp;
                g_app.viewer.bitmap2.Reset();
                g_app.viewer.isSpreadActive = false;
                g_app.nav.currentPath = msg->path;
                ViewerResetView();
                InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
                UpdateWindow(g_app.wnd.hwndViewer); // 待ち行列に回さず、すぐ描く
                if (msg->reduced) ViewerRefine(msg->path); // 速く読んだので、裏で細かい絵に差し替える

                // アニメーション開始（非同期デコード完了後、StreamCacheにデータあり）
                ViewerStartAnimationIfNeeded(msg->path);

                auto size = d2dBmp->GetSize();
                int total = (int)g_app.nav.viewableFiles.size();
                wchar_t pageInfo[64];
                swprintf_s(pageInfo, _countof(pageInfo), L"%d / %d", g_app.nav.currentFileIndex + 1, total);
                UpdateStatusBar(msg->path, (int)std::lround(size.width), (int)std::lround(size.height), pageInfo, 0);
            }
        }
        else if (!msg->wicBmp) ViewerShowLoadError(msg->path, msg->error);
        if (msg->wicBmp) msg->wicBmp->Release();
        delete msg;
        return 0;
    }

    case WM_ASYNC_SPREAD_DONE:
    {
        auto* msg = reinterpret_cast<AsyncSpreadDoneMsg*>(lParam);
        if (!msg) return 0;
        PrefetchForegroundDone(msg->generation); // 取っておいた先読みは、描いた後に送る
        if (msg->generation != GetAsyncDecodeGeneration()) {
            if (msg->wicBmp1) msg->wicBmp1->Release();
            if (msg->wicBmp2) msg->wicBmp2->Release();
            delete msg;
            return 0;
        }
        if (g_app.viewer.deviceContext) {
            ComPtr<ID2D1Bitmap> bmp1, bmp2;
            bool ok1 = msg->wicBmp1 && SUCCEEDED(WicBitmapToD2D(msg->wicBmp1, g_app.viewer.deviceContext.Get(), bmp1.GetAddressOf()));
            bool ok2 = msg->wicBmp2 && SUCCEEDED(WicBitmapToD2D(msg->wicBmp2, g_app.viewer.deviceContext.Get(), bmp2.GetAddressOf()));
            if (ok1) CachePut(msg->path1, bmp1);
            if (ok2) CachePut(msg->path2, bmp2);
            if (ok1 && ok2) {
                ViewerStopAnimation();
                g_app.viewer.bitmap = bmp1;
                g_app.viewer.bitmap2 = bmp2;
                g_app.viewer.isSpreadActive = true;
                g_app.viewer.rotation = 0;
                g_app.nav.currentPath = msg->path1;
                ViewerResetView();
                InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
                UpdateWindow(g_app.wnd.hwndViewer); // 待ち行列に回さず、すぐ描く

                // アニメーション開始（非同期デコード完了後、StreamCacheにデータあり）
                ViewerStartAnimationIfNeeded(msg->path1, msg->path2);

                // ステータスバー更新
                auto size = bmp1->GetSize();
                int total = (int)g_app.nav.viewableFiles.size();
                wchar_t pageInfo[64];
                swprintf_s(pageInfo, _countof(pageInfo), L"%d / %d", g_app.nav.currentFileIndex + 1, total);
                UpdateStatusBar(msg->path1, (int)std::lround(size.width), (int)std::lround(size.height), pageInfo, 0);
            } else if (ok1) {
                ViewerSetBitmap(bmp1, msg->path1);
            } else {
                ViewerShowLoadError(msg->path1, msg->error);
            }
        }
        if (msg->wicBmp1) msg->wicBmp1->Release();
        if (msg->wicBmp2) msg->wicBmp2->Release();
        delete msg;
        return 0;
    }

    case WM_HOVER_PREVIEW_DONE:
        HandleHoverPreviewDone(hwnd, wParam, lParam);
        return 0;

    case WM_APP + 50: // インラインリネームキャンセル（遅延処理）
        CancelInlineRename();
        return 0;

    case WM_SHELF_COVER_DONE:
        ShelfViewOnCoverDone(wParam, lParam);
        return 0;

    case WM_APP + 8: // WM_THUMB_DONE
        OnThumbnailDone(wParam, lParam);
        return 0;

    case WM_NAV_PROBED: // HDD・ネットワーク上の場所の下見が終わった
        OnNavProbed(lParam);
        return 0;

    case WM_ARCHIVE_LOADED:
    {
        int generation = (int)wParam;
        auto* result = reinterpret_cast<ArchiveLoadResult*>(lParam);
        if (!result) return 0;
        if (generation != GetArchiveLoadGeneration()) {
            delete result;
            return 0;
        }
        ApplyArchiveLoadResult(result);
        delete result;
        return 0;
    }

    case WM_TOGGLE_FULLSCREEN:
        ToggleFullscreen(hwnd);
        return 0;

    case WM_FOLDER_CHANGED:
    {
        CacheBumpEpoch(); // 書き換わったファイルの、古い復号結果を入れない
        // フォルダ内容が変更された → 再読み込み
        if (g_app.nav.listIsFolder) ReloadFolderOnChange(); // HDD・ネットワーク上なら裏で読む
        return 0;
    }

    case WM_FOLDER_LISTED:
        OnFolderListed(lParam);
        return 0;

    case WM_SPREAD_SIZES: // 見開きの判定に使う大きさが分かった
        OnSpreadSizes(wParam, lParam);
        return 0;

    case WM_TREE_LISTED: // ツリーの ▶ で開いたフォルダの中身を読み終えた
        OnTreeListed(lParam);
        return 0;

    case WM_SHELF_SYNCED: // 元のフォルダのある棚を読み終えた。変わっていれば描き直す
        if (BookshelfSyncApply(lParam))
        {
            BookshelfSyncHold(true); // 描き直しでもう一度読みに行かない
            if (GetTreeMode() == 1) ShowBookshelfTree();
            const std::wstring place = ShelfViewPlace();
            if (IsShelfPlace(place)) ShowShelfLevel(place.substr(6), false);
            BookshelfSyncHold(false);
        }
        return 0;

    case WM_DEEP_SEARCH_RESULTS: // 深い絞り込みで見つかった物が溜まった
        OnTreeDeepResults();
        return 0;
    case WM_DEEP_SEARCH_DONE:
        OnTreeDeepDone(lParam);
        return 0;

    // WM_DEFERRED_INIT は廃止（WM_CREATE 内で同期実行に統合）

    case WM_STARTUP_NOTICE:
    {
        const bool extract = (StartupNotice)wParam == StartupNotice::ExtractZip;
        const std::wstring text = extract ? I18nGet(L"notice.extract") : I18nGet(L"notice.missing") + L"\n\n7z.dll";
        MessageBoxW(hwnd, text.c_str(), L"karikari", MB_OK | MB_ICONWARNING);
        return 0;
    }

    case WM_OPEN_PAGE_FAILED:
        OnOpenPageFailed(hwnd);
        return 0;

    case WM_DROPFILES: // ビューア以外へのドロップ
        OpenDroppedFiles((HDROP)wParam);
        return 0;

    case WM_UPDATE_CHECKED:
        OnStartupUpdateChecked(hwnd);
        return 0;

    case WM_RESTORE_LAST_PATH:
    {
        // 現在は CreateMainWindow 内で同期実行のため通常は到達しない
        if (!g_restorePath.empty())
        {
            NavigateTo(g_restorePath);
            if (g_restoreIndex >= 0)
                GoToFile(g_restoreIndex);
            g_restorePath.clear();
        }
        return 0;
    }

    case WM_SHOW_CONTEXT_MENU:
    {
        bool isViewer = (wParam == 1);
        if (isViewer && !GetCachedSettings().viewerContextMenu) return 0; // 設定で出さない（初期）
        int x = (short)LOWORD(lParam), y = (short)HIWORD(lParam);
        ShowContextMenu(hwnd, x, y, isViewer);
        return 0;
    }

    case WM_SPLITTER_MOVED:
    {
        UINT id = (UINT)wParam;
        int newPos = (int)lParam;
        if (id == IDC_MAIN_SPLITTER)
        {
            g_app.mainSplitPos = newPos;
            LayoutChildren(hwnd);
            g_app.mainSplitPos = g_layoutMainSplit; // 端を越えたドラッグは収めた位置にする
        }
        else if (id == IDC_SIDEBAR_SPLITTER)
        {
            g_app.sidebarSplitPos = newPos - g_layoutMainY;
            LayoutChildren(hwnd);
            g_app.sidebarSplitPos = g_layoutSidebarSplit;
        }
        return 0;
    }

    case WM_TIMER:
    {
        if (wParam == kSlideshowTimer)
        {
            SlideshowTick();
            return 0;
        }
        if (wParam == kToolbarPeekTimer)
        {
            UpdateToolbarPeek(hwnd);
            return 0;
        }
        if (wParam == kUpdateCheckTimer)
        {
            OnUpdateCheckTimer(hwnd);
            return 0;
        }
        if (wParam == kMediaPreloadTimer)
        {
            OnMediaPreloadTimer(hwnd);
            return 0;
        }
        if (wParam == kHoverTimerId)
        {
            KillTimer(hwnd, kHoverTimerId);
            if (g_app.hoverPreviewEnabled && !g_hoverPath.empty())
            {
                POINT pt;
                GetCursorPos(&pt);
                ShowHoverPreview(g_hoverPath, pt);
            }
            return 0;
        }
        if (wParam == kTreeFilterTimer)
        {
            KillTimer(hwnd, kTreeFilterTimer);
            SetTreeFilter(WindowText(g_app.wnd.hwndTreeFilter));
            return 0;
        }
        if (wParam == kTreeNavTimer)
        {
            KillTimer(hwnd, kTreeNavTimer);
            if (!g_pendingTreePath.empty() && GetTreeMode() == 0)
            {
                NavigateTo(g_pendingTreePath, { true, false });
            }
            g_pendingTreePath.clear();
        }
        if (wParam == 100) // kIdlePrefetchTimer（nav.cppで定義）
        {
            KillTimer(hwnd, 100);
            int idx = g_app.nav.currentFileIndex;
            int dir = g_app.nav.lastNavDirection;
            if (dir == 0) dir = 1;
            if (idx >= 0 && !g_app.nav.viewableFiles.empty())
                PrefetchIdleStart(idx, dir);
        }
        return 0;
    }

    case WM_PATH_INFO:
    {
        const std::vector<std::wstring> done = TakePathInfoResults();
        UpdateTreePathInfo(done);
        // 棚の中を見ているなら、ファイル一覧のサイズと日時を入れ直す
        const std::wstring catId = ShelfViewCategory();
        if (!catId.empty() && !done.empty())
            UpdateList([&] { SetListItems(ShelfFileItems(catId), false); }, true);
        // ★の一覧: 裏で調べ終わった★があれば、見つからない★を薄く出し直す（ドラッグ中は行がずれるので作り直さない）
        if (GetTreeMode() == 3 && !g_starDrag.pressed)
        {
            for (const std::wstring& p : done)
            {
                const bool star = std::any_of(StarsGetAll().begin(), StarsGetAll().end(), [&p](const StarEntry& e) {
                    return _wcsicmp(OuterArchivePath(e.path).c_str(), p.c_str()) == 0; });
                if (star) { RebuildStarsListKeepScroll(); break; }
            }
        }
        return 0;
    }

    case WM_LIBRARY_CHANGED:
        if (GetTreeMode() == 0) RefreshTree();
        else if (GetTreeMode() == 1) ReloadBookshelfTree();
        OnStarsChanged(); // 名前の変更で★のパスが変わった時
        return 0;

    case WM_ENDSESSION: // シャットダウン・サインアウト。この後、通常の終了処理は行われないことがある
        if (wParam)
        {
            FavoritesSave();
            BookshelfSave();
            HistorySave();
            NavHistorySave();
        }
        return 0;

    case WM_CLOSE:
        ViewerDetachOnAppClose(); // 切り離した窓が先に壊れないよう、部品をメインに戻してから閉じる
        break;

    case WM_ENABLE:
        ViewerDetachEnable(wParam != 0); // 設定の小窓などの間は、切り離した窓も押せなくする
        break;

    case WM_DESTROY:
    {
        // ツリーキャッシュ保存（アイコン + サブフォルダ）
        SaveTreeCaches();

        // 設定保存（既存設定を読み込んでから上書き）
        AppSettings settings;
        LoadSettings(settings);
        WINDOWPLACEMENT wp = {};
        wp.length = sizeof(wp);
        GetWindowPlacement(hwnd, &wp);
        settings.windowRect = wp.rcNormalPosition;
        settings.maximized = (wp.showCmd == SW_SHOWMAXIMIZED);
        settings.mainSplitPos = g_app.mainSplitPos;
        settings.sidebarSplitPos = g_app.sidebarSplitPos;
        if (const int w = ShelfViewCoverWidth(); w > 0) settings.shelfCoverWidth = w; // 書き込み待ちの間に閉じた時も残す
        {
            const std::wstring path = g_app.nav.inArchiveMode ? g_app.nav.currentArchive : g_app.nav.currentFolder;
            const auto& files = g_app.nav.viewableFiles;
            const int idx = g_app.nav.currentFileIndex;
            // 書庫の読み込み完了前に終了した場合は、前回の再開位置を保持する
            const bool stillLoading = g_app.nav.inArchiveMode && files.empty() && g_app.nav.shownFile.empty()
                && _wcsicmp(path.c_str(), settings.lastPath.c_str()) == 0;
            if (!stillLoading)
            {
                settings.lastFileIndex = idx;
                settings.lastImagePath = !g_app.nav.shownFile.empty() ? g_app.nav.shownFile : g_app.nav.currentPath;
            }
            // 棚の表紙を出している時はビューアーが空で、currentFolder は前の古い場所なので覚えない
            settings.lastPath = ShelfViewCategory().empty() ? path : L"";
            settings.lastTreeMode = GetTreeMode();
            settings.lastShelfPlace = ShelfViewPlace();
        }
        settings.viewMode = g_app.viewer.viewMode;
        settings.isRTL = g_app.viewer.isRTL;
        settings.scaleMode = (int)g_app.viewer.scaleMode;
        ViewerDetachFillSettings(settings);

        // ファイルリスト列順序・幅を保存
        if (g_app.wnd.hwndList)
        {
            int colCount = Header_GetItemCount(ListView_GetHeader(g_app.wnd.hwndList));
            if (colCount > 0)
            {
                settings.columnOrder.resize(colCount);
                ListView_GetColumnOrderArray(g_app.wnd.hwndList, colCount, settings.columnOrder.data());
                settings.columnWidths.resize(colCount);
                for (int i = 0; i < colCount; i++)
                    settings.columnWidths[i] = ListView_GetColumnWidth(g_app.wnd.hwndList, i);
            }
        }

        SaveSettings(settings);

        g_app.viewer.bitmap.Reset();
        g_app.viewer.bitmap2.Reset();
        if (g_app.viewer.deviceContext) g_app.viewer.deviceContext->SetTarget(nullptr);
        g_app.viewer.backBuffer.Reset();
        g_app.viewer.swapChain.Reset();
        g_app.viewer.deviceContext.Reset();
        PostQuitMessage(0);
        return 0;
    }
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool RegisterMainWindow(HINSTANCE hInst)
{
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(101), IMAGE_ICON,
        GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
    wc.hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(101), IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"KarikariWindow";
    return RegisterClassExW(&wc) != 0;
}

HWND CreateMainWindow(HINSTANCE hInst, int nCmdShow)
{
    // 設定復元
    AppSettings settings;
    bool hasSettings = LoadSettings(settings);

    int x = CW_USEDEFAULT, y = CW_USEDEFAULT, w = 1200, h = 800;
    if (hasSettings)
    {
        x = settings.windowRect.left;
        y = settings.windowRect.top;
        w = settings.windowRect.right - settings.windowRect.left;
        h = settings.windowRect.bottom - settings.windowRect.top;
        if (w < 400) w = 400;
        if (h < 300) h = 300;
        if (x != CW_USEDEFAULT)
        {
            const RECT r = FitWindowToScreens({ x, y, x + w, y + h }, GetWorkAreas());
            x = r.left; y = r.top; w = r.right - r.left; h = r.bottom - r.top;
        }
        g_app.mainSplitPos = settings.mainSplitPos;
        g_app.sidebarSplitPos = settings.sidebarSplitPos;
    }

    HWND hwnd = CreateWindowExW(
        0,
        L"KarikariWindow", L"karikari",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        x, y, w, h,
        nullptr, nullptr, hInst, nullptr);

    if (!hwnd) return nullptr;

    g_app.wnd.hwndMain = hwnd;

    DragAcceptFiles(hwnd, TRUE);

    // Step 1: ウィンドウ表示
    if (hasSettings && settings.maximized)
        ShowWindow(hwnd, SW_SHOWMAXIMIZED);
    else
        ShowWindow(hwnd, nCmdShow);

    // スプリッター位置を再適用（WM_SIZE でクランプされた可能性があるため）
    if (hasSettings)
    {
        g_app.mainSplitPos = settings.mainSplitPos;
        g_app.sidebarSplitPos = settings.sidebarSplitPos;
        LayoutChildren(hwnd);
    }

    // Step 2: 空のUIを先に描画
    UpdateWindow(hwnd);
    if (hasSettings) ViewerDetachRestore(settings); // 前回ビューアーを切り離していたら、切り離した窓も出す

    // 旧版が残した仮表示用の画像（閲覧画像の複製）を削除
    DeleteFileW((GetDataDir() + L"\\last_view.cache").c_str());

    DeleteLegacyIconCaches();
    DeleteLegacyEntryCaches();

    // Step 3: 前回のツリーのモード（本棚・履歴）に戻してから、前回の書庫/フォルダを復元（消えていれば空のまま）
    if (hasSettings && settings.lastTreeMode == 1) EnterBookshelfMode();
    else if (hasSettings && settings.lastTreeMode == 2) HandleCommand(hwnd, IDM_NAV_HISTORY);
    else if (hasSettings && settings.lastTreeMode == 3) EnterStarsMode();
    // HDD・ネットワーク上なら有無を確かめない（回り出すまで起動が止まる）。無ければ NavigateTo が何もしない
    if (hasSettings && !settings.lastPath.empty()
        && (IsSlowPath(settings.lastPath) || GetFileAttributesW(OuterArchivePath(settings.lastPath).c_str()) != INVALID_FILE_ATTRIBUTES))
    {
        NavigateOptions opts;
        opts.resumePath = UpgradeArchivePath(settings.lastImagePath); // 以前の形（!）も読む
        opts.resumeIndex = settings.lastFileIndex;
        // 再開位置への移動は、書庫・フォルダとも読み終わった時に NavigateTo の側で行う
        NavigateTo(settings.lastPath, opts);

        if (IsListTreeMode(GetTreeMode()) && g_app.wnd.hwndHistoryList)
            SelectOpenHistoryRow(g_app.wnd.hwndHistoryList, true); // 開いた本の行を選ぶ
    }
    // 本棚画面を出していたら、その場所を出す（戻る記録には入れない）
    if (hasSettings && ((settings.lastTreeMode == 1 && ShelfPlaceExists(settings.lastShelfPlace))
                        || (settings.lastTreeMode == 3 && IsStarsPlace(settings.lastShelfPlace))
                        || (settings.lastTreeMode == 2 && IsHistoryPlace(settings.lastShelfPlace))))
    {
        NavigateOptions opts;
        opts.updateHistory = false;
        NavigateTo(settings.lastShelfPlace, opts);
    }

    ScheduleStartupUpdateCheck(hwnd);
    ScheduleMediaPreload(hwnd);
    return hwnd;
}

