#include "viewer_toolbar.h"
#include "detach.h"
#include "archive_utils.h"
#include "viewer_toolbar_fit.h"
#include <vector>
#include "theme.h"
#include "icon_font.h"
#include "viewer.h"
#include "navbar.h"
#include "settings.h"
#include "stars.h"
#include "rating.h"
#include "shelfview.h"
#include "slideshow.h"
#include <algorithm>

// navbar.cpp のキャッシュ関数を再利用
extern HIMAGELIST LoadImageListCache(const wchar_t* cacheName);
extern void SaveImageListCache(HIMAGELIST hil, const wchar_t* cacheName);

// ビューアーツールバー用イメージリスト作成（アイコン＋テキスト統合）
struct ViewerImgDef {
    const wchar_t* text;
    bool useIconFont;  // true=Segoe Fluent Icons, false=GUIフォント
};

static const ViewerImgDef kViewerImages[] = {
    { L"\uE892", true  },  //  0: First (SkipBack)
    { L"\uE76B", true  },  //  1: Prev (ChevronLeft)
    { L"\uE76C", true  },  //  2: Next (ChevronRight)
    { L"\uE893", true  },  //  3: Last (SkipForward)
    { L"\uE740", true  },  //  4: FitWindow (FullScreen)
    { L"W",      false },  //  5: FitWidth
    { L"H",      false },  //  6: FitHeight
    { L"1:1",    false },  //  7: Original
    { L"\uE8A3", true  },  //  8: ZoomIn (ZoomIn icon)
    { L"\uE71F", true  },  //  9: ZoomOut (ZoomOut icon)
    { L"A",      false },  // 10: Auto
    { L"1",      false },  // 11: Single
    { L"2",      false },  // 12: Spread
    { L"\uE72A", true  },  // 13: Binding LTR (→)
    { L"\uE72B", true  },  // 14: Binding RTL (←)
    { L"\uE7AD", true  },  // 15: Rotate CW (Rotate)
    { L"\uE72E", true  },  // 16: Keep zoom (Lock)
    { L"\uE9A6", true  },  // 17: Enlarge small images (FitPage)
    { L"\uF0E2", true  },  // 18: Open archives as thumbnails (GridView)
    { L"\uE734", true  },  // 19: Star (FavoriteStar, 付いていない)
    { L"\uE735", true  },  // 20: Star (FavoriteStarFill, 付いている)
    { L"\uE8B0", true  },  // 21: Click zones (Cursor)
    { L"\uE768", true  },  // 22: Slideshow (Play)
    { L"\uE8A7", true  },  // 23: Detach (OpenInNewWindow, 切り離していない)
    { L"\uE73F", true  },  // 24: Attach (BackToWindow, 切り離している)
};

// 白テキスト→黒背景で描画し、輝度をアルファに変換して目標色でプリマルチプライ
static void RenderTextToBitmap32(HDC hdcMem, HFONT hFont, const wchar_t* text, int textLen,
                                  int cx, int cy, void* pBits, BYTE tR, BYTE tG, BYTE tB)
{
    HFONT hOldFont = (HFONT)SelectObject(hdcMem, hFont);
    memset(pBits, 0, cx * cy * 4);
    SetBkMode(hdcMem, TRANSPARENT);
    SetTextColor(hdcMem, RGB(255, 255, 255));

    RECT rcText = { 0, 0, cx, cy };
    DrawTextW(hdcMem, text, textLen, &rcText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    BYTE* pixels = (BYTE*)pBits;
    for (int i = 0; i < cx * cy; i++)
    {
        BYTE alpha = (std::max)({ pixels[i * 4], pixels[i * 4 + 1], pixels[i * 4 + 2] });
        pixels[i * 4 + 0] = (BYTE)(tB * alpha / 255);
        pixels[i * 4 + 1] = (BYTE)(tG * alpha / 255);
        pixels[i * 4 + 2] = (BYTE)(tR * alpha / 255);
        pixels[i * 4 + 3] = alpha;
    }
    SelectObject(hdcMem, hOldFont);
}

static HIMAGELIST CreateViewerIconImageList(int cx, int cy)
{
    // キャッシュから読み込み試行（アイコン数が一致する場合のみ使用）
    constexpr int kExpectedCount = _countof(kViewerImages);
    HIMAGELIST cached = LoadImageListCache(IconCacheName(ThemeIsDark() ? L"viewer_icons_dark" : L"viewer_icons").c_str());
    if (cached && ImageList_GetImageCount(cached) == kExpectedCount) return cached;
    if (cached) ImageList_Destroy(cached);

    const BYTE fg = ThemeIsDark() ? 0xD8 : 50;
    constexpr int kCount = _countof(kViewerImages);
    HIMAGELIST hil = ImageList_Create(cx, cy, ILC_COLOR32, kCount, 4);

    HFONT hIconFont = CreateFontW(
        20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH,
        IconFontName());

    HFONT hTextFont = CreateFontW(
        18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH,
        L"Segoe UI");

    HDC hdcScreen = GetDC(nullptr);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);

    for (int i = 0; i < kCount; i++)
    {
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

        HFONT hFont = kViewerImages[i].useIconFont ? hIconFont : hTextFont;
        RenderTextToBitmap32(hdcMem, hFont, kViewerImages[i].text, -1,
                             cx, cy, pBits, fg, fg, fg);

        SelectObject(hdcMem, hOld);
        ImageList_Add(hil, hbmp, nullptr);
        DeleteObject(hbmp);
    }

    DeleteDC(hdcMem);
    ReleaseDC(nullptr, hdcScreen);
    DeleteObject(hIconFont);
    DeleteObject(hTextFont);

    SaveImageListCache(hil, IconCacheName(ThemeIsDark() ? L"viewer_icons_dark" : L"viewer_icons").c_str());
    return hil;
}

