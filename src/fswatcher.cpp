#include "fswatcher.h"
#include <memory>
#include <thread>

static std::thread g_watchThread;
// 止める合図（手動リセット）。スレッドも持つので、待ち切れずに切り離しても、使い終わるまで閉じない
struct StopEvent
{
    HANDLE h = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    ~StopEvent() { if (h) CloseHandle(h); }
};
static std::shared_ptr<StopEvent> g_watchStop;

static void WatcherThread(std::wstring folderPath, std::shared_ptr<StopEvent> stop)
{
    const HANDLE stopEvent = stop->h;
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

    auto stop = std::make_shared<StopEvent>();
    if (!stop->h) return;
    g_watchStop = stop;
    g_watchThread = std::thread(WatcherThread, folderPath, stop);
}

void FsWatcherStop()
{
    if (g_watchStop) SetEvent(g_watchStop->h);
    if (g_watchThread.joinable())
    {
        // 切れた NAS では、開く・取り消す所で長く待たされる。画面を止めないよう、待ち切れなければ切り離す
        // （スレッドは自分の物だけを使うので、後で勝手に終わる）
        if (WaitForSingleObject(g_watchThread.native_handle(), 300) == WAIT_OBJECT_0) g_watchThread.join();
        else g_watchThread.detach();
    }
    g_watchStop.reset();
}
