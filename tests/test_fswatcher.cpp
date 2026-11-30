#include <gtest/gtest.h>
#include "app.h"
#include "fswatcher.h"
#include <functional>

// 実フォルダを監視し、WM_FOLDER_CHANGED がメッセージ専用ウィンドウへ届くことを確認する
struct FsWatcherTest : ::testing::Test {
    std::wstring dir;
    HWND prev = nullptr, hwnd = nullptr;
    void SetUp() override {
        wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
        dir = std::wstring(tmp) + L"karikari_watch_" + std::to_wstring(GetCurrentProcessId());
        CreateDirectoryW(dir.c_str(), nullptr);
        prev = g_app.wnd.hwndMain;
        hwnd = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
        g_app.wnd.hwndMain = hwnd;
    }
    void TearDown() override {
        FsWatcherStop();
        DestroyWindow(hwnd);
        g_app.wnd.hwndMain = prev;
        DeleteFileW(P(L"a").c_str()); DeleteFileW(P(L"b").c_str());
        for (int i = 0; i < 600; i++) DeleteFileW(P((L"many" + std::to_wstring(i)).c_str()).c_str());
        RemoveDirectoryW(dir.c_str());
    }
    std::wstring P(const wchar_t* n) { return dir + L"\\" + n; }
    void Touch(const std::wstring& p) {
        HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        DWORD w; WriteFile(h, "x", 1, &w, nullptr); CloseHandle(h);
    }
    int Drain() { int n = 0; MSG m; while (PeekMessageW(&m, hwnd, WM_FOLDER_CHANGED, WM_FOLDER_CHANGED, PM_REMOVE)) n++; return n; }
    bool Changed(DWORD ms = 3000) { for (DWORD t = 0; t < ms; t += 20) { if (Drain()) return true; Sleep(20); } return false; }
};

TEST_F(FsWatcherTest, DetectsCreateRenameDelete) {
    FsWatcherStart(dir); Sleep(150);
    Touch(P(L"a")); EXPECT_TRUE(Changed()); Sleep(700); Drain();
    MoveFileW(P(L"a").c_str(), P(L"b").c_str()); EXPECT_TRUE(Changed()); Sleep(700); Drain();
    DeleteFileW(P(L"b").c_str()); EXPECT_TRUE(Changed());
}

TEST_F(FsWatcherTest, DetectsManyChanges) {
    FsWatcherStart(dir); Sleep(150);
    for (int i = 0; i < 600; i++) Touch(P((L"many" + std::to_wstring(i)).c_str()));
    EXPECT_TRUE(Changed());
    Sleep(700); Drain();
    Touch(P(L"a")); // あふれた後も監視が続いている
    EXPECT_TRUE(Changed());
}

TEST_F(FsWatcherTest, SilentWhenIdleOrStopped) {
    FsWatcherStart(dir); Sleep(800);
    EXPECT_EQ(Drain(), 0);
    FsWatcherStop();
    Touch(P(L"a"));
    EXPECT_FALSE(Changed(600));
}

TEST_F(FsWatcherTest, RestartIsFastAndDoesNotLeak) {
    for (int i = 0; i < 20; i++) FsWatcherStart(dir);
    DWORD before = 0, after = 0;
    GetProcessHandleCount(GetCurrentProcess(), &before);
    ULONGLONG t = GetTickCount64();
    for (int i = 0; i < 500; i++) { if (i % 7 == 0) Touch(P(L"a")); FsWatcherStart(dir); }
    EXPECT_LT(GetTickCount64() - t, 5000u);
    GetProcessHandleCount(GetCurrentProcess(), &after);
    EXPECT_LE(after, before + 10);
}
