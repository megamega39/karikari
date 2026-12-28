#include "theme.h"
#include "filelist.h"
#include <dwmapi.h>
#include <uxtheme.h>
#include <vsstyle.h>
#include <windowsx.h>

static int g_mode = ThemeLight;
static std::atomic<bool> g_dark{false}; // サムネイルのスレッドからも読む

// === uxtheme の非公開関数 ===
// 序数の意味は OS の版で変わる。135 が SetPreferredAppMode になった 18362 以降だけで使い、
// 取得できなければ何もしない（その部分は標準の表示のまま）
namespace {
struct UxPrivate {
    using AllowWindowFn = BOOL(WINAPI*)(HWND, BOOL);
    using SetAppModeFn = int(WINAPI*)(int);
    using FlushMenusFn = void(WINAPI*)();
    AllowWindowFn allowWindow = nullptr;
    SetAppModeFn setAppMode = nullptr;
    FlushMenusFn flushMenus = nullptr;

    UxPrivate()
    {
        using VerFn = LONG(WINAPI*)(OSVERSIONINFOW*);
        HMODULE nt = GetModuleHandleW(L"ntdll.dll");
        auto ver = nt ? (VerFn)(void*)GetProcAddress(nt, "RtlGetVersion") : nullptr;
        OSVERSIONINFOW vi = { sizeof(vi) };
        if (!ver || ver(&vi) != 0 || vi.dwMajorVersion != 10 || vi.dwBuildNumber < 18362) return;
        HMODULE ux = GetModuleHandleW(L"uxtheme.dll");
        if (!ux) return;
        allowWindow = (AllowWindowFn)(void*)GetProcAddress(ux, MAKEINTRESOURCEA(133));
        setAppMode = (SetAppModeFn)(void*)GetProcAddress(ux, MAKEINTRESOURCEA(135));
        flushMenus = (FlushMenusFn)(void*)GetProcAddress(ux, MAKEINTRESOURCEA(136));
    }
};
}

static const UxPrivate& Ux()
{
    static const UxPrivate ux;
    return ux;
}

static bool HighContrast()
{
    HIGHCONTRASTW hc = { sizeof(hc) };
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON);
}

bool ThemeRefresh()
{
    const bool dark = ResolveDark(g_mode, HighContrast());
    if (dark == g_dark) return false;
    g_dark = dark;
    if (Ux().setAppMode) Ux().setAppMode(dark ? 2 : 0); // 2=ForceDark, 0=Default
    if (Ux().flushMenus) Ux().flushMenus();
    return true;
}

bool ThemeSetMode(int mode)
{
    g_mode = SanitizeThemeMode(mode);
    return ThemeRefresh();
}

bool ThemeIsDark() { return g_dark; }

static const COLORREF kDarkColors[(int)ThemeRole::Count] = {
    RGB(0x20, 0x20, 0x20), // Bar
    RGB(0x25, 0x25, 0x26), // Panel
    RGB(0x33, 0x33, 0x37), // Hover
    RGB(0x09, 0x47, 0x71), // Select
    RGB(0x3F, 0x3F, 0x46), // Border
    RGB(0xD8, 0xD8, 0xD8), // Text
    RGB(0x90, 0x90, 0x90), // DimText
    RGB(0x6C, 0xB4, 0xEE), // Link
};

COLORREF ThemeColor(ThemeRole role) { return kDarkColors[(int)role]; }

HBRUSH ThemeBrush(ThemeRole role)
{
    static HBRUSH brushes[(int)ThemeRole::Count] = {}; // 色は固定なので作り直さない
    HBRUSH& b = brushes[(int)role];
    if (!b) b = CreateSolidBrush(ThemeColor(role));
    return b;
}

COLORREF ThemeListBackground()
{
    return g_dark ? ThemeColor(ThemeRole::Panel) : RGB(235, 244, 255); // leeyez_kai準拠 #EBF4FF
}

static void SetTheme(HWND hwnd, const wchar_t* dark, const wchar_t* light)
{
    if (!hwnd) return;
    if (Ux().allowWindow) Ux().allowWindow(hwnd, g_dark);
    SetWindowTheme(hwnd, g_dark ? dark : light, nullptr);
}

void ThemeApplyTitleBar(HWND hwnd)
{
    const BOOL dark = g_dark;
    if (Ux().allowWindow) Ux().allowWindow(hwnd, dark);
    if (FAILED(DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark)))) // DWMWA_USE_IMMERSIVE_DARK_MODE
        DwmSetWindowAttribute(hwnd, 19, &dark, sizeof(dark));         // 20H1 より前の番号
}

// 並べ替えた列の見出しの文字の右に、向きの三角を描く（leeyes と同じ形・大きさ。Windows 標準の印は文字の上に小さく出て目立たない）
static void DrawSortMark(HWND header, int column, HDC hdc, const RECT& rc, bool ascending)
{
    wchar_t text[64] = L"";
    HDITEMW item = {};
    item.mask = HDI_TEXT;
    item.pszText = text;
    item.cchTextMax = _countof(text);
    SendMessageW(header, HDM_GETITEMW, column, (LPARAM)&item);
    HFONT font = (HFONT)SendMessageW(header, WM_GETFONT, 0, 0);
    HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
    SIZE size = {};
    GetTextExtentPoint32W(hdc, text, lstrlenW(text), &size);
    if (old) SelectObject(hdc, old);

    const int rows = MulDiv(6, GetDeviceCaps(hdc, LOGPIXELSY), 96);
    const int width = rows * 2 - 1;
    // 文字は左端から 6 px。列の右端に置くと、欄が狭い時に隠れて見えない
    auto px = [hdc](int v) { return MulDiv(v, GetDeviceCaps(hdc, LOGPIXELSX), 96); };
    const int left = std::min((int)rc.left + px(6) + (int)size.cx + px(12), (int)rc.right - width - px(5));
    const int top = (rc.top + rc.bottom - rows) / 2;
    if (left < rc.left) return;
    HBRUSH brush = CreateSolidBrush(g_dark ? ThemeColor(ThemeRole::DimText) : RGB(128, 128, 128));
    for (int i = 0; i < rows; i++) // 1 行ずつ 2 px 狭くする
    {
        const int y = ascending ? top + rows - 1 - i : top + i;
        RECT line = { left + i, y, left + width - i, y + 1 };
        FillRect(hdc, &line, brush);
    }
    DeleteObject(brush);
}

