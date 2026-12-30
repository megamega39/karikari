#include "command.h"
#include "network_path.h"
#include "detach.h"
#include "shell_open.h"
#include "viewer.h"
#include "viewer_toolbar.h"
#include "toolbar_custom.h"
#include "context_menu.h"
#include "bookshelf.h"
#include "navbar.h"
#include "addressbar.h"
#include "tree.h"
#include "shelfview.h"
#include "filelist.h"
#include "nav.h"
#include "settings.h"
#include "upscale.h"
#include "input_utils.h"
#include "history.h"
#include "stars.h"
#include "rating.h"
#include "archive.h"
#include "media.h"
#include "window.h"
#include "help.h"
#include "i18n.h"
#include "file_utils.h"
#include "gesture_overlay.h"
#include "slideshow.h"
#include "correction_view.h"
#include "correction_dialog.h"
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
    owner = PopupOwner(owner);
    struct ThreadData {
        HWND owner;
        bool folderMode;
        std::wstring result;
    std::wstring mediaLabel = I18nGet(L"open.media"), allLabel = I18nGet(L"open.all"); // 作る側のスレッドで控える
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
                const std::wstring media = td->mediaLabel, all = td->allLabel;
                // 一覧に出る拡張子と同じものを並べる（*.jpg;*.png;...）
                std::wstring spec;
                auto addExts = [&spec](auto& exts) {
                    for (auto e : exts) { if (!spec.empty()) spec += L';'; spec += L'*'; spec += e; }
                };
                addExts(kImageExts); addExts(kArchiveExts); addExts(kVideoExts); addExts(kAudioExts);
                COMDLG_FILTERSPEC filters[] = {
                    { media.c_str(), spec.c_str() },
                    { all.c_str(), L"*.*" },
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
static void UpdateFolderLabel()
{
    if (g_app.wnd.hwndFolderLabel)
        SetWindowTextW(g_app.wnd.hwndFolderLabel, I18nGet(L"ui.folder").c_str());
}

static void RevealCurrentPath()
{
    if (g_app.nav.inArchiveMode && !g_app.nav.currentArchive.empty())
        SelectTreePath(g_app.nav.currentArchive);
    else if (!g_app.nav.currentFolder.empty())
        SelectTreePath(g_app.nav.currentFolder);
}

// 開いている場所をツリーに出す。見えていなければ、中ほどに来るようにスクロールする
static void RevealInTree()
{
    HWND tree = g_app.wnd.hwndTree;
    auto position = [tree] {
        SCROLLINFO si = {};
        si.cbSize = sizeof(si);
        si.fMask = SIF_POS;
        GetScrollInfo(tree, SB_VERT, &si);
        return si.nPos;
    };
    const int before = position();
    RevealCurrentPath();
    HTREEITEM sel = TreeView_GetSelection(tree);
    RECT row, rc;
    if (!sel || position() == before || !TreeView_GetItemRect(tree, sel, &row, FALSE)) return;
    GetClientRect(tree, &rc);
    const int height = std::max(1L, row.bottom - row.top);
    // 行が中ほどに来るまで、1行ずつ送る
    const int lines = (int)row.top / height - (int)rc.bottom / height / 2;
    for (int n = std::abs(lines); n > 0; n--)
        SendMessageW(tree, WM_VSCROLL, lines > 0 ? SB_LINEDOWN : SB_LINEUP, 0);
    SendMessageW(tree, WM_VSCROLL, SB_ENDSCROLL, 0);
}

// 並び順を変えて保存する
static void ApplyTreeSort(TreeSortMode mode, bool descending)
{
    if (mode == GetTreeSortMode() && descending == GetTreeSortDescending()) return;
    SetTreeSortMode(mode, descending);
    ShelfViewResort(); // 右の画面もツリーと同じ並びに
    AppSettings s;
    LoadSettings(s);
    const wchar_t* modeNames[] = { L"Name", L"Date", L"Size", L"Type" };
    s.treeSortMode = modeNames[(int)mode];
    s.treeSortDescending = descending;
    SaveSettings(s);
    UpdateSortButtonLabels();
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
            ReloadArchiveAsync(); // 裏で開き直す（大きい書庫・HDD 上の書庫で画面を止めない）
        }
        else if (!g_app.nav.currentFolder.empty())
        {
            if (IsUncPath(g_app.nav.currentFolder)) ReloadFolderOnChange(); // NAS は裏で読み直す（切れていても止まらない）
            else ReloadFolder();
        }
        ForgetNetwork();    // NAS・パソコンも探し直す
        ForgetDriveNames(); // ドライブの名前を付け替えた時に、F5 で直るように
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
            UpdateFolderLabel();
            LayoutChildren(hwnd);
            RevealCurrentPath();
            break;
        }
        // 他モード → 履歴モードへ。右には履歴の表紙を並べる（★画面と同じ）
        EnterHistoryMode();
        ShowHistoryScreen();
        break;
    }

    // ★画面（トグル：もう一度押すと通常に戻る）。左に★の一覧、右に★の並び
    case IDM_NAV_STARS:
    {
        if (GetTreeMode() == 3)
        {
            ShowNormalTree();
            UpdateFolderLabel();
            LayoutChildren(hwnd);
            RevealCurrentPath();
            break;
        }
        EnterStarsMode();
        ShowStarsScreen();
        break;
    }

    // 深い絞り込み（絞り込み欄の横のトグル・Ctrl+Shift+F）。オンの間、ツリーの絞り込み欄は Enter で選んでいるフォルダから下を探す
    case IDM_NAV_SEARCH:
        if (IsTreeDeepSearch()) SetTreeDeepSearch(false);
        else BeginDeepSearchAt(L"");
        break;

    // 本棚表示（トグル：もう一度押すと通常に戻る）
    case IDM_NAV_BOOKSHELF:
    {
        if (GetTreeMode() == 1)
        {
            // 本棚モード解除 → 通常モードへ
            ShowNormalTree();
            UpdateFolderLabel();
            LayoutChildren(hwnd);
            RevealCurrentPath();
            break;
        }
        // 通常モードの展開状態を保存
        if (GetTreeMode() == 0) SaveNormalTreeState();
        // 他モード → 本棚モードへ
        UpdateSortButtonLabels();
        g_app.isRevealing = true; // ツリー再構築中のTVN_SELCHANGED抑制
        ShowBookshelfTree();
        g_app.isRevealing = false;
        // 本棚画面に棚の一覧を出す（そこから棚に入る）
        SelectBookshelfNode(L"BOOKSHELF_ROOT");
        ShowShelfLevel(L"");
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
        g_app.viewer.scrollX = 0.0f; // 動かした位置も真ん中に戻す
        g_app.viewer.scrollY = 0.0f;
        InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
        UpdateZoomLabel();
        break;

    // ビューアー - 表示モード
    case IDM_VIEW_AUTO:    ViewerSetViewMode(0); break;
    case IDM_VIEW_SINGLE:  ViewerSetViewMode(1); break;
    case IDM_VIEW_SPREAD:  ViewerSetViewMode(2); break;
    case IDM_VIEW_BINDING: ViewerToggleBinding(); break;
    case IDM_VIEW_ROTATE_CW: ViewerRotateCW(); break;
    case IDM_VIEW_KEEP_ZOOM:
    {
        // 設定画面の「ページを替えても拡大率を保つ」と同じ値を切り替えて保存する
        AppSettings s;
        LoadSettings(s);
        s.keepZoom = !s.keepZoom;
        SaveSettings(s);
        InvalidateSettingsCache();
        break;
    }
    case IDM_VIEW_ENLARGE:
    {
        // 「ウィンドウに合わせる」で小さい画像も拡大するか。設定に保存し、次の起動でも引き継ぐ
        AppSettings s;
        LoadSettings(s);
        s.enlargeSmallImages = !s.enlargeSmallImages;
        SaveSettings(s);
        InvalidateSettingsCache();
        InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
        break;
    }
    case IDM_VIEW_ARCHIVE_LIST:
    {
        // 書庫を開いたら、まずサムネイル一覧を出すか。次に書庫を開いた時から効く
        AppSettings s;
        LoadSettings(s);
        s.archiveOpenList = !s.archiveOpenList;
        SaveSettings(s);
        InvalidateSettingsCache();
        break;
    }
    case IDM_VIEW_SLIDESHOW:
        SlideshowToggle();
        break;

    case IDM_VIEW_CORRECTION:
        ToggleCorrectionDialog();
        break;

    case IDM_VIEW_DETACH:
        ToggleViewerDetach();
        break;

    case IDM_VIEW_CLICK_ZONES:
    {
        // 画像の端のクリックでページを送るか
        AppSettings s;
        LoadSettings(s);
        s.clickZones = !s.clickZones;
        SaveSettings(s);
        InvalidateSettingsCache();
        ViewerClickZonesChanged(); // オフにした時に端の案内を消す
        break;
    }

    // ホバープレビュー ON/OFF
    case IDM_NAV_HOVER:
    {
        g_app.hoverPreviewEnabled = !g_app.hoverPreviewEnabled;
        NavBarCheck(IDM_NAV_HOVER, g_app.hoverPreviewEnabled);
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
        // ツールバーだけを隠していて、ほかに消える物が無い時は、押しても何も起きないように見えるのでツールバーを出す
        if (g_app.showBars && GetCachedSettings().hideViewerToolbar && !g_app.showAddressBar && !g_app.showStatusBar)
        {
            HandleCommand(hwnd, IDM_NAV_TOGGLE_VIEWER_TB);
            break;
        }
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
        RECT rc; GetClientRect(g_app.wnd.hwndMain, &rc);
        SendMessageW(g_app.wnd.hwndMain, WM_SIZE, 0, MAKELPARAM(rc.right, rc.bottom));
        AppSettings ss = GetCachedSettings();
        ss.showNavBar = g_app.showNavBar;
        SaveSettings(ss);
        break;
    }

    // アドレスバーだけの表示切替
    case IDM_NAV_TOGGLE_ADDRESSBAR:
    {
        g_app.showAddressBar = !g_app.showAddressBar;
        LayoutChildren(g_app.wnd.hwndMain);
        AppSettings ss;
        LoadSettings(ss);
        ss.showAddressBar = g_app.showAddressBar;
        SaveSettings(ss);
        InvalidateSettingsCache();
        break;
    }

    // サイドバー（ツリー + ファイルリスト）表示切替
    case IDM_NAV_TOGGLE_SIDEBAR:
    {
        g_app.showSidebar = !g_app.showSidebar;
        RECT rc; GetClientRect(g_app.wnd.hwndMain, &rc);
        SendMessageW(g_app.wnd.hwndMain, WM_SIZE, 0, MAKELPARAM(rc.right, rc.bottom));
        AppSettings ss = GetCachedSettings();
        ss.showSidebar = g_app.showSidebar;
        SaveSettings(ss);
        break;
    }

    // 右の画面のツールバーだけを隠す・出す
    case IDM_NAV_TOGGLE_VIEWER_TB:
    {
        if (g_app.simpleMode) { HandleCommand(hwnd, IDM_NAV_SIMPLE_VIEWER_TB); break; } // シンプルモードは専用の設定で
        AppSettings ss;
        LoadSettings(ss);
        // 「バーを隠す」で消えている時に押したら、出したいという事なので、そちらを戻す
        ss.hideViewerToolbar = g_app.showBars && !ss.hideViewerToolbar;
        ss.showBars = g_app.showBars = true;
        SaveSettings(ss);
        InvalidateSettingsCache();
        LayoutChildren(g_app.wnd.hwndMain);
        break;
    }

    // ファイル一覧だけを隠す・出す
    case IDM_NAV_TOGGLE_FILELIST:
    {
        AppSettings ss;
        LoadSettings(ss);
        ss.hideFileList = !ss.hideFileList;
        SaveSettings(ss);
        InvalidateSettingsCache();
        FileListHiddenChanged();
        break;
    }

    // 設定 / ヘルプ
    case IDM_NAV_SETTINGS: ShowSettingsDialog(hwnd); break;
    case IDM_NAV_HELP:
        SendMessageW(hwnd, WM_KEYDOWN, VK_F1, 0); // F1 と同じ
        break;

    // ファイル（STA ワーカースレッドでダイアログ表示、メインスレッドは協調ポンプ）
    case IDM_FILE_OPEN:
    case IDM_FILE_OPEN_FOLDER:
    {
        std::wstring path = ShowFileDialogOnSTA(hwnd, cmd == IDM_FILE_OPEN_FOLDER);
        if (!path.empty()) NavigateTo(path);
        break;
    }
    case IDM_VIEW_FULLSCREEN:
        ToggleFullscreen(hwnd);
        break;

    // シンプルモード（バーを隠す。サイドバーは残す）
    case IDM_NAV_SIMPLE_MODE:
    {
        g_app.simpleMode = !g_app.simpleMode;
        // 全画面モード中なら先に解除
        if (g_app.simpleMode && g_app.isFullscreen) ToggleFullscreen(hwnd);
        LayoutChildren(hwnd);
        // 全画面への出入りでは一時的に外れるだけなので、ここでだけ保存する
        AppSettings ss;
        LoadSettings(ss);
        ss.simpleMode = g_app.simpleMode;
        SaveSettings(ss);
        break;
    }

    // シンプルモードでビューアーのツールバーを出す・隠す（小さなツールバーのボタン）
    case IDM_NAV_SIMPLE_VIEWER_TB:
    {
        g_app.simpleViewerToolbar = !g_app.simpleViewerToolbar;
        if (g_app.wnd.hwndSideNavRight)
            SendMessageW(g_app.wnd.hwndSideNavRight, TB_CHECKBUTTON, IDM_NAV_SIMPLE_VIEWER_TB, MAKELONG(g_app.simpleViewerToolbar, 0));
        LayoutChildren(hwnd);
        AppSettings ss;
        LoadSettings(ss);
        ss.simpleViewerToolbar = g_app.simpleViewerToolbar;
        SaveSettings(ss);
        break;
    }

    // リスト/グリッド表示切替
    case IDM_NAV_LIST: SwitchToListView(); break;
    case IDM_NAV_GRID: SwitchToGridView(); break;

    case IDM_BOOKSHELF_CLEAR:
    {
        if (GetTreeMode() == 3) // 同じ見出しを★でも使う。本棚には触らない
        {
            if (!StarsGetAll().empty() && MessageBoxW(hwnd, I18nGet(L"dlg.starsclear").c_str(), I18nGet(L"dlg.confirm").c_str(),
                MB_YESNO | MB_ICONQUESTION) == IDYES)
            {
                StarsClear();
                OnStarsChanged();
            }
            break;
        }
        if (MessageBoxW(hwnd, I18nGet(L"dlg.bookshelfclear").c_str(), I18nGet(L"dlg.confirm").c_str(),
            MB_YESNO | MB_ICONQUESTION) == IDYES)
        {
            BookshelfClear();
            if (GetTreeMode() == 1) ShowBookshelfTree();
        }
        break;
    }

    case IDM_TREE_REVEAL:
        RevealInTree();
        break;

    case IDM_TREE_TOP:
    case IDM_TREE_BOTTOM: // スクロールだけを動かす（選択は変えない）
        SendMessageW(g_app.wnd.hwndTree, WM_VSCROLL, cmd == IDM_TREE_TOP ? SB_TOP : SB_BOTTOM, 0);
        SendMessageW(g_app.wnd.hwndTree, WM_VSCROLL, SB_ENDSCROLL, 0);
        break;

    case IDM_TREE_SORT_DIR:
        ApplyTreeSort(GetTreeSortMode(), !GetTreeSortDescending());
        break;

    case IDM_BOOKSHELF_SORT:
    case IDM_TREE_SORT:
    {
        // ソートドロップダウンメニュー表示
        HMENU hMenu = CreatePopupMenu();
        TreeSortMode curMode = GetTreeSortMode();
        AppendMenuW(hMenu, MF_STRING | (curMode == SortByName ? MF_CHECKED : 0), 2510, I18nGet(L"list.name").c_str());
        AppendMenuW(hMenu, MF_STRING | (curMode == SortByDate ? MF_CHECKED : 0), 2511, I18nGet(L"list.date").c_str());
        AppendMenuW(hMenu, MF_STRING | (curMode == SortBySize ? MF_CHECKED : 0), 2512, I18nGet(L"list.size").c_str());
        AppendMenuW(hMenu, MF_STRING | (curMode == SortByType ? MF_CHECKED : 0), 2513, I18nGet(L"list.type").c_str());

        RECT rc;
        HWND sortBtn = (cmd == IDM_BOOKSHELF_SORT) ?
            g_app.wnd.hwndBookshelfSortBtn : g_app.wnd.hwndTreeSortBtn;
        GetWindowRect(sortBtn, &rc);
        int sortCmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN,
                                 rc.left, rc.bottom, 0, hwnd, nullptr);
        DestroyMenu(hMenu);

        // 向きは変えない（昇順・降順のボタンで変える）
        if (sortCmd >= 2510 && sortCmd <= 2513)
            ApplyTreeSort((TreeSortMode)(sortCmd - 2510), GetTreeSortDescending());
        break;
    }
    }

    // ビューアーツールバーのボタン状態を更新
    UpdateViewerToolbarState();

    // ナビバー（とシンプルモードの小さなツールバー）の本棚・履歴・★ボタンのハイライト更新
    NavBarCheck(IDM_NAV_BOOKSHELF, GetTreeMode() == 1);
    NavBarCheck(IDM_NAV_HISTORY, GetTreeMode() == 2);
    NavBarCheck(IDM_NAV_STARS, GetTreeMode() == 3);
}

