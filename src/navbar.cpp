#include "navbar.h"
#include "icon_font.h"
#include "i18n.h"
#include "utils.h"
#include "settings.h"

// 一番上の列の大きさ（設定の %）。元の大きさ（100%）の数字に掛けて使う
static int NavPct() { return GetCachedSettings().navBarScale; }
static int NS(int v) { return ScaleNavBar(v, NavPct()); }
static int g_navPctBuilt = 100; // 今の列のボタンを作った時の %（変わった時だけ作り直す）

// Segoe Fluent Icons のコードポイント
struct NavButtonDef {
    UINT cmd;
    const wchar_t* icon;
    const wchar_t* tooltip;
};

static const NavButtonDef kNavButtons[] = {
    { IDM_NAV_BACK,      L"\uE72B", L"戻る" },
    { IDM_NAV_FORWARD,   L"\uE72A", L"進む" },
    { IDM_NAV_UP,        L"\uE74A", L"上へ" },
    { IDM_NAV_REFRESH,   L"\uE72C", L"更新" },
    { IDM_NAV_BOOKSHELF, L"\uE82D", L"本棚" },
    { IDM_NAV_HISTORY,   L"\uE81C", L"履歴" },
    { IDM_NAV_STARS,     L"\uE734", L"★" },
    { 0, nullptr, nullptr }, // セパレータ
    { IDM_NAV_LIST,      L"\uE8FD", L"リスト表示" },
    { IDM_NAV_GRID,      L"\uE80A", L"グリッド表示" },
    { IDM_NAV_HOVER,     L"\uE7B3", L"ホバープレビュー" },
};

// 右端に配置するボタン
static const NavButtonDef kNavButtonsRight[] = {
    { IDM_NAV_TOGGLE_SIDEBAR, L"\uE700", L"サイドバー表示切替" },
    { IDM_NAV_SIMPLE_MODE, L"S", L"シンプルモード" },
    { IDM_NAV_TOGGLE_BARS, L"\uE740", L"バーを隠して広く表示" },
    { IDM_NAV_SETTINGS,    L"\uE713", L"設定" },
    { IDM_NAV_HELP,        L"\uE897", L"ヘルプ" },
};

// 32bitビットマップに正しいアルファ付きテキストを描画するヘルパー
// 手法: 白テキストを黒背景に描画 → 輝度をアルファに → 目標色でプリマルチプライ
static void RenderTextToBitmap(HDC hdcMem, HFONT hFont, const wchar_t* text, int textLen,
                               int cx, int cy, void* pBits, BYTE tR, BYTE tG, BYTE tB)
{
    HFONT hOldFont = (HFONT)SelectObject(hdcMem, hFont);
    memset(pBits, 0, cx * cy * 4);
    SetBkMode(hdcMem, TRANSPARENT);
    SetTextColor(hdcMem, RGB(255, 255, 255)); // 白テキスト → 黒背景

    RECT rcText = { 0, 0, cx, cy };
    DrawTextW(hdcMem, text, textLen, &rcText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // 輝度をアルファに変換、目標色でプリマルチプライ
    BYTE* pixels = (BYTE*)pBits;
    for (int i = 0; i < cx * cy; i++)
    {
        BYTE alpha = (std::max)({ pixels[i * 4], pixels[i * 4 + 1], pixels[i * 4 + 2] });
        pixels[i * 4 + 0] = (BYTE)(tB * alpha / 255); // B
        pixels[i * 4 + 1] = (BYTE)(tG * alpha / 255); // G
        pixels[i * 4 + 2] = (BYTE)(tR * alpha / 255); // R
        pixels[i * 4 + 3] = alpha;
    }
    SelectObject(hdcMem, hOldFont);
}

// イメージリストをファイルキャッシュから読み込み/保存
#include <shlobj.h>
#include "theme.h"
#include <shlwapi.h>
static std::wstring GetCachePath(const wchar_t* name)
{
    return GetDataDir() + L"\\" + name;
}

HIMAGELIST LoadImageListCache(const wchar_t* cacheName)
{
    std::wstring path = GetCachePath(cacheName);
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) return nullptr;

    LARGE_INTEGER liSize;
    if (!GetFileSizeEx(hFile, &liSize) || liSize.QuadPart == 0 || liSize.QuadPart > 100LL * 1024 * 1024) {
        CloseHandle(hFile); return nullptr;
    }
    DWORD size = (DWORD)liSize.QuadPart;
    std::vector<BYTE> data(size);
    DWORD read; ReadFile(hFile, data.data(), size, &read, nullptr);
    CloseHandle(hFile);

    ComPtr<IStream> pStream;
    pStream.Attach(SHCreateMemStream(data.data(), size));
    if (!pStream) return nullptr;
    HIMAGELIST hil = ImageList_Read(pStream.Get());
    return hil;
}

