#pragma once

#define KARIKARI_VERSION L"1.9.4"

#ifndef UNICODE
#define UNICODE
#endif
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <commctrl.h>
#include <atomic>
#include <d2d1_1.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <shellapi.h>
#include <string>
#include <memory>
#include <vector>
#include <algorithm>
#include <unordered_map>

using Microsoft::WRL::ComPtr;

// コントロールID
enum ControlID : UINT {
    IDC_NAVBAR = 100,
    IDC_ADDRESSBAR_LABEL,
    IDC_ADDRESSBAR_EDIT,
    IDC_TREEVIEW,
    IDC_LISTVIEW,
    IDC_VIEWER_TOOLBAR,
    IDC_VIEWER,
    IDC_STATUSBAR,
    IDC_MAIN_SPLITTER,
    IDC_SIDEBAR_SPLITTER,
    IDC_SIDENAV = 140,     // シンプルモードの時だけツリーの上に出す小さなツールバー
    IDC_SIDENAV_RIGHT,     // 同じく右端の組（ツールバー・S・設定・ヘルプ）
};

// ナビバーコマンド
enum NavCommand : UINT {
    IDM_NAV_BACK = 200,
    IDM_NAV_FORWARD,
    IDM_NAV_UP,
    IDM_NAV_REFRESH,
    IDM_NAV_HOVER,
    IDM_NAV_BOOKSHELF,
    IDM_NAV_HISTORY,
    IDM_NAV_LIST,
    IDM_NAV_GRID,
    IDM_NAV_SETTINGS,
    IDM_NAV_HELP,
    IDM_NAV_TOGGLE_BARS,
    IDM_NAV_TOGGLE_SIDEBAR,
    IDM_NAV_TOGGLE_NAVBAR,
    IDM_NAV_TOGGLE_ADDRESSBAR,
    IDM_NAV_SIMPLE_MODE,
    IDM_FILE_OPEN,
    IDM_FILE_OPEN_FOLDER,
    IDM_TREE_SORT = 250,
    IDM_BOOKSHELF_CLEAR = 251,
    IDM_BOOKSHELF_SORT = 252,
    IDM_TREE_TOP = 253,    // ツリーの一番上へ
    IDM_TREE_BOTTOM = 254, // ツリーの一番下へ
    IDM_TREE_REVEAL = 255, // 開いている場所をツリーに表示
    IDM_TREE_SORT_DIR = 256, // 昇順・降順の切り替え
    IDM_NAV_STARS = 257,     // ★画面（切り替え）
    IDM_NAV_SIMPLE_VIEWER_TB = 258, // シンプルモードでビューアーのツールバーを出す・隠す
    IDM_NAV_SEARCH = 259,    // 深い絞り込み（切り替え。絞り込み欄の横のトグル）
    IDM_NAV_TOGGLE_FILELIST = 260, // ファイル一覧だけを隠す・出す（ツリーは残す）
    IDM_NAV_TOGGLE_VIEWER_TB = 261, // 右の画面のツールバーだけを隠す・出す
};

// ビューアーコマンド
enum ViewerCommand : UINT {
    IDM_VIEW_FIRST = 300,
    IDM_VIEW_PREV,
    IDM_VIEW_NEXT,
    IDM_VIEW_LAST,
    IDM_VIEW_FIT_WINDOW,
    IDM_VIEW_FIT_WIDTH,
    IDM_VIEW_FIT_HEIGHT,
    IDM_VIEW_ORIGINAL,
    IDM_VIEW_ZOOMIN,
    IDM_VIEW_ZOOMOUT,
    IDM_VIEW_SINGLE,
    IDM_VIEW_SPREAD,
    IDM_VIEW_AUTO,
    IDM_VIEW_BINDING,
    IDM_VIEW_ZOOM_RESET,
    IDM_VIEW_ROTATE_CW,
    IDM_VIEW_FULLSCREEN,
    IDM_VIEW_KEEP_ZOOM, // ページを替えても拡大率を保つ（切り替え）
    IDM_VIEW_ENLARGE,   // 「ウィンドウに合わせる」で小さい画像も拡大する（切り替え）
    IDM_VIEW_ARCHIVE_LIST, // 書庫を開いたらサムネイル一覧を出す（切り替え）
    IDM_VIEW_CLICK_ZONES,  // 画像の端のクリックでページを送る（切り替え）
    IDM_VIEW_SLIDESHOW,    // 自動ページ送り（切り替え。右クリックで間隔）
    IDM_VIEW_DETACH,       // ビューアーを別の窓に切り離す・戻す（detach.cpp）
    IDM_VIEW_CORRECTION,   // 画像の補正の窓を開く・閉じる（correction_dialog.cpp）
};

// 履歴ドロップダウンメニューID
constexpr UINT IDM_HIST_DROPDOWN_BACK = 2000;
constexpr UINT IDM_HIST_DROPDOWN_FWD = 3000;