static void ExecuteAction(HWND hwnd, const std::wstring& action, HWND focused);

void BeginDeepSearchAt(const std::wstring& scope)
{
    HWND hwnd = g_app.wnd.hwndMain;
    if (!hwnd) return;
    if (GetTreeMode() != 0)
    {
        // 深い絞り込みは通常のツリーで行う
        ShowNormalTree();
        UpdateFolderLabel();
        LayoutChildren(hwnd);
        RevealCurrentPath();
    }
    if (!g_app.showSidebar) HandleCommand(hwnd, IDM_NAV_TOGGLE_SIDEBAR); // 欄が見えるように
    SetTreeDeepSearch(true);
    if (!scope.empty()) SetTreeDeepScope(scope);
    if (HWND box = g_app.wnd.hwndTreeFilter)
    {
        SetFocus(box);
        SendMessageW(box, EM_SETSEL, 0, -1);
    }
}

// 設定 hideFileList が替わった後に呼ぶ: フォーカスと配置を合わせる
void FileListHiddenChanged()
{
    const bool hide = GetCachedSettings().hideFileList;
    const HWND focus = GetFocus();
    if (hide && focus && (focus == g_app.wnd.hwndList || focus == g_app.wnd.hwndFilterBox))
        SetFocus(g_app.wnd.hwndMain); // 見えない所にキー入力が行かないように
    LayoutChildren(g_app.wnd.hwndMain);
}