void SaveImageListCache(HIMAGELIST hil, const wchar_t* cacheName)
{
    ComPtr<IStream> pStream;
    pStream.Attach(SHCreateMemStream(nullptr, 0));
    if (!pStream) return;
    ImageList_Write(hil, pStream.Get());

    STATSTG stat; pStream->Stat(&stat, STATFLAG_NONAME);
    LARGE_INTEGER zero = {}; pStream->Seek(zero, STREAM_SEEK_SET, nullptr);

    std::vector<BYTE> data((size_t)stat.cbSize.QuadPart);
    ULONG read; pStream->Read(data.data(), (ULONG)data.size(), &read);

    std::wstring path = GetCachePath(cacheName);
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (hFile != INVALID_HANDLE_VALUE)
    {
        DWORD written; WriteFile(hFile, data.data(), (DWORD)data.size(), &written, nullptr);
        CloseHandle(hFile);
    }
}

// アイコンフォントでビットマップを作成してイメージリストに追加
static HIMAGELIST CreateIconImageList(int cx, int cy)
{
    // キャッシュから読み込み試行（ボタンの数が変わっていたら作り直す。古い絵で並びがずれないように）
    int expectedCount = 0;
    for (auto& b : kNavButtons) if (b.icon) expectedCount++;
    // キャッシュは元の大きさ（100%）の絵だけ。他の大きさは毎回描く（20 個ほどなので速い）
    const bool useCache = NavPct() == 100;
    HIMAGELIST cached = useCache ? LoadImageListCache(IconCacheName(ThemeIsDark() ? L"navbar_icons_dark" : L"navbar_icons").c_str()) : nullptr;
    if (cached && ImageList_GetImageCount(cached) == expectedCount) return cached;
    if (cached) ImageList_Destroy(cached);
    const BYTE fg = ThemeIsDark() ? 0xD8 : 50;
    HIMAGELIST hil = ImageList_Create(cx, cy, ILC_COLOR32, 16, 4);

    HFONT hFont = CreateFontW(
        NS(27), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH,
        IconFontName());

    HDC hdcScreen = GetDC(nullptr);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);

    for (auto& btn : kNavButtons)
    {
        if (!btn.icon) continue;

        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = cx;
        bmi.bmiHeader.biHeight = -cy;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        void* pBits = nullptr;
        HBITMAP hbmp = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
        HBITMAP hOld = (HBITMAP)SelectObject(hdcMem, hbmp);

        RenderTextToBitmap(hdcMem, hFont, btn.icon, 1, cx, cy, pBits, fg, fg, fg);

        SelectObject(hdcMem, hOld);
        ImageList_Add(hil, hbmp, nullptr);
        DeleteObject(hbmp);
    }

    DeleteDC(hdcMem);
    ReleaseDC(nullptr, hdcScreen);
    DeleteObject(hFont);

    // キャッシュに保存（次回起動時はビットマップ生成をスキップ）
    if (useCache) SaveImageListCache(hil, IconCacheName(ThemeIsDark() ? L"navbar_icons_dark" : L"navbar_icons").c_str());
    return hil;
}