// カスタムメッセージ
constexpr UINT WM_SPLITTER_MOVED = WM_APP + 1;
constexpr UINT WM_TOGGLE_FULLSCREEN = WM_APP + 2;
constexpr UINT WM_SHOW_CONTEXT_MENU = WM_APP + 5;
constexpr UINT WM_RESTORE_LAST_PATH = WM_APP + 6;
constexpr UINT WM_ARCHIVE_LOADED = WM_APP + 11;
constexpr UINT WM_ASYNC_SPREAD_DONE = WM_APP + 12;
constexpr UINT WM_STARTUP_NOTICE = WM_APP + 60; // 必要な DLL がないことを知らせる（wParam = StartupNotice）
// WM_DEFERRED_INIT 廃止済み

// スケールモード
enum ScaleMode { FitWindow, FitWidth, FitHeight, Original };

// ファイルアイテム
struct FileItem {
    std::wstring name;
    std::wstring fullPath;
    bool isDirectory;
    ULONGLONG fileSize;
    FILETIME lastWriteTime;
};

// === AppState: 責務ごとに分割 ===

struct WindowHandles {
    HWND hwndMain = nullptr;
    HWND hwndNavBar = nullptr;
    HWND hwndNavBarRight = nullptr;
    HWND hwndSideNav = nullptr;       // シンプルモードの時だけツリーの上に出す ← → ↑ 本棚 履歴 ★
    HWND hwndSideNavRight = nullptr;  // 同じく右端の組（ツールバー・S・設定・ヘルプ）
    HWND hwndAddressLabel = nullptr;
    HWND hwndAddressEdit = nullptr;
    HWND hwndFolderLabel = nullptr;   // 「フォルダ」ラベル
    HWND hwndTreeSortBtn = nullptr;   // ツリーソートボタン
    HWND hwndBookshelfToolbar = nullptr;  // 本棚ツールバー（アイコン+ラベル+全削除+ソート）
    HWND hwndBookshelfSortBtn = nullptr;  // 本棚ソートボタン（ツールバー内、右端に配置）
    HWND hwndTreeHeaderPad = nullptr;       // 見出しの右端（スクロールバーの上）
    HWND hwndTreeSortDirBtn = nullptr;      // 昇順・降順（通常）
    HWND hwndTreeDeepBtn = nullptr;         // 絞り込み欄の横の、深い絞り込みのトグル（通常モード）
    HWND hwndBookshelfSortDirBtn = nullptr; // 同（本棚ツールバー内）
    HWND hwndTreeScrollBtn[3] = {};      // 一番上へ・開いている場所・一番下へ（通常）
    HWND hwndBookshelfScrollBtn[3] = {}; // 同（本棚ツールバー内）
    HWND hwndTree = nullptr;
    HWND hwndList = nullptr;
    HWND hwndFilterBox = nullptr;
    HWND hwndFilterPad = nullptr;     // フィルター右横パッド
    HWND hwndTreeFilter = nullptr;    // ツリーのフィルター（通常・本棚。見出しの行の中）
    HWND hwndViewerTbLeft = nullptr;   // ビューアーツールバー左（ページナビ）
    HWND hwndViewerTbRight = nullptr;  // ビューアーツールバー右（表示設定）
    HWND hwndViewer = nullptr;
    HWND hwndStatusBar = nullptr;
    HWND hwndMainSplitter = nullptr;
    HWND hwndSidebarSplitter = nullptr;
    HWND hwndMediaPlayer = nullptr;
    HWND hwndHistoryToolbar = nullptr;  // 履歴ツールバー
    HWND hwndHistoryList = nullptr;     // 履歴ListView
    HWND hwndHistoryFilter = nullptr;   // 履歴フィルター
    HWND hwndPageCounter = nullptr;   // ページカウンター "27 / 1127"
    HWND hwndZoomLabel = nullptr;     // ズーム率 "100%"
};

// 1ページ分のアニメーション状態
struct ApngFile; // apng.h
struct AnimState {
    enum Type { None, Gif, WebP, Apng } type = None;
    // GIF
    std::shared_ptr<const std::vector<BYTE>> gifData; // 書庫内GIFの元データ（デコーダが参照し続けるため保持）
    ComPtr<IWICBitmapDecoder> gifDecoder;
    ComPtr<IWICBitmap> gifCanvas;
    ComPtr<IWICBitmap> gifPrevCanvas;
    UINT gifCanvasW = 0, gifCanvasH = 0;
    UINT gifFrameCount = 0, gifCurrentFrame = 0;
    // WebP
    void* webpDecoder = nullptr;
    std::vector<BYTE> webpFileData;
    UINT webpCanvasW = 0, webpCanvasH = 0;
    int webpPrevTimestamp = 0;
    // APNG（コマごとの PNG を WIC で読み、描く先に重ねる。apng.h）
    std::shared_ptr<const ApngFile> apng;
    std::vector<BYTE> apngCanvas, apngPrev; // 描く先と、「前に戻す」コマの前の描く先（PBGRA）
    UINT apngFrame = 0;                     // 次に描くコマ
    // タイミング
    int nextDelay = 100;
    int elapsed = 0;
    bool IsActive() const { return type != None; }
};

