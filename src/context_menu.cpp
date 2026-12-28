#include "context_menu.h"
#include "archive_utils.h"
#include "nav.h"
#include "bookshelf.h"
#include "favorites.h"
#include "stars.h"
#include "rating.h"
#include "tree.h"
#include "filelist.h"
#include "archive.h"
#include "i18n.h"
#include <shlwapi.h>
#include <shlobj.h>
#include <shellapi.h>
#include "media.h"
#include "viewer.h"
#include "window.h"
#include "utils.h"
#include "orientation.h"
#include "image_extra.h"
#include "file_utils.h"
#include "theme.h"
#include "settings.h"
#include "text_format.h"
#include "modal_loop.h"
#include "command.h"
#include <algorithm>
#include <wincodec.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

// メニューの文言に、今の割り当てを付ける
static std::wstring LabelWithKey(const std::wstring& label, const wchar_t* actionName)
{
    return LabelWithKeyIn(GetKeyBindings(), label, actionName, KeyBindingToString);
}

// 前方宣言
static void ToggleFullscreen(HWND hwnd);

// 簡易テキスト入力ダイアログ
static INT_PTR CALLBACK InputDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM)
{
    if (msg == WM_COMMAND)
    {
        if (LOWORD(wParam) == IDOK)
        {
            wchar_t* buf = (wchar_t*)GetWindowLongPtrW(hDlg, GWLP_USERDATA);
            if (buf) GetDlgItemTextW(hDlg, 101, buf, 256);
            DestroyWindow(hDlg);
            return TRUE;
        }
        if (LOWORD(wParam) == IDCANCEL)
        {
            wchar_t* buf = (wchar_t*)GetWindowLongPtrW(hDlg, GWLP_USERDATA);
            if (buf) buf[0] = L'\0';
            DestroyWindow(hDlg);
            return TRUE;
        }
    }
    return FALSE;
}

bool ShowInputDialog(HWND hwndParent, const wchar_t* title, const wchar_t* prompt,
                     wchar_t* buf, int bufSize, const wchar_t* defaultText)
{
    wcscpy_s(buf, bufSize, defaultText);

    struct { DLGTEMPLATE dt; WORD menu, cls, title; wchar_t titleText[64]; } tmpl = {};
    tmpl.dt.style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    tmpl.dt.cx = 1; tmpl.dt.cy = 1;
    wcsncpy_s(tmpl.titleText, title, _TRUNCATE);

    HWND hDlg = CreateDialogIndirectW(g_app.hInstance, &tmpl.dt, hwndParent, InputDlgProc);
    if (!hDlg) return false;

    RECT rc = { 0, 0, 320, 120 };
    AdjustWindowRectEx(&rc, GetWindowLong(hDlg, GWL_STYLE), FALSE, GetWindowLong(hDlg, GWL_EXSTYLE));
    RECT parentRc; GetWindowRect(hwndParent, &parentRc);
    int px = parentRc.left + (parentRc.right - parentRc.left - (rc.right - rc.left)) / 2;
    int py = parentRc.top + (parentRc.bottom - parentRc.top - (rc.bottom - rc.top)) / 2;
    SetWindowPos(hDlg, nullptr, px, py, rc.right - rc.left, rc.bottom - rc.top, SWP_NOZORDER);
    SetWindowLongPtrW(hDlg, GWLP_USERDATA, (LONG_PTR)buf);

    static HFONT hFont = CreateFontW(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    HWND hLabel = CreateWindowExW(0, L"STATIC", prompt, WS_CHILD | WS_VISIBLE, 10, 10, 290, 20, hDlg, nullptr, g_app.hInstance, nullptr);
    SendMessageW(hLabel, WM_SETFONT, (WPARAM)hFont, TRUE);
    HWND hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", defaultText, WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 10, 34, 290, 24, hDlg, (HMENU)101, g_app.hInstance, nullptr);
    SendMessageW(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hEdit, EM_SETSEL, 0, -1);
    HWND hOk = CreateWindowExW(0, L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 150, 70, 70, 28, hDlg, (HMENU)IDOK, g_app.hInstance, nullptr);
    HWND hCancel = CreateWindowExW(0, L"BUTTON", I18nGet(L"settings.cancel").c_str(), WS_CHILD | WS_VISIBLE, 230, 70, 70, 28, hDlg, (HMENU)IDCANCEL, g_app.hInstance, nullptr);
    SendMessageW(hOk, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hCancel, WM_SETFONT, (WPARAM)hFont, TRUE);

    ThemeApplyDialog(hDlg);
    ShowWindow(hDlg, SW_SHOW);
    SetFocus(hEdit);
    EnableWindow(hwndParent, FALSE);

    const bool closed = RunModalLoop(hDlg, true); // アプリの終了を受けたら本体へ渡し直す
    EnableWindow(hwndParent, TRUE);
    SetForegroundWindow(hwndParent);

    return closed && buf[0] != L'\0'; // 終了で抜けた時は入力を使わない
}

void CopyToClipboard(HWND hwnd, const std::wstring& text)
{
    if (text.empty()) return;
    if (!OpenClipboard(hwnd)) return;
    EmptyClipboard();
    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (hMem)
    {
        memcpy(GlobalLock(hMem), text.c_str(), bytes);
        GlobalUnlock(hMem);
        SetClipboardData(CF_UNICODETEXT, hMem);
    }
    CloseClipboard();
}

// パスからダブルクォートを除去（ファイルシステムで使えない文字だが安全のため）
static std::wstring SanitizePath(const std::wstring& p)
{
    std::wstring s = p;
    s.erase(std::remove(s.begin(), s.end(), L'"'), s.end());
    return s;
}

void ShowInExplorer(const std::wstring& path)
{
    // 書庫内パスの場合は書庫ファイル自体を対象にする
    const std::wstring realPath = SanitizePath(OuterArchivePath(path));

    DWORD attr = GetFileAttributesW(realPath.c_str());
    std::wstring cmdLine;
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY))
        cmdLine = L"explorer.exe \"" + realPath + L"\"";
    else
        cmdLine = L"explorer.exe /select,\"" + realPath + L"\"";

    STARTUPINFOW si = {}; si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    if (CreateProcessW(nullptr, &cmdLine[0], nullptr, nullptr, FALSE,
        0, nullptr, nullptr, &si, &pi))
    {
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
}