// 絵をボタンの中央に置く（文字は使わないので、文字の行を 0 にする）。高さはバーに合わせる
static void SetNavButtonSize(HWND hwnd, int width)
{
    const int height = NS(52);
    SendMessageW(hwnd, TB_SETMAXTEXTROWS, 0, 0);
    SendMessageW(hwnd, TB_SETPADDING, 0, MAKELPARAM(0, 0));
    SendMessageW(hwnd, TB_SETBUTTONSIZE, 0, MAKELONG(width, height));
    // ▼ のあるツールバーは、指定より大きくなる。はみ出した分を引いて指定し直す
    const DWORD size = (DWORD)SendMessageW(hwnd, TB_GETBUTTONSIZE, 0, 0);
    const int overW = LOWORD(size) - width, overH = HIWORD(size) - height;
    if (overW > 0 || overH > 0)
        SendMessageW(hwnd, TB_SETBUTTONSIZE, 0, MAKELONG(width - std::max(0, overW), height - std::max(0, overH)));
    SendMessageW(hwnd, TB_AUTOSIZE, 0, 0);
}

// 左の列のボタンの大きさ（設定の % を掛ける）
static void SizeLeftNavButtons(HWND hwnd)
{
    // ツールバーの高さを固定
    SetNavButtonSize(hwnd, NS(58));
    // 戻る・進むは、▼ が絵の近くに来るように詰める（cx は ▼ の分を含む）
    for (UINT cmd : { IDM_NAV_BACK, IDM_NAV_FORWARD })
    {
        TBBUTTONINFOW info = {};
        info.cbSize = sizeof(info);
        info.dwMask = TBIF_SIZE;
        info.cx = (WORD)NS(58);
        SendMessageW(hwnd, TB_SETBUTTONINFOW, cmd, (LPARAM)&info);
    }
}

// 無効時用イメージリスト（グレーアウト表示）
static HIMAGELIST CreateDisabledImageList()
{
    const BYTE gray = ThemeIsDark() ? 0x58 : 180;
    const int sz = NS(36);
    HIMAGELIST hilDisabled = ImageList_Create(sz, sz, ILC_COLOR32, 16, 4);
    HFONT hFont = CreateFontW(NS(27), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH, IconFontName());
    HDC hdcScreen = GetDC(nullptr);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    for (auto& btn : kNavButtons)
    {
        if (!btn.icon) continue;
        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = sz; bmi.bmiHeader.biHeight = -sz;
        bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32;
        void* pBits = nullptr;
        HBITMAP hbmp = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
        HBITMAP hOld = (HBITMAP)SelectObject(hdcMem, hbmp);
        RenderTextToBitmap(hdcMem, hFont, btn.icon, 1, sz, sz, pBits, gray, gray, gray);
        SelectObject(hdcMem, hOld);
        ImageList_Add(hilDisabled, hbmp, nullptr);
        DeleteObject(hbmp);
    }
    DeleteDC(hdcMem); ReleaseDC(nullptr, hdcScreen); DeleteObject(hFont);
    return hilDisabled;
}

HWND CreateNavBar(HWND parent, HINSTANCE hInst)
{
    HWND hwnd = CreateWindowExW(
        0, TOOLBARCLASSNAMEW, nullptr,
        WS_CHILD | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS
        | CCS_NODIVIDER | CCS_NOPARENTALIGN | CCS_NORESIZE,
        0, 0, 0, 0,
        parent, (HMENU)(UINT_PTR)IDC_NAVBAR, hInst, nullptr);

    if (!hwnd) return nullptr;

    SendMessageW(hwnd, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);

    // ドロップダウン矢印の描画を有効化（ボタン追加前に設定）
    DWORD exStyle = (DWORD)SendMessageW(hwnd, TB_GETEXTENDEDSTYLE, 0, 0);
    SendMessageW(hwnd, TB_SETEXTENDEDSTYLE, 0, exStyle | TBSTYLE_EX_DRAWDDARROWS);

    // イメージリスト作成・設定（ボタンサイズに合わせて32x32）
    HIMAGELIST hil = CreateIconImageList(NS(36), NS(36));
    SendMessageW(hwnd, TB_SETIMAGELIST, 0, (LPARAM)hil);

    SendMessageW(hwnd, TB_SETDISABLEDIMAGELIST, 0, (LPARAM)CreateDisabledImageList());

    // ボタン追加
    int imgIndex = 0;
    for (auto& def : kNavButtons)
    {
        TBBUTTON tb = {};
        if (!def.icon)
        {
            tb.fsStyle = BTNS_SEP;
            tb.iBitmap = 12;
        }
        else
        {
            tb.iBitmap = imgIndex++;
            tb.idCommand = def.cmd;
            tb.fsState = TBSTATE_ENABLED;
            tb.fsStyle = BTNS_BUTTON;
            // 戻る/進むボタンにドロップダウン矢印を付ける
            if (def.cmd == IDM_NAV_BACK || def.cmd == IDM_NAV_FORWARD)
                tb.fsStyle |= BTNS_DROPDOWN;
        }
        SendMessageW(hwnd, TB_ADDBUTTONS, 1, (LPARAM)&tb);
    }

    SizeLeftNavButtons(hwnd);
    g_navPctBuilt = NavPct();

    g_app.wnd.hwndNavBar = hwnd;
    return hwnd;
}

