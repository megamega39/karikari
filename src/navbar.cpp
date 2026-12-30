#include "navbar.h"
#include "toolbar_custom.h"
#include "icon_font.h"
#include "i18n.h"
#include "utils.h"
#include "settings.h"
#include <cmath>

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

// 初めは右端に配置するボタン（並べ替えで左右を移れるので、絵は左右で同じ 1 つの一覧を使う。左の続きの番号）
static const NavButtonDef kNavButtonsRight[] = {
    { IDM_NAV_TOGGLE_SIDEBAR, L"\uE90C", L"サイドバー表示切替" },
    { IDM_NAV_TOGGLE_FILELIST, L"\uE90E", L"ファイル一覧だけを隠す" },
    { IDM_NAV_TOGGLE_VIEWER_TB, L"\uF8FE", L"右のツールバーだけを隠す" }, // kTopPaneIcon
    { IDM_NAV_SIMPLE_MODE, L"S", L"シンプルモード" },
    { IDM_NAV_TOGGLE_BARS, L"\uE740", L"バーを隠して広く表示" },
    { IDM_NAV_SETTINGS,    L"\uE713", L"設定" },
    { IDM_NAV_HELP,        L"\uE897", L"ヘルプ" },
};

static void RenderLetterToBitmap(HDC hdcScreen, const wchar_t* text, int cx, int cy, void* pBits,
                                 BYTE tR, BYTE tG, BYTE tB, int kHeight = 23); // kHeight: 字の高さ