// セパレータインデックス
static int g_pageCounterSepIndex = -1;  // 左TB内
static int g_zoomLabelSepIndex = -1;    // 右TB内
static int g_ratingSepIndex = -1;       // 右TB内（5 段階の星）
static HWND g_ratingBar = nullptr;

struct VBtnDef { int type; UINT cmd; int imgIdx; int sepWidth; };

static HWND CreateToolbarBase(HWND parent, HINSTANCE hInst, UINT id, HIMAGELIST hil)
{
    HWND hwnd = CreateWindowExW(
        0, TOOLBARCLASSNAMEW, nullptr,
        WS_CHILD | TBSTYLE_FLAT | TBSTYLE_LIST | TBSTYLE_TOOLTIPS
        | CCS_NODIVIDER | CCS_NOPARENTALIGN | CCS_NORESIZE,
        0, 0, 0, 0,
        parent, (HMENU)(UINT_PTR)id, hInst, nullptr);
    if (!hwnd) return nullptr;
    SendMessageW(hwnd, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    SendMessageW(hwnd, TB_SETIMAGELIST, 0, (LPARAM)hil);
    return hwnd;
}

// 区切りの番号。TB_HIDEBUTTON で組と一緒に隠せるように、左から順に kSepIdBase, +1, ... を付ける
constexpr UINT kSepIdBase = 9000;
constexpr UINT kRatingId = 9100; // 5 段階の星の場所

static void AddToolbarButtons(HWND hwnd, const VBtnDef* btns, int count,
                               int* pLabelSepIdx1 = nullptr, int* pLabelSepIdx2 = nullptr)
{
    int labelCount = 0, sepCount = 0;
    for (int i = 0; i < count; i++)
    {
        TBBUTTON tb = {};
        if (btns[i].type == 1) { tb.fsStyle = BTNS_SEP; tb.iBitmap = btns[i].sepWidth; tb.idCommand = kSepIdBase + sepCount++; }
        else if (btns[i].type == 2) {
            tb.fsStyle = BTNS_SEP; tb.iBitmap = btns[i].sepWidth; tb.idCommand = btns[i].cmd;
            if (labelCount == 0 && pLabelSepIdx1) *pLabelSepIdx1 = i;
            else if (labelCount == 1 && pLabelSepIdx2) *pLabelSepIdx2 = i;
            labelCount++;
        }
        else { tb.iBitmap = btns[i].imgIdx; tb.idCommand = btns[i].cmd; tb.fsState = TBSTATE_ENABLED; tb.fsStyle = BTNS_BUTTON; }
        SendMessageW(hwnd, TB_ADDBUTTONS, 1, (LPARAM)&tb);
    }
    SendMessageW(hwnd, TB_SETBUTTONSIZE, 0, MAKELONG(32, 32));
    SendMessageW(hwnd, TB_AUTOSIZE, 0, 0);
}

void CreateViewerToolbars(HWND parent, HINSTANCE hInst)
{
    HIMAGELIST hil = CreateViewerIconImageList(24, 24);

    // === 左ツールバー（ページナビ） ===
    static const VBtnDef leftBtns[] = {
        { 0, IDM_VIEW_FIRST, 0, 0 },   // |<
        { 0, IDM_VIEW_PREV,  1, 0 },   // <
        { 2, 0,              0, 90 },  // ページカウンター
        { 0, IDM_VIEW_NEXT,  2, 0 },   // >
        { 0, IDM_VIEW_LAST,  3, 0 },   // >|
    };
    g_pageCounterSepIndex = -1;
    HWND hLeft = CreateToolbarBase(parent, hInst, IDC_VIEWER_TOOLBAR, hil);
    AddToolbarButtons(hLeft, leftBtns, _countof(leftBtns), &g_pageCounterSepIndex);

    g_app.wnd.hwndPageCounter = CreateWindowExW(
        0, L"STATIC", L"0 / 0",
        WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
        0, 0, 90, 28, hLeft, nullptr, hInst, nullptr);
    static HFONT labelFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0,
        CLEARTYPE_QUALITY, 0, L"Segoe UI");
    SendMessageW(g_app.wnd.hwndPageCounter, WM_SETFONT, (WPARAM)labelFont, TRUE);
    ThemeAttachToolbar(hLeft);

    g_app.wnd.hwndViewerTbLeft = hLeft;

    // === 右ツールバー（表示設定） ===
    static const VBtnDef rightBtns[] = {
        { 0, IDM_VIEW_FIT_WINDOW,  4, 0 },
        { 0, IDM_VIEW_FIT_WIDTH,   5, 0 },
        { 0, IDM_VIEW_FIT_HEIGHT,  6, 0 },
        { 0, IDM_VIEW_ORIGINAL,    7, 0 },
        { 0, IDM_VIEW_ENLARGE,    17, 0 },
        { 1, 0,                    0, 8 },
        { 0, IDM_VIEW_BINDING,    13, 0 },
        { 0, IDM_VIEW_ROTATE_CW,  15, 0 },
        { 1, 0,                    0, 8 },
        { 0, IDM_VIEW_ZOOMIN,      8, 0 },
        { 2, 0,                    0, 60 },  // ズーム率
        { 0, IDM_VIEW_ZOOMOUT,     9, 0 },
        { 0, IDM_VIEW_KEEP_ZOOM,  16, 0 },
        { 1, 0,                    0, 8 },
        { 0, IDM_VIEW_AUTO,       10, 0 },
        { 0, IDM_VIEW_SINGLE,     11, 0 },
        { 0, IDM_VIEW_SPREAD,     12, 0 },
        { 1, 0,                    0, 8 },
        { 2, kRatingId,            0, kRatingBarWidth }, // 5 段階の星
        { 1, 0,                    0, 8 },
        { 0, IDM_VIEW_ARCHIVE_LIST, 18, 0 },
        { 0, IDM_VIEW_CLICK_ZONES, 21, 0 },
        { 0, IDM_VIEW_SLIDESHOW,  22, 0 },
        { 0, IDM_VIEW_STAR,       19, 0 },
        { 0, IDM_VIEW_DETACH,     23, 0 },
    };
    g_zoomLabelSepIndex = -1;
    HWND hRight = CreateToolbarBase(parent, hInst, IDC_VIEWER_TOOLBAR + 1, hil);
    AddToolbarButtons(hRight, rightBtns, _countof(rightBtns), &g_zoomLabelSepIndex, &g_ratingSepIndex);
    g_ratingBar = CreateRatingBar(hRight, hInst);

    g_app.wnd.hwndZoomLabel = CreateWindowExW(
        0, L"STATIC", L"100%",
        WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE | SS_NOTIFY,
        0, 0, 60, 28, hRight, (HMENU)(UINT_PTR)IDM_VIEW_ZOOM_RESET, hInst, nullptr);
    SendMessageW(g_app.wnd.hwndZoomLabel, WM_SETFONT, (WPARAM)labelFont, TRUE);
    ThemeAttachToolbar(hRight);
    // クリックでズームリセット（STATICの親がツールバーなのでサブクラスで転送）
    SetWindowSubclass(g_app.wnd.hwndZoomLabel, [](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
        UINT_PTR, DWORD_PTR) -> LRESULT {
        if (msg == WM_LBUTTONUP)
            SendMessageW(g_app.wnd.hwndMain, WM_COMMAND, IDM_VIEW_ZOOM_RESET, 0);
        else if (msg == WM_RBUTTONUP) // 右クリックで拡大率の固定を切り替える（鍵のボタンと同じ）
            SendMessageW(g_app.wnd.hwndMain, WM_COMMAND, IDM_VIEW_KEEP_ZOOM, 0);
        return DefSubclassProc(hwnd, msg, wParam, lParam);
    }, 0, 0);

    g_app.wnd.hwndViewerTbRight = hRight;

    // チェック可能ボタンに変更（スケールモード/表示モード/綴じ方向）
    UINT checkCmds[] = {
        IDM_VIEW_FIT_WINDOW, IDM_VIEW_FIT_WIDTH, IDM_VIEW_FIT_HEIGHT, IDM_VIEW_ORIGINAL,
        IDM_VIEW_AUTO, IDM_VIEW_SINGLE, IDM_VIEW_SPREAD, IDM_VIEW_KEEP_ZOOM, IDM_VIEW_ENLARGE,
        IDM_VIEW_ARCHIVE_LIST, IDM_VIEW_CLICK_ZONES, IDM_VIEW_SLIDESHOW
    };
    for (UINT cmd : checkCmds)
    {
        TBBUTTONINFOW tbi = {};
        tbi.cbSize = sizeof(tbi);
        tbi.dwMask = TBIF_STYLE;
        SendMessageW(hRight, TB_GETBUTTONINFOW, cmd, (LPARAM)&tbi);
        tbi.fsStyle |= BTNS_CHECK;
        SendMessageW(hRight, TB_SETBUTTONINFOW, cmd, (LPARAM)&tbi);
    }

    // 初期状態を設定
    UpdateViewerToolbarState();
}