// 画像だけ表示: シンプルモードにしてサイドバーも隠す。もう一度で入る前の状態に戻す
static void ToggleImageOnly(HWND hwnd)
{
    static bool remembered = false, prevSimple = false, prevSidebar = true;
    const bool imageOnly = g_app.simpleMode && !g_app.showSidebar;
    if (imageOnly)
    {
        // 入る前を覚えていない時（起動した時からこの状態など）は、ふつうの表示に戻す
        g_app.simpleMode = remembered ? prevSimple : false;
        g_app.showSidebar = remembered ? prevSidebar : true;
        if (g_app.simpleMode && !g_app.showSidebar) { g_app.simpleMode = false; g_app.showSidebar = true; }
        remembered = false;
    }
    else
    {
        prevSimple = g_app.simpleMode;
        prevSidebar = g_app.showSidebar;
        remembered = true;
        if (g_app.isFullscreen) ToggleFullscreen(hwnd); // シンプルモードの操作と同じく、先に全画面を解く
        g_app.simpleMode = true;
        g_app.showSidebar = false;
    }
    LayoutChildren(hwnd);
    AppSettings ss;
    LoadSettings(ss);
    ss.simpleMode = g_app.simpleMode;
    ss.showSidebar = g_app.showSidebar;
    SaveSettings(ss);
}

