#pragma once
#include <windows.h>

// 自前のモーダル画面のメッセージループ。hDlg が閉じたら true を返す。
// アプリの終了（WM_QUIT）を受けたら、本体のループでも終われるよう投げ直して false を返す。
// dialogKeys: Tab・Enter・Esc をダイアログとして扱う（IsDialogMessageW を通す）
inline bool RunModalLoop(HWND hDlg, bool dialogKeys)
{
    MSG msg;
    while (IsWindow(hDlg))
    {
        if (GetMessageW(&msg, nullptr, 0, 0) <= 0)
        {
            PostQuitMessage((int)msg.wParam);
            return false;
        }
        if (dialogKeys && IsDialogMessageW(hDlg, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return true;
}