// 英字をアイコンとして描く。行の高さで中央に置くと下に寄り、小さい文字向けの補正で形も崩れるため、
// 大きく描いて実際の範囲を測り、隣のアイコンと同じ高さに縮めて置く
static void RenderLetterToBitmap(HDC hdcScreen, const wchar_t* text, int cx, int cy, void* pBits,
                                 BYTE tR, BYTE tG, BYTE tB, int kHeight = 23) // kHeight: 字の高さ
{
    static constexpr int kBig = 512;
    memset(pBits, 0, cx * cy * 4);
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = kBig;
    bmi.bmiHeader.biHeight = -kBig;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    void* bigBits = nullptr;
    HBITMAP bmp = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &bigBits, nullptr, 0);
    if (!bmp) return;
    HDC hdc = CreateCompatibleDC(hdcScreen);
    HGDIOBJ oldBmp = SelectObject(hdc, bmp);
    HFONT font = CreateFontW(-384, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HGDIOBJ oldFont = SelectObject(hdc, font);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    RECT rc = { 0, 0, kBig, kBig };
    DrawTextW(hdc, text, 1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    GdiFlush();

    const BYTE* src = (const BYTE*)bigBits;
    auto cover = [src](int x, int y) { return (int)src[(y * kBig + x) * 4 + 1]; };
    int l = kBig, t = kBig, r = -1, b = -1;
    for (int y = 0; y < kBig; y++)
        for (int x = 0; x < kBig; x++)
            if (cover(x, y) > 127) { l = std::min(l, x); r = std::max(r, x); t = std::min(t, y); b = std::max(b, y); }
    if (r >= l)
    {
        const double step = (b - t + 1) / (double)kHeight;
        const int w = std::min(cx, (int)((r - l + 1) / step + 0.999));
        const double srcLeft = (l + r + 1) / 2.0 - w * step / 2; // 幅の端数を左右に振り分ける
        const int dx = (cx - w) / 2, dy = (cy - kHeight) / 2;
        BYTE* pixels = (BYTE*)pBits;
        for (int y = 0; y < kHeight; y++)
            for (int x = 0; x < w; x++)
            {
                int sum = 0, n = 0;
                for (int sy = t + (int)(y * step); sy < t + (int)((y + 1) * step); sy++)
                    for (int sx = (int)(srcLeft + x * step); sx < (int)(srcLeft + (x + 1) * step); sx++, n++)
                        if (sx >= 0 && sx < kBig && sy < kBig) sum += cover(sx, sy);
                const int alpha = n ? sum / n : 0;
                BYTE* p = pixels + ((dy + y) * cx + dx + x) * 4;
                p[0] = (BYTE)(tB * alpha / 255);
                p[1] = (BYTE)(tG * alpha / 255);
                p[2] = (BYTE)(tR * alpha / 255);
                p[3] = (BYTE)alpha;
            }
    }
    SelectObject(hdc, oldFont);
    SelectObject(hdc, oldBmp);
    DeleteObject(font);
    DeleteObject(bmp);
    DeleteDC(hdc);
}

static HIMAGELIST CreateRightIconImageList(int cx, int cy)
{
    int expectedCount = 0;
    for (auto& b : kNavButtonsRight) if (b.icon) expectedCount++;

    const bool useCache = NavPct() == 100; // 左の列と同じく、キャッシュは元の大きさだけ
    HIMAGELIST cached = useCache ? LoadImageListCache(IconCacheName(ThemeIsDark() ? L"navbar_right2_dark" : L"navbar_right2").c_str()) : nullptr;
    if (cached && ImageList_GetImageCount(cached) == expectedCount) return cached;
    if (cached) ImageList_Destroy(cached);

    const BYTE fg = ThemeIsDark() ? 0xD8 : 50;
    HIMAGELIST hil = ImageList_Create(cx, cy, ILC_COLOR32, 4, 2);
    HFONT hFontIcon = CreateFontW(NS(27), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH, IconFontName());

    HDC hdcScreen = GetDC(nullptr);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    for (auto& btn : kNavButtonsRight)
    {
        if (!btn.icon) continue; // セパレータはスキップ
        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = cx;
        bmi.bmiHeader.biHeight = -cy;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        void* pBits = nullptr;
        HBITMAP hbmp = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
        HBITMAP hOld = (HBITMAP)SelectObject(hdcMem, hbmp);
        // 英字は専用の描き方、PUA グリフ（U+E000〜）は Segoe Fluent Icons
        if (btn.icon[0] < 0xE000) RenderLetterToBitmap(hdcScreen, btn.icon, cx, cy, pBits, fg, fg, fg, NS(23));
        else RenderTextToBitmap(hdcMem, hFontIcon, btn.icon, 1, cx, cy, pBits, fg, fg, fg);
        SelectObject(hdcMem, hOld);
        ImageList_Add(hil, hbmp, nullptr);
        DeleteObject(hbmp);
    }
    DeleteDC(hdcMem);
    ReleaseDC(nullptr, hdcScreen);
    DeleteObject(hFontIcon);
    if (useCache) SaveImageListCache(hil, IconCacheName(ThemeIsDark() ? L"navbar_right2_dark" : L"navbar_right2").c_str());
    return hil;
}

HWND CreateNavBarRight(HWND parent, HINSTANCE hInst)
{
    HWND hwnd = CreateWindowExW(
        0, TOOLBARCLASSNAMEW, nullptr,
        WS_CHILD | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS
        | CCS_NODIVIDER | CCS_NOPARENTALIGN | CCS_NORESIZE,
        0, 0, 0, 0,
        parent, (HMENU)(UINT_PTR)(IDC_NAVBAR + 1), hInst, nullptr);

    if (!hwnd) return nullptr;

    SendMessageW(hwnd, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);

    HIMAGELIST hil = CreateRightIconImageList(NS(36), NS(36));
    SendMessageW(hwnd, TB_SETIMAGELIST, 0, (LPARAM)hil);

    int imgIndex = 0;
    for (auto& def : kNavButtonsRight)
    {
        TBBUTTON tb = {};
        if (!def.icon)
        {
            tb.fsStyle = BTNS_SEP;
            tb.iBitmap = 12;
        }
        else
        {
            tb.iBitmap = imgIndex++;
            tb.idCommand = def.cmd;
            tb.fsState = TBSTATE_ENABLED;
            tb.fsStyle = BTNS_BUTTON;
        }
        SendMessageW(hwnd, TB_ADDBUTTONS, 1, (LPARAM)&tb);
    }

    SetNavButtonSize(hwnd, NS(52));

    g_app.wnd.hwndNavBarRight = hwnd;
    return hwnd;
}

// === シンプルモードの小さなツールバー ===
// ナビバーと同じ字を小さく描く。数が少ないのでファイルには残さない。
// ナビバーと同じく左右2つの窓に分け、右の組（表示・アプリの設定）は右端に寄せる
static const NavButtonDef kSideNavButtons[] = {
    { IDM_NAV_BACK,      L"\uE72B", nullptr },
    { IDM_NAV_FORWARD,   L"\uE72A", nullptr },
    { IDM_NAV_UP,        L"\uE74A", nullptr },
    { 0, nullptr, nullptr }, // セパレータ
    { IDM_NAV_BOOKSHELF, L"\uE82D", nullptr },
    { IDM_NAV_HISTORY,   L"\uE81C", nullptr },
    { IDM_NAV_STARS,     L"\uE734", nullptr },
};
static const NavButtonDef kSideNavButtonsRight[] = {
    { IDM_NAV_TOGGLE_SIDEBAR, L"\uE700", nullptr }, // ツリーを出す・隠す（ナビバー右端と同じ順）
    { IDM_NAV_SIMPLE_VIEWER_TB, L"\uE70D", nullptr }, // ビューアーのツールバーを出す・隠す
    { IDM_NAV_SIMPLE_MODE, L"S", nullptr },
    { IDM_NAV_SETTINGS,  L"\uE713", nullptr },
    { IDM_NAV_HELP,      L"\uE897", nullptr },
};
constexpr int kSideIcon = 24, kSideBtnW = 26, kSideBtnH = 28;

template <size_t N>
static HIMAGELIST CreateSideIconList(const NavButtonDef (&defs)[N], bool disabled)
{
    const BYTE fg = disabled ? (ThemeIsDark() ? 0x58 : 180) : (ThemeIsDark() ? 0xD8 : 50);
    HIMAGELIST hil = ImageList_Create(kSideIcon, kSideIcon, ILC_COLOR32, 8, 2);
    HFONT hFont = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, IconFontName());
    HDC hdcScreen = GetDC(nullptr);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    for (auto& btn : defs)
    {
        if (!btn.icon) continue;
        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = kSideIcon; bmi.bmiHeader.biHeight = -kSideIcon;
        bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32;
        void* pBits = nullptr;
        HBITMAP hbmp = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
        HBITMAP hOld = (HBITMAP)SelectObject(hdcMem, hbmp);
        // 英字は専用の描き方（ナビバーの右端と同じ。字の高さはアイコンに合わせて縮める）
        if (btn.icon[0] < 0xE000) RenderLetterToBitmap(hdcScreen, btn.icon, kSideIcon, kSideIcon, pBits, fg, fg, fg, 15);
        else RenderTextToBitmap(hdcMem, hFont, btn.icon, 1, kSideIcon, kSideIcon, pBits, fg, fg, fg);
        SelectObject(hdcMem, hOld);
        ImageList_Add(hil, hbmp, nullptr);
        DeleteObject(hbmp);
    }
    DeleteDC(hdcMem); ReleaseDC(nullptr, hdcScreen); DeleteObject(hFont);
    return hil;
}