void DeleteFileWithUI(HWND hwnd, const std::wstring& target)
{
    const std::wstring path = target; // 削除中に一覧が作り直されても使えるように控える
    const std::wstring msg = InsertName(I18nGet(L"dlg.delete"), PathFindFileNameW(path.c_str()));
    if (MessageBoxW(hwnd, msg.c_str(), I18nGet(L"dlg.confirm").c_str(), MB_YESNO | MB_ICONQUESTION) != IDYES) return;

    // 表示中なら、ファイルを放す
    const bool showing = IsShowingFile(path);
    const std::wstring shown = g_app.nav.shownFile;
    if (showing)
    {
        ViewerStopAnimation();
        g_app.viewer.bitmap.Reset();
        g_app.viewer.bitmap2.Reset();
        ExitMediaMode();
    }

    bool deleted = false;
    {
        ArchiveSuspend suspend(IsArchiveFile(path));
        std::wstring from = path;
        from.push_back(L'\0'); // 二重の終端
        SHFILEOPSTRUCTW op = {};
        op.hwnd = hwnd;
        op.wFunc = FO_DELETE;
        op.pFrom = from.c_str();
        // ごみ箱に入らないとき（ネットワークドライブ等）だけ、完全に削除してよいか Windows が確認する
        op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_WANTNUKEWARNING;
        // 成功が返っても、確認で「いいえ」を選ぶなどして残っていることがある
        deleted = SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted
            && GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES;
        suspend.Release();
    }

    if (deleted)
    {
        RemoveFileItemByPath(path);
        RemoveTreeItemByPath(path);
    }
    else if (showing && _wcsicmp(g_app.nav.shownFile.c_str(), shown.c_str()) == 0)
    {
        auto it = g_app.nav.viewableFileIndex.find(ToLowerW(shown));
        if (it != g_app.nav.viewableFileIndex.end()) GoToFile(it->second); // 残ったので表示し直す
    }
}