void ApplyViewerToolbarTheme()
{
    HWND left = g_app.wnd.hwndViewerTbLeft, right = g_app.wnd.hwndViewerTbRight;
    if (!left || !right) return;
    HIMAGELIST hil = CreateViewerIconImageList(24, 24); // 左右で共有
    HIMAGELIST old = (HIMAGELIST)SendMessageW(left, TB_SETIMAGELIST, 0, (LPARAM)hil);
    SendMessageW(right, TB_SETIMAGELIST, 0, (LPARAM)hil);
    if (old) ImageList_Destroy(old);
    ThemeApplyToolbar(left);
    ThemeApplyToolbar(right);
    if (g_ratingBar) InvalidateRect(g_ratingBar, nullptr, FALSE);
}

void ApplyPageButtonOrder(bool reverse)
{
    HWND tb = g_app.wnd.hwndViewerTbLeft;
    if (!tb) return;
    const UINT normal[] = { IDM_VIEW_FIRST, IDM_VIEW_PREV, IDM_VIEW_NEXT, IDM_VIEW_LAST };
    const int index[] = { 0, 1, 3, 4 }; // 2 はページ数
    for (int i = 0; i < 4; i++)
        SendMessageW(tb, TB_SETCMDID, index[i], reverse ? normal[3 - i] : normal[i]);
}

