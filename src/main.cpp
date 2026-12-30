#include "thumb_disk.h"
#include "app.h"
#include "decoder.h"
#include "viewer.h"
#include "splitter.h"
#include "archive.h"
#include "pdf.h"
#include "history.h"
#include "stars.h"
#include "correction_view.h"
#include "upscale.h"
#include "correction_dialog.h"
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
#include "theme.h"
#include "window.h"
#include "filelist.h"
#include "task_pool.h"
#include "utils.h"
#include "command.h"
#include "startup_check.h"
#include "shelfview.h"
#include <shellscalingapi.h>

AppState g_app;

static std::wstring LongPath(const wchar_t* path)
{
    wchar_t buf[1024];
    const DWORD n = GetLongPathNameW(path, buf, _countof(buf));
    return (n > 0 && n < _countof(buf)) ? std::wstring(buf) : std::wstring(path);
}

static StartupNotice CheckStartupFiles(bool archiveOk)
{
    wchar_t exe[MAX_PATH] = {}, temp[MAX_PATH + 1] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    GetTempPathW(_countof(temp), temp);

    StartupFiles f;
    f.archiveOk = archiveOk;
    f.inTemp = IsUnderDir(LongPath(exe).c_str(), LongPath(temp).c_str()); // 短い名前（ABCDEF~1 等）で返ることがある
    PathRemoveFileSpecW(exe);
    const std::wstring dir = EnsureTrailingSlash(exe);
    auto has = [&dir](const wchar_t* name) { return PathFileExistsW((dir + name).c_str()) != FALSE; };
    f.has7z = has(L"7z.dll");
    f.hasMpv = has(L"libmpv-2.dll") || has(L"mpv-2.dll");
    return DecideStartupNotice(f);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow)
{
    // Per-Monitor DPI Awareness v2（Windows 10 1703+）
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    // COM 初期化。主スレッドは MTA（ファイルダイアログなど STA が要る物は専用のスレッドで出す）。
    // 主スレッドが MTA でいる間は、自分で初期化しない裏のスレッドも MTA として COM を使える
    HRESULT hrCom = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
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
        ThemeSetMode(startupSettings.theme); // ウィンドウを作る前に決める（白く光らせない）
        ThumbDiskConfigure(startupSettings.thumbDiskCache, startupSettings.thumbDiskCacheMB);
        ThumbDiskTrimAsync(); // 上限を超えていたら裏で古い物を消す
        g_app.showBars = startupSettings.showBars;
        g_app.showSidebar = startupSettings.showSidebar;
        g_app.showNavBar = startupSettings.showNavBar;
        g_app.showAddressBar = startupSettings.showAddressBar;
        g_app.showStatusBar = startupSettings.showStatusBar;
        g_app.simpleMode = startupSettings.simpleMode;
        g_app.simpleViewerToolbar = startupSettings.simpleViewerToolbar;
    }

    CleanupStaleTempFiles(GetDataDir()); // 前回の強制終了で残った一時ファイル
    LoadKeyBindings(); // ショートカットキー読み込み（デフォルト初期化含む）
    const StartupNotice notice = CheckStartupFiles(InitArchive());
    HistoryLoad();
    StarsLoad();
    CorrectionLoad();
    NavHistoryLoad();
    FavoritesLoad();
    BookshelfLoad();
    StarsMigrate();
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

    if (notice != StartupNotice::None)
        PostMessageW(hwnd, WM_STARTUP_NOTICE, (WPARAM)notice, 0);

    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        if (PreDispatchInput(msg)) continue; // 割り当て済みのキー・マウス
        if (CorrectionDialogInput(msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    // 1. 利用者データを最初に保存（以降で何が起きても失わない）
    FavoritesSave();
    BookshelfSave();
    HistorySave();
    CorrectionFlush();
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
    const bool shelfDone = ShelfViewShutdown(kShutdownTimeoutMs);
    const bool tasksDone = TaskWaitAll(kShutdownTimeoutMs);
    ThumbDiskShutdown(1000); // 片付けの途中で終わっても困らない
    CleanupTempFiles();
    if (!thumbsDone || !shelfDone || !tasksDone)
        TerminateProcess(GetCurrentProcess(), 0);

    // 4. 資源の解放
    UpscaleShutdown();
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

    // PDF を描いた後は、Windows の PDF 機能が DLL を外す時の後片付けで終了コードが壊れる。
    // 保存と解放はすべて済んでいるので、そこを飛ばして終える
    if (PdfWasRendered())
        TerminateProcess(GetCurrentProcess(), (UINT)msg.wParam);

    return (int)msg.wParam;
}
