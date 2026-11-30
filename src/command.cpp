#include "command.h"
#include "viewer.h"
#include "viewer_toolbar.h"
#include "context_menu.h"
#include "bookshelf.h"
#include "navbar.h"
#include "addressbar.h"
#include "tree.h"
#include "filelist.h"
#include "nav.h"
#include "settings.h"
#include "input_utils.h"
#include "history.h"
#include "archive.h"
#include "media.h"
#include "window.h"
#include "help.h"
#include "menubar.h"
#include "i18n.h"
#include <shellapi.h>
#include <shlwapi.h>
#include <shobjidl.h>
#include <windowsx.h>

// 履歴関連（window.cpp内のstatic関数を呼び出す必要があるため、extern宣言）
extern void BuildHistoryList();
extern std::wstring g_historyFilterText;

// ToggleFullscreen（window.cppに残っている）
extern void ToggleFullscreen(HWND hwnd);

// ファイル選択ダイアログを STA ワーカースレッドで表示
// メインスレッドは MsgWaitForMultipleObjects で協調的にメッセージポンプを回しつつ待機
// （メインスレッドが MTA の場合に IFileOpenDialog を直接呼ぶとデッドロックするため）
static std::wstring ShowFileDialogOnSTA(HWND owner, bool folderMode)
{
    struct ThreadData {
        HWND owner;
        bool folderMode;
        std::wstring result;
    };
    ThreadData td{ owner, folderMode, L"" };

    HANDLE hThread = CreateThread(nullptr, 0, [](LPVOID p) -> DWORD {
        auto* td = static_cast<ThreadData*>(p);
        HRESULT hrCom = OleInitialize(nullptr);
        if (FAILED(hrCom) && hrCom != S_FALSE) return 0;

        IFileOpenDialog* pDlg = nullptr;
        HRESULT hrCreate = CoCreateInstance(CLSID_FileOpenDialog, nullptr,
                                             CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER,
                                             IID_PPV_ARGS(&pDlg));
        if (SUCCEEDED(hrCreate))
        {
            DWORD flags = 0;
            pDlg->GetOptions(&flags);
            if (td->folderMode)
            {
                pDlg->SetOptions(flags | FOS_PICKFOLDERS | FOS_PATHMUSTEXIST);
            }
            else
            {
                pDlg->SetOptions(flags | FOS_PATHMUSTEXIST | FOS_FILEMUSTEXIST);
                COMDLG_FILTERSPEC filters[] = {
                    { L"画像/書庫/動画",
                      L"*.jpg;*.jpeg;*.png;*.bmp;*.gif;*.webp;*.avif;*.heic;*.tif;*.tiff;"
                      L"*.zip;*.7z;*.rar;*.cbz;*.cbr;*.cb7;"
                      L"*.mp4;*.mkv;*.webm;*.mov;*.avi;*.wmv;*.m4v;*.mp3;*.flac;*.wav" },
                    { L"すべてのファイル", L"*.*" },
                };
                pDlg->SetFileTypes(_countof(filters), filters);
            }

            HRESULT hrShow = pDlg->Show(td->owner);
            if (SUCCEEDED(hrShow))
            {
                IShellItem* pItem = nullptr;
                if (SUCCEEDED(pDlg->GetResult(&pItem)))
                {
                    PWSTR pszPath = nullptr;
                    if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath)))
                    {
                        td->result = pszPath;
                        CoTaskMemFree(pszPath);
                    }
                    pItem->Release();
                }
            }
            pDlg->Release();
        }
        OleUninitialize();
        return 0;
    }, &td, 0, nullptr);

    if (!hThread) return L"";

    EnableWindow(owner, FALSE);
    for (;;)
    {
        DWORD rc = MsgWaitForMultipleObjects(1, &hThread, FALSE, INFINITE, QS_ALLINPUT);
        if (rc == WAIT_OBJECT_0) break; // スレッド完了
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    EnableWindow(owner, TRUE);
    SetForegroundWindow(owner);
    CloseHandle(hThread);
    return td.result;
}

// === UIモード切替ヘルパー ===
static void ShowNormalUI()
{
    ShowWindow(g_app.wnd.hwndFolderLabel, SW_SHOW);
    if (g_app.wnd.hwndTreeSortBtn) ShowWindow(g_app.wnd.hwndTreeSortBtn, SW_SHOW);
    ShowWindow(g_app.wnd.hwndTree, SW_SHOW);
    ShowWindow(g_app.wnd.hwndSidebarSplitter, SW_SHOW);
    ShowWindow(g_app.wnd.hwndFilterBox, SW_SHOW);
    ShowWindow(g_app.wnd.hwndList, SW_SHOW);
    if (g_app.wnd.hwndFolderLabel)
        SetWindowTextW(g_app.wnd.hwndFolderLabel, I18nGet(L"ui.folder").c_str());
}

static void HideHistoryUI()
{
    ShowWindow(g_app.wnd.hwndHistoryToolbar, SW_HIDE);
    ShowWindow(g_app.wnd.hwndHistoryList, SW_HIDE);
    if (g_app.wnd.hwndHistoryFilter) ShowWindow(g_app.wnd.hwndHistoryFilter, SW_HIDE);
}

static void HideBookshelfUI()
{
    if (g_app.wnd.hwndBookshelfToolbar) ShowWindow(g_app.wnd.hwndBookshelfToolbar, SW_HIDE);
}

static void HideNormalUI()
{
    ShowWindow(g_app.wnd.hwndFolderLabel, SW_HIDE);
    if (g_app.wnd.hwndTreeSortBtn) ShowWindow(g_app.wnd.hwndTreeSortBtn, SW_HIDE);
}

static void RevealCurrentPath()
{
    if (g_app.nav.inArchiveMode && !g_app.nav.currentArchive.empty())
        SelectTreePath(g_app.nav.currentArchive);
    else if (!g_app.nav.currentFolder.empty())
        SelectTreePath(g_app.nav.currentFolder);
}