// 本棚の絵（フォントの U+E82D と同じ形）。縦横の直線だけの絵なので、フォントのままだと線がドットの境目に
// かかって灰色ににじむ（22 ドットでは上の方がつぶれる）。線の外側をドットにそろえ、太さは隣の絵と同じ（端数は薄い線で足す）にする。height: 絵の高さ
static constexpr wchar_t kBookIcon = L'\uE82D';
static constexpr wchar_t kTopPaneIcon = L'\uF8FE'; // 上に区切りのある窓。フォントに無いので、下に区切りのある窓（U+E90E）を上下逆にして描く
static void RenderBookToBitmap(int cx, int cy, void* pBits, BYTE tR, BYTE tG, BYTE tB, int height)
{
    auto at = [height](int v) { return (v * height + 16) / 32; }; // フォントの絵は 32 ドットで線がそろう。その座標から
    const double t = std::max(1.0, height / 16.0); // フォントの線の太さ
    const int w = at(24), left = (cx - w) / 2, top = (cy - height) / 2;
    // 端数の薄い所は、狭いすき間（題名の札の中、本の厚み）と反対の側に出す。すき間が灰色で埋まらないように
    const double solid = std::floor(t), soft = t - solid;
    const int shift = soft > 0.25 ? 1 : 0; // 札の外側に薄い線が出る分、上の線から離す
    const int labelL = at(4), labelT = std::max(2, at(4)) + shift, labelB = std::max(labelT + 3, at(10) + shift);
    const int cover = std::min(at(28), (int)(height - t - 1)); // 表紙の下の線の下端。その下が本の厚み

    // 角の丸い四角の中か。直線の外側は整数の座標なので、くっきり出る
    auto inside = [](double x, double y, double l, double tp, double r, double b, double rad) {
        if (x < l || x >= r || y < tp || y >= b) return false;
        const double dx = std::max({ l + rad - x, x - (r - rad), 0.0 }), dy = std::max({ tp + rad - y, y - (b - rad), 0.0 });
        return dx * dx + dy * dy <= rad * rad;
    };
    auto frame = [&](double x, double y, double l, double tp, double r, double b, double rad, double in, double out) {
        return inside(x, y, l - out, tp - out, r + out, b + out, rad + out) &&
               !inside(x, y, l + in, tp + in, r - in, b - in, std::max(0.0, rad - in));
    };
    const double rad = 4.0 * height / 32;
    auto hit = [&](double x, double y) {
        if (x < 0 || x >= w || y < 0 || y >= height) return false;
        if (y >= cover - t && y < cover && x >= solid) return true;                  // 表紙の下
        if (frame(x, y, labelL, labelT, w - labelL, labelB, 0.75, solid, soft)) return true; // 題名の札
        if (y >= cover && x >= w / 2.0) return y >= height - t;                  // 厚みの右は開いている
        return frame(x, y, 0, 0, w, height, rad, t, 0);
    };

    BYTE* pixels = (BYTE*)pBits;
    for (int y = 0; y < cy; y++)
        for (int x = 0; x < cx; x++, pixels += 4)
        {
            int n = 0;
            for (int i = 0; i < 64; i++) n += hit(x - left + (i % 8 + 0.5) / 8, y - top + (i / 8 + 0.5) / 8);
            const int alpha = n * 255 / 64;
            pixels[0] = (BYTE)(tB * alpha / 255);
            pixels[1] = (BYTE)(tG * alpha / 255);
            pixels[2] = (BYTE)(tR * alpha / 255);
            pixels[3] = (BYTE)alpha;
        }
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

// ナビバーの絵の一覧（左右で共有。kNavButtons、kNavButtonsRight の順）。disabled は灰色
static HIMAGELIST CreateNavIconList(bool disabled)
{
    std::vector<const wchar_t*> icons;
    for (auto& b : kNavButtons) if (b.icon) icons.push_back(b.icon);
    for (auto& b : kNavButtonsRight) if (b.icon) icons.push_back(b.icon);

    // キャッシュは元の大きさ（100%）の絵だけ。他の大きさは毎回描く（20 個ほどなので速い）
    const bool useCache = !disabled && NavPct() == 100;
    const std::wstring cacheName = IconCacheName(ThemeIsDark() ? L"navbar_icons7_dark" : L"navbar_icons7");
    HIMAGELIST cached = useCache ? LoadImageListCache(cacheName.c_str()) : nullptr;
    // ボタンの数が変わっていたら作り直す（古い絵で並びがずれないように）
    if (cached && ImageList_GetImageCount(cached) == (int)icons.size()) return cached;
    if (cached) ImageList_Destroy(cached);

    const BYTE fg = disabled ? (ThemeIsDark() ? 0x58 : 180) : (ThemeIsDark() ? 0xD8 : 50);
    const int sz = NS(36);
    HIMAGELIST hil = ImageList_Create(sz, sz, ILC_COLOR32, (int)icons.size(), 4);
    HDC hdcScreen = GetDC(nullptr);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    for (const wchar_t* icon : icons)
    {
        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = sz; bmi.bmiHeader.biHeight = -sz;
        bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32;
        void* pBits = nullptr;
        HBITMAP hbmp = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
        HBITMAP hOld = (HBITMAP)SelectObject(hdcMem, hbmp);
        // 英字は専用の描き方、PUA グリフ（U+E000〜）は Segoe Fluent Icons
        if (icon[0] < 0xE000) RenderLetterToBitmap(hdcScreen, icon, sz, sz, pBits, fg, fg, fg, NS(23));
        else if (icon[0] == kBookIcon) RenderBookToBitmap(sz, sz, pBits, fg, fg, fg, NS(27));
        else if (icon[0] == kTopPaneIcon)
        {
            RenderIconGlyph(L"\uE90E", NS(27), sz, sz, pBits, RGB(fg, fg, fg));
            DWORD* px = static_cast<DWORD*>(pBits);
            for (int y = 0; y < sz / 2; y++) std::swap_ranges(px + y * sz, px + (y + 1) * sz, px + (sz - 1 - y) * sz);
        }
        else RenderIconGlyph(icon, NS(27), sz, sz, pBits, RGB(fg, fg, fg));
        SelectObject(hdcMem, hOld);
        ImageList_Add(hil, hbmp, nullptr);
        DeleteObject(hbmp);
    }
    DeleteDC(hdcMem); ReleaseDC(nullptr, hdcScreen);
    if (useCache) SaveImageListCache(hil, cacheName.c_str());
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

// 左右のボタンの大きさ（設定の % を掛ける）。ボタンが左右を移った時にも呼ぶ
void SizeNavBarButtons()
{
    HWND left = g_app.wnd.hwndNavBar, right = g_app.wnd.hwndNavBarRight;
    if (left) SetNavButtonSize(left, NS(58));
    if (right) SetNavButtonSize(right, NS(52));
    // 戻る・進むは、▼ が絵の近くに来るように詰める（cx は ▼ の分を含む）
    for (HWND tb : { left, right })
        for (UINT cmd : { IDM_NAV_BACK, IDM_NAV_FORWARD })
        {
            TBBUTTONINFOW info = {};
            info.cbSize = sizeof(info);
            info.dwMask = TBIF_SIZE;
            info.cx = (WORD)NS(58);
            if (tb) SendMessageW(tb, TB_SETBUTTONINFOW, cmd, (LPARAM)&info); // 無い方は何も起きない
        }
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

    SendMessageW(hwnd, TB_SETIMAGELIST, 0, (LPARAM)CreateNavIconList(false));
    SendMessageW(hwnd, TB_SETDISABLEDIMAGELIST, 0, (LPARAM)CreateNavIconList(true));

    // ボタン追加
    int imgIndex = 0, seps = 0;
    for (auto& def : kNavButtons)
    {
        TBBUTTON tb = {};
        if (!def.icon)
        {
            tb.fsStyle = BTNS_SEP;
            tb.iBitmap = 12;
            tb.idCommand = kToolbarSepId + seps++;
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

    g_navPctBuilt = NavPct();
    g_app.wnd.hwndNavBar = hwnd;
    return hwnd;
}

// 英字をアイコンとして描く。行の高さで中央に置くと下に寄り、小さい文字向けの補正で形も崩れるため、
// 大きく描いて実際の範囲を測り、隣のアイコンと同じ高さに縮めて置く
static void RenderLetterToBitmap(HDC hdcScreen, const wchar_t* text, int cx, int cy, void* pBits,
                                 BYTE tR, BYTE tG, BYTE tB, int kHeight)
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

    // 戻る・進むを右に移した時の ▼ のため、左と同じにしておく
    SendMessageW(hwnd, TB_SETEXTENDEDSTYLE, TBSTYLE_EX_DRAWDDARROWS, TBSTYLE_EX_DRAWDDARROWS);
    HWND left = g_app.wnd.hwndNavBar;
    SendMessageW(hwnd, TB_SETIMAGELIST, 0, SendMessageW(left, TB_GETIMAGELIST, 0, 0));
    SendMessageW(hwnd, TB_SETDISABLEDIMAGELIST, 0, SendMessageW(left, TB_GETDISABLEDIMAGELIST, 0, 0));

    int imgIndex = 0, seps = 0;
    for (auto& def : kNavButtons) if (def.icon) imgIndex++; // 絵は左の続き
    for (auto& def : kNavButtonsRight)
    {
        TBBUTTON tb = {};
        if (!def.icon)
        {
            tb.fsStyle = BTNS_SEP;
            tb.iBitmap = 12;
            tb.idCommand = kToolbarSepId + seps++;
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

    g_app.wnd.hwndNavBarRight = hwnd;
    SizeNavBarButtons();
    ToolbarCustomAttach(ToolbarSet::Nav, left, hwnd);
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
    { IDM_NAV_TOGGLE_SIDEBAR, L"\uE90C", nullptr }, // ツリーを出す・隠す（ナビバー右端と同じ順）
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
        else if (btn.icon[0] == kBookIcon) RenderBookToBitmap(kSideIcon, kSideIcon, pBits, fg, fg, fg, 18);
        else RenderIconGlyph(btn.icon, 18, kSideIcon, kSideIcon, pBits, RGB(fg, fg, fg));
        SelectObject(hdcMem, hOld);
        ImageList_Add(hil, hbmp, nullptr);
        DeleteObject(hbmp);
    }
    DeleteDC(hdcMem); ReleaseDC(nullptr, hdcScreen);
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
        // 左右で共有しているので、右を新しい方に替えてから、左で古い方を捨てる
        HIMAGELIST icons = CreateNavIconList(false), gray = CreateNavIconList(true);
        if (HWND right = g_app.wnd.hwndNavBarRight)
        {
            SendMessageW(right, TB_SETIMAGELIST, 0, (LPARAM)icons);
            SendMessageW(right, TB_SETDISABLEDIMAGELIST, 0, (LPARAM)gray);
        }
        replace(tb, TB_SETIMAGELIST, icons);
        replace(tb, TB_SETDISABLEDIMAGELIST, gray);
    }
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
    SizeNavBarButtons();
}

void NavUpdateButtons()
{
    for (HWND tb : { g_app.wnd.hwndNavBar, g_app.wnd.hwndNavBarRight, g_app.wnd.hwndSideNav })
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
