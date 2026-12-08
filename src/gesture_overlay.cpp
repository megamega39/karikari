#include "gesture_overlay.h"
#include "app.h"
#include "theme.h"
#include "settings.h"
#include "input_utils.h"

// メインウィンドウに重ねる透明な窓。色キー（kKey）の所は透けて、クリックも下へ通る。
// 押したまま動かしている間だけ出し、軌跡の線と案内の吹き出しを描く
static HWND g_wnd = nullptr;
static std::vector<POINT> g_trail;   // スクリーン座標
static POINT g_cursor = {};
static std::wstring g_label;
static HFONT g_font = nullptr;
static UINT g_fontDpi = 0;
constexpr COLORREF kKey = RGB(255, 0, 255);

static HFONT LabelFont(UINT dpi)
{
    if (g_font && g_fontDpi == dpi) return g_font;
    if (g_font) DeleteObject(g_font);
    NONCLIENTMETRICSW ncm = { sizeof(ncm) };
    SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0, dpi);
    LOGFONTW lf = ncm.lfMessageFont;
    lf.lfHeight = lf.lfHeight * 13 / 10;
    lf.lfWeight = FW_SEMIBOLD;
    g_font = CreateFontIndirectW(&lf);
    g_fontDpi = dpi;
    return g_font;
}

COLORREF GestureTrailColor(int colorSetting)
{
    switch (SanitizeGestureColor(colorSetting))
    {
    case kGestureColorOrange: return RGB(0xFF, 0x7A, 0x00);
    case kGestureColorGreen:  return RGB(0x39, 0xFF, 0x14);
    case kGestureColorCyan:   return RGB(0x00, 0xE5, 0xFF);
    case kGestureColorYellow: return RGB(0xFF, 0xD6, 0x00);
    case kGestureColorSystem: return GetSysColor(COLOR_HIGHLIGHT);
    default:                  return RGB(0xFF, 0x2D, 0x2D); // 赤
    }
}

static HPEN RoundPen(int width, COLORREF color)
{
    LOGBRUSH lb = { BS_SOLID, color, 0 };
    return ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND, width, &lb, 0, nullptr);
}

void GestureDrawTrail(HDC hdc, const POINT* pts, int count, UINT dpi, int colorSetting)
{
    if (!pts || count < 2) return;
    HPEN line = RoundPen(MulDiv(5, (int)dpi, 96), GestureTrailColor(colorSetting));
    HGDIOBJ old = SelectObject(hdc, line);
    Polyline(hdc, pts, count);
    SelectObject(hdc, old);
    DeleteObject(line);
}

static void Paint(HWND hwnd, HDC hdc)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    const UINT dpi = GetDpiForWindow(hwnd);
    auto S = [dpi](int v) { return MulDiv(v, (int)dpi, 96); };

    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    HBRUSH key = CreateSolidBrush(kKey);
    FillRect(mem, &rc, key);
    DeleteObject(key);

    POINT origin = { 0, 0 };
    ClientToScreen(hwnd, &origin);

    // 軌跡
    if (g_trail.size() >= 2)
    {
        std::vector<POINT> pts(g_trail);
        for (auto& p : pts) { p.x -= origin.x; p.y -= origin.y; }
        GestureDrawTrail(mem, pts.data(), (int)pts.size(), dpi, GetCachedSettings().gestureColor);
    }

    // 案内の吹き出し（カーソルの右下。はみ出す時は反対側へ）
    if (!g_label.empty())
    {
        HGDIOBJ oldFont = SelectObject(mem, LabelFont(dpi));
        RECT tr = { 0, 0, 0, 0 };
        DrawTextW(mem, g_label.c_str(), -1, &tr, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
        const int padX = S(10), padY = S(6);
        const int w = tr.right + padX * 2, h = tr.bottom + padY * 2;
        int x = g_cursor.x - origin.x + S(18), y = g_cursor.y - origin.y + S(18);
        if (x + w > rc.right) x = g_cursor.x - origin.x - S(12) - w;
        if (y + h > rc.bottom) y = g_cursor.y - origin.y - S(12) - h;
        if (x < 0) x = 0;
        if (y < 0) y = 0;

        const bool dark = ThemeIsDark();
        const COLORREF bk = dark ? RGB(45, 45, 48) : RGB(250, 250, 250);
        const COLORREF fg = dark ? RGB(240, 240, 240) : RGB(20, 20, 20);
        const COLORREF line = dark ? RGB(90, 90, 96) : RGB(160, 160, 160);
        HBRUSH bb = CreateSolidBrush(bk);
        HPEN bp = CreatePen(PS_SOLID, 1, line);
        HGDIOBJ ob = SelectObject(mem, bb), op = SelectObject(mem, bp);
        RoundRect(mem, x, y, x + w, y + h, S(8), S(8));
        SelectObject(mem, ob);
        SelectObject(mem, op);
        DeleteObject(bb);
        DeleteObject(bp);

        SetBkMode(mem, TRANSPARENT);
        SetTextColor(mem, fg);
        RECT lr = { x + padX, y + padY, x + w - padX, y + h - padY };
        DrawTextW(mem, g_label.c_str(), -1, &lr, DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(mem, oldFont);
    }

    BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

static LRESULT CALLBACK OverlayProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        Paint(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_NCHITTEST:
        return HTTRANSPARENT;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void GestureOverlayShow(HWND owner, const std::vector<POINT>& trail, POINT cursor, const std::wstring& label)
{
    if (!owner) return;
    if (!g_wnd)
    {
        WNDCLASSEXW wc = { sizeof(wc) };
        wc.lpfnWndProc = OverlayProc;
        wc.hInstance = g_app.hInstance;
        wc.lpszClassName = L"KarikariGestureOverlay";
        RegisterClassExW(&wc);
        g_wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
            wc.lpszClassName, L"", WS_POPUP, 0, 0, 0, 0, owner, nullptr, g_app.hInstance, nullptr);
        if (!g_wnd) return;
        SetLayeredWindowAttributes(g_wnd, kKey, 0, LWA_COLORKEY);
    }
    g_trail = trail;
    g_cursor = cursor;
    g_label = label;

    // メインウィンドウの中身の所に重ねる
    RECT rc;
    GetClientRect(owner, &rc);
    MapWindowPoints(owner, nullptr, (POINT*)&rc, 2);
    if (!IsWindowVisible(g_wnd))
        SetWindowPos(g_wnd, HWND_TOP, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top,
                     SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(g_wnd, nullptr, FALSE);
    UpdateWindow(g_wnd);
}

void GestureOverlayHide()
{
    if (g_wnd && IsWindowVisible(g_wnd)) ShowWindow(g_wnd, SW_HIDE);
    g_trail.clear();
    g_label.clear();
}