// 列見出しの通知は一覧に届く。ダークの文字色はテーマでは変わらないので、ここで指定する。並べ替えの三角もここで描く
static LRESULT CALLBACK ListProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    if (msg == WM_NOTIFY)
    {
        auto* hdr = (NMHDR*)lParam;
        const bool files = hwnd == g_app.wnd.hwndList;
        if ((g_dark || files) && hdr->code == NM_CUSTOMDRAW && hdr->hwndFrom == ListView_GetHeader(hwnd))
        {
            auto* cd = (NMCUSTOMDRAW*)lParam;
            const int mark = files ? FileListSortMark((int)cd->dwItemSpec) : 0;
            if (cd->dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (cd->dwDrawStage == CDDS_ITEMPREPAINT)
            {
                if (g_dark) SetTextColor(cd->hdc, ThemeColor(ThemeRole::Text));
                return mark ? CDRF_NOTIFYPOSTPAINT : CDRF_DODEFAULT;
            }
            if (cd->dwDrawStage == CDDS_ITEMPOSTPAINT && mark) DrawSortMark(hdr->hwndFrom, (int)cd->dwItemSpec, cd->hdc, cd->rc, mark > 0);
            return CDRF_DODEFAULT;
        }
    }
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, ListProc, id);
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

void ThemeAttachList(HWND hwnd)
{
    if (hwnd) SetWindowSubclass(hwnd, ListProc, 0x7448, 0); // 2 回呼んでも 1 つだけ付く
}

void ThemeApplyList(HWND hwnd, const wchar_t* lightTheme, COLORREF lightBk)
{
    if (!hwnd) return;
    SetTheme(hwnd, L"DarkMode_Explorer", lightTheme);
    ThemeAttachList(hwnd);
    if (HWND header = ListView_GetHeader(hwnd))
        SetTheme(header, L"DarkMode_ItemsView", nullptr);
    const COLORREF bk = g_dark ? ThemeColor(ThemeRole::Panel) : lightBk;
    ListView_SetBkColor(hwnd, bk);
    ListView_SetTextBkColor(hwnd, bk);
    ListView_SetTextColor(hwnd, g_dark ? ThemeColor(ThemeRole::Text) : GetSysColor(COLOR_WINDOWTEXT));
    ThemeApplyTooltip(ListView_GetToolTips(hwnd));
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

void ThemeApplyTree(HWND hwnd)
{
    if (!hwnd) return;
    SetTheme(hwnd, L"DarkMode_Explorer", nullptr);
    TreeView_SetBkColor(hwnd, g_dark ? ThemeColor(ThemeRole::Panel) : (COLORREF)-1);
    TreeView_SetTextColor(hwnd, g_dark ? ThemeColor(ThemeRole::Text) : (COLORREF)-1);
    // 開閉マークを重ねて描くので、途中の状態が見えないようにする
    TreeView_SetExtendedStyle(hwnd, g_dark ? TVS_EX_DOUBLEBUFFER : 0, TVS_EX_DOUBLEBUFFER);
    TreeView_SetLineColor(hwnd, g_dark ? ThemeColor(ThemeRole::DimText) : CLR_DEFAULT);
    ThemeApplyTooltip(TreeView_GetToolTips(hwnd));
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME);
}

void ThemeApplyControl(HWND hwnd) { SetTheme(hwnd, L"DarkMode_Explorer", nullptr); }

// 未入力時の案内（フィルター...）は標準の色では背景に埋もれるため、重ねて描く
static LRESULT CALLBACK EditProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, EditProc, id);
    const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
    if (msg != WM_PAINT || !g_dark || GetWindowTextLengthW(hwnd) != 0) return r;
    wchar_t cue[128] = {};
    if (!SendMessageW(hwnd, EM_GETCUEBANNER, (WPARAM)cue, _countof(cue)) || !cue[0]) return r;
    RECT rc;
    SendMessageW(hwnd, EM_GETRECT, 0, (LPARAM)&rc);
    HideCaret(hwnd);
    HDC hdc = GetDC(hwnd);
    FillRect(hdc, &rc, ThemeBrush(ThemeRole::Panel));
    HFONT font = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
    HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, ThemeColor(ThemeRole::DimText));
    DrawTextW(hdc, cue, -1, &rc, DT_SINGLELINE | DT_NOPREFIX);
    if (old) SelectObject(hdc, old);
    ReleaseDC(hwnd, hdc);
    ShowCaret(hwnd);
    return r;
}

void ThemeApplyEdit(HWND hwnd)
{
    if (!hwnd) return;
    SetTheme(hwnd, L"DarkMode_CFD", nullptr);
    SetWindowSubclass(hwnd, EditProc, 0x7448, 0);
    InvalidateRect(hwnd, nullptr, TRUE);
}