// 窓が狭い時は、右の組のボタンを使う回数が少ない組から隠す（順は viewer_toolbar_fit.h）。
// 右の組の区切りは左から 9000（拡大の後）・9001（回転の後）・9002（鍵の後）・9003（見開きの後）
static const std::vector<UINT> kHideGroups[kViewerHideGroups] = {
    { IDM_VIEW_ARCHIVE_LIST, IDM_VIEW_CLICK_ZONES, IDM_VIEW_SLIDESHOW },                            // ①（★との間の区切りは残す）
    { IDM_VIEW_BINDING, IDM_VIEW_ROTATE_CW, kSepIdBase + 1 },                   // ②
    { IDM_VIEW_FIT_WIDTH, IDM_VIEW_FIT_HEIGHT, IDM_VIEW_ORIGINAL, IDM_VIEW_ENLARGE }, // ③ ウィンドウに合わせるは残す
    { IDM_VIEW_KEEP_ZOOM },                                                     // ④
    { IDM_VIEW_AUTO, IDM_VIEW_SINGLE, IDM_VIEW_SPREAD, kSepIdBase + 2 },        // ⑤
};

// ボタン1つの幅（区切りは自分の幅、ボタンはツールバーのボタンの幅）
static int ToolbarItemWidth(HWND tb, UINT id)
{
    const int index = (int)SendMessageW(tb, TB_COMMANDTOINDEX, id, 0);
    TBBUTTON b = {};
    if (index < 0 || !SendMessageW(tb, TB_GETBUTTON, index, (LPARAM)&b)) return 0;
    if (b.fsStyle & BTNS_SEP) return b.iBitmap;
    return LOWORD(SendMessageW(tb, TB_GETBUTTONSIZE, 0, 0));
}

