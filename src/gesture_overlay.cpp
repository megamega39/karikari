#include "gesture_overlay.h"
#include "app.h"
#include "theme.h"
#include "settings.h"
#include "input_utils.h"
#include <algorithm>
#include <climits>

// メインウィンドウに重ねる透明な窓。色キー（kKey）の所は透けて、クリックも下へ通る。
// 押したまま動かしている間だけ出し、軌跡の線と案内の吹き出しを描く
static HWND g_wnd = nullptr;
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

// 軌跡は g_bufDC（窓と同じ大きさ）に、増えた所だけ描き足す。窓へは変わった所だけ写す
// （大きな画面で、動かすたびに全体を作り直して全部描き直すと重いため）
static HDC g_bufDC = nullptr;
static HBITMAP g_buf = nullptr;
static HGDIOBJ g_bufOld = nullptr;
static int g_bufW = 0, g_bufH = 0;
static size_t g_drawn = 0;        // g_bufDC に描いた点の数
static POINT g_first = {};        // 描いた軌跡の始まり（別の軌跡になったかを見る）
static RECT g_labelRect = {};     // 吹き出しの場所（窓の中の座標）

static void ClearBuffer()
{
    if (!g_bufDC) return;
    RECT all = { 0, 0, g_bufW, g_bufH };
    HBRUSH key = CreateSolidBrush(kKey);
    FillRect(g_bufDC, &all, key);
    DeleteObject(key);
    g_drawn = 0;
}

static void FreeBuffer()
{
    if (g_bufDC) { SelectObject(g_bufDC, g_bufOld); DeleteDC(g_bufDC); g_bufDC = nullptr; }
    if (g_buf) { DeleteObject(g_buf); g_buf = nullptr; }
    g_bufW = g_bufH = 0;
    g_drawn = 0;
}

static bool EnsureBuffer(int w, int h)
{
    if (g_bufDC && g_bufW == w && g_bufH == h) return true;
    FreeBuffer();
    HDC screen = GetDC(nullptr);
    g_bufDC = CreateCompatibleDC(screen);
    g_buf = CreateCompatibleBitmap(screen, w, h);
    ReleaseDC(nullptr, screen);
    if (!g_bufDC || !g_buf) { FreeBuffer(); return false; }
    g_bufOld = SelectObject(g_bufDC, g_buf);
    g_bufW = w;
    g_bufH = h;
    ClearBuffer();
    return true;
}

// 吹き出しの場所（カーソルの右下。はみ出す時は反対側へ）
static RECT LabelRect(HDC dc, UINT dpi, POINT cursor)
{
    if (g_label.empty()) return RECT{};
    auto S = [dpi](int v) { return MulDiv(v, (int)dpi, 96); };
    HGDIOBJ oldFont = SelectObject(dc, LabelFont(dpi));
    RECT tr = { 0, 0, 0, 0 };
    DrawTextW(dc, g_label.c_str(), -1, &tr, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
    const int w = tr.right + S(10) * 2, h = tr.bottom + S(6) * 2;
    int x = cursor.x + S(18), y = cursor.y + S(18);
    if (x + w > g_bufW) x = cursor.x - S(12) - w;
    if (y + h > g_bufH) y = cursor.y - S(12) - h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    return RECT{ x, y, x + w, y + h };
}

static void DrawLabel(HDC dc, UINT dpi, RECT r)
{
    auto S = [dpi](int v) { return MulDiv(v, (int)dpi, 96); };
    const bool dark = ThemeIsDark();
    const COLORREF bk = dark ? RGB(45, 45, 48) : RGB(250, 250, 250);
    const COLORREF fg = dark ? RGB(240, 240, 240) : RGB(20, 20, 20);
    const COLORREF line = dark ? RGB(90, 90, 96) : RGB(160, 160, 160);
    HBRUSH bb = CreateSolidBrush(bk);
    HPEN bp = CreatePen(PS_SOLID, 1, line);
    HGDIOBJ ob = SelectObject(dc, bb), op = SelectObject(dc, bp);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, S(8), S(8));
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(bb);
    DeleteObject(bp);

    HGDIOBJ oldFont = SelectObject(dc, LabelFont(dpi));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, fg);
    RECT lr = { r.left + S(10), r.top + S(6), r.right - S(10), r.bottom - S(6) };
    DrawTextW(dc, g_label.c_str(), -1, &lr, DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
}