void CopyImageToClipboard(HWND hwnd)
{
    if (!g_app.viewer.bitmap || g_app.nav.currentPath.empty()) return;

    // WIC でデコード（書庫内画像にも対応）
    std::vector<BYTE> buf; // converter は CopyPixels まで元データを読むので、先に宣言して後に破棄する
    ComPtr<IWICFormatConverter> converter;
    UINT orientation = 1;
    std::wstring arcPath, entryPath;

    if (IsExtraImagePath(g_app.nav.currentPath))
    {
        // SVG・PSD は白地で、元の大きさにする
        ComPtr<IWICBitmap> bmp;
        if (!ReadExtraImageBytes(g_app.nav.currentPath, buf) ||
            FAILED(DecodeExtraToWic(buf.data(), buf.size(), g_app.viewer.wicFactory.Get(), ExtraPurpose::Original, 0, 0, 0xFFFFFFFFu, bmp.GetAddressOf())))
            return;
        if (FAILED(g_app.viewer.wicFactory->CreateFormatConverter(converter.GetAddressOf()))) return;
        converter->Initialize(bmp.Get(), GUID_WICPixelFormat32bppBGRA,
            WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
    }
    else if (SplitArchivePath(g_app.nav.currentPath, arcPath, entryPath))
    {
        // 書庫内画像: メモリ展開 → WIC デコード
        if (!ExtractToMemory(arcPath, entryPath, buf)) return;

        ComPtr<IWICStream> stream;
        if (FAILED(g_app.viewer.wicFactory->CreateStream(stream.GetAddressOf()))) return;
        if (FAILED(stream->InitializeFromMemory(buf.data(), (DWORD)buf.size()))) return;

        ComPtr<IWICBitmapDecoder> decoder;
        if (FAILED(g_app.viewer.wicFactory->CreateDecoderFromStream(
            stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf()))) return;

        ComPtr<IWICBitmapFrameDecode> frame;
        if (FAILED(decoder->GetFrame(0, frame.GetAddressOf()))) return;
        orientation = ReadOrientation(frame.Get());

        if (FAILED(g_app.viewer.wicFactory->CreateFormatConverter(converter.GetAddressOf()))) return;
        converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppBGRA,
            WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
    }
    else
    {
        // 通常ファイル
        ComPtr<IWICBitmapDecoder> decoder;
        HRESULT hr = g_app.viewer.wicFactory->CreateDecoderFromFilename(
            g_app.nav.currentPath.c_str(), nullptr, GENERIC_READ,
            WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf());
        if (FAILED(hr)) return;

        ComPtr<IWICBitmapFrameDecode> frame;
        decoder->GetFrame(0, frame.GetAddressOf());
        if (!frame) return;
        orientation = ReadOrientation(frame.Get());

        g_app.viewer.wicFactory->CreateFormatConverter(converter.GetAddressOf());
        converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppBGRA,
            WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
    }

    if (!converter) return;
    ComPtr<IWICBitmapSource> oriented;
    if (FAILED(ApplyOrientation(converter.Get(), orientation, g_app.viewer.wicFactory.Get(), oriented))) return;

    UINT imgW = 0, imgH = 0;
    oriented->GetSize(&imgW, &imgH);
    if (imgW == 0 || imgH == 0 || (ULONGLONG)imgW * imgH * 4 > 0x7FFFFFFFULL) return; // 計算の桁あふれ防止

    if (!OpenClipboard(hwnd)) return;
    EmptyClipboard();

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = imgW;
    bmi.bmiHeader.biHeight = -(int)imgH;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;

    void* dibBits = nullptr;
    HBITMAP hBmp = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &dibBits, nullptr, 0);
    if (hBmp && dibBits)
    {
        oriented->CopyPixels(nullptr, imgW * 4, imgW * imgH * 4, (BYTE*)dibBits);
        if (!SetClipboardData(CF_BITMAP, hBmp))
            DeleteObject(hBmp); // 失敗時は自分で解放
    }
    CloseClipboard();
}

// 名前を聞く（前後の空白は取る）。取り消し・空なら false
static bool AskStarCategoryName(HWND hwnd, const std::wstring& current, std::wstring& name)
{
    wchar_t buf[256] = {};
    if (!ShowInputDialog(hwnd, I18nGet(L"dlg.starcatname").c_str(), I18nGet(L"dlg.starcatprompt").c_str(), buf, 256, current.c_str()))
        return false;
    name = buf;
    const size_t first = name.find_first_not_of(L" \t　");
    if (first == std::wstring::npos) return false;
    name = name.substr(first, name.find_last_not_of(L" \t　") - first + 1);
    return true;
}

static void RenameStarCategory(HWND hwnd, const std::wstring& catId)
{
    std::wstring name;
    if (catId.empty() || !AskStarCategoryName(hwnd, StarsCategoryName(catId), name)) return;
    StarsRenameCategory(catId, name);
    OnStarsChanged();
}