static int ToolbarMaxWidth(HWND tb)
{
    SIZE sz = {};
    SendMessageW(tb, TB_GETMAXSIZE, 0, (LPARAM)&sz);
    return sz.cx;
}

void FitViewerToolbar(int available)
{
    HWND left = g_app.wnd.hwndViewerTbLeft, right = g_app.wnd.hwndViewerTbRight;
    if (!left || !right) return;
    // 5 段階の星は、設定でオフなら右隣の区切り（9004）と一緒に隠す
    const bool stars = GetCachedSettings().starRating;
    if ((SendMessageW(right, TB_ISBUTTONHIDDEN, kRatingId, 0) != 0) == stars)
        for (UINT id : { kRatingId, kSepIdBase + 4 }) SendMessageW(right, TB_HIDEBUTTON, id, MAKELONG(!stars, 0));
    if (g_ratingBar) ShowWindow(g_ratingBar, stars ? SW_SHOWNA : SW_HIDE);
    // 全部出した時の右の組の幅 = 今の幅 + 今隠れている物の幅
    int rightFull = ToolbarMaxWidth(right);
    int groupW[kViewerHideGroups] = {};
    for (int g = 0; g < kViewerHideGroups; g++)
        for (UINT id : kHideGroups[g])
        {
            const int w = ToolbarItemWidth(right, id);
            groupW[g] += w;
            if (SendMessageW(right, TB_ISBUTTONHIDDEN, id, 0)) rightFull += w;
        }
    const int hide = ViewerGroupsToHide(available, ToolbarMaxWidth(left), rightFull, groupW, 8);
    for (int g = 0; g < kViewerHideGroups; g++)
        for (UINT id : kHideGroups[g])
        {
            const bool want = g < hide;
            if ((SendMessageW(right, TB_ISBUTTONHIDDEN, id, 0) != 0) != want) // 変わる物だけ（ちらつかせない）
                SendMessageW(right, TB_HIDEBUTTON, id, MAKELONG(want, 0));
        }
}

void LayoutViewerToolbarLabels()
{
    // ページカウンター（左TB内）
    if (g_app.wnd.hwndPageCounter && g_app.wnd.hwndViewerTbLeft && g_pageCounterSepIndex >= 0)
    {
        RECT rc;
        SendMessageW(g_app.wnd.hwndViewerTbLeft, TB_GETITEMRECT, g_pageCounterSepIndex, (LPARAM)&rc);
        MoveWindow(g_app.wnd.hwndPageCounter, rc.left, rc.top + 2,
                   rc.right - rc.left, rc.bottom - rc.top - 4, TRUE);
    }

    // ズーム率（右TB内）
    if (g_app.wnd.hwndZoomLabel && g_app.wnd.hwndViewerTbRight && g_zoomLabelSepIndex >= 0)
    {
        RECT rc;
        SendMessageW(g_app.wnd.hwndViewerTbRight, TB_GETITEMRECT, g_zoomLabelSepIndex, (LPARAM)&rc);
        MoveWindow(g_app.wnd.hwndZoomLabel, rc.left, rc.top + 2,
                   rc.right - rc.left, rc.bottom - rc.top - 4, TRUE);
    }

    // 5 段階の星（右TB内）
    if (g_ratingBar && g_app.wnd.hwndViewerTbRight && g_ratingSepIndex >= 0)
    {
        RECT rc;
        SendMessageW(g_app.wnd.hwndViewerTbRight, TB_GETITEMRECT, g_ratingSepIndex, (LPARAM)&rc);
        MoveWindow(g_ratingBar, rc.left, rc.top + 2, rc.right - rc.left, rc.bottom - rc.top - 4, TRUE);
    }
}

void UpdatePageCounter(int current, int total)
{
    if (!g_app.wnd.hwndPageCounter) return;
    wchar_t buf[64];
    swprintf_s(buf, _countof(buf), L"%d / %d", current, total);
    SetWindowTextW(g_app.wnd.hwndPageCounter, buf);
}

void UpdateZoomLabel()
{
    if (!g_app.wnd.hwndZoomLabel) return;
    wchar_t buf[32];
    swprintf_s(buf, _countof(buf), L"%d%%", ViewerGetEffectiveZoomPercent());
    SetWindowTextW(g_app.wnd.hwndZoomLabel, buf);
}