void HandleCommand(HWND hwnd, UINT cmd)
{
    switch (cmd)
    {
    // ナビバー
    case IDM_NAV_BACK:    NavigateBack(); break;
    case IDM_NAV_FORWARD: NavigateForward(); break;
    case IDM_NAV_UP:      NavigateUp(); break;
    case IDM_NAV_REFRESH:
        if (g_app.nav.inArchiveMode && !g_app.nav.currentArchive.empty())
        {
            LoadArchiveToList(g_app.nav.currentArchive);
        }
        else if (!g_app.nav.currentFolder.empty())
        {
            LoadFolder(g_app.nav.currentFolder);
            PopulateListView();
        }
        RefreshTree();
        RevealCurrentPath();
        break;

    // 履歴表示（トグル：もう一度押すと通常に戻る）
    case IDM_NAV_HISTORY:
    {
        if (GetTreeMode() == 2)
        {
            // 履歴モード解除 → 通常モードへ
            ShowNormalTree();
            HideHistoryUI();
            ShowNormalUI();
            LayoutChildren(hwnd);
            RevealCurrentPath();
            break;
        }
        // 他モード → 履歴モードへ
        if (GetTreeMode() == 0) SaveNormalTreeState();
        HideBookshelfUI();
        // 履歴モード有効化
        ShowHistoryTree(); // treeMode=2に設定
        HideNormalUI();
        ShowWindow(g_app.wnd.hwndTree, SW_HIDE);
        // 履歴UI表示
        ShowWindow(g_app.wnd.hwndHistoryToolbar, SW_SHOW);
        ShowWindow(g_app.wnd.hwndHistoryList, SW_SHOW);
        if (g_app.wnd.hwndHistoryFilter)
            ShowWindow(g_app.wnd.hwndHistoryFilter, SW_SHOW);
        // ファイルリスト関連も明示的に表示
        ShowWindow(g_app.wnd.hwndSidebarSplitter, SW_SHOW);
        ShowWindow(g_app.wnd.hwndFilterBox, SW_SHOW);
        ShowWindow(g_app.wnd.hwndList, SW_SHOW);
        // フィルターテキストを保持（モード切替で消さない）
        if (g_app.wnd.hwndHistoryFilter)
            SetWindowTextW(g_app.wnd.hwndHistoryFilter, g_historyFilterText.c_str());
        BuildHistoryList();
        LayoutChildren(hwnd);
        UpdateAddressBar(I18nGet(L"ui.history").c_str());
        break;
    }

    // 本棚表示（トグル：もう一度押すと通常に戻る）
    case IDM_NAV_BOOKSHELF:
    {
        if (GetTreeMode() == 1)
        {
            // 本棚モード解除 → 通常モードへ
            ShowNormalTree();
            HideBookshelfUI();
            ShowNormalUI();
            LayoutChildren(hwnd);
            RevealCurrentPath();
            break;
        }
        // 通常モードの展開状態を保存
        if (GetTreeMode() == 0) SaveNormalTreeState();
        // 他モード → 本棚モードへ
        if (GetTreeMode() == 2) HideHistoryUI();
        ShowNormalUI(); // ツリーとリストを表示
        HideNormalUI(); // フォルダラベル/ソートボタンを非表示
        if (g_app.wnd.hwndBookshelfToolbar) ShowWindow(g_app.wnd.hwndBookshelfToolbar, SW_SHOW);
        if (g_app.wnd.hwndBookshelfSortBtn) ShowWindow(g_app.wnd.hwndBookshelfSortBtn, SW_SHOW);
        UpdateSortButtonLabels();
        g_app.isRevealing = true; // ツリー再構築中のTVN_SELCHANGED抑制
        ShowBookshelfTree();
        RevealCurrentPath();
        g_app.isRevealing = false;
        UpdateAddressBar(I18nGet(L"ui.bookshelf").c_str());
        LayoutChildren(hwnd);
        break;
    }

    // ビューアー - ページ送り
    case IDM_VIEW_FIRST: GoToFile(0); break;
    case IDM_VIEW_PREV:  GoToFile(g_app.nav.currentFileIndex - 1); break;
    case IDM_VIEW_NEXT:  GoToFile(g_app.nav.currentFileIndex + 1); break;
    case IDM_VIEW_LAST:  GoToFile((int)g_app.nav.viewableFiles.size() - 1); break;

    // ビューアー - スケールモード
    case IDM_VIEW_FIT_WINDOW: ViewerSetScaleMode(FitWindow); break;
    case IDM_VIEW_FIT_WIDTH:  ViewerSetScaleMode(FitWidth); break;
    case IDM_VIEW_FIT_HEIGHT: ViewerSetScaleMode(FitHeight); break;
    case IDM_VIEW_ORIGINAL:   ViewerSetScaleMode(Original); break;

    // ビューアー - ズーム
    case IDM_VIEW_ZOOMIN:  ViewerZoomIn(); break;
    case IDM_VIEW_ZOOMOUT: ViewerZoomOut(); break;
    case IDM_VIEW_ZOOM_RESET:
        g_app.viewer.zoom = 1.0f;
        InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
        UpdateZoomLabel();
        break;

    // ビューアー - 表示モード
    case IDM_VIEW_AUTO:    ViewerSetViewMode(0); break;
    case IDM_VIEW_SINGLE:  ViewerSetViewMode(1); break;
    case IDM_VIEW_SPREAD:  ViewerSetViewMode(2); break;
    case IDM_VIEW_BINDING: ViewerToggleBinding(); break;
    case IDM_VIEW_ROTATE_CW: ViewerRotateCW(); break;

    // ホバープレビュー ON/OFF
    case IDM_NAV_HOVER:
    {
        g_app.hoverPreviewEnabled = !g_app.hoverPreviewEnabled;
        SendMessageW(g_app.wnd.hwndNavBar, TB_CHECKBUTTON, IDM_NAV_HOVER,
                     MAKELONG(g_app.hoverPreviewEnabled, 0));
        if (!g_app.hoverPreviewEnabled && g_app.hwndHoverPreview)
        {
            DestroyWindow(g_app.hwndHoverPreview);
            g_app.hwndHoverPreview = nullptr;
        }
        break;
    }

    // バー一括表示切替（アドレス/ツール/ステータス）
    case IDM_NAV_TOGGLE_BARS:
    {
        g_app.showBars = !g_app.showBars;
        RECT rc; GetClientRect(g_app.wnd.hwndMain, &rc);
        SendMessageW(g_app.wnd.hwndMain, WM_SIZE, 0, MAKELPARAM(rc.right, rc.bottom));
        AppSettings ss = GetCachedSettings();
        ss.showBars = g_app.showBars;
        SaveSettings(ss);
        break;
    }

    // ナビゲーションバー表示切替
    case IDM_NAV_TOGGLE_NAVBAR:
    {
        g_app.showNavBar = !g_app.showNavBar;
        if (g_app.wnd.hwndNavBar)
            ShowWindow(g_app.wnd.hwndNavBar, g_app.showNavBar ? SW_SHOW : SW_HIDE);
        if (g_app.wnd.hwndNavBarRight)
            ShowWindow(g_app.wnd.hwndNavBarRight, g_app.showNavBar ? SW_SHOW : SW_HIDE);
        RECT rc; GetClientRect(g_app.wnd.hwndMain, &rc);
        SendMessageW(g_app.wnd.hwndMain, WM_SIZE, 0, MAKELPARAM(rc.right, rc.bottom));
        AppSettings ss = GetCachedSettings();
        ss.showNavBar = g_app.showNavBar;
        SaveSettings(ss);
        break;
    }

    // サイドバー（ツリー + ファイルリスト）表示切替
    case IDM_NAV_TOGGLE_SIDEBAR:
    {
        g_app.showSidebar = !g_app.showSidebar;
        if (!g_app.showSidebar)
        {
            // すべてのサイドバー要素を非表示
            if (g_app.wnd.hwndFolderLabel)       ShowWindow(g_app.wnd.hwndFolderLabel, SW_HIDE);
            if (g_app.wnd.hwndTreeSortBtn)       ShowWindow(g_app.wnd.hwndTreeSortBtn, SW_HIDE);
            if (g_app.wnd.hwndBookshelfToolbar)  ShowWindow(g_app.wnd.hwndBookshelfToolbar, SW_HIDE);
            if (g_app.wnd.hwndBookshelfSortBtn)  ShowWindow(g_app.wnd.hwndBookshelfSortBtn, SW_HIDE);
            if (g_app.wnd.hwndTree)              ShowWindow(g_app.wnd.hwndTree, SW_HIDE);
            if (g_app.wnd.hwndSidebarSplitter)   ShowWindow(g_app.wnd.hwndSidebarSplitter, SW_HIDE);
            if (g_app.wnd.hwndMainSplitter)      ShowWindow(g_app.wnd.hwndMainSplitter, SW_HIDE);
            if (g_app.wnd.hwndFilterBox)         ShowWindow(g_app.wnd.hwndFilterBox, SW_HIDE);
            if (g_app.wnd.hwndFilterPad)         ShowWindow(g_app.wnd.hwndFilterPad, SW_HIDE);
            if (g_app.wnd.hwndList)              ShowWindow(g_app.wnd.hwndList, SW_HIDE);
            if (g_app.wnd.hwndHistoryToolbar)    ShowWindow(g_app.wnd.hwndHistoryToolbar, SW_HIDE);
            if (g_app.wnd.hwndHistoryFilter)     ShowWindow(g_app.wnd.hwndHistoryFilter, SW_HIDE);
            if (g_app.wnd.hwndHistoryList)       ShowWindow(g_app.wnd.hwndHistoryList, SW_HIDE);
        }
        else
        {
            // 現在のモードに合わせて再表示
            if (g_app.wnd.hwndMainSplitter)    ShowWindow(g_app.wnd.hwndMainSplitter, SW_SHOW);
            if (g_app.wnd.hwndSidebarSplitter) ShowWindow(g_app.wnd.hwndSidebarSplitter, SW_SHOW);
            if (g_app.wnd.hwndFilterBox)       ShowWindow(g_app.wnd.hwndFilterBox, SW_SHOW);
            if (g_app.wnd.hwndFilterPad)       ShowWindow(g_app.wnd.hwndFilterPad, SW_SHOW);
            if (g_app.wnd.hwndList)            ShowWindow(g_app.wnd.hwndList, SW_SHOW);
            int mode = GetTreeMode();
            if (mode == 0)
            {
                if (g_app.wnd.hwndFolderLabel) ShowWindow(g_app.wnd.hwndFolderLabel, SW_SHOW);
                if (g_app.wnd.hwndTreeSortBtn) ShowWindow(g_app.wnd.hwndTreeSortBtn, SW_SHOW);
                if (g_app.wnd.hwndTree)        ShowWindow(g_app.wnd.hwndTree, SW_SHOW);
            }
            else if (mode == 1)
            {
                if (g_app.wnd.hwndBookshelfToolbar) ShowWindow(g_app.wnd.hwndBookshelfToolbar, SW_SHOW);
                if (g_app.wnd.hwndBookshelfSortBtn) ShowWindow(g_app.wnd.hwndBookshelfSortBtn, SW_SHOW);
                if (g_app.wnd.hwndTree)             ShowWindow(g_app.wnd.hwndTree, SW_SHOW);
            }
            else if (mode == 2)
            {
                if (g_app.wnd.hwndHistoryToolbar) ShowWindow(g_app.wnd.hwndHistoryToolbar, SW_SHOW);
                if (g_app.wnd.hwndHistoryFilter)  ShowWindow(g_app.wnd.hwndHistoryFilter, SW_SHOW);
                if (g_app.wnd.hwndHistoryList)    ShowWindow(g_app.wnd.hwndHistoryList, SW_SHOW);
            }
        }
        RECT rc; GetClientRect(g_app.wnd.hwndMain, &rc);
        SendMessageW(g_app.wnd.hwndMain, WM_SIZE, 0, MAKELPARAM(rc.right, rc.bottom));
        AppSettings ss = GetCachedSettings();
        ss.showSidebar = g_app.showSidebar;
        SaveSettings(ss);
        break;
    }

    // 設定 / ヘルプ
    case IDM_NAV_SETTINGS: ShowSettingsDialog(hwnd); break;
    case IDM_NAV_HELP:
        SendMessageW(hwnd, WM_KEYDOWN, VK_F1, 0); // F1 と同じ
        break;

    case IDM_HELP_ABOUT:
        ShowHelpDialog(hwnd, 5); // About タブ (TAB_ABOUT = TAB_COUNT - 1 = 5)
        break;

    // ファイル（STA ワーカースレッドでダイアログ表示、メインスレッドは協調ポンプ）
    case IDM_FILE_OPEN:
    case IDM_FILE_OPEN_FOLDER:
    {
        std::wstring path = ShowFileDialogOnSTA(hwnd, cmd == IDM_FILE_OPEN_FOLDER);
        if (!path.empty()) NavigateTo(path);
        break;
    }
    case IDM_FILE_EXIT:
        DestroyWindow(hwnd);
        break;

    case IDM_VIEW_FULLSCREEN:
        ToggleFullscreen(hwnd);
        break;

    // シンプルモード（全UI非表示）
    case IDM_NAV_SIMPLE_MODE:
    {
        g_app.simpleMode = !g_app.simpleMode;
        if (g_app.simpleMode)
        {
            // 全画面モード中なら先に解除
            if (g_app.isFullscreen) ToggleFullscreen(hwnd);
            // メニューバーは初期非表示、上端ホバーで表示するタイマー起動
            SetMenu(hwnd, nullptr);
            g_simpleMenuShown = false;
            SetTimer(hwnd, kSimpleMenuTimer, 150, nullptr);
            for (HWND h : { g_app.wnd.hwndNavBar, g_app.wnd.hwndNavBarRight,
                            g_app.wnd.hwndAddressLabel, g_app.wnd.hwndAddressEdit,
                            g_app.wnd.hwndFolderLabel, g_app.wnd.hwndTreeSortBtn,
                            g_app.wnd.hwndTree, g_app.wnd.hwndFilterBox, g_app.wnd.hwndFilterPad,
                            g_app.wnd.hwndList, g_app.wnd.hwndMainSplitter,
                            g_app.wnd.hwndSidebarSplitter, g_app.wnd.hwndViewerTbLeft,
                            g_app.wnd.hwndViewerTbRight, g_app.wnd.hwndStatusBar,
                            g_app.wnd.hwndBookshelfToolbar, g_app.wnd.hwndBookshelfSortBtn,
                            g_app.wnd.hwndHistoryToolbar, g_app.wnd.hwndHistoryList,
                            g_app.wnd.hwndHistoryFilter })
                if (h) ShowWindow(h, SW_HIDE);
        }
        else
        {
            // メニューバーを復帰、タイマー停止
            KillTimer(hwnd, kSimpleMenuTimer);
            SetMenu(hwnd, GetMainMenu());
            // ナビバーは showNavBar に従う
            if (g_app.wnd.hwndNavBar)
                ShowWindow(g_app.wnd.hwndNavBar, g_app.showNavBar ? SW_SHOW : SW_HIDE);
            if (g_app.wnd.hwndNavBarRight)
                ShowWindow(g_app.wnd.hwndNavBarRight, g_app.showNavBar ? SW_SHOW : SW_HIDE);
            // showBars に基づく要素再表示
            if (g_app.showBars)
            {
                if (g_app.wnd.hwndAddressLabel) ShowWindow(g_app.wnd.hwndAddressLabel, SW_SHOW);
                if (g_app.wnd.hwndAddressEdit)  ShowWindow(g_app.wnd.hwndAddressEdit, SW_SHOW);
                if (g_app.wnd.hwndStatusBar)    ShowWindow(g_app.wnd.hwndStatusBar, SW_SHOW);
                if (g_app.wnd.hwndViewerTbLeft) ShowWindow(g_app.wnd.hwndViewerTbLeft, SW_SHOW);
                if (g_app.wnd.hwndViewerTbRight) ShowWindow(g_app.wnd.hwndViewerTbRight, SW_SHOW);
            }
            // showSidebar に基づく要素再表示（モード別）
            if (g_app.showSidebar)
            {
                if (g_app.wnd.hwndMainSplitter)    ShowWindow(g_app.wnd.hwndMainSplitter, SW_SHOW);
                if (g_app.wnd.hwndSidebarSplitter) ShowWindow(g_app.wnd.hwndSidebarSplitter, SW_SHOW);
                if (g_app.wnd.hwndFilterBox)       ShowWindow(g_app.wnd.hwndFilterBox, SW_SHOW);
                if (g_app.wnd.hwndFilterPad)       ShowWindow(g_app.wnd.hwndFilterPad, SW_SHOW);
                if (g_app.wnd.hwndList)            ShowWindow(g_app.wnd.hwndList, SW_SHOW);
                int mode = GetTreeMode();
                if (mode == 0)
                {
                    if (g_app.wnd.hwndFolderLabel) ShowWindow(g_app.wnd.hwndFolderLabel, SW_SHOW);
                    if (g_app.wnd.hwndTreeSortBtn) ShowWindow(g_app.wnd.hwndTreeSortBtn, SW_SHOW);
                    if (g_app.wnd.hwndTree)        ShowWindow(g_app.wnd.hwndTree, SW_SHOW);
                }
                else if (mode == 1)
                {
                    if (g_app.wnd.hwndBookshelfToolbar) ShowWindow(g_app.wnd.hwndBookshelfToolbar, SW_SHOW);
                    if (g_app.wnd.hwndBookshelfSortBtn) ShowWindow(g_app.wnd.hwndBookshelfSortBtn, SW_SHOW);
                    if (g_app.wnd.hwndTree)             ShowWindow(g_app.wnd.hwndTree, SW_SHOW);
                }
                else if (mode == 2)
                {
                    if (g_app.wnd.hwndHistoryToolbar) ShowWindow(g_app.wnd.hwndHistoryToolbar, SW_SHOW);
                    if (g_app.wnd.hwndHistoryFilter)  ShowWindow(g_app.wnd.hwndHistoryFilter, SW_SHOW);
                    if (g_app.wnd.hwndHistoryList)    ShowWindow(g_app.wnd.hwndHistoryList, SW_SHOW);
                }
            }
        }
        LayoutChildren(hwnd);
        break;
    }

    // リスト/グリッド表示切替
    case IDM_NAV_LIST: SwitchToListView(); break;
    case IDM_NAV_GRID: SwitchToGridView(); break;

    case IDM_BOOKSHELF_CLEAR:
    {
        if (MessageBoxW(hwnd, I18nGet(L"dlg.bookshelfclear").c_str(), I18nGet(L"dlg.confirm").c_str(),
            MB_YESNO | MB_ICONQUESTION) == IDYES)
        {
            BookshelfClear();
            if (GetTreeMode() == 1) ShowBookshelfTree();
        }
        break;
    }

    case IDM_BOOKSHELF_SORT:
    case IDM_TREE_SORT:
    {
        // ソートドロップダウンメニュー表示
        HMENU hMenu = CreatePopupMenu();
        TreeSortMode curMode = GetTreeSortMode();
        bool curDesc = GetTreeSortDescending();

        AppendMenuW(hMenu, MF_STRING | (curMode == SortByName ? MF_CHECKED : 0), 2510, I18nGet(L"list.name").c_str());
        AppendMenuW(hMenu, MF_STRING | (curMode == SortByDate ? MF_CHECKED : 0), 2511, I18nGet(L"list.date").c_str());
        AppendMenuW(hMenu, MF_STRING | (curMode == SortBySize ? MF_CHECKED : 0), 2512, I18nGet(L"list.size").c_str());
        AppendMenuW(hMenu, MF_STRING | (curMode == SortByType ? MF_CHECKED : 0), 2513, I18nGet(L"list.type").c_str());
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hMenu, MF_STRING | (!curDesc ? MF_CHECKED : 0), 2514, I18nGet(L"sort.asc").c_str());
        AppendMenuW(hMenu, MF_STRING | (curDesc ? MF_CHECKED : 0), 2515, I18nGet(L"sort.desc").c_str());

        RECT rc;
        HWND sortBtn = (cmd == IDM_BOOKSHELF_SORT) ?
            g_app.wnd.hwndBookshelfSortBtn : g_app.wnd.hwndTreeSortBtn;
        GetWindowRect(sortBtn, &rc);
        int sortCmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN,
                                 rc.left, rc.bottom, 0, hwnd, nullptr);
        DestroyMenu(hMenu);

        if (sortCmd >= 2510 && sortCmd <= 2513)
        {
            TreeSortMode newMode = (TreeSortMode)(sortCmd - 2510);
            bool newDesc = (curMode == newMode) ? !curDesc : curDesc; // 同じモード→方向反転、異なるモード→現在の方向を維持
            SetTreeSortMode(newMode, newDesc);
            // 設定保存
            AppSettings s; LoadSettings(s);
            const wchar_t* modeNames[] = { L"Name", L"Date", L"Size", L"Type" };
            s.treeSortMode = modeNames[(int)newMode];
            s.treeSortDescending = newDesc;
            SaveSettings(s);
        }
        else if (sortCmd == 2514) // 昇順
        {
            SetTreeSortMode(curMode, false);
            AppSettings s; LoadSettings(s);
            s.treeSortDescending = false;
            SaveSettings(s);
        }
        else if (sortCmd == 2515) // 降順
        {
            SetTreeSortMode(curMode, true);
            AppSettings s; LoadSettings(s);
            s.treeSortDescending = true;
            SaveSettings(s);
        }
        // 本棚モード時はツリー再構築
        if (sortCmd >= 2510 && GetTreeMode() == 1)
            ShowBookshelfTree();
        // ソートボタンラベル更新
        if (sortCmd >= 2510)
            UpdateSortButtonLabels();
        break;
    }
    }

    // ビューアーツールバーのボタン状態を更新
    UpdateViewerToolbarState();

    // ナビバーの本棚・履歴ボタンのハイライト更新
    if (g_app.wnd.hwndNavBar)
    {
        SendMessageW(g_app.wnd.hwndNavBar, TB_CHECKBUTTON, IDM_NAV_BOOKSHELF, MAKELONG(GetTreeMode() == 1, 0));
        SendMessageW(g_app.wnd.hwndNavBar, TB_CHECKBUTTON, IDM_NAV_HISTORY, MAKELONG(GetTreeMode() == 2, 0));
    }
}