static bool IsClass(HWND hwnd, const wchar_t* name)
{
    wchar_t cls[64] = {};
    GetClassNameW(hwnd, cls, _countof(cls));
    return _wcsicmp(cls, name) == 0;
}

static void ThemeApplyCombo(HWND hwnd)
{
    SetTheme(hwnd, L"DarkMode_CFD", nullptr);
    // 開いた一覧は、ダークを許可すると選択行が白地に白文字になる。背景と文字の色は WM_CTLCOLORLISTBOX で付くので許可しない
    COMBOBOXINFO info = { sizeof(info) };
    if (!GetComboBoxInfo(hwnd, &info)) return;
    if (Ux().allowWindow) Ux().allowWindow(info.hwndList, FALSE);
    SetWindowTheme(info.hwndList, nullptr, nullptr);
}
void ThemeApplyTooltip(HWND hwnd) { SetTheme(hwnd, L"DarkMode_Explorer", nullptr); }

HBRUSH ThemeScrollTrackBrush()
{
    static HBRUSH brush = CreateSolidBrush(RGB(0x17, 0x17, 0x17)); // Windows のダークのスクロールバーと同じ
    return brush;
}

LRESULT ThemeCtlColor(UINT msg, HDC hdc)
{
    const ThemeRole bk = (msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX) ? ThemeRole::Panel : ThemeRole::Bar;
    SetTextColor(hdc, ThemeColor(ThemeRole::Text));
    SetBkColor(hdc, ThemeColor(bk));
    return (LRESULT)ThemeBrush(bk);
}

// グループ見出しの文字色は指定できないため、自分で描く
LRESULT ThemeGroupHeaderDraw(NMLVCUSTOMDRAW* cd)
{
    HWND list = cd->nmcd.hdr.hwndFrom;
    wchar_t text[256] = {};
    LVGROUP group = {};
    group.cbSize = sizeof(group);
    group.mask = LVGF_HEADER;
    group.pszHeader = text;
    group.cchHeader = _countof(text);
    const int id = (int)cd->nmcd.dwItemSpec;
    if (ListView_GetGroupInfo(list, id, &group) == -1) return CDRF_DODEFAULT;

    RECT rc = {};
    if (!ListView_GetGroupRect(list, id, LVGGR_HEADER, &rc)) return CDRF_DODEFAULT;
    HDC hdc = cd->nmcd.hdc;
    FillRect(hdc, &rc, ThemeBrush(ThemeRole::Panel));
    HFONT font = (HFONT)SendMessageW(list, WM_GETFONT, 0, 0);
    HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, ThemeColor(ThemeRole::Link));
    rc.left += 8;
    SIZE size = {};
    GetTextExtentPoint32W(hdc, text, lstrlenW(text), &size);
    DrawTextW(hdc, text, -1, &rc, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
    RECT line = { rc.left + size.cx + 8, (rc.top + rc.bottom) / 2, rc.right - 8, (rc.top + rc.bottom) / 2 + 1 };
    if (line.left < line.right) FillRect(hdc, &line, ThemeBrush(ThemeRole::Border));
    if (old) SelectObject(hdc, old);
    return CDRF_SKIPDEFAULT;
}

// === ツールバー ===

// ページ数とズーム率はツールバーの子なので、色の問い合わせはツールバーに届く
static LRESULT CALLBACK ToolbarProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    if (msg == WM_CTLCOLORSTATIC)
    {
        if (g_dark) return ThemeCtlColor(msg, (HDC)wParam);
        SetBkColor((HDC)wParam, GetSysColor(COLOR_WINDOW));
        SetTextColor((HDC)wParam, GetSysColor(COLOR_WINDOWTEXT));
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    }
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, ToolbarProc, id);
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

void ThemeAttachToolbar(HWND hwnd)
{
    if (hwnd) SetWindowSubclass(hwnd, ToolbarProc, 0x7448, 0);
}

// === 入力欄（1行の EDIT は文字を上下の中央に置けないので、上に余白を作る） ===
// フィルター欄の右端の「×」（文字がある時だけ出し、押すと中身を消す）
constexpr int kFilterClearW = 20;
constexpr LRESULT kFilterClearHit = HTOBJECT; // × の上（DefWindowProc は何もしない値）
static const wchar_t kFilterHasTextProp[] = L"KarikariFilterHasText";

static bool FilterHasText(HWND hwnd) { return GetWindowTextLengthW(hwnd) > 0; }

