#include "app.h"
#include "decoder.h"
#include "viewer.h"
#include "splitter.h"
#include "archive.h"
#include "history.h"
#include "nav.h"
#include "cache.h"
#include "stream_cache.h"
#include "prefetch.h"
#include "media.h"
#include "favorites.h"
#include "bookshelf.h"
#include "fswatcher.h"
#include "i18n.h"
#include "settings.h"
#include "window.h"
#include "filelist.h"
#include "task_pool.h"
#include "utils.h"
#include "command.h"
#include <shellscalingapi.h>

AppState g_app;

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow)
{
    // Per-Monitor DPI Awareness v2（Windows 10 1703+）
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    // COM 初期化（リンクDLLが MTA 初期化済みの場合は RPC_E_CHANGED_MODE になるが
    // ファイルダイアログは専用 STA スレッドで表示するため主スレッドは MTA でも OK）
    HRESULT hrCom = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(hrCom) && hrCom != RPC_E_CHANGED_MODE && hrCom != S_FALSE)
    {
        MessageBoxW(nullptr, L"COM の初期化に失敗しました", L"エラー", MB_OK);
        return 1;
    }

    INITCOMMONCONTROLSEX icc = {};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_TREEVIEW_CLASSES | ICC_LISTVIEW_CLASSES
              | ICC_BAR_CLASSES | ICC_COOL_CLASSES;
    InitCommonControlsEx(&icc);

    g_app.hInstance = hInstance;

    if (FAILED(InitD2D()))
    {
        MessageBoxW(nullptr, L"Direct2D の初期化に失敗しました", L"エラー", MB_OK);
        CoUninitialize();
        return 1;
    }

    // 設定を読み込んで起動時に反映
    {
        AppSettings startupSettings;
        LoadSettings(startupSettings);
        I18nInit(startupSettings.language.empty() ? L"ja" : startupSettings.language);
        CacheInit((size_t)startupSettings.cacheSizeMB * 1024 * 1024,
                  std::max(10, startupSettings.cacheSizeMB / 3));
        g_app.showBars = startupSettings.showBars;
        g_app.showSidebar = startupSettings.showSidebar;
        g_app.showNavBar = startupSettings.showNavBar;
    }

    CleanupStaleTempFiles(GetDataDir()); // 前回の強制終了で残った一時ファイル
    LoadKeyBindings(); // ショートカットキー読み込み（デフォルト初期化含む）
    InitArchive();
    HistoryLoad();
    NavHistoryLoad();
    FavoritesLoad();
    BookshelfLoad();
    // MediaInit は遅延初期化（libmpv-2.dll 112MB の LoadLibrary が重いため）
    // MediaPlay 初回呼び出し時に自動初期化
    RegisterViewerClass(hInstance);
    RegisterSplitterClass(hInstance);
    RegisterMainWindow(hInstance);

    HWND hwnd = CreateMainWindow(hInstance, nCmdShow);
    if (!hwnd)
    {
        CoUninitialize();
        return 1;
    }

    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        if (PreDispatchInput(msg)) continue; // 割り当て済みのキー・マウス
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    // 1. 利用者データを最初に保存（以降で何が起きても失わない）
    FavoritesSave();
    HistorySave();
    NavHistorySave();

    // 2. 新しい処理を止める
    TaskBeginShutdown();
    PrefetchShutdown();
    FsWatcherStop();
    MediaShutdown();

    // 3. 実行中の処理を待つ。使用中の資源を解放するとクラッシュするため、
    //    時間内に終わらなければ（応答しないネットワークドライブ等）解放せずに終了する
    constexpr DWORD kShutdownTimeoutMs = 3000;
    const bool thumbsDone = ThumbShutdown(kShutdownTimeoutMs);
    const bool tasksDone = TaskWaitAll(kShutdownTimeoutMs);
    CleanupTempFiles();
    if (!thumbsDone || !tasksDone)
        TerminateProcess(GetCurrentProcess(), 0);

    // 4. 資源の解放
    CacheClear();
    StreamCacheClear();
    CloseArchive();
    // bitmap/deviceContext は WM_DESTROY で解放済み。残りのリソースをここで解放
    g_app.viewer.wicFactory.Reset();
    g_app.viewer.backBuffer.Reset();
    g_app.viewer.swapChain.Reset();
    g_app.viewer.deviceContext.Reset();
    g_app.viewer.d3dDevice.Reset();
    g_app.viewer.d2dFactory.Reset();
    CoUninitialize();

    return (int)msg.wParam;
}
