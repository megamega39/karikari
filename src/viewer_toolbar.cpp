#include "viewer_toolbar.h"
#include "detach.h"
#include "archive_utils.h"
#include "viewer_toolbar_fit.h"
#include "toolbar_custom.h"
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
#include "correction_view.h"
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
    { L"\uE9E9", true  },  // 25: Correction (Equalizer)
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

static HWND g_ratingBar = nullptr;

struct VBtnDef { int type; UINT cmd; int imgIdx; int sepWidth; };

static HWND CreateToolbarBase(HWND parent, HINSTANCE hInst, UINT id, HIMAGELIST hil)
{
    HWND hwnd = CreateWindowExW(
        0, TOOLBARCLASSNAMEW, nullptr,
        WS_CHILD | WS_CLIPCHILDREN /* 重ねた数字や星を、ボタンの描き直しで消さない */ | TBSTYLE_FLAT | TBSTYLE_LIST | TBSTYLE_TOOLTIPS
        | CCS_NODIVIDER | CCS_NOPARENTALIGN | CCS_NORESIZE,
        0, 0, 0, 0,
        parent, (HMENU)(UINT_PTR)id, hInst, nullptr);
    if (!hwnd) return nullptr;
    SendMessageW(hwnd, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    SendMessageW(hwnd, TB_SETIMAGELIST, 0, (LPARAM)hil);
    return hwnd;
}

static void AddToolbarButtons(HWND hwnd, const VBtnDef* btns, int count)
{
    int sepCount = 0;
    for (int i = 0; i < count; i++)
    {
        TBBUTTON tb = {};
        if (btns[i].type == 1) { tb.fsStyle = BTNS_SEP; tb.iBitmap = btns[i].sepWidth; tb.idCommand = kToolbarSepId + sepCount++; }
        else if (btns[i].type == 2) {
            tb.fsStyle = BTNS_SEP; tb.iBitmap = btns[i].sepWidth; tb.idCommand = btns[i].cmd;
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
        { 2, kToolbarPageId, 0, 90 },  // ページカウンター
        { 0, IDM_VIEW_NEXT,  2, 0 },   // >
        { 0, IDM_VIEW_LAST,  3, 0 },   // >|
    };
    HWND hLeft = CreateToolbarBase(parent, hInst, IDC_VIEWER_TOOLBAR, hil);
    AddToolbarButtons(hLeft, leftBtns, _countof(leftBtns));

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
        { 2, kToolbarZoomId,       0, 60 },  // ズーム率
        { 0, IDM_VIEW_ZOOMOUT,     9, 0 },
        { 0, IDM_VIEW_KEEP_ZOOM,  16, 0 },
        { 1, 0,                    0, 8 },
        { 0, IDM_VIEW_AUTO,       10, 0 },
        { 0, IDM_VIEW_SINGLE,     11, 0 },
        { 0, IDM_VIEW_SPREAD,     12, 0 },
        { 1, 0,                    0, 8 },
        { 2, kToolbarRatingId,            0, kRatingBarWidth }, // 5 段階の星
        { 1, 0,                    0, 8 },
        { 0, IDM_VIEW_ARCHIVE_LIST, 18, 0 },
        { 0, IDM_VIEW_CLICK_ZONES, 21, 0 },
        { 0, IDM_VIEW_SLIDESHOW,  22, 0 },
        { 0, IDM_VIEW_CORRECTION, 25, 0 },
        { 0, IDM_VIEW_DETACH,     23, 0 },
    };
    HWND hRight = CreateToolbarBase(parent, hInst, IDC_VIEWER_TOOLBAR + 1, hil);
    AddToolbarButtons(hRight, rightBtns, _countof(rightBtns));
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
        if (msg == WM_NCHITTEST && ToolbarArranging()) return HTTRANSPARENT; // 並べ替え中は、下のツールバーがつかむ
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
        IDM_VIEW_ARCHIVE_LIST, IDM_VIEW_CLICK_ZONES, IDM_VIEW_SLIDESHOW, IDM_VIEW_CORRECTION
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

    ToolbarCustomAttach(ToolbarSet::Viewer, hLeft, hRight);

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

// 窓が狭い時は、ボタンを使う回数が少ない組から隠す（順は viewer_toolbar_fit.h）。
// 区切りは、隣り合うボタンが無くなれば一緒に消える（toolbar_layout.h）
static const std::vector<UINT> kHideGroups[kViewerHideGroups] = {
    { IDM_VIEW_ARCHIVE_LIST, IDM_VIEW_CLICK_ZONES, IDM_VIEW_SLIDESHOW, IDM_VIEW_CORRECTION },                            // ①
    { IDM_VIEW_BINDING, IDM_VIEW_ROTATE_CW },                   // ②
    { IDM_VIEW_FIT_WIDTH, IDM_VIEW_FIT_HEIGHT, IDM_VIEW_ORIGINAL, IDM_VIEW_ENLARGE }, // ③ ウィンドウに合わせるは残す
    { IDM_VIEW_KEEP_ZOOM },                                                     // ④
    { IDM_VIEW_AUTO, IDM_VIEW_SINGLE, IDM_VIEW_SPREAD },      // ⑤
};

void FitViewerToolbar(int available)
{
    if (!g_app.wnd.hwndViewerTbRight) return;
    // 5 段階の星は、設定でオフなら隠す
    const bool stars = GetCachedSettings().starRating;
    auto hiddenAt = [stars](int groups) {
        return [stars, groups](UINT id) {
            if (id == kToolbarRatingId && !stars) return true;
            for (int g = 0; g < groups; g++)
                if (std::find(kHideGroups[g].begin(), kHideGroups[g].end(), id) != kHideGroups[g].end()) return true;
            return false;
        };
    };
    int width[kViewerHideGroups + 1];
    for (int n = 0; n <= kViewerHideGroups; n++) width[n] = ToolbarWidthFor(ToolbarSet::Viewer, hiddenAt(n));
    ToolbarApplyVisible(ToolbarSet::Viewer, hiddenAt(ViewerGroupsToHide(available, width, 8)));
}

// ツールバーの中の子の窓を、その場所の区切りに合わせる。区切りが左右どちらにあってもよい。隠れていれば一緒に隠す
static void PlaceToolbarChild(HWND child, UINT id)
{
    if (!child) return;
    for (HWND tb : { g_app.wnd.hwndViewerTbLeft, g_app.wnd.hwndViewerTbRight })
    {
        RECT rc = {};
        if (!tb || SendMessageW(tb, TB_COMMANDTOINDEX, id, 0) < 0) continue;
        if (GetParent(child) != tb) SetParent(child, tb);
        const bool shown = !SendMessageW(tb, TB_ISBUTTONHIDDEN, id, 0) && SendMessageW(tb, TB_GETRECT, id, (LPARAM)&rc);
        if (shown) MoveWindow(child, rc.left, rc.top + 2, rc.right - rc.left, rc.bottom - rc.top - 4, TRUE);
        ShowWindow(child, shown ? SW_SHOWNA : SW_HIDE);
        return;
    }
}

void LayoutViewerToolbarLabels()
{
    PlaceToolbarChild(g_app.wnd.hwndPageCounter, kToolbarPageId);
    PlaceToolbarChild(g_app.wnd.hwndZoomLabel, kToolbarZoomId);
    PlaceToolbarChild(g_ratingBar, kToolbarRatingId);
}

void UpdatePageCounter(int current, int total)
{
    ViewerPageGaugeRefresh();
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

// ボタン押下状態を更新（スケールモード、表示モード、綴じ方向）
void UpdateViewerToolbarState()
{
    if (!g_app.wnd.hwndViewerTbRight) return;

    // ボタンは左右どちらの窓にもありうるので、両方に送る（無い方は何も起きない）
    auto Send = [](UINT msg, UINT cmd, LPARAM lParam) {
        SendMessageW(g_app.wnd.hwndViewerTbLeft, msg, cmd, lParam);
        SendMessageW(g_app.wnd.hwndViewerTbRight, msg, cmd, lParam);
    };
    auto SetChecked = [&Send](UINT cmd, bool checked) { Send(TB_CHECKBUTTON, cmd, MAKELONG(checked, 0)); };

    // スケールモード
    SetChecked(IDM_VIEW_FIT_WINDOW, g_app.viewer.scaleMode == FitWindow);
    SetChecked(IDM_VIEW_FIT_WIDTH,  g_app.viewer.scaleMode == FitWidth);
    SetChecked(IDM_VIEW_FIT_HEIGHT, g_app.viewer.scaleMode == FitHeight);
    SetChecked(IDM_VIEW_ORIGINAL,   g_app.viewer.scaleMode == Original);

    // 小さい画像も拡大（効くのは「ウィンドウに合わせる」の時だけなので、それ以外は灰色）
    SetChecked(IDM_VIEW_ENLARGE, GetCachedSettings().enlargeSmallImages);
    Send(TB_ENABLEBUTTON, IDM_VIEW_ENLARGE, MAKELONG(g_app.viewer.scaleMode == FitWindow, 0));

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

    // 画像の補正（窓を開いているかではなく、今の本で補正が効いているか）
    SetChecked(IDM_VIEW_CORRECTION, CorrectionCurrent().enabled && !IsNeutralCorrection(CorrectionCurrent().params));

    // 綴じ方向: アイコンを切り替え（→=LTR, ←=RTL）
    TBBUTTONINFOW tbi = {};
    tbi.cbSize = sizeof(tbi);
    tbi.dwMask = TBIF_IMAGE;
    tbi.iImage = g_app.viewer.isRTL ? 14 : 13;  // 14=←, 13=→
    Send(TB_SETBUTTONINFOW, IDM_VIEW_BINDING, (LPARAM)&tbi);

    // ビューアーの切り離し: 切り離している時は「戻す」の絵
    tbi.iImage = IsViewerDetached() ? 24 : 23;
    Send(TB_SETBUTTONINFOW, IDM_VIEW_DETACH, (LPARAM)&tbi);

    UpdateRatingBar();
}

// ★を付ける相手: 書庫（PDF も）を見ているなら書庫まるごと、そうでなければ見ている画像・動画
std::wstring CurrentStarTarget()
{
    // ★・本棚の並びを出している間は相手なし（裏で開いたままの書庫に★が付くと、見えていない物に付いてしまう）
    if (!g_app.nav.isMediaMode && ShelfViewShouldShow() && !ShelfViewIsFolder()) return L"";
    if (g_app.nav.inArchiveMode) return ArchiveOfPlace(g_app.nav.currentArchive); // 中のフォルダなら、それが入っている書庫
    return g_app.nav.shownFile;
}