// 中身は★を付けたまま未分類へ戻す
static void DeleteStarCategory(HWND hwnd, const std::wstring& catId)
{
    if (catId.empty()) return;
    if (MessageBoxW(hwnd, I18nGet(L"dlg.stardeletecat").c_str(), I18nGet(L"dlg.confirm").c_str(), MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    StarsRemoveCategory(catId);
    OnStarsChanged();
}

// 見つからない★があれば「見つからない★を外す（N件）」を足す
static void AppendRemoveMissingStars(HMENU hMenu)
{
    const int n = (int)MissingStarPaths().size();
    if (n == 0) return;
    wchar_t text[256];
    swprintf_s(text, I18nGet(L"ctx.removemissingstars").c_str(), n);
    AppendMenuW(hMenu, MF_STRING, CTX_REMOVE_MISSING_STARS, text);
}

void ShowStarCategoryMenu(HWND hwnd, const std::wstring& catId, POINT pt)
{
    HMENU hMenu = CreatePopupMenu();
    AppendMenuW(hMenu, MF_STRING, CTX_STAR_CAT_NEW, I18nGet(L"ctx.starnewcat").c_str());
    AppendRemoveMissingStars(hMenu);
    if (!catId.empty()) // 未分類は名前の変更・削除ができない
    {
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hMenu, MF_STRING, CTX_STAR_CAT_RENAME, I18nGet(L"ctx.starrenamecat").c_str());
        AppendMenuW(hMenu, MF_STRING, CTX_STAR_CAT_DELETE, I18nGet(L"ctx.stardeletecat").c_str());
    }
    const UINT cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(hMenu);
    if (cmd == CTX_STAR_CAT_NEW)
    {
        std::wstring name;
        if (AskStarCategoryName(hwnd, L"", name))
        {
            StarsAddCategory(name); // 空のまま作る。ドラッグで入れる
            OnStarsChanged();
        }
    }
    else if (cmd == CTX_REMOVE_MISSING_STARS) RemoveMissingStars(hwnd);
    else if (cmd == CTX_STAR_CAT_RENAME) RenameStarCategory(hwnd, catId);
    else if (cmd == CTX_STAR_CAT_DELETE) DeleteStarCategory(hwnd, catId);
}

// ファイル/フォルダ用コンテキストメニュー共通ヘルパー
void ShowFileContextMenu(HWND hwnd, const std::wstring& path, POINT pt, const std::wstring& shelfId, bool fromHistory)
{
    // 書庫内ファイルではメニューを出さない。履歴・★の一覧にある中の書庫では、一覧から外せるように出す
    // （お気に入り・本棚・削除・名前の変更は、ディスクにある物だけ）
    const bool inner = path.find(kArchiveSep) != std::wstring::npos;
    if (inner && !(fromHistory && IsInnerArchivePlace(path))) return;

    HMENU hMenu = CreatePopupMenu();

    // 履歴の一覧で押した時は、先頭に「履歴から削除」。★の一覧（同じ左の一覧）では「★を外す」
    const bool starsList = fromHistory && GetTreeMode() == 3;
    if (starsList)
    {
        AppendMenuW(hMenu, MF_STRING, CTX_REMOVE_STAR, I18nGet(L"ctx.removestar").c_str());
        AppendRemoveMissingStars(hMenu);
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    }
    else if (fromHistory)
    {
        AppendMenuW(hMenu, MF_STRING, CTX_REMOVE_HISTORY, I18nGet(L"ctx.removehistory").c_str());
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    }

    // 関連付けで開く（ファイルのみ、フォルダは非表示）
    {
        DWORD attr = GetFileAttributesW(path.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY))
            AppendMenuW(hMenu, MF_STRING, CTX_OPEN_ASSOC, I18nGet(L"ctx.openassoc").c_str());
    }

    AppendMenuW(hMenu, MF_STRING, CTX_OPEN_EXPLORER, I18nGet(L"ctx.explorer").c_str());
    AppendMenuW(hMenu, MF_STRING, CTX_COPY_PATH, I18nGet(L"ctx.copypath").c_str());
    // フォルダなら、その下を検索画面で探せる（書庫の中は探さない）
    bool searchable = false;
    if (!inner)
    {
        const DWORD attr = GetFileAttributesW(path.c_str());
        searchable = attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
        if (searchable) AppendMenuW(hMenu, MF_STRING, CTX_SEARCH_HERE, I18nGet(L"ctx.searchhere").c_str());
    }
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);

    // ★が付いていれば、どこで押しても外せる（★の一覧では先頭に出している）
    if (!starsList && StarsHas(path))
        AppendMenuW(hMenu, MF_STRING, CTX_REMOVE_STAR, I18nGet(L"ctx.removestar").c_str());

    // ★のカテゴリー（★付きの時）。移す先の一覧と、入っているカテゴリーの名前の変更・削除
    std::vector<StarCategory> starCats; // メニューを出している間に変わってもよいように写す
    std::wstring starCat;
    if (StarsHas(path))
    {
        starCats = StarsGetCategories();
        starCat = StarsCategoryOf(path);
        HMENU hMove = CreatePopupMenu();
        AppendMenuW(hMove, MF_STRING | (starCat.empty() ? MF_CHECKED : 0u), CTX_STAR_CAT_BASE, I18nGet(L"stars.uncategorized").c_str());
        for (int i = 0; i < (int)starCats.size(); i++)
            AppendMenuW(hMove, MF_STRING | (starCats[i].id == starCat ? MF_CHECKED : 0u), CTX_STAR_CAT_BASE + 1 + i,
                        EscapeMenuText(starCats[i].name).c_str());
        AppendMenuW(hMove, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hMove, MF_STRING, CTX_STAR_CAT_NEW, I18nGet(L"ctx.starnewcat").c_str());
        AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hMove, I18nGet(L"ctx.starmove").c_str());
        if (!starCat.empty())
        {
            AppendMenuW(hMenu, MF_STRING, CTX_STAR_CAT_RENAME, I18nGet(L"ctx.starrenamecat").c_str());
            AppendMenuW(hMenu, MF_STRING, CTX_STAR_CAT_DELETE, I18nGet(L"ctx.stardeletecat").c_str());
        }
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    }

    // 5 段階の星
    const int rating = BookshelfRatingOf(path);
    if (!inner && GetCachedSettings().starRating)
    {
        HMENU hRate = CreatePopupMenu();
        for (int r = kMaxRating; r >= 1; r--)
            AppendMenuW(hRate, MF_STRING | (r == rating ? MF_CHECKED : 0u), CTX_RATE_BASE + r, RatingText(r).c_str());
        AppendMenuW(hRate, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hRate, MF_STRING | (rating ? 0u : MF_GRAYED), CTX_RATE_BASE, I18nGet(L"ctx.rateclear").c_str());
        AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hRate, I18nGet(L"ctx.rate").c_str());
    }

    // お気に入り
    if (inner) {}
    else if (FavoritesContains(path))
        AppendMenuW(hMenu, MF_STRING, CTX_REMOVE_FAV, I18nGet(L"ctx.removefav").c_str());
    else
        AppendMenuW(hMenu, MF_STRING, CTX_ADD_FAV, I18nGet(L"ctx.addfav").c_str());

    // 本棚に追加（サブメニュー）
    HMENU hShelfMenu = CreatePopupMenu();
    auto cats = BookshelfGetCategories(); // メニューを出している間に変わってもよいように写す
    auto isRatingShelf = [](const std::wstring& id) { return RatingOfShelfId(id) > 0; }; // 星の棚は、上の星のメニューで
    cats.erase(std::remove_if(cats.begin(), cats.end(), [&](const BookshelfCategory& c) { return isRatingShelf(c.id); }), cats.end());
    constexpr int kMaxShelves = CTX_SHELF_REMOVE_BASE - CTX_SHELF_BASE;
    for (int i = 0; i < (int)cats.size() && i < kMaxShelves; i++)
        AppendMenuW(hShelfMenu, MF_STRING, CTX_SHELF_BASE + i, EscapeMenuText(cats[i].name).c_str());
    if (!cats.empty())
        AppendMenuW(hShelfMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hShelfMenu, MF_STRING, CTX_SHELF_NEW, I18nGet(L"ctx.newshelf").c_str());
    // フォルダの場合:「フォルダを本棚として追加」
    DWORD pathAttr = GetFileAttributesW(path.c_str());
    if (pathAttr != INVALID_FILE_ATTRIBUTES && (pathAttr & FILE_ATTRIBUTE_DIRECTORY))
    {
        AppendMenuW(hShelfMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hShelfMenu, MF_STRING, CTX_SHELF_AS_CAT, I18nGet(L"ctx.shelfascat").c_str());
    }
    if (inner) DestroyMenu(hShelfMenu);
    else AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hShelfMenu, I18nGet(L"ctx.addshelf").c_str());

    // 本棚から解除（本棚に含まれている場合）
    // 本棚の中で押したときは、その棚だけ。ほかの場所では、入っている棚から選ぶ
    std::vector<std::wstring> inShelves = BookshelfFindShelves(path);
    inShelves.erase(std::remove_if(inShelves.begin(), inShelves.end(), isRatingShelf), inShelves.end());
    if (!shelfId.empty() && std::find(inShelves.begin(), inShelves.end(), shelfId) != inShelves.end()) inShelves = { shelfId };
    if (inShelves.size() == 1)
        AppendMenuW(hMenu, MF_STRING, CTX_SHELF_REMOVE_BASE, I18nGet(L"ctx.removeshelf").c_str());
    else if (inShelves.size() > 1)
    {
        HMENU hRemove = CreatePopupMenu();
        for (int i = 0; i < (int)inShelves.size() && i < kMaxShelves; i++)
            for (auto& cat : cats)
                if (cat.id == inShelves[i]) AppendMenuW(hRemove, MF_STRING, CTX_SHELF_REMOVE_BASE + i, EscapeMenuText(cat.name).c_str());
        AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hRemove, I18nGet(L"ctx.removeshelf").c_str());
    }

    // 削除（通常モード・本棚モードのみ、特殊フォルダ・ドライブ・書庫内は非表示）
    {
        bool canDelete = true;
        int treeMode = GetTreeMode();
        if (treeMode == 2 || treeMode == 3) canDelete = false; // 履歴・★モード

        std::wstring arcPath, entryPath;
        if (canDelete && SplitArchivePath(path, arcPath, entryPath)) canDelete = false;

        if (canDelete && PathIsRootW(path.c_str())) canDelete = false;

        if (canDelete)
        {
            static const KNOWNFOLDERID specialFolders[] = {
                FOLDERID_Desktop, FOLDERID_Downloads, FOLDERID_Documents,
                FOLDERID_Pictures, FOLDERID_Videos, FOLDERID_Music
            };
            for (auto& fid : specialFolders)
            {
                wchar_t* knownPath = nullptr;
                if (SUCCEEDED(SHGetKnownFolderPath(fid, 0, nullptr, &knownPath)))
                {
                    bool match = (_wcsicmp(path.c_str(), knownPath) == 0);
                    CoTaskMemFree(knownPath);
                    if (match) { canDelete = false; break; }
                }
            }
        }

        if (canDelete)
        {
            AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(hMenu, MF_STRING, CTX_RENAME, I18nGet(L"ctx.rename").c_str());
            AppendMenuW(hMenu, MF_STRING, CTX_DELETE, I18nGet(L"ctx.delete").c_str());
        }
    }

    // プロパティ（実ファイル/フォルダのみ）
    {
        const std::wstring realP = OuterArchivePath(path);
        if (GetFileAttributesW(realP.c_str()) != INVALID_FILE_ATTRIBUTES)
        {
            AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(hMenu, MF_STRING, CTX_PROPERTIES, I18nGet(L"ctx.properties").c_str());
        }
    }

    UINT cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(hMenu);

    std::wstring fileName = path;
    auto slashPos = fileName.find_last_of(L'\\');
    if (slashPos != std::wstring::npos) fileName = fileName.substr(slashPos + 1);

    if (cmd == CTX_PROPERTIES && !path.empty())
    {
        const std::wstring propPath = OuterArchivePath(path);
        // wscript経由でプロパティダイアログ表示
        // VBSの InvokeVerb("Properties") が最も確実
        wchar_t tmpPath[MAX_PATH];
        GetTempPathW(MAX_PATH, tmpPath);
        std::wstring vbsPath = std::wstring(tmpPath) + L"karikari_prop.vbs";
        // 親フォルダとファイル名に分割
        std::wstring parent = propPath, name;
        auto pos = propPath.find_last_of(L'\\');
        if (pos != std::wstring::npos) { parent = propPath.substr(0, pos); name = propPath.substr(pos + 1); }
        else { parent = L"."; name = propPath; }
        // パスのダブルクォートをVBSエスケープ（"" に置換）
        for (auto* s : {&parent, &name}) {
            size_t pos = 0;
            while ((pos = s->find(L'"', pos)) != std::wstring::npos) {
                s->replace(pos, 1, L"\"\"");
                pos += 2;
            }
        }
        // VBSスクリプト生成
        std::wstring vbs = L"Set s=CreateObject(\"Shell.Application\")\r\n"
            L"Set f=s.NameSpace(\"" + parent + L"\")\r\n"
            L"If Not f Is Nothing Then\r\n"
            L"  Set i=f.ParseName(\"" + name + L"\")\r\n"
            L"  If Not i Is Nothing Then i.InvokeVerb \"properties\"\r\n"
            L"End If\r\n"
            L"WScript.Sleep 30000\r\n";
        HANDLE hFile = CreateFileW(vbsPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        if (hFile != INVALID_HANDLE_VALUE)
        {
            // BOM + UTF-16LE
            BYTE bom[] = {0xFF, 0xFE};
            DWORD written;
            WriteFile(hFile, bom, 2, &written, nullptr);
            WriteFile(hFile, vbs.c_str(), (DWORD)(vbs.size() * sizeof(wchar_t)), &written, nullptr);
            CloseHandle(hFile);
            std::wstring cmdLine = L"wscript.exe \"" + vbsPath + L"\"";
            STARTUPINFOW si = {}; si.cb = sizeof(si);
            PROCESS_INFORMATION pi = {};
            if (CreateProcessW(nullptr, &cmdLine[0], nullptr, nullptr, FALSE,
                CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
            {
                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
            }
        }
    }
    else if (cmd == CTX_OPEN_ASSOC && !path.empty())
    {
        std::wstring openPath = SanitizePath(OuterArchivePath(path));
        // CreateProcessW + cmd /c start で関連付けアプリを起動
        // パスからダブルクォートを除去済みなのでインジェクション防止
        std::wstring cmdLine = L"cmd /c start \"\" \"" + openPath + L"\"";
        STARTUPINFOW si = {}; si.cb = sizeof(si);
        PROCESS_INFORMATION pi = {};
        if (CreateProcessW(nullptr, &cmdLine[0], nullptr, nullptr, FALSE,
            CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
        {
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
        }
    }
    else if (cmd == CTX_OPEN_EXPLORER && !path.empty()) ShowInExplorer(path);
    else if (cmd == CTX_SEARCH_HERE && searchable) BeginDeepSearchAt(path);
    else if (cmd == CTX_COPY_PATH && !path.empty()) CopyToClipboard(hwnd, path);
    else if (cmd == CTX_REMOVE_HISTORY && !path.empty()) RemoveHistoryRow(path);
    else if (cmd == CTX_RATE_BASE) RatePath(path, 0);
    else if (cmd > CTX_RATE_BASE && cmd <= CTX_RATE_BASE + kMaxRating)
    {
        if ((int)(cmd - CTX_RATE_BASE) != rating) RatePath(path, cmd - CTX_RATE_BASE);
    }
    else if (cmd == CTX_REMOVE_STAR && !path.empty()) { StarsRemove(path); OnStarsChanged(); }
    else if (cmd == CTX_REMOVE_MISSING_STARS) RemoveMissingStars(hwnd);
    else if (cmd >= CTX_STAR_CAT_BASE && cmd <= CTX_STAR_CAT_BASE + starCats.size())
    {
        const UINT i = cmd - CTX_STAR_CAT_BASE;
        StarsMoveTo(path, i == 0 ? std::wstring() : starCats[i - 1].id);
        OnStarsChanged();
    }
    else if (cmd == CTX_STAR_CAT_NEW)
    {
        std::wstring name;
        if (AskStarCategoryName(hwnd, L"", name))
        {
            StarsMoveTo(path, StarsAddCategory(name));
            OnStarsChanged();
        }
    }
    else if (cmd == CTX_STAR_CAT_RENAME) RenameStarCategory(hwnd, starCat);
    else if (cmd == CTX_STAR_CAT_DELETE) DeleteStarCategory(hwnd, starCat);
    else if (cmd == CTX_ADD_FAV) { FavoritesAdd(path); RefreshFavoritesInTree(); }
    else if (cmd == CTX_REMOVE_FAV) { FavoritesRemove(path); RefreshFavoritesInTree(); }
    else if (cmd >= CTX_SHELF_REMOVE_BASE && cmd < CTX_SHELF_REMOVE_BASE + inShelves.size())
    {
        BookshelfRemoveItem(inShelves[cmd - CTX_SHELF_REMOVE_BASE], path);
        if (GetTreeMode() == 1) ShowBookshelfTree();
    }
    else if (cmd == CTX_SHELF_NEW)
    {
        // 新しい本棚を作成して追加
        wchar_t buf[256] = {};
        if (ShowInputDialog(hwnd, I18nGet(L"ctx.shelfname").c_str(), I18nGet(L"ctx.shelfprompt").c_str(), buf, 256, L""))
        {
            BookshelfAddItems(BookshelfAddCategory(buf), { { fileName, path } });
            if (GetTreeMode() == 1) ShowBookshelfTree();
        }
    }
    else if (cmd == CTX_SHELF_AS_CAT)
    {
        // フォルダを本棚として追加（フォルダ名で本棚作成→配下の書庫も追加）
        const std::wstring catId = BookshelfAddCategory(fileName, path); // 元のフォルダを覚え、棚を出すたびに中身を合わせる
        std::vector<BookshelfItem> newItems;
        std::wstring searchPath = path;
        if (!searchPath.empty() && searchPath.back() != L'\\') searchPath += L'\\';
        searchPath += L'*';
        WIN32_FIND_DATAW fd;
        HANDLE hFind = FindFirstFileExW(searchPath.c_str(), FindExInfoBasic, &fd,
                                         FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
        if (hFind != INVALID_HANDLE_VALUE)
        {
            do
            {
                if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) continue;
                bool isDir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
                bool isArc = !isDir && IsArchiveFile(fd.cFileName);
                bool isImg = !isDir && IsImageFile(fd.cFileName);
                if (isDir || isArc || isImg)
                {
                    std::wstring childPath = path;
                    if (childPath.back() != L'\\') childPath += L'\\';
                    childPath += fd.cFileName;
                    newItems.push_back({ fd.cFileName, childPath });
                }
            } while (FindNextFileW(hFind, &fd));
            FindClose(hFind);
        }
        BookshelfAddItems(catId, newItems);
        if (GetTreeMode() == 1) ShowBookshelfTree();
    }
    else if (cmd >= CTX_SHELF_BASE && cmd < CTX_SHELF_BASE + (int)cats.size())
    {
        int idx = cmd - CTX_SHELF_BASE;
        const std::wstring catId = cats[idx].id; // 追加の前に読み直すので控える
        BookshelfAddItems(catId, { { fileName, path } });
        if (GetTreeMode() == 1) ShowBookshelfTree();
    }
    else if (cmd == CTX_RENAME)
    {
        // どこから呼ばれたか判定: ファイルリスト or ツリービュー
        int sel = (int)SendMessageW(g_app.wnd.hwndList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
        bool fromList = (sel >= 0 && sel < (int)g_app.nav.fileItems.size()
            && _wcsicmp(g_app.nav.fileItems[sel].fullPath.c_str(), path.c_str()) == 0);

        if (fromList && !g_app.nav.inArchiveMode)
        {
            StartInlineRename(sel);
        }
        else
        {
            // ツリービューのインラインラベル編集（右クリックしたノードを直接編集）
            HTREEITEM hTarget = g_treeRClickItem;
            if (!hTarget)
                hTarget = (HTREEITEM)SendMessageW(g_app.wnd.hwndTree, TVM_GETNEXTITEM, TVGN_CARET, 0);
            if (hTarget)
            {
                g_treeEditAllowed = true;
                SendMessageW(g_app.wnd.hwndTree, TVM_EDITLABEL, 0, (LPARAM)hTarget);
            }
        }
    }
    else if (cmd == CTX_DELETE)
        DeleteFileWithUI(hwnd, path);
}

static void ToggleFullscreen(HWND hwnd)
{
    SendMessageW(hwnd, WM_TOGGLE_FULLSCREEN, 0, 0);
}

void ShowContextMenu(HWND hwnd, int x, int y, bool isViewer)
{
    HMENU hMenu = CreatePopupMenu();

    if (isViewer)
    {
        AppendMenuW(hMenu, MF_STRING, CTX_FULLSCREEN, LabelWithKey(I18nGet(L"ctx.fullscreen"), L"fullscreen").c_str());
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hMenu, MF_STRING, CTX_COPY_IMAGE, LabelWithKey(I18nGet(L"ctx.copyimage"), L"copy_image").c_str());
        AppendMenuW(hMenu, MF_STRING, CTX_COPY_PATH, I18nGet(L"ctx.copypath").c_str());
        AppendMenuW(hMenu, MF_STRING, CTX_COPY_PARENT_PATH, I18nGet(L"ctx.copyparentpath").c_str());
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hMenu, MF_STRING, CTX_OPEN_EXPLORER, I18nGet(L"ctx.explorer").c_str());
    }
    else
    {
        AppendMenuW(hMenu, MF_STRING, CTX_OPEN_EXPLORER, I18nGet(L"ctx.explorer").c_str());
        AppendMenuW(hMenu, MF_STRING, CTX_COPY_PATH, I18nGet(L"ctx.copypath").c_str());
    }

    UINT cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, 0, hwnd, nullptr);
    DestroyMenu(hMenu);

    switch (cmd)
    {
    case CTX_FULLSCREEN: ToggleFullscreen(hwnd); break;
    case CTX_COPY_IMAGE: CopyImageToClipboard(hwnd); break;
    case CTX_COPY_PATH:  CopyToClipboard(hwnd, g_app.nav.currentPath); break;
    case CTX_COPY_PARENT_PATH:
    {
        CopyToClipboard(hwnd, ParentPath(g_app.nav.currentPath));
        break;
    }
    case CTX_OPEN_EXPLORER:
        if (!g_app.nav.currentPath.empty())
            ShowInExplorer(g_app.nav.currentPath);
        break;
    }
}
