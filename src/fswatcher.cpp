#include "fswatcher.h"
#include <thread>

static std::thread g_watchThread;
static HANDLE g_watchStopEvent = nullptr; // 手動リセット。UI スレッドが作り、スレッド終了後に閉じる

static void WatcherThread(std::wstring folderPath, HANDLE stopEvent)
{
    HANDLE hDir = CreateFileW(folderPath.c_str(),
        FILE_LIST_DIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, nullptr);
    if (hDir == INVALID_HANDLE_VALUE) return;

    HANDLE ioEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!ioEvent) { CloseHandle(hDir); return; }

    alignas(DWORD) BYTE buf[16384];
    for (;;)
    {
        OVERLAPPED ol = {};
        ol.hEvent = ioEvent;
        ResetEvent(ioEvent);
        if (!ReadDirectoryChangesW(hDir, buf, sizeof(buf), FALSE,
            FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME |
            FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE,
            nullptr, &ol, nullptr))
            break;

        // 変化か停止まで待つ（発行は1回だけ。完了するまで再発行しない）
        HANDLE waits[] = { stopEvent, ioEvent };
        DWORD wait = WaitForMultipleObjects(2, waits, FALSE, INFINITE);
        DWORD bytes = 0;
        if (wait != WAIT_OBJECT_0 + 1)
        {
            // 取り消しの完了を確認してから抜ける。
            // 待たずに buf / ol を破棄すると、後からカーネルが書き込む
            CancelIoEx(hDir, &ol);
            GetOverlappedResult(hDir, &ol, &bytes, TRUE);
            break;
        }
        if (!GetOverlappedResult(hDir, &ol, &bytes, FALSE)) break;

        // 変化をまとめる。停止要求が来たらすぐ抜ける
        if (WaitForSingleObject(stopEvent, 300) == WAIT_OBJECT_0) break;

        // bytes == 0 は通知があふれた場合。内容は不明だが変化はしている
        if (g_app.wnd.hwndMain)
            PostMessageW(g_app.wnd.hwndMain, WM_FOLDER_CHANGED, 0, 0);
    }

    CloseHandle(ioEvent);
    CloseHandle(hDir);
}

void FsWatcherStart(const std::wstring& folderPath)
{
    FsWatcherStop();
    if (folderPath.empty()) return;

    g_watchStopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!g_watchStopEvent) return;
    g_watchThread = std::thread(WatcherThread, folderPath, g_watchStopEvent);
}

void FsWatcherStop()
{
    if (g_watchStopEvent) SetEvent(g_watchStopEvent);
    if (g_watchThread.joinable()) g_watchThread.join();
    if (g_watchStopEvent) { CloseHandle(g_watchStopEvent); g_watchStopEvent = nullptr; }
}