struct ViewerState {
    ComPtr<ID2D1Factory1> d2dFactory;         // D2D 1.1 Factory
    ComPtr<ID2D1DeviceContext> deviceContext;  // DeviceContext (旧: renderTarget)
    ComPtr<ID3D11Device> d3dDevice;           // D3D11デバイス
    ComPtr<IDXGISwapChain1> swapChain;        // スワップチェーン
    ComPtr<ID2D1Bitmap1> backBuffer;          // バックバッファ
    ComPtr<IWICImagingFactory> wicFactory;
    ComPtr<ID2D1Bitmap> bitmap;
    ComPtr<ID2D1Bitmap> bitmap2;

    // アニメーション
    AnimState anim1, anim2;  // ページ1/2のアニメ状態
    UINT_PTR animTimer = 0;
    bool isAnimating = false;
    ULONGLONG lastAnimTick = 0;

    // レガシーアニメーション（互換用）
    std::vector<ComPtr<ID2D1Bitmap>> animFrames;
    std::vector<int> animDelays;
    int animCurrentFrame = 0;

    // ワーカースレッドからのビューサイズ参照用（GetClientRect代替）
    std::atomic<UINT> cachedViewW{0};
    std::atomic<UINT> cachedViewH{0};

    float zoom = 1.0f;
    float scrollX = 0.0f;
    float scrollY = 0.0f;
    bool isPanning = false;
    POINT panStart = {};
    float panScrollStartX = 0.0f;
    float panScrollStartY = 0.0f;
    ScaleMode scaleMode = FitWindow;

    int viewMode = 0;       // 0=自動, 1=単独, 2=強制見開き
    int rotation = 0;       // 0, 90, 180, 270
    bool isRTL = false;
    bool isSpreadActive = false;
    std::wstring missingPath;    // 見つからなかったファイル。画像が無い時、画面の中央で知らせる（空なら出さない）
    int pagesInView = 1;         // 表示することにした枚数（デコード完了を待たずに確定。ページ送りに使う）
};

struct NavState {
    std::wstring currentPath;
    std::wstring currentFolder;
    std::wstring currentArchive;
    std::wstring currentArchiveEntry;

    std::vector<FileItem> fileItems;
    std::vector<std::wstring> viewableFiles;
    std::unordered_map<std::wstring, int> viewableFileIndex; // lowercase path → index (O(1)検索)
    std::unordered_map<std::wstring, int> fileItemIndex;   // lowercase path → fileItems index (O(1)検索)
    int currentFileIndex = -1;
    std::wstring shownFile;    // 表示中のファイル（動画も含む）。番号は一覧の変化でずれるので、パスで覚える
    std::wstring shownFile2;   // 2枚表示の2枚目
    bool listIsFolder = false; // 一覧が currentFolder の中身か（書庫・本棚カテゴリなら false）

    std::vector<std::wstring> historyBack;
    std::vector<std::wstring> historyForward;

    bool inArchiveMode = false;
    bool archiveFolders = false; // 中に書庫がある書庫なので、中身をフォルダの形で見せている（currentArchive は中のフォルダのこともある）
    bool isMediaMode = false;
    int lastNavDirection = 1;  // プリフェッチ方向（1=前進, -1=後退）
};

struct NavigateOptions {
    bool updateHistory = true;
    bool syncTreeSelection = true;
    bool rebuildTree = true;
    // 起動時の再開位置。画像パスを優先し、なければ番号を使う
    std::wstring resumePath;
    int resumeIndex = -1;
    bool askPassword = true; // ネットワークで必要なら、Windows のパスワードの画面を出す（起動時の復元では出さない）
};

struct AppState {
    HINSTANCE hInstance = nullptr;
    WindowHandles wnd;
    ViewerState viewer;
    NavState nav;

    // レイアウト
    int mainSplitPos = 300;
    int sidebarSplitPos = 300;

    // UI状態
    bool isRevealing = false;
    bool suppressListNotify = false; // LVN_ITEMCHANGED 再入防止
    bool suppressListScroll = false; // 選択した行へスクロールしない（再読み込みで、利用者のスクロール位置を保つ）
    bool hoverPreviewEnabled = false; // ホバープレビュー有効
    HWND hwndHoverPreview = nullptr;  // ホバープレビューウィンドウ
    bool showBars = true;             // アドレス/ツール/ステータス 3 バー一括表示
    bool showSidebar = true;          // 左サイドバー（ツリー + ファイルリスト）表示
    bool showNavBar = true;           // ナビゲーションバー（戻る/進む等）表示
    bool showAddressBar = false;      // アドレスバー表示（初期値はオフ。settings.h）
    bool showStatusBar = false;       // ステータスバー表示（設定。初期値はオフ）
    bool simpleMode = false;          // シンプルモード（バーを隠す。サイドバーは残す）
    bool simpleViewerToolbar = false; // シンプルモードでもビューアーのツールバーを出す
    bool isFullscreen = false;
    LONG savedStyle = 0;
    LONG savedExStyle = 0;
    RECT savedRect = {};
};

extern AppState g_app;