// 文字の有無が変わったら × を描き直す
static void FilterSyncClear(HWND hwnd)
{
    const bool has = FilterHasText(hwnd);
    if (has == (GetPropW(hwnd, kFilterHasTextProp) != nullptr)) return;
    if (has) SetPropW(hwnd, kFilterHasTextProp, (HANDLE)1);
    else RemovePropW(hwnd, kFilterHasTextProp);
    RedrawWindow(hwnd, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
}

static void FilterClear(HWND hwnd)
{
    SetWindowTextW(hwnd, L""); // 変更通知（EN_CHANGE）で一覧の絞り込みも解除される
    FilterSyncClear(hwnd);
}

static LRESULT CALLBACK FilterProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    switch (msg)
    {
    case WM_NCCALCSIZE:
    {
        const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        RECT& rc = *(RECT*)lParam; // wParam が TRUE でも先頭は RECT
        HDC hdc = GetDC(hwnd);
        HFONT font = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
        HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
        TEXTMETRICW tm = {};
        GetTextMetricsW(hdc, &tm);
        if (old) SelectObject(hdc, old);
        ReleaseDC(hwnd, hdc);
        InflateRect(&rc, -1, -1); // 枠
        rc.right -= kFilterClearW; // ×（空の時も幅は取っておき、入力範囲を変えない）
        const int space = (rc.bottom - rc.top) - tm.tmHeight;
        if (space > 1) rc.top += space / 2;
        return r;
    }
    case WM_NCPAINT:
    {
        RECT rw, rc;
        GetWindowRect(hwnd, &rw);
        GetClientRect(hwnd, &rc);
        MapWindowPoints(hwnd, nullptr, (POINT*)&rc, 2);
        OffsetRect(&rc, -rw.left, -rw.top);
        OffsetRect(&rw, -rw.left, -rw.top);
        HDC hdc = GetWindowDC(hwnd);
        ExcludeClipRect(hdc, rc.left, rc.top, rc.right, rc.bottom);
        FillRect(hdc, &rw, g_dark ? ThemeBrush(ThemeRole::Panel) : GetSysColorBrush(COLOR_WINDOW));
        FrameRect(hdc, &rw, g_dark ? ThemeBrush(ThemeRole::DimText) : GetSysColorBrush(COLOR_WINDOWFRAME));
        if (FilterHasText(hwnd))
        {
            RECT x = { rw.right - 1 - kFilterClearW, rw.top + 1, rw.right - 1, rw.bottom - 1 };
            HFONT font = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
            HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, g_dark ? ThemeColor(ThemeRole::DimText) : GetSysColor(COLOR_GRAYTEXT));
            DrawTextW(hdc, L"\u00D7", 1, &x, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            if (old) SelectObject(hdc, old);
        }
        ReleaseDC(hwnd, hdc);
        return 0;
    }
    case WM_NCHITTEST: // 余白を押しても入力できるように。× の上だけは別
    {
        RECT rw;
        GetWindowRect(hwnd, &rw);
        const int x = GET_X_LPARAM(lParam);
        if (FilterHasText(hwnd) && x >= rw.right - 1 - kFilterClearW && x < rw.right) return kFilterClearHit;
        return HTCLIENT;
    }
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
        if (wParam == (WPARAM)kFilterClearHit)
        {
            FilterClear(hwnd);
            SetFocus(hwnd);
            return 0;
        }
        break;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE && FilterHasText(hwnd)) { FilterClear(hwnd); return 0; }
        break;
    case WM_CHAR:
        if (wParam == 0x1B) return 0; // Esc の文字で鳴らさない
        break;
    case WM_SETFONT:
    {
        const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        SendMessageW(hwnd, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(3, 3)); // フォントを変えると戻る
        return r;
    }
    case WM_NCDESTROY:
        RemovePropW(hwnd, kFilterHasTextProp);
        RemoveWindowSubclass(hwnd, FilterProc, id);
        break;
    }
    const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
    switch (msg) // 文字を変える操作の後に、× の表示を合わせる
    {
    case WM_CHAR: case WM_KEYDOWN: case WM_KEYUP: case WM_SETTEXT: case WM_PASTE: case WM_CUT:
    case WM_CLEAR: case WM_UNDO: case EM_UNDO: case EM_REPLACESEL: case WM_IME_CHAR:
    case WM_IME_COMPOSITION: case WM_IME_ENDCOMPOSITION:
        FilterSyncClear(hwnd);
        break;
    }
    return r;
}

// === 縦のスクロールバーの場所を、要らない時も帯として残す ===
// フィルター欄や見出しの右端の四角（スクロールバーの幅）と揃えるため。中身の幅は有無で変わらない
static void ScrollReserveRect(HWND hwnd, RECT& strip)
{
    RECT rw, rc;
    GetWindowRect(hwnd, &rw);
    GetClientRect(hwnd, &rc);
    MapWindowPoints(hwnd, nullptr, (POINT*)&rc, 2);
    OffsetRect(&rc, -rw.left, -rw.top);
    strip = { rc.right, rc.top, rc.right + GetSystemMetrics(SM_CXVSCROLL), rc.bottom };
}