// 書き換えの要る所だけ: 軌跡の写しに吹き出しを重ねて窓へ
static void Paint(HWND hwnd, HDC hdc, const RECT& area)
{
    const int w = area.right - area.left, h = area.bottom - area.top;
    if (w <= 0 || h <= 0 || !g_bufDC) return;
    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, w, h);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    BitBlt(mem, 0, 0, w, h, g_bufDC, area.left, area.top, SRCCOPY);
    if (!g_label.empty() && !IsRectEmpty(&g_labelRect))
    {
        RECT r = g_labelRect;
        OffsetRect(&r, -area.left, -area.top);
        DrawLabel(mem, GetDpiForWindow(hwnd), r);
    }
    BitBlt(hdc, area.left, area.top, w, h, mem, 0, 0, SRCCOPY);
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
        Paint(hwnd, hdc, ps.rcPaint);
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
    if (g_wnd && !IsWindow(g_wnd)) g_wnd = nullptr; // 持ち主だった切り離した窓と一緒に壊れた
    if (g_wnd && GetWindow(g_wnd, GW_OWNER) != owner) SetWindowLongPtrW(g_wnd, GWLP_HWNDPARENT, (LONG_PTR)owner); // いつも始めた窓の手前に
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
    g_label = label;

    // メインウィンドウの中身の所に重ねる
    RECT rc;
    GetClientRect(owner, &rc);
    MapWindowPoints(owner, nullptr, (POINT*)&rc, 2);
    const int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0 || !EnsureBuffer(w, h)) return;
    if (!IsWindowVisible(g_wnd))
    {
        ClearBuffer();
        g_labelRect = RECT{};
        SetWindowPos(g_wnd, HWND_TOP, rc.left, rc.top, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
    const UINT dpi = GetDpiForWindow(g_wnd);
    const int margin = MulDiv(8, (int)dpi, 96); // 線の太さ（丸い端）の分

    // 軌跡: 前に描いた続きなら増えた所だけ、別の軌跡なら描き直す
    if (trail.size() < g_drawn || (g_drawn > 0 && (trail[0].x != g_first.x || trail[0].y != g_first.y)))
    {
        ClearBuffer();
        InvalidateRect(g_wnd, nullptr, FALSE);
    }
    if (trail.size() >= 2 && trail.size() > g_drawn)
    {
        const size_t from = g_drawn > 0 ? g_drawn - 1 : 0; // つなぎ目の点から
        std::vector<POINT> pts(trail.begin() + from, trail.end());
        RECT dirty = { LONG_MAX, LONG_MAX, LONG_MIN, LONG_MIN };
        for (auto& p : pts)
        {
            p.x -= rc.left; p.y -= rc.top;
            dirty.left = (std::min)(dirty.left, p.x); dirty.top = (std::min)(dirty.top, p.y);
            dirty.right = (std::max)(dirty.right, p.x); dirty.bottom = (std::max)(dirty.bottom, p.y);
        }
        GestureDrawTrail(g_bufDC, pts.data(), (int)pts.size(), dpi, GetCachedSettings().gestureColor);
        InflateRect(&dirty, margin, margin);
        InvalidateRect(g_wnd, &dirty, FALSE);
        g_first = trail[0];
        g_drawn = trail.size();
    }

    // 吹き出し: 前の場所と新しい場所を書き換える
    if (!IsRectEmpty(&g_labelRect)) InvalidateRect(g_wnd, &g_labelRect, FALSE);
    g_labelRect = LabelRect(g_bufDC, dpi, POINT{ cursor.x - rc.left, cursor.y - rc.top });
    if (!IsRectEmpty(&g_labelRect)) InvalidateRect(g_wnd, &g_labelRect, FALSE);
    UpdateWindow(g_wnd);
}

void GestureOverlayHide()
{
    if (g_wnd && IsWindowVisible(g_wnd)) ShowWindow(g_wnd, SW_HIDE);
    FreeBuffer(); // 次に出す時に作り直す（大きな画面の分を持ち続けない）
    g_labelRect = RECT{};
    g_label.clear();
}