void RunViewerAction(const std::wstring& action)
{
    if (action.empty()) return;
    // 本棚・履歴・★は、もうそのモードでも（ボタンのように通常へ戻さず）右に一覧を出す
    const int mode = GetTreeMode();
    if (action == L"bookshelf" && mode == 1)
    {
        // 今見ている本の棚の並び（分からなければ棚の一覧）
        HTREEITEM sel = g_app.wnd.hwndTree ? TreeView_GetSelection(g_app.wnd.hwndTree) : nullptr;
        const std::wstring cat = ShelfIdOfTreeItem(sel);
        SelectBookshelfNode(cat.empty() ? L"BOOKSHELF_ROOT" : L"CAT:" + cat);
        ShowShelfLevel(cat);
        return;
    }
    if (action == L"history" && mode == 2) { ShowHistoryScreen(); return; }
    if (action == L"stars" && mode == 3) { ShowStarsScreen(); return; }
    ExecuteAction(g_app.wnd.hwndMain, action, g_app.wnd.hwndViewer);
}

static void ExecuteAction(HWND hwnd, const std::wstring& action, HWND focused)
{
    // ナビゲーション
    if (action == L"prev_page")
        GoToPrevView();
    else if (action == L"next_page")
        GoToNextView();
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
    else if (action == L"toggle_enlarge") HandleCommand(hwnd, IDM_VIEW_ENLARGE);
    else if (action == L"toggle_archive_list") HandleCommand(hwnd, IDM_VIEW_ARCHIVE_LIST);
    else if (action == L"page_list")
    {
        // 見ている書庫のページ・フォルダの中身のサムネイルの並びを出す（見ていた所を選んだ状態で）
        if (g_app.nav.inArchiveMode) ShelfViewReturnToArchive(true);
        else ShelfViewReturnToFolder();
    }
    else if (action == L"toggle_click_zones") HandleCommand(hwnd, IDM_VIEW_CLICK_ZONES);
    else if (action == L"slideshow")      SlideshowToggle();
    else if (action == L"correction")     HandleCommand(hwnd, IDM_VIEW_CORRECTION);
    else if (action == L"correction_toggle") CorrectionToggle();
    else if (action == L"ai_upscale")     UpscaleToggle();
    else if (action == L"page_gauge_always") ViewerPageGaugeToggleAlways();
    else if (action == L"slideshow_shuffle") SlideshowToggleShuffle();
    else if (action == L"search")         HandleCommand(hwnd, IDM_NAV_SEARCH);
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
    else if (action == L"zoom_reset") HandleCommand(hwnd, IDM_VIEW_ZOOM_RESET);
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
        if (sel >= 0 && sel < (int)g_app.nav.fileItems.size() && !g_app.nav.inArchiveMode)
            DeleteFileWithUI(hwnd, g_app.nav.fileItems[sel].fullPath);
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
    else if (action == L"stars")          HandleCommand(hwnd, IDM_NAV_STARS);
    else if (action.size() == 6 && action.compare(0, 5, L"rate_") == 0) RateCurrent(action[5] - L'0');
    else if (action == L"detach_viewer")  HandleCommand(hwnd, IDM_VIEW_DETACH);
    else if (action == L"detached_toolbar") ViewerDetachToggleToolbar();
    else if (action == L"keep_zoom")      HandleCommand(hwnd, IDM_VIEW_KEEP_ZOOM);
    else if (action == L"simple_viewer_toolbar") HandleCommand(hwnd, IDM_NAV_SIMPLE_VIEWER_TB);
    else if (action == L"list_view")      HandleCommand(hwnd, IDM_NAV_LIST);
    else if (action == L"grid_view")      HandleCommand(hwnd, IDM_NAV_GRID);
    else if (action == L"hover_preview")  HandleCommand(hwnd, IDM_NAV_HOVER);
    else if (action == L"settings")       HandleCommand(hwnd, IDM_NAV_SETTINGS);
    else if (action == L"toggle_bars")    HandleCommand(hwnd, IDM_NAV_TOGGLE_BARS);
    else if (action == L"toggle_sidebar") HandleCommand(hwnd, IDM_NAV_TOGGLE_SIDEBAR);
    else if (action == L"toggle_file_list") HandleCommand(hwnd, IDM_NAV_TOGGLE_FILELIST);
    else if (action == L"toggle_viewer_toolbar") HandleCommand(hwnd, IDM_NAV_TOGGLE_VIEWER_TB);
    else if (action == L"toggle_navbar")  HandleCommand(hwnd, IDM_NAV_TOGGLE_NAVBAR);
    else if (action == L"toggle_addressbar") HandleCommand(hwnd, IDM_NAV_TOGGLE_ADDRESSBAR);
    else if (action == L"simple_mode")    HandleCommand(hwnd, IDM_NAV_SIMPLE_MODE);
    else if (action == L"image_only")     ToggleImageOnly(hwnd);
    else if (action == L"file_open")      HandleCommand(hwnd, IDM_FILE_OPEN);
    else if (action == L"file_open_folder") HandleCommand(hwnd, IDM_FILE_OPEN_FOLDER);

    // キーで表示方法・綴じ方向を変えた時も、ツールバーのボタンの押下状態を合わせる
    UpdateViewerToolbarState();
}