static LRESULT CALLBACK ScrollReserveProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    switch (msg)
    {
    case WM_NCCALCSIZE:
    {
        const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        if (!(GetWindowLongW(hwnd, GWL_STYLE) & WS_VSCROLL))
        {
            RECT& rc = *(RECT*)lParam; // wParam が TRUE でも先頭は新しい中身の矩形
            const int w = GetSystemMetrics(SM_CXVSCROLL);
            rc.right = (rc.right - rc.left > w) ? rc.right - w : rc.left;
        }
        return r;
    }
    case WM_NCPAINT:
    {
        const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        const LONG style = GetWindowLongW(hwnd, GWL_STYLE);
        const bool vs = (style & WS_VSCROLL) != 0, hs = (style & WS_HSCROLL) != 0;
        if (vs && !(hs && g_dark)) return r;
        RECT strip;
        ScrollReserveRect(hwnd, strip);
        // 縦と横のスクロールバーが出会う右下の角（帯だけの時は塗られず白く残り、ダークでは Windows が明るい四角を描く）
        RECT corner = { strip.left, strip.bottom, strip.right, strip.bottom + GetSystemMetrics(SM_CYHSCROLL) };
        HDC hdc = GetWindowDC(hwnd);
        if (!vs)
        {
            // スクロールバーの地そのものを描く（出ている時と同じ見た目。テーマはその部品のものを使う）
            if (hs) strip.bottom = corner.bottom;
            HTHEME theme = OpenThemeData(hwnd, L"ScrollBar");
            if (!theme || FAILED(DrawThemeBackground(theme, hdc, SBP_UPPERTRACKVERT, SCRBS_NORMAL, &strip, nullptr)))
                FillRect(hdc, &strip, g_dark ? ThemeBrush(ThemeRole::Bar) : GetSysColorBrush(COLOR_3DFACE));
            if (theme) CloseThemeData(theme);
        }
        if (hs && g_dark)
            FillRect(hdc, &corner, ThemeScrollTrackBrush()); // スクロールバーの溝と同じ色でつなげる
        ReleaseDC(hwnd, hdc);
        return r;
    }
    case WM_THEMECHANGED:
    {
        const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        RedrawWindow(hwnd, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
        return r;
    }
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, ScrollReserveProc, id);
        break;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

void ThemeAttachScrollReserve(HWND hwnd)
{
    SetWindowSubclass(hwnd, ScrollReserveProc, 0x744A, 0);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

void ThemeAttachFilter(HWND hwnd)
{
    SetWindowSubclass(hwnd, FilterProc, 0x7449, 0);
    SendMessageW(hwnd, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(3, 3));
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

// === 見出しの文字 ===
static LRESULT CALLBACK HeaderLabelProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    switch (msg)
    {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect(hdc, &rc, g_dark ? ThemeBrush(ThemeRole::Bar) : GetSysColorBrush(COLOR_3DFACE));
        wchar_t text[128] = {};
        GetWindowTextW(hwnd, text, _countof(text));
        HFONT font = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
        HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, g_dark ? ThemeColor(ThemeRole::Text) : GetSysColor(COLOR_WINDOWTEXT));
        rc.left += 4;
        DrawTextW(hdc, text, -1, &rc, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        if (old) SelectObject(hdc, old);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SETTEXT:
    case WM_SETFONT:
    {
        const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        InvalidateRect(hwnd, nullptr, FALSE); // 標準の描画（余白なし）を描き直す
        return r;
    }
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, HeaderLabelProc, id);
        break;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

void ThemeAttachHeaderLabel(HWND hwnd)
{
    SetWindowSubclass(hwnd, HeaderLabelProc, 0x744A, 0);
}

void ThemeApplyToolbar(HWND hwnd)
{
    if (!hwnd) return;
    SetWindowSubclass(hwnd, ToolbarProc, 0x7448, 0);
    ThemeApplyTooltip((HWND)SendMessageW(hwnd, TB_GETTOOLTIPS, 0, 0));
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

LRESULT ThemeToolbarDraw(NMTBCUSTOMDRAW* cd)
{
    NMCUSTOMDRAW& nm = cd->nmcd;
    switch (nm.dwDrawStage)
    {
    case CDDS_PREPAINT:
    {
        RECT rc;
        GetClientRect(nm.hdr.hwndFrom, &rc);
        FillRect(nm.hdc, &rc, ThemeBrush(ThemeRole::Bar));
        return CDRF_NOTIFYITEMDRAW;
    }
    case CDDS_ITEMPREPAINT:
    {
        TBBUTTONINFOW info = {};
        info.cbSize = sizeof(info);
        info.dwMask = TBIF_STYLE;
        // 区切りはふつう ID を持たない（0）。組と一緒に隠すために番号を付けた区切り（ビューアーのツールバー）は形で見分ける
        if (nm.dwItemSpec != 0)
            SendMessageW(nm.hdr.hwndFrom, TB_GETBUTTONINFOW, nm.dwItemSpec, (LPARAM)&info);
        if (nm.dwItemSpec == 0 || (info.fsStyle & BTNS_SEP))
        {
            const int x = (nm.rc.left + nm.rc.right) / 2;
            RECT line = { x, nm.rc.top + 4, x + 1, nm.rc.bottom - 4 };
            FillRect(nm.hdc, &line, ThemeBrush(ThemeRole::Border));
            return CDRF_SKIPDEFAULT;
        }
        if (nm.uItemState & (CDIS_CHECKED | CDIS_SELECTED))
            FillRect(nm.hdc, &nm.rc, ThemeBrush(ThemeRole::Select));
        else if ((nm.uItemState & CDIS_HOT) && !(nm.uItemState & CDIS_DISABLED))
            FillRect(nm.hdc, &nm.rc, ThemeBrush(ThemeRole::Hover));

        LRESULT r = TBCDRF_NOBACKGROUND | TBCDRF_NOEDGES | TBCDRF_NOOFFSET;
        if (info.fsStyle & BTNS_DROPDOWN) r |= CDRF_NOTIFYPOSTPAINT;
        return r;
    }
    case CDDS_ITEMPOSTPAINT: // 標準の矢印は黒く、背景に埋もれるので重ねて描く
    {
        const int cx = nm.rc.right - 6, cy = (nm.rc.top + nm.rc.bottom) / 2 - 1;
        const bool enabled = !(nm.uItemState & CDIS_DISABLED);
        const ThemeRole bk = (nm.uItemState & CDIS_SELECTED) ? ThemeRole::Select
            : ((nm.uItemState & CDIS_HOT) && enabled) ? ThemeRole::Hover : ThemeRole::Bar;
        RECT area = { nm.rc.right - 15, nm.rc.top, nm.rc.right, nm.rc.bottom };
        FillRect(nm.hdc, &area, ThemeBrush(bk));
        HBRUSH brush = ThemeBrush(enabled ? ThemeRole::Text : ThemeRole::Border);
        for (int i = 0; i < 4; i++)
        {
            RECT row = { cx - 3 + i, cy - 1 + i, cx + 4 - i, cy + i };
            FillRect(nm.hdc, &row, brush);
        }
        return CDRF_DODEFAULT;
    }
    }
    return CDRF_DODEFAULT;
}

// === ステータスバー ===

static void PaintStatusBar(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC screen = BeginPaint(hwnd, &ps);
    RECT rc;
    GetClientRect(hwnd, &rc);
    HDC hdc = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateCompatibleBitmap(screen, std::max(1L, rc.right), std::max(1L, rc.bottom));
    HGDIOBJ oldBmp = SelectObject(hdc, bmp);
    HFONT font = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
    HGDIOBJ oldFont = font ? SelectObject(hdc, font) : nullptr;

    FillRect(hdc, &rc, ThemeBrush(ThemeRole::Bar));
    RECT top = { 0, 0, rc.right, 1 };
    FillRect(hdc, &top, ThemeBrush(ThemeRole::Border));
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, ThemeColor(ThemeRole::Text));
    const int parts = (int)SendMessageW(hwnd, SB_GETPARTS, 0, 0);
    for (int i = 0; i < parts; i++)
    {
        RECT part = {};
        SendMessageW(hwnd, SB_GETRECT, i, (LPARAM)&part);
        if (i > 0)
        {
            RECT line = { part.left - 1, 4, part.left, rc.bottom - 4 };
            FillRect(hdc, &line, ThemeBrush(ThemeRole::Border));
        }
        std::wstring text(LOWORD(SendMessageW(hwnd, SB_GETTEXTLENGTHW, i, 0)) + 1, L'\0');
        SendMessageW(hwnd, SB_GETTEXTW, i, (LPARAM)&text[0]);
        part.left += 2;
        DrawTextW(hdc, text.c_str(), -1, &part, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    }
    BitBlt(screen, 0, 0, rc.right, rc.bottom, hdc, 0, 0, SRCCOPY);
    if (oldFont) SelectObject(hdc, oldFont);
    SelectObject(hdc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(hdc);
    EndPaint(hwnd, &ps);
}

static LRESULT CALLBACK StatusProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    if (g_dark)
    {
        if (msg == WM_PAINT) { PaintStatusBar(hwnd); return 0; }
        if (msg == WM_ERASEBKGND) return 1;
    }
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, StatusProc, id);
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

void ThemeApplyStatusBar(HWND hwnd)
{
    if (!hwnd) return;
    SetWindowSubclass(hwnd, StatusProc, 0x7448, 0);
    InvalidateRect(hwnd, nullptr, TRUE);
}

// === 枠線 ===

void ThemeDrawBorder(HWND hwnd)
{
    RECT rw, rc;
    GetWindowRect(hwnd, &rw);
    GetClientRect(hwnd, &rc);
    MapWindowPoints(hwnd, nullptr, (POINT*)&rc, 2);
    OffsetRect(&rc, -rw.left, -rw.top);
    OffsetRect(&rw, -rw.left, -rw.top);
    HDC hdc = GetWindowDC(hwnd);
    ExcludeClipRect(hdc, rc.left, rc.top, rc.right, rc.bottom);
    FillRect(hdc, &rw, ThemeBrush(ThemeRole::Panel));
    FrameRect(hdc, &rw, ThemeBrush(ThemeRole::Border));
    ReleaseDC(hwnd, hdc);
}

// === 選択行 ===
// 標準の選択色は暗い背景との差が小さいため、自分の色にする

LRESULT ThemeListDraw(NMLVCUSTOMDRAW* cd)
{
    if (cd->dwItemType == LVCDI_GROUP)
        return cd->nmcd.dwDrawStage == CDDS_PREPAINT ? ThemeGroupHeaderDraw(cd) : CDRF_DODEFAULT;
    HWND list = cd->nmcd.hdr.hwndFrom;
    if ((GetWindowLongW(list, GWL_STYLE) & LVS_TYPEMASK) != LVS_REPORT) return CDRF_DODEFAULT;
    if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
    if (cd->nmcd.dwDrawStage != CDDS_ITEMPREPAINT) return CDRF_DODEFAULT;
    // 目印（右クリックしたメニューの行）も選択と同じ色
    if (ListView_GetItemState(list, cd->nmcd.dwItemSpec, LVIS_SELECTED | LVIS_DROPHILITED) & (LVIS_SELECTED | LVIS_DROPHILITED))
    {
        cd->nmcd.uItemState &= ~(CDIS_SELECTED | CDIS_FOCUS | CDIS_HOT);
        cd->clrTextBk = ThemeColor(ThemeRole::Select);
        cd->clrText = ThemeColor(ThemeRole::Text);
        FillRect(cd->nmcd.hdc, &cd->nmcd.rc, ThemeBrush(ThemeRole::Select));
        return CDRF_NEWFONT;
    }
    return CDRF_DODEFAULT;
}

// ダーク用テーマの開閉マークは ＞ なので、ライトと同じ［＋］［－］を重ねて描く。
// 位置と点線の間隔は、ライトの標準の描画に合わせてある
static void DrawTreeButton(NMTVCUSTOMDRAW* cd)
{
    HWND tree = cd->nmcd.hdr.hwndFrom;
    HTREEITEM node = (HTREEITEM)cd->nmcd.dwItemSpec;
    TVITEMW item = {};
    item.mask = TVIF_CHILDREN | TVIF_STATE;
    item.hItem = node;
    item.stateMask = TVIS_EXPANDED;
    if (!TreeView_GetItem(tree, &item) || item.cChildren == 0) return;

    RECT label;
    int iconW = 0, iconH = 0;
    if (!TreeView_GetItemRect(tree, node, &label, TRUE)) return;
    if (!ImageList_GetIconSize(TreeView_GetImageList(tree, TVSIL_NORMAL), &iconW, &iconH)) return;

    const int indent = (int)TreeView_GetIndent(tree);
    const int half = std::max(4, iconW / 4);
    const int cx = label.left - (iconW + 3) - indent + iconW / 2;
    const int cy = label.top + (((label.bottom - label.top) / 2 + 1) & ~1); // 点線に合わせて偶数
    HDC hdc = cd->nmcd.hdc;
    auto fill = [hdc](int l, int t, int r, int btm, ThemeRole role) {
        RECT rc = { l, t, r, btm };
        FillRect(hdc, &rc, ThemeBrush(role));
    };

    const int cell = iconW / 2;
    fill(cx - cell, label.top, cx + cell, label.bottom, ThemeRole::Panel);

    // 点線（上下のつながりと、アイコンまで）
    const COLORREF dot = ThemeColor(ThemeRole::DimText);
    const bool up = TreeView_GetPrevSibling(tree, node) || TreeView_GetParent(tree, node);
    const bool down = TreeView_GetNextSibling(tree, node) != nullptr;
    for (int y = label.top; y < label.bottom; y += 2)
        if ((y < cy - half && up) || (y > cy + half && down)) SetPixelV(hdc, cx, y, dot);
    for (int x = cx + half + 2; x < cx + cell; x += 2)
        SetPixelV(hdc, x, cy, dot);

    RECT box = { cx - half, cy - half, cx + half + 1, cy + half + 1 };
    FrameRect(hdc, &box, ThemeBrush(ThemeRole::DimText));
    const int arm = half - 2;
    fill(cx - arm, cy, cx + arm + 1, cy + 1, ThemeRole::Text);
    if (!(item.state & TVIS_EXPANDED))
        fill(cx, cy - arm, cx + 1, cy + arm + 1, ThemeRole::Text);
}

LRESULT ThemeTreeDraw(NMTVCUSTOMDRAW* cd)
{
    switch (cd->nmcd.dwDrawStage)
    {
    case CDDS_PREPAINT:
        return CDRF_NOTIFYITEMDRAW;
    case CDDS_ITEMPREPAINT:
        if (!(cd->nmcd.uItemState & CDIS_SELECTED)) return CDRF_NOTIFYPOSTPAINT;
        cd->nmcd.uItemState &= ~(CDIS_SELECTED | CDIS_FOCUS | CDIS_HOT);
        cd->clrTextBk = ThemeColor(ThemeRole::Select);
        cd->clrText = ThemeColor(ThemeRole::Text);
        return CDRF_NEWFONT | CDRF_NOTIFYPOSTPAINT;
    case CDDS_ITEMPOSTPAINT:
        DrawTreeButton(cd);
        break;
    }
    return CDRF_DODEFAULT;
}

// === ダイアログ ===

// チェックボックスの文字色はテーマでは変わらないため、全体を描く
static LRESULT DrawCheckBox(NMCUSTOMDRAW* cd)
{
    // CDDS_PREERASE で省略を返すと CDDS_PREPAINT が届かないので、ここでまとめて描く
    if (cd->dwDrawStage != CDDS_PREPAINT) return CDRF_DODEFAULT;
    HWND hwnd = cd->hdr.hwndFrom;
    HTHEME theme = OpenThemeData(hwnd, L"Button");
    if (!theme) return CDRF_DODEFAULT;
    FillRect(cd->hdc, &cd->rc, ThemeBrush(ThemeRole::Bar));
    int state = SendMessageW(hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED ? 5 : 1; // CBS_CHECKEDNORMAL / CBS_UNCHECKEDNORMAL
    if (cd->uItemState & CDIS_DISABLED) state += 3;
    else if (cd->uItemState & CDIS_SELECTED) state += 2;
    else if (cd->uItemState & CDIS_HOT) state += 1;
    SIZE size = { 13, 13 };
    GetThemePartSize(theme, cd->hdc, 3 /*BP_CHECKBOX*/, state, nullptr, TS_DRAW, &size);
    RECT box = { cd->rc.left, (cd->rc.top + cd->rc.bottom - size.cy) / 2 };
    box.right = box.left + size.cx;
    box.bottom = box.top + size.cy;
    DrawThemeBackground(theme, cd->hdc, 3, state, &box, nullptr);
    CloseThemeData(theme);

    wchar_t text[512] = {};
    GetWindowTextW(hwnd, text, _countof(text));
    HFONT font = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
    HGDIOBJ old = font ? SelectObject(cd->hdc, font) : nullptr;
    SetBkMode(cd->hdc, TRANSPARENT);
    SetTextColor(cd->hdc, ThemeColor((cd->uItemState & CDIS_DISABLED) ? ThemeRole::DimText : ThemeRole::Text));
    RECT rc = { box.right + 4, cd->rc.top, cd->rc.right, cd->rc.bottom };
    DrawTextW(cd->hdc, text, -1, &rc, DT_SINGLELINE | DT_VCENTER);
    if ((cd->uItemState & CDIS_FOCUS) && !(SendMessageW(hwnd, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS))
    {
        DrawTextW(cd->hdc, text, -1, &rc, DT_SINGLELINE | DT_CALCRECT);
        OffsetRect(&rc, 0, (cd->rc.bottom - cd->rc.top - (rc.bottom - rc.top)) / 2);
        InflateRect(&rc, 1, 0);
        FrameRect(cd->hdc, &rc, ThemeBrush(ThemeRole::DimText));
    }
    if (old) SelectObject(cd->hdc, old);
    return CDRF_SKIPDEFAULT;
}

static LRESULT CALLBACK TabProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    if (!g_dark && msg != WM_NCDESTROY) return DefSubclassProc(hwnd, msg, wParam, lParam);
    switch (msg)
    {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        FillRect(hdc, &ps.rcPaint, ThemeBrush(ThemeRole::Bar));
        HFONT font = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
        HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
        SetBkMode(hdc, TRANSPARENT);
        const int sel = TabCtrl_GetCurSel(hwnd);
        for (int i = 0; i < TabCtrl_GetItemCount(hwnd); i++)
        {
            RECT rc;
            TabCtrl_GetItemRect(hwnd, i, &rc);
            wchar_t text[128] = {};
            TCITEMW item = {};
            item.mask = TCIF_TEXT;
            item.pszText = text;
            item.cchTextMax = _countof(text);
            SendMessageW(hwnd, TCM_GETITEMW, i, (LPARAM)&item);
            FillRect(hdc, &rc, ThemeBrush(i == sel ? ThemeRole::Hover : ThemeRole::Bar));
            SetTextColor(hdc, ThemeColor(i == sel ? ThemeRole::Text : ThemeRole::DimText));
            DrawTextW(hdc, text, -1, &rc, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX);
            if (i == sel)
            {
                RECT line = { rc.left, rc.bottom - 2, rc.right, rc.bottom };
                FillRect(hdc, &line, ThemeBrush(ThemeRole::Link));
            }
        }
        if (old) SelectObject(hdc, old);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, TabProc, id);
        break;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK DialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    if (!g_dark && msg != WM_NCDESTROY) return DefSubclassProc(hwnd, msg, wParam, lParam); // 開いたままライトに戻した
    switch (msg)
    {
    case WM_ERASEBKGND:
    {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wParam, &rc, ThemeBrush(ThemeRole::Bar));
        return 1;
    }
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return ThemeCtlColor(msg, (HDC)wParam);
    case WM_NOTIFY:
    {
        auto* hdr = (NMHDR*)lParam;
        if (hdr->code != NM_CUSTOMDRAW) break;
        if (IsClass(hdr->hwndFrom, WC_LISTVIEWW)) return ThemeListDraw((NMLVCUSTOMDRAW*)hdr);
        if (IsClass(hdr->hwndFrom, WC_BUTTONW) &&
            (GetWindowLongW(hdr->hwndFrom, GWL_STYLE) & BS_TYPEMASK) == BS_AUTOCHECKBOX)
            return DrawCheckBox((NMCUSTOMDRAW*)hdr);
        if (IsClass(hdr->hwndFrom, WC_LINK))
        {
            auto* cd = (NMCUSTOMDRAW*)hdr;
            if (cd->dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (cd->dwDrawStage == CDDS_ITEMPREPAINT)
                SetTextColor(cd->hdc, ThemeColor(cd->dwItemSpec != (DWORD_PTR)-1 ? ThemeRole::Link : ThemeRole::Text));
            return CDRF_DODEFAULT;
        }
        break;
    }
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, DialogProc, id);
        break;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

void ThemeApplyDialog(HWND hDlg)
{
    // ライトで開いたものには何もしない。一度でもダークにしたものは、ライトへも戻す
    DWORD_PTR data = 0;
    const bool touched = GetWindowSubclass(hDlg, DialogProc, 0x7448, &data) != FALSE;
    if (!g_dark && !touched) return;
    SetWindowSubclass(hDlg, DialogProc, 0x7448, 0); // 部品が背景を問い合わせる前に付ける
    ThemeApplyTitleBar(hDlg);
    for (HWND h = GetWindow(hDlg, GW_CHILD); h; h = GetWindow(h, GW_HWNDNEXT))
    {
        if (IsClass(h, WC_LISTVIEWW)) ThemeApplyList(h, nullptr, GetSysColor(COLOR_WINDOW));
        else if (IsClass(h, WC_TABCONTROLW)) SetWindowSubclass(h, TabProc, 0x7448, 0);
        else if (IsClass(h, WC_COMBOBOXW)) ThemeApplyCombo(h);
        else if (IsClass(h, WC_EDITW))
        {
            if (GetWindowLongW(h, GWL_STYLE) & WS_VSCROLL)
            {
                ThemeApplyControl(h); // スクロールバーも暗くなる
                // ダークのテーマの枠は白く目立つので外す
                const LONG ex = GetWindowLongW(h, GWL_EXSTYLE);
                SetWindowLongW(h, GWL_EXSTYLE, g_dark ? ex & ~WS_EX_CLIENTEDGE : ex | WS_EX_CLIENTEDGE);
                SetWindowPos(h, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
            }
            else ThemeApplyEdit(h);
        }
        else if (!IsClass(h, WC_LINK) && !IsClass(h, WC_STATICW)) ThemeApplyControl(h);
    }
    if (!IsWindowVisible(hDlg)) return;
    // ダイアログは背景の色（設定画面ではタブの地の色）を覚えていて、知らせないとボタンの四隅に前の色が残る
    SendMessageW(hDlg, WM_THEMECHANGED, 0, 0);
    RedrawWindow(hDlg, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}