static void ExecuteAction(HWND hwnd, const std::wstring& action, HWND focused)
{
    // ナビゲーション
    if (action == L"prev_page")
        GoToFile(g_app.nav.currentFileIndex - GetPagesPerView());
    else if (action == L"next_page")
        GoToFile(g_app.nav.currentFileIndex + GetPagesPerView());
    else if (action == L"first_page")
        GoToFile(0);
    else if (action == L"last_page")
        GoToFile((int)g_app.nav.viewableFiles.size() - 1);
    else if (action == L"prev_archive")
    {
        if (g_app.nav.inArchiveMode && !g_app.nav.currentArchive.empty())
            NavigateToSiblingArchive(-1);
        else if (g_app.isFullscreen)
            NavigateToSiblingFolder(-1); // 最大化時はフォルダベースで移動
        else
        {
            SetFocus(g_app.wnd.hwndTree);
        }
    }
    else if (action == L"next_archive")
    {
        if (g_app.nav.inArchiveMode && !g_app.nav.currentArchive.empty())
            NavigateToSiblingArchive(1);
        else if (g_app.isFullscreen)
            NavigateToSiblingFolder(1);
        else
        {
            SetFocus(g_app.wnd.hwndTree);
            SendMessageW(g_app.wnd.hwndTree, TVM_ENDEDITLABELNOW, TRUE, 0);
        }
    }
    else if (action == L"nav_back")    NavigateBack();
    else if (action == L"nav_forward") NavigateForward();
    else if (action == L"nav_up")      NavigateUp();
    else if (action == L"open_item")
    {
        // ツリーにフォーカス時: 展開/折畳み切替
        if (focused == g_app.wnd.hwndTree)
        {
            HTREEITEM hSel = (HTREEITEM)SendMessageW(g_app.wnd.hwndTree, TVM_GETNEXTITEM, TVGN_CARET, 0);
            if (hSel)
            {
                UINT state = (UINT)SendMessageW(g_app.wnd.hwndTree, TVM_GETITEMSTATE, (WPARAM)hSel, TVIS_EXPANDED);
                SendMessageW(g_app.wnd.hwndTree, TVM_EXPAND,
                    (state & TVIS_EXPANDED) ? TVE_COLLAPSE : TVE_EXPAND, (LPARAM)hSel);
            }
            return;
        }
        // ファイルリスト: 選択アイテムを開く
        int sel = (int)SendMessageW(g_app.wnd.hwndList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
        if (sel >= 0 && sel < (int)g_app.nav.fileItems.size())
        {
            auto& item = g_app.nav.fileItems[sel];
            if (item.isDirectory || IsArchiveFile(item.name))
            {
                NavigateTo(item.fullPath);
                return;
            }
        }
        // フォールバック: ツリーの展開/折畳み
        HTREEITEM hSel = (HTREEITEM)SendMessageW(g_app.wnd.hwndTree, TVM_GETNEXTITEM, TVGN_CARET, 0);
        if (hSel)
        {
            UINT state = (UINT)SendMessageW(g_app.wnd.hwndTree, TVM_GETITEMSTATE, (WPARAM)hSel, TVIS_EXPANDED);
            SendMessageW(g_app.wnd.hwndTree, TVM_EXPAND,
                (state & TVIS_EXPANDED) ? TVE_COLLAPSE : TVE_EXPAND, (LPARAM)hSel);
        }
    }
    // 表示
    else if (action == L"fit_window")     ViewerSetScaleMode(FitWindow);
    else if (action == L"fit_width")      ViewerSetScaleMode(FitWidth);
    else if (action == L"fit_height")     ViewerSetScaleMode(FitHeight);
    else if (action == L"original_size")  ViewerSetScaleMode(Original);
    else if (action == L"view_single")    ViewerSetViewMode(1);
    else if (action == L"view_spread")    ViewerSetViewMode(2);
    else if (action == L"view_auto")      ViewerSetViewMode(0);
    else if (action == L"view_cycle")     ViewerSetViewMode((g_app.viewer.viewMode + 1) % 3);
    else if (action == L"toggle_binding") ViewerToggleBinding();
    else if (action == L"bind_ltr")       { g_app.viewer.isRTL = false; InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE); }
    else if (action == L"bind_rtl")       { g_app.viewer.isRTL = true; InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE); }
    else if (action == L"fullscreen")     ToggleFullscreen(hwnd);
    // ズーム
    else if (action == L"zoom_in")    ViewerZoomIn();
    else if (action == L"zoom_out")   ViewerZoomOut();
    else if (action == L"zoom_reset") { g_app.viewer.zoom = 1.0f; InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE); UpdateZoomLabel(); }
    else if (action == L"zoom_in_smooth")  ViewerZoomSmooth(true);
    else if (action == L"zoom_out_smooth") ViewerZoomSmooth(false);
    // 編集
    else if (action == L"copy_image")  CopyImageToClipboard(hwnd);
    else if (action == L"rotate_cw")   ViewerRotateCW();
    else if (action == L"rotate_ccw")  ViewerRotateCCW();
    else if (action == L"rename")
    {
        if (focused == g_app.wnd.hwndTree)
        {
            // ツリーにフォーカス: インラインラベル編集
            HTREEITEM hSel = (HTREEITEM)SendMessageW(g_app.wnd.hwndTree, TVM_GETNEXTITEM, TVGN_CARET, 0);
            if (hSel)
            {
                g_treeEditAllowed = true;
                SendMessageW(g_app.wnd.hwndTree, TVM_EDITLABEL, 0, (LPARAM)hSel);
            }
        }
        else
        {
            // ファイルリスト: インラインリネーム
            int sel = (int)SendMessageW(g_app.wnd.hwndList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
            if (sel >= 0 && sel < (int)g_app.nav.fileItems.size() && !g_app.nav.inArchiveMode)
                StartInlineRename(sel);
        }
    }
    else if (action == L"delete_file")
    {
        int sel = (int)SendMessageW(g_app.wnd.hwndList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
        if (sel >= 0 && sel < (int)g_app.nav.fileItems.size())
        {
            auto& item = g_app.nav.fileItems[sel];
            if (!g_app.nav.inArchiveMode)
            {
                std::wstring msg = L"\"" + item.name + L"\" " + I18nGet(L"dlg.delete");
                std::wstring delPath = item.fullPath;
                if (MessageBoxW(hwnd, msg.c_str(), I18nGet(L"dlg.confirm").c_str(), MB_YESNO | MB_ICONQUESTION) == IDYES)
                {
                    if (_wcsicmp(delPath.c_str(), g_app.nav.currentPath.c_str()) == 0)
                    {
                        ViewerStopAnimation();
                        g_app.viewer.bitmap.Reset();
                        g_app.viewer.bitmap2.Reset();
                        MediaStop();
                    }
                    if (IsArchiveFile(delPath))
                        CloseCurrentArchive();
                    std::wstring shPath = delPath;
                    shPath.push_back(L'\0');
                    SHFILEOPSTRUCTW op = {};
                    op.wFunc = FO_DELETE;
                    op.pFrom = shPath.c_str();
                    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION;
                    if (SHFileOperationW(&op) == 0)
                    {
                        RemoveFileItemByPath(delPath);
                        RemoveTreeItemByPath(delPath);
                    }
                }
            }
        }
    }
    // メディア
    else if (action == L"play_pause") { if (g_app.nav.isMediaMode) MediaTogglePlayPause(); }
    // その他
    else if (action == L"refresh")    HandleCommand(hwnd, IDM_NAV_REFRESH);
    else if (action == L"help")       ShowHelpDialog(hwnd);
    else if (action == L"escape")     { if (g_app.isFullscreen) ToggleFullscreen(hwnd); }
    // 新規アクション
    else if (action == L"bookshelf")      HandleCommand(hwnd, IDM_NAV_BOOKSHELF);
    else if (action == L"history")        HandleCommand(hwnd, IDM_NAV_HISTORY);
    else if (action == L"list_view")      HandleCommand(hwnd, IDM_NAV_LIST);
    else if (action == L"grid_view")      HandleCommand(hwnd, IDM_NAV_GRID);
    else if (action == L"hover_preview")  HandleCommand(hwnd, IDM_NAV_HOVER);
    else if (action == L"settings")       HandleCommand(hwnd, IDM_NAV_SETTINGS);
    else if (action == L"toggle_bars")    HandleCommand(hwnd, IDM_NAV_TOGGLE_BARS);
    else if (action == L"toggle_sidebar") HandleCommand(hwnd, IDM_NAV_TOGGLE_SIDEBAR);
    else if (action == L"toggle_navbar")  HandleCommand(hwnd, IDM_NAV_TOGGLE_NAVBAR);
    else if (action == L"simple_mode")    HandleCommand(hwnd, IDM_NAV_SIMPLE_MODE);
    else if (action == L"file_open")      HandleCommand(hwnd, IDM_FILE_OPEN);
    else if (action == L"file_open_folder") HandleCommand(hwnd, IDM_FILE_OPEN_FOLDER);
}

void HandleKeyDown(HWND hwnd, WPARAM vk)
{
    HWND focused = GetFocus();

    // テキスト入力中はEsc以外スキップ
    if (focused == g_app.wnd.hwndAddressEdit ||
        focused == g_app.wnd.hwndFilterBox ||
        focused == g_app.wnd.hwndHistoryFilter)
    {
        if (vk == VK_ESCAPE) SetFocus(g_app.wnd.hwndMain);
        return;
    }

    bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    bool alt = (GetKeyState(VK_MENU) & 0x8000) != 0;

    std::wstring action = FindAction((UINT)vk, ctrl, shift, alt);
    if (!action.empty())
        ExecuteAction(hwnd, action, focused);
}

// === キー・マウス割り当ての振り分け ===

static bool g_swallowUp[(int)MouseCode::DoubleClick + 1] = {}; // 対応する UP を消費するボタン
static bool g_suppressAltUp = false; // Alt 併用の実行後、Alt 解放でメニューを開かない

static bool IsWindowClass(HWND hwnd, const wchar_t* name)
{
    wchar_t cls[64] = {};
    return hwnd && GetClassNameW(hwnd, cls, 64) && _wcsicmp(cls, name) == 0;
}

// ビューアーまたは動画描画面か（再生コントロールバーは除く）
static bool IsViewerSurface(HWND hwnd)
{
    auto within = [hwnd](HWND parent) { return parent && (hwnd == parent || IsChild(parent, hwnd)); };
    if (!hwnd || IsWindowClass(hwnd, L"KarikariMediaControl")) return false;
    return within(g_app.wnd.hwndViewer) || within(g_app.wnd.hwndMediaPlayer);
}

static KeyCombo WithModifiers(KeyCombo kc)
{
    kc.ctrl = GetKeyState(VK_CONTROL) < 0;
    kc.shift = GetKeyState(VK_SHIFT) < 0;
    kc.alt = GetKeyState(VK_MENU) < 0;
    return kc;
}

static bool RunCombo(const KeyCombo& kc, int count = 1)
{
    std::wstring action = FindAction(kc);
    if (action.empty()) return false;
    if (kc.alt) g_suppressAltUp = true;
    HWND main = g_app.wnd.hwndMain;
    for (int i = 0; i < count && IsWindow(main) && IsWindowEnabled(main); i++)
        ExecuteAction(main, action, GetFocus());
    return true;
}

static bool HandleBoundKey(UINT vk)
{
    if (vk == VK_PROCESSKEY || vk == VK_PACKET) return false;
    HWND focused = GetFocus();
    if (IsWindowClass(focused, L"Edit")) return false; // 文字入力・名前変更中
    if ((vk == VK_SPACE || vk == VK_RETURN) && IsWindowClass(focused, L"Button")) return false;

    KeyCombo kc;
    kc.vk = vk;
    kc = WithModifiers(kc);
    // 修飾なし ↑/↓ はツリー・リストの既存処理に任せる
    if ((vk == VK_UP || vk == VK_DOWN) && !kc.ctrl && !kc.shift && !kc.alt) return false;
    return RunCombo(kc);
}

// --- マウスボタン長押しの連続実行 ---
// キーは OS が WM_KEYDOWN を繰り返すが、マウスの DOWN は1回なのでタイマーで補う。
static UINT_PTR g_holdTimer = 0;
static KeyCombo g_holdCombo;
static std::wstring g_holdAction;

// 連続実行してよいアクションか（全画面・削除などは誤連打を防ぐため1回のみ）
static bool IsRepeatableAction(const std::wstring& a)
{
    return a == L"prev_page" || a == L"next_page"
        || a == L"zoom_in" || a == L"zoom_out"
        || a == L"zoom_in_smooth" || a == L"zoom_out_smooth";
}

// Windows のキーリピート設定に合わせる
static UINT HoldDelayMs()
{
    int v = 1; // 0-3 → 250-1000ms
    SystemParametersInfoW(SPI_GETKEYBOARDDELAY, 0, &v, 0);
    return 250u * (UINT)(std::clamp(v, 0, 3) + 1);
}

static UINT HoldIntervalMs()
{
    DWORD v = 31; // 0-31 → 約2.5-30回/秒
    SystemParametersInfoW(SPI_GETKEYBOARDSPEED, 0, &v, 0);
    return (UINT)(1000.0 / (2.5 + 27.5 * (std::min)(v, (DWORD)31) / 31.0));
}

// 物理ボタンが押されているか（ウィンドウ外で離されて UP が届かない場合にも検出できる）
static bool IsButtonHeld(MouseCode code)
{
    int vk = 0;
    bool swapped = GetSystemMetrics(SM_SWAPBUTTON) != 0; // GetAsyncKeyState は物理ボタン基準
    switch (code)
    {
    case MouseCode::Left:   vk = swapped ? VK_RBUTTON : VK_LBUTTON; break;
    case MouseCode::Right:  vk = swapped ? VK_LBUTTON : VK_RBUTTON; break;
    case MouseCode::Middle: vk = VK_MBUTTON; break;
    case MouseCode::X1:     vk = VK_XBUTTON1; break;
    case MouseCode::X2:     vk = VK_XBUTTON2; break;
    default: return false;
    }
    return GetAsyncKeyState(vk) < 0;
}

static void StopHold()
{
    if (g_holdTimer) KillTimer(nullptr, g_holdTimer);
    g_holdTimer = 0;
}

static void CALLBACK HoldTimerProc(HWND, UINT, UINT_PTR id, DWORD)
{
    if (id != g_holdTimer) return; // 停止後に届いた古いタイマー
    HWND main = g_app.wnd.hwndMain;
    if (!IsWindow(main) || !IsWindowEnabled(main) || GetForegroundWindow() != main
        || !IsButtonHeld(g_holdCombo.mouse)
        || !SameCombo(g_holdCombo, WithModifiers(g_holdCombo))
        || FindAction(g_holdCombo) != g_holdAction)
    {
        StopHold();
        return;
    }
    SetTimer(nullptr, g_holdTimer, HoldIntervalMs(), HoldTimerProc);
    RunCombo(g_holdCombo);
}

static void StartHold(const KeyCombo& kc)
{
    StopHold();
    std::wstring action = FindAction(kc);
    if (!IsRepeatableAction(action)) return;
    g_holdCombo = kc;
    g_holdAction = action;
    g_holdTimer = SetTimer(nullptr, 0, HoldDelayMs(), HoldTimerProc);
}

static bool HandleButtonDown(const MSG& msg, MouseCode code)
{
    StopHold(); // 別のボタンを押したら止める
    g_swallowUp[(int)code] = false;
    KeyCombo kc = WithModifiers(MakeMouseCombo(code));
    if (!IsAssignable(kc)) return false;
    if ((code == MouseCode::Left || code == MouseCode::Right) && !IsViewerSurface(msg.hwnd)) return false;
    if (FindAction(kc).empty()) return false;
    // アクションがモーダル表示する場合に備え、実行前に立てる
    g_swallowUp[(int)code] = true;
    StartHold(kc);
    return RunCombo(kc);
}

static bool HandleButtonUp(MouseCode code)
{
    if (g_holdCombo.mouse == code) StopHold();
    bool swallow = g_swallowUp[(int)code];
    g_swallowUp[(int)code] = false;
    return swallow;
}

static bool HandleWheel(const MSG& msg)
{
    static int accum = 0;
    static KeyCombo last;
    static HWND lastTarget = nullptr;

    POINT pt = { GET_X_LPARAM(msg.lParam), GET_Y_LPARAM(msg.lParam) };
    HWND target = WindowFromPoint(pt);
    if (!IsViewerSurface(target)) { accum = 0; return false; }

    int delta = GET_WHEEL_DELTA_WPARAM(msg.wParam);
    bool tilt = (msg.message == WM_MOUSEHWHEEL);
    MouseCode code = tilt ? (delta > 0 ? MouseCode::TiltRight : MouseCode::TiltLeft)
                          : (delta > 0 ? MouseCode::WheelUp : MouseCode::WheelDown);
    KeyCombo kc = WithModifiers(MakeMouseCombo(code));
    if (!SameCombo(kc, last) || target != lastTarget) accum = 0;
    last = kc;
    lastTarget = target;

    if (FindAction(kc).empty()) return false;
    int steps = TakeWheelSteps(accum, delta);
    if (steps != 0) RunCombo(kc, steps < 0 ? -steps : steps);
    return true;
}

bool PreDispatchInput(const MSG& msg)
{
    bool key = msg.message >= WM_KEYFIRST && msg.message <= WM_KEYLAST;
    bool mouse = msg.message >= WM_MOUSEFIRST && msg.message <= WM_MOUSELAST;
    if (!key && !mouse) return false;

    HWND main = g_app.wnd.hwndMain;
    if (!main || GetAncestor(msg.hwnd, GA_ROOT) != main || !IsWindowEnabled(main)) return false;

    auto xCode = [&msg] { return GET_XBUTTON_WPARAM(msg.wParam) == XBUTTON1 ? MouseCode::X1 : MouseCode::X2; };
    switch (msg.message)
    {
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (msg.wParam == VK_MENU)
        {
            if (!(msg.lParam & (1 << 30))) g_suppressAltUp = false; // 新しい押下
            return false;
        }
        return HandleBoundKey((UINT)msg.wParam);
    case WM_KEYUP:
    case WM_SYSKEYUP:
        if (msg.wParam == VK_MENU && g_suppressAltUp)
        {
            g_suppressAltUp = false;
            return true;
        }
        return false;

    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: return HandleButtonDown(msg, MouseCode::Left);
    case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: return HandleButtonDown(msg, MouseCode::Right);
    case WM_MBUTTONDOWN: case WM_MBUTTONDBLCLK: return HandleButtonDown(msg, MouseCode::Middle);
    case WM_XBUTTONDOWN: case WM_XBUTTONDBLCLK: return HandleButtonDown(msg, xCode());
    case WM_LBUTTONUP: return HandleButtonUp(MouseCode::Left);
    case WM_RBUTTONUP: return HandleButtonUp(MouseCode::Right);
    case WM_MBUTTONUP: return HandleButtonUp(MouseCode::Middle);
    case WM_XBUTTONUP: return HandleButtonUp(xCode());

    case WM_MOUSEWHEEL:
    case WM_MOUSEHWHEEL:
        return HandleWheel(msg);
    }
    return false;
}

bool HandleAppCommand(HWND hwnd, LPARAM lParam)
{
    // マウスのサイドボタンは WM_XBUTTON 側で処理する
    if (!IsWindowEnabled(hwnd) || GET_DEVICE_LPARAM(lParam) == FAPPCOMMAND_MOUSE) return false;
    UINT vk = AppCommandToVk(GET_APPCOMMAND_LPARAM(lParam));
    return vk && HandleBoundKey(vk);
}

void PostDoubleClick()
{
    if (IsAssignable(WithModifiers(MakeMouseCombo(MouseCode::DoubleClick))))
        PostMessageW(g_app.wnd.hwndMain, WM_INPUT_DBLCLICK, 0, 0);
}

void HandleDoubleClick()
{
    RunCombo(MakeMouseCombo(MouseCode::DoubleClick));
}