void HandleKeyDown(HWND hwnd, WPARAM vk)
{
    HWND focused = GetFocus();

    // テキスト入力中はEsc以外スキップ
    if (focused == g_app.wnd.hwndAddressEdit ||
        focused == g_app.wnd.hwndFilterBox ||
        focused == g_app.wnd.hwndTreeFilter ||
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

bool RunBoundKey(UINT vk) { return HandleBoundKey(vk); }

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
    if (!IsWindow(main) || !IsWindowEnabled(main) || !IsAppRootWindow(GetForegroundWindow())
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

// 左ボタンは押しただけではジェスチャーにしない（クリック・ダブルクリック・動画の再生/停止に使う）。
// 押した入力はそのままビューアーへ流し、1画目が決まった時にジェスチャーへ切り替える。
// 保留するのは修飾キーなしの時だけで、修飾なしの左クリックには割り当てがない（IsAssignable）ので、クリックを待たせる必要はない
static struct
{
    bool active = false;
    HWND hwnd = nullptr;
    GestureTracker tracker;
    std::vector<POINT> trail;
} g_leftPending;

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
    HWND shelf = ShelfViewWindow();
    const bool onShelf = shelf && IsWindowVisible(shelf) && (target == shelf || IsChild(shelf, target));
    const bool onGrid = target && target == g_app.wnd.hwndList && FileListIsGrid();
    if (!onShelf && !onGrid && !IsViewerSurface(target)) { accum = 0; return false; }

    int delta = GET_WHEEL_DELTA_WPARAM(msg.wParam);
    bool tilt = (msg.message == WM_MOUSEHWHEEL);
    const bool middle = !tilt && (GET_KEYSTATE_WPARAM(msg.wParam) & MK_MBUTTON); // ホイールを押し込みながら
    MouseCode code = tilt ? (delta > 0 ? MouseCode::TiltRight : MouseCode::TiltLeft)
                   : middle ? (delta > 0 ? MouseCode::MidWheelUp : MouseCode::MidWheelDown)
                          : (delta > 0 ? MouseCode::WheelUp : MouseCode::WheelDown);
    KeyCombo kc = WithModifiers(MakeMouseCombo(code));
    if (!SameCombo(kc, last) || target != lastTarget) accum = 0;
    last = kc;
    lastTarget = target;

    const std::wstring action = FindAction(kc);
    if (onShelf || onGrid)
    {
        // 右の一覧と、左の一覧のグリッドの上: 拡大・縮小の操作でサムネイルの大きさを変える。ほかは一覧のスクロールなどに任せる
        const int dir = (action == L"zoom_in_smooth" || action == L"zoom_in") ? 1
                      : (action == L"zoom_out_smooth" || action == L"zoom_out") ? -1 : 0;
        if (dir == 0) { accum = 0; return false; }
        const int steps = TakeWheelSteps(accum, delta);
        if (steps != 0) (onGrid ? GridViewZoom : ShelfViewZoom)(dir * (steps < 0 ? -steps : steps), pt);
        return true;
    }
    if (action.empty()) return false;
    int steps = TakeWheelSteps(accum, delta);
    if (steps != 0) RunCombo(kc, steps < 0 ? -steps : steps);
    return true;
}

// --- マウスジェスチャー（右ボタンを押したまま動かす） ---
// ビューアーと右の一覧の上で右ボタンを押したら、離すまでの入力をここで受ける。
// 動かして離せばジェスチャーの操作、動かさずに離せば今まで通りの右クリック（メニュー）
static struct
{
    bool active = false;
    bool cancelled = false;   // 左クリックか Esc で取り消した（右を離すまで何もしない）
    bool onShelf = false;     // 右の一覧の上で始めた（ほかはビューアー・動画の面）
    MouseCode button = MouseCode::Right; // 描いているボタン
    HWND capture = nullptr;
    GestureTracker tracker;
    std::vector<POINT> trail; // 軌跡（スクリーン座標）
} g_gesture;

static std::wstring GestureLabel(const GestureTracker& t)
{
    std::wstring arrows = GestureArrows(t.code);
    if (t.tooLong) return arrows + L"…  " + I18nGet(L"gesture.none");
    const std::wstring action = FindAction(MakeGestureCombo(t.code));
    return arrows + L"  " + (action.empty() ? I18nGet(L"gesture.none") : ActionDisplayName(action));
}

static UINT_PTR g_gestureWatch = 0;

static void EndGesture()
{
    if (g_gestureWatch) { KillTimer(nullptr, g_gestureWatch); g_gestureWatch = 0; }
    g_gesture.active = false;
    g_gesture.trail.clear();
    if (g_gesture.capture && GetCapture() == g_gesture.capture) ReleaseCapture();
    g_gesture.capture = nullptr;
    GestureOverlayHide();
}

static void ShowGestureOverlay(POINT pt)
{
    const bool trail = GetCachedSettings().gestureTrail;
    // 線はジェスチャーを始めた窓（切り離したビューアーの窓も）の上に重ねる
    HWND root = g_gesture.capture ? GetAncestor(g_gesture.capture, GA_ROOT) : nullptr;
    GestureOverlayShow(IsAppRootWindow(root) ? root : g_app.wnd.hwndMain, trail ? g_gesture.trail : std::vector<POINT>{},
                       pt, GestureLabel(g_gesture.tracker));
}

// 描いている間に Alt+Tab などで捕捉を失うと、次の入力が来るまで線が残るので、見張って消す。
// ボタンの状態は見ない（離した直後、UP を処理する前に取り消してしまわないように）。
// 捕捉したまま離せば UP は必ずこちらへ来る
static void CALLBACK GestureWatchProc(HWND, UINT, UINT_PTR, DWORD)
{
    if (g_gesture.active && GetCapture() == g_gesture.capture) return;
    g_gesture.cancelled = true;
    EndGesture();
}

static void WatchGesture()
{
    if (!g_gestureWatch) g_gestureWatch = SetTimer(nullptr, 0, 100, GestureWatchProc);
}

static int GestureThreshold() { return MulDiv(20, (int)GetDpiForWindow(g_app.wnd.hwndMain), 96); }

static bool StartGesture(const MSG& msg)
{
    const AppSettings& s = GetCachedSettings();
    if (!s.mouseGesture || !GestureUsesRight(s.gestureButton)) return false;
    HWND shelf = ShelfViewWindow();
    const bool onShelf = shelf && IsWindowVisible(shelf) && (msg.hwnd == shelf || IsChild(shelf, msg.hwnd));
    if (!onShelf && !IsViewerSurface(msg.hwnd)) return false;

    StopHold();
    g_swallowUp[(int)MouseCode::Right] = false;
    g_gesture.active = true;
    g_gesture.cancelled = false;
    g_gesture.onShelf = onShelf;
    g_gesture.button = MouseCode::Right;
    g_gesture.tracker.Start(msg.pt);
    g_gesture.trail.assign(1, msg.pt);
    g_gesture.capture = msg.hwnd;
    SetCapture(msg.hwnd); // 一覧の右ドラッグ・ビューアーのパンに入らないよう、離すまでこちらで受ける
    WatchGesture();
    return true;
}

// 左ボタン: 修飾なしで、ビューアーの面の上、画像を動かせない時だけ保留にする
static void StartLeftPending(const MSG& msg)
{
    g_leftPending.active = false;
    const AppSettings& s = GetCachedSettings();
    if (!s.mouseGesture || !GestureUsesLeft(s.gestureButton)) return;
    if (!IsViewerSurface(msg.hwnd)) return;
    if (GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_SHIFT) < 0 || GetKeyState(VK_MENU) < 0) return;
    const bool onViewer = g_app.wnd.hwndViewer && (msg.hwnd == g_app.wnd.hwndViewer || IsChild(g_app.wnd.hwndViewer, msg.hwnd));
    if (onViewer && ViewerCanPan()) return; // 拡大中などは今まで通り画像を動かす
    if (onViewer && ViewerPageGaugeAt(msg.pt)) return; // ページゲージのドラッグ
    g_leftPending.active = true;
    g_leftPending.hwnd = msg.hwnd;
    g_leftPending.tracker.Start(msg.pt);
    g_leftPending.trail.assign(1, msg.pt);
}

// 保留中の入力。true ならその入力は飲み込む
static bool HandleLeftPending(const MSG& msg)
{
    switch (msg.message)
    {
    case WM_MOUSEMOVE:
        if (!IsButtonHeld(MouseCode::Left) || g_app.viewer.isPanning)
        {
            g_leftPending.active = false;
            return false;
        }
        g_leftPending.tracker.Feed(msg.pt, GestureThreshold());
        g_leftPending.trail.push_back(msg.pt);
        if (!g_leftPending.tracker.HasStroke()) return false;
        // 1画目が決まった: ここからジェスチャー（クリックの割り当ては捨てる）
        g_leftPending.active = false;
        StopHold();
        g_gesture.active = true;
        g_gesture.cancelled = false;
        g_gesture.onShelf = false;
        g_gesture.button = MouseCode::Left;
        g_gesture.tracker = g_leftPending.tracker;
        g_gesture.trail = GetCachedSettings().gestureTrail ? g_leftPending.trail : std::vector<POINT>{};
        g_gesture.capture = g_leftPending.hwnd;
        if (GetCapture() != g_gesture.capture) SetCapture(g_gesture.capture);
        WatchGesture();
        ShowGestureOverlay(msg.pt);
        return true;
    case WM_LBUTTONUP: // 動かさずに離した: ただのクリック
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        g_leftPending.active = false; // ほかの操作が始まった。左はただのクリックとして流す
        return false;
    }
    return false;
}

static void FinishGesture(const MSG& msg)
{
    const bool cancelled = g_gesture.cancelled;
    const bool onShelf = g_gesture.onShelf;
    const GestureTracker t = g_gesture.tracker;
    const MouseCode button = g_gesture.button;
    EndGesture();
    if (cancelled) return;

    HWND main = g_app.wnd.hwndMain;
    if (t.HasStroke() || button != MouseCode::Right) // 左は1画目が決まってから始まるので、いつも画がある
    {
        if (t.tooLong) return;
        const std::wstring action = FindAction(MakeGestureCombo(t.code));
        if (!action.empty()) ExecuteAction(main, action, GetFocus());
        return;
    }
    // 動かさずに離した: Ctrl などを押しながらの右クリックに割り当てがあればそれ、なければメニュー
    const KeyCombo kc = WithModifiers(MakeMouseCombo(MouseCode::Right));
    if (IsAssignable(kc) && RunCombo(kc)) return;
    if (onShelf)
        ShelfViewContextMenuAt(msg.pt);
    else if (g_app.wnd.hwndViewer && (msg.hwnd == g_app.wnd.hwndViewer || IsChild(g_app.wnd.hwndViewer, msg.hwnd)))
        PostMessageW(main, WM_SHOW_CONTEXT_MENU, 1, MAKELPARAM(msg.pt.x, msg.pt.y));
}

// true ならその入力は飲み込む
static bool HandleGestureInput(const MSG& msg)
{
    if (g_leftPending.active && HandleLeftPending(msg)) return true;
    if (!g_gesture.active)
    {
        if (msg.message == WM_RBUTTONDOWN || msg.message == WM_RBUTTONDBLCLK) return StartGesture(msg);
        if (msg.message == WM_LBUTTONDOWN) StartLeftPending(msg); // 入力は飲まない
        return false;
    }

    const bool left = g_gesture.button == MouseCode::Left;
    const UINT upMsg = left ? WM_LBUTTONUP : WM_RBUTTONUP;
    const MouseCode other = left ? MouseCode::Right : MouseCode::Left;

    // 捕捉を失った・ウィンドウの外で離して UP が来なかった
    if (GetCapture() != g_gesture.capture || !IsButtonHeld(g_gesture.button))
    {
        if (msg.message == upMsg) { FinishGesture(msg); return true; }
        g_gesture.cancelled = true;
        EndGesture();
        return false;
    }

    switch (msg.message)
    {
    case WM_MOUSEMOVE:
        if (!g_gesture.cancelled)
        {
            const bool added = g_gesture.tracker.Feed(msg.pt, GestureThreshold());
            const bool trail = GetCachedSettings().gestureTrail;
            if (trail) g_gesture.trail.push_back(msg.pt);
            if (g_gesture.tracker.HasStroke()) ViewerShowCursor(); // 捕捉中はビューアーに動きが届かない
            if (g_gesture.tracker.HasStroke() && (added || trail || g_gesture.tracker.tooLong))
                ShowGestureOverlay(msg.pt);
        }
        return true;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
        if (msg.message == upMsg) FinishGesture(msg);
        return true; // もう片方のボタンの UP は、取り消しで押した分なので飲む
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
        // 描いているのと別のボタンを押したら取り消し
        g_gesture.cancelled = true;
        GestureOverlayHide();
        g_swallowUp[(int)other] = true;
        return true;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (msg.wParam == VK_ESCAPE)
        {
            g_gesture.cancelled = true;
            GestureOverlayHide();
            return true;
        }
        return false;
    }
    return false; // ホイールなどはいつも通り
}

bool PreDispatchInput(const MSG& msg)
{
    bool key = msg.message >= WM_KEYFIRST && msg.message <= WM_KEYLAST;
    bool mouse = msg.message >= WM_MOUSEFIRST && msg.message <= WM_MOUSELAST;
    if (!key && !mouse) return false;

    HWND main = g_app.wnd.hwndMain;
    if (!main || !IsAppRootWindow(GetAncestor(msg.hwnd, GA_ROOT)) || !IsWindowEnabled(main)) return false; // 切り離したビューアーの窓も
    if (ToolbarArrangeInput(msg)) return true;
    if (HandleGestureInput(msg)) return true;

    auto xCode = [&msg] { return GET_XBUTTON_WPARAM(msg.wParam) == XBUTTON1 ? MouseCode::X1 : MouseCode::X2; };
    switch (msg.message)
    {
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (msg.wParam == VK_MENU) return false;
        return HandleBoundKey((UINT)msg.wParam);
    case WM_KEYUP:
    case WM_SYSKEYUP:
        // Alt を離した時は Windows に渡さない。渡すと（Alt+何かを割り当てで使った後も含めて）、
        // メニューバーの無い窓で見えないメニュー待ちになり、次のキーが効かなくなる
        return msg.wParam == VK_MENU;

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