// 右ツールバーのボタン押下状態を更新（スケールモード、表示モード、綴じ方向）
void UpdateViewerToolbarState()
{
    HWND tb = g_app.wnd.hwndViewerTbRight;
    if (!tb) return;

    auto SetChecked = [tb](UINT cmd, bool checked) {
        SendMessageW(tb, TB_CHECKBUTTON, cmd, MAKELONG(checked, 0));
    };

    // スケールモード
    SetChecked(IDM_VIEW_FIT_WINDOW, g_app.viewer.scaleMode == FitWindow);
    SetChecked(IDM_VIEW_FIT_WIDTH,  g_app.viewer.scaleMode == FitWidth);
    SetChecked(IDM_VIEW_FIT_HEIGHT, g_app.viewer.scaleMode == FitHeight);
    SetChecked(IDM_VIEW_ORIGINAL,   g_app.viewer.scaleMode == Original);

    // 小さい画像も拡大（効くのは「ウィンドウに合わせる」の時だけなので、それ以外は灰色）
    SetChecked(IDM_VIEW_ENLARGE, GetCachedSettings().enlargeSmallImages);
    SendMessageW(tb, TB_ENABLEBUTTON, IDM_VIEW_ENLARGE, MAKELONG(g_app.viewer.scaleMode == FitWindow, 0));

    // 表示モード
    SetChecked(IDM_VIEW_AUTO,   g_app.viewer.viewMode == 0);
    SetChecked(IDM_VIEW_SINGLE, g_app.viewer.viewMode == 1);
    SetChecked(IDM_VIEW_SPREAD, g_app.viewer.viewMode == 2);

    // ページを替えても拡大率を保つ
    SetChecked(IDM_VIEW_KEEP_ZOOM, GetCachedSettings().keepZoom);

    // 書庫を開いたらサムネイル一覧を出す
    SetChecked(IDM_VIEW_ARCHIVE_LIST, GetCachedSettings().archiveOpenList);

    // 画像の端のクリックでページを送る
    SetChecked(IDM_VIEW_CLICK_ZONES, GetCachedSettings().clickZones);

    // 自動ページ送り
    SetChecked(IDM_VIEW_SLIDESHOW, SlideshowIsRunning());

    // 綴じ方向: アイコンを切り替え（→=LTR, ←=RTL）
    TBBUTTONINFOW tbi = {};
    tbi.cbSize = sizeof(tbi);
    tbi.dwMask = TBIF_IMAGE;
    tbi.iImage = g_app.viewer.isRTL ? 14 : 13;  // 14=←, 13=→
    SendMessageW(tb, TB_SETBUTTONINFOW, IDM_VIEW_BINDING, (LPARAM)&tbi);

    // ビューアーの切り離し: 切り離している時は「戻す」の絵
    tbi.iImage = IsViewerDetached() ? 24 : 23;
    SendMessageW(tb, TB_SETBUTTONINFOW, IDM_VIEW_DETACH, (LPARAM)&tbi);

    UpdateStarButton();
}

// ★を付ける相手: 書庫（PDF も）を見ているなら書庫まるごと、そうでなければ見ている画像・動画
std::wstring CurrentStarTarget()
{
    // ★・本棚の並びを出している間は相手なし（裏で開いたままの書庫に★が付くと、見えていない物に付いてしまう）
    if (!g_app.nav.isMediaMode && ShelfViewShouldShow() && !ShelfViewIsFolder()) return L"";
    if (g_app.nav.inArchiveMode) return ArchiveOfPlace(g_app.nav.currentArchive); // 中のフォルダなら、それが入っている書庫
    return g_app.nav.shownFile;
}

// ★のボタン: 見ている物が★付きなら塗った★。何も見ていなければ押せない
void UpdateStarButton()
{
    HWND tb = g_app.wnd.hwndViewerTbRight;
    if (!tb) return;
    const std::wstring target = CurrentStarTarget();
    TBBUTTONINFOW tbi = {};
    tbi.cbSize = sizeof(tbi);
    tbi.dwMask = TBIF_IMAGE;
    tbi.iImage = StarsHas(target) ? 20 : 19;
    SendMessageW(tb, TB_SETBUTTONINFOW, IDM_VIEW_STAR, (LPARAM)&tbi);
    SendMessageW(tb, TB_ENABLEBUTTON, IDM_VIEW_STAR, MAKELONG(!target.empty(), 0));
    UpdateRatingBar();
}
