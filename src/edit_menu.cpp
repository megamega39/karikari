#include "edit_menu.h"
#include "i18n.h"
#include <commctrl.h>

namespace {

enum : UINT { kUndo = 1, kCut, kCopy, kPaste, kDelete, kSelectAll };

void ShowEditMenu(HWND hEdit, LPARAM lParam)
{
    POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
    if (lParam == -1) // Shift+F10・メニューキー: 文字を打っている位置の近くに出す
    {
        if (!GetCaretPos(&pt)) pt = { 0, 0 };
        RECT rc;
        GetClientRect(hEdit, &rc);
        pt.y = rc.bottom;
        ClientToScreen(hEdit, &pt);
    }
    if (GetFocus() != hEdit) SetFocus(hEdit);

    DWORD selStart = 0, selEnd = 0;
    SendMessageW(hEdit, EM_GETSEL, (WPARAM)&selStart, (LPARAM)&selEnd);
    const bool hasSel = selEnd > selStart;
    const bool readOnly = (GetWindowLongW(hEdit, GWL_STYLE) & ES_READONLY) != 0;
    const int len = GetWindowTextLengthW(hEdit);
    const bool canPaste = !readOnly && IsClipboardFormatAvailable(CF_UNICODETEXT);
    const bool canUndo = !readOnly && SendMessageW(hEdit, EM_CANUNDO, 0, 0) != 0;
    auto flag = [](bool on) { return MF_STRING | (on ? MF_ENABLED : MF_GRAYED); };

    HMENU m = CreatePopupMenu();
    AppendMenuW(m, flag(canUndo), kUndo, I18nGet(L"edit.undo").c_str());
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, flag(hasSel && !readOnly), kCut, I18nGet(L"edit.cut").c_str());
    AppendMenuW(m, flag(hasSel), kCopy, I18nGet(L"edit.copy").c_str());
    AppendMenuW(m, flag(canPaste), kPaste, I18nGet(L"edit.paste").c_str());
    AppendMenuW(m, flag(hasSel && !readOnly), kDelete, I18nGet(L"edit.delete").c_str());
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, flag(len > 0 && !(selStart == 0 && (int)selEnd >= len)), kSelectAll, I18nGet(L"edit.selectall").c_str());
    const UINT cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hEdit, nullptr);
    DestroyMenu(m);

    // 押した後は、Windows の入力欄に元からある働きを使う（EN_CHANGE も普通に届く）
    switch (cmd)
    {
    case kUndo: SendMessageW(hEdit, WM_UNDO, 0, 0); break;
    case kCut: SendMessageW(hEdit, WM_CUT, 0, 0); break;
    case kCopy: SendMessageW(hEdit, WM_COPY, 0, 0); break;
    case kPaste: SendMessageW(hEdit, WM_PASTE, 0, 0); break;
    case kDelete: SendMessageW(hEdit, WM_CLEAR, 0, 0); break;
    case kSelectAll: SendMessageW(hEdit, EM_SETSEL, 0, -1); break;
    default: break;
    }
}

LRESULT CALLBACK EditMenuProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    switch (msg)
    {
    case WM_CONTEXTMENU:
        ShowEditMenu(hwnd, lParam);
        return 0;
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, EditMenuProc, id);
        break;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

} // namespace

void AttachEditMenu(HWND hEdit)
{
    if (hEdit) SetWindowSubclass(hEdit, EditMenuProc, 0x454D, 0);
}