template <size_t N>
static HWND CreateSideToolbar(HWND parent, HINSTANCE hInst, UINT id, const NavButtonDef (&defs)[N])
{
    HWND hwnd = CreateWindowExW(0, TOOLBARCLASSNAMEW, nullptr,
        WS_CHILD | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_NODIVIDER | CCS_NOPARENTALIGN | CCS_NORESIZE,
        0, 0, 0, 0, parent, (HMENU)(UINT_PTR)id, hInst, nullptr);
    if (!hwnd) return nullptr;
    SendMessageW(hwnd, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    SendMessageW(hwnd, TB_SETIMAGELIST, 0, (LPARAM)CreateSideIconList(defs, false));
    SendMessageW(hwnd, TB_SETDISABLEDIMAGELIST, 0, (LPARAM)CreateSideIconList(defs, true));
    int imgIndex = 0;
    for (auto& def : defs)
    {
        TBBUTTON tb = {};
        if (!def.icon) { tb.fsStyle = BTNS_SEP; tb.iBitmap = 8; }
        else
        {
            tb.iBitmap = imgIndex++;
            tb.idCommand = def.cmd;
            tb.fsState = TBSTATE_ENABLED;
            // 本棚・履歴・★は、その画面の間は押された見た目にする（ナビバーと同じ）。ツールバーは出している間
            tb.fsStyle = (def.cmd == IDM_NAV_BOOKSHELF || def.cmd == IDM_NAV_HISTORY || def.cmd == IDM_NAV_STARS ||
                          def.cmd == IDM_NAV_SIMPLE_VIEWER_TB) ? BTNS_CHECK : BTNS_BUTTON;
            if (def.cmd == IDM_NAV_SIMPLE_VIEWER_TB && g_app.simpleViewerToolbar) tb.fsState |= TBSTATE_CHECKED;
        }
        SendMessageW(hwnd, TB_ADDBUTTONS, 1, (LPARAM)&tb);
    }
    SendMessageW(hwnd, TB_SETMAXTEXTROWS, 0, 0);
    SendMessageW(hwnd, TB_SETPADDING, 0, MAKELPARAM(0, 0));
    SendMessageW(hwnd, TB_SETBUTTONSIZE, 0, MAKELONG(kSideBtnW, kSideBtnH));
    SendMessageW(hwnd, TB_AUTOSIZE, 0, 0);
    ThemeApplyToolbar(hwnd);
    return hwnd;
}

HWND CreateSideNavBar(HWND parent, HINSTANCE hInst)
{
    g_app.wnd.hwndSideNav = CreateSideToolbar(parent, hInst, IDC_SIDENAV, kSideNavButtons);
    g_app.wnd.hwndSideNavRight = CreateSideToolbar(parent, hInst, IDC_SIDENAV_RIGHT, kSideNavButtonsRight);
    return g_app.wnd.hwndSideNav;
}

void ApplyNavBarTheme()
{
    auto replace = [](HWND tb, UINT msg, HIMAGELIST hil) {
        HIMAGELIST old = (HIMAGELIST)SendMessageW(tb, msg, 0, (LPARAM)hil);
        if (old) ImageList_Destroy(old);
    };
    if (HWND tb = g_app.wnd.hwndNavBar)
    {
        replace(tb, TB_SETIMAGELIST, CreateIconImageList(NS(36), NS(36)));
        replace(tb, TB_SETDISABLEDIMAGELIST, CreateDisabledImageList());
    }
    if (HWND tb = g_app.wnd.hwndNavBarRight)
        replace(tb, TB_SETIMAGELIST, CreateRightIconImageList(NS(36), NS(36)));
    if (HWND tb = g_app.wnd.hwndSideNav)
    {
        replace(tb, TB_SETIMAGELIST, CreateSideIconList(kSideNavButtons, false));
        replace(tb, TB_SETDISABLEDIMAGELIST, CreateSideIconList(kSideNavButtons, true));
        ThemeApplyToolbar(tb);
    }
    if (HWND tb = g_app.wnd.hwndSideNavRight)
    {
        replace(tb, TB_SETIMAGELIST, CreateSideIconList(kSideNavButtonsRight, false));
        replace(tb, TB_SETDISABLEDIMAGELIST, CreateSideIconList(kSideNavButtonsRight, true));
        ThemeApplyToolbar(tb);
    }
    ThemeApplyToolbar(g_app.wnd.hwndNavBar);
    ThemeApplyToolbar(g_app.wnd.hwndNavBarRight);
}

void ApplyNavBarScale()
{
    const int pct = NavPct();
    if (pct == g_navPctBuilt) return;
    g_navPctBuilt = pct;
    ApplyNavBarTheme(); // 絵を今の大きさで作り直す
    if (HWND tb = g_app.wnd.hwndNavBar) SizeLeftNavButtons(tb);
    if (HWND tb = g_app.wnd.hwndNavBarRight) SetNavButtonSize(tb, NS(52));
}

void NavUpdateButtons()
{
    for (HWND tb : { g_app.wnd.hwndNavBar, g_app.wnd.hwndSideNav })
    {
        if (!tb) continue;
        SendMessageW(tb, TB_ENABLEBUTTON, IDM_NAV_BACK, MAKELONG(!g_app.nav.historyBack.empty(), 0));
        SendMessageW(tb, TB_ENABLEBUTTON, IDM_NAV_FORWARD, MAKELONG(!g_app.nav.historyForward.empty(), 0));
    }
}

void UpdateNavbarTooltips()
{
    // 左ツールバーのツールチップ文字列テーブルを更新
    // kNavButtons の tooltip はイニシャルのみ使用。
    // 実際のツールチップは TBN_GETINFOTIP で window.cpp が返すため、
    // ここでは kNavButtons / kNavButtonsRight の tooltip を直接書き換える。
    // ただし const 配列なので、代わりに何もしない（window.cpp 側で I18nGet を使う）。
    // この関数は将来的な拡張ポイントとして残す。
}
