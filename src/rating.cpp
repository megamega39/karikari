#include "rating.h"
#include "toolbar_custom.h"
#include "archive_utils.h"
#include "i18n.h"
#include "icon_font.h"
#include "settings.h"
#include "shelfview.h"
#include "theme.h"
#include "stars.h"
#include "viewer_toolbar.h"
#include "window.h"
#include <commctrl.h>
#include <windowsx.h>

static HWND g_bar = nullptr;
static int g_barHover = 0;       // マウスを乗せている星（0 = 無し）
static std::wstring g_barTarget; // 星を付ける相手
static int g_barRating = 0;

int RatingShownOf(const std::wstring& path)
{
    return GetCachedSettings().starRating ? StarsRatingOf(path) : 0;
}

void RatePath(const std::wstring& path, int rating)
{
    if (!GetCachedSettings().starRating || path.empty()) return;
    if (path.find(kArchiveSep) != std::wstring::npos && !IsInnerArchivePlace(path)) return; // 書庫の中の画像には付けない
    const bool clear = rating == 0 || rating == StarsRatingOf(path);
    if (clear) StarsRemove(path);
    else StarsSetRating(path, rating);
    if (g_app.wnd.hwndStatusBar)
        SendMessageW(g_app.wnd.hwndStatusBar, SB_SETTEXTW, 3, (LPARAM)(clear ? I18nGet(L"status.ratingRemoved") : RatingText(rating)).c_str());
    OnStarsChanged(true);
}

void RatingSettingChanged()
{
    ShelfViewRatingsChanged();
    UpdateRatingBar();
}

void RateCurrent(int rating)
{
    std::wstring path;
    if (!ShelfViewRatingTarget(path)) path = CurrentStarTarget();
    RatePath(path, rating);
}

// 5 つの星を描く（filled 個を塗る）
static void DrawStars(HDC dc, int left, int top, int starW, int height, int filled, COLORREF on, COLORREF off)
{
    static HFONT font = nullptr;
    static int fontH = 0;
    const int want = std::max(8, std::min(starW, height) * 9 / 10);
    if (!font || fontH != want)
    {
        if (font) DeleteObject(font);
        font = CreateFontW(-want, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, IconFontName());
        fontH = want;
    }
    HGDIOBJ old = SelectObject(dc, font);
    const int oldMode = SetBkMode(dc, TRANSPARENT);
    const COLORREF oldColor = GetTextColor(dc);
    for (int i = 0; i < kMaxRating; i++)
    {
        RECT rc = { left + i * starW, top, left + (i + 1) * starW, top + height };
        SetTextColor(dc, i < filled ? on : off);
        DrawTextW(dc, i < filled ? L"\uE735" : L"\uE734", 1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_NOCLIP);
    }
    SetTextColor(dc, oldColor);
    SetBkMode(dc, oldMode);
    SelectObject(dc, old);
}

static int BarStarAt(HWND hwnd, int x)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int w = rc.right / kMaxRating;
    return StarAt(x, (rc.right - w * kMaxRating) / 2, w);
}

static LRESULT CALLBACK RatingBarProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    auto setHover = [hwnd](int star) {
        if (star == g_barHover) return;
        g_barHover = star;
        InvalidateRect(hwnd, nullptr, FALSE);
    };
    switch (msg)
    {
    case WM_NCHITTEST:
        if (ToolbarArranging()) return HTTRANSPARENT; // 並べ替え中は、下のツールバーがつかむ
        break;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC wdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        // ちらつかないよう、裏で描いてから写す
        HDC dc = CreateCompatibleDC(wdc);
        HBITMAP bmp = CreateCompatibleBitmap(wdc, rc.right, rc.bottom);
        HGDIOBJ old = SelectObject(dc, bmp);
        const bool dark = ThemeIsDark();
        FillRect(dc, &rc, dark ? ThemeBrush(ThemeRole::Bar) : GetSysColorBrush(COLOR_WINDOW));
        const int w = rc.right / kMaxRating;
        const COLORREF off = g_barTarget.empty() ? (dark ? RGB(70, 70, 70) : RGB(215, 215, 215)) : (dark ? RGB(140, 140, 140) : RGB(150, 150, 150));
        DrawStars(dc, (rc.right - w * kMaxRating) / 2, 0, w, rc.bottom, g_barHover ? g_barHover : g_barRating,
            dark ? RGB(255, 200, 40) : RGB(240, 165, 0), off);
        BitBlt(wdc, 0, 0, rc.right, rc.bottom, dc, 0, 0, SRCCOPY);
        SelectObject(dc, old);
        DeleteObject(bmp);
        DeleteDC(dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE:
    {
        TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
        setHover(g_barTarget.empty() ? 0 : BarStarAt(hwnd, GET_X_LPARAM(lParam)));
        return 0;
    }
    case WM_MOUSELEAVE:
        setHover(0);
        return 0;
    case WM_LBUTTONDOWN:
    {
        const std::wstring target = g_barTarget;
        const int star = BarStarAt(hwnd, GET_X_LPARAM(lParam));
        g_barHover = 0; // 外した時に、乗せている星がまだ光って見えないように（動かすとまた光る）
        RatePath(target, star);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

HWND CreateRatingBar(HWND parent, HINSTANCE hInst)
{
    WNDCLASSW wc = {};
    wc.lpfnWndProc = RatingBarProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_HAND);
    wc.lpszClassName = L"KarikariRating";
    RegisterClassW(&wc); // 2 回目からは失敗してよい（もう登録してある）
    g_bar = CreateWindowExW(0, wc.lpszClassName, nullptr, WS_CHILD | WS_VISIBLE, 0, 0, kRatingBarWidth, 28, parent, nullptr, hInst, nullptr);
    return g_bar;
}

void UpdateRatingBar()
{
    if (!g_bar) return;
    std::wstring target = CurrentStarTarget();
    const int rating = RatingShownOf(target);
    if (target == g_barTarget && rating == g_barRating) return;
    if (target.empty()) g_barHover = 0;
    g_barTarget = std::move(target);
    g_barRating = rating;
    InvalidateRect(g_bar, nullptr, FALSE);
}
