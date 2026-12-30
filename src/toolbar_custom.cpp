#include "toolbar_custom.h"
#include "toolbar_layout.h"
#include "settings.h"
#include "theme.h"
#include "i18n.h"
#include "window.h"
#include "viewer_toolbar.h"
#include "navbar.h"
#include <windowsx.h>
#include <commctrl.h>

struct ItemName { UINT id; const wchar_t* action; const wchar_t* label; };
static const ItemName kItems[] = {
    { IDM_NAV_BACK, L"nav_back", L"nav.back" },
    { IDM_NAV_FORWARD, L"nav_forward", L"nav.forward" },
    { IDM_NAV_UP, L"nav_up", L"nav.up" },
    { IDM_NAV_REFRESH, L"refresh", L"nav.refresh" },
    { IDM_NAV_BOOKSHELF, L"bookshelf", L"ui.bookshelf" },
    { IDM_NAV_HISTORY, L"history", L"ui.history" },
    { IDM_NAV_STARS, L"stars", L"ui.stars" },
    { IDM_NAV_LIST, L"list_view", L"nav.list" },
    { IDM_NAV_GRID, L"grid_view", L"nav.grid" },
    { IDM_NAV_HOVER, L"hover_preview", L"nav.hover" },
    { IDM_NAV_SETTINGS, L"settings", L"ui.settings" },
    { IDM_NAV_HELP, L"help", L"ui.help" },
    { IDM_NAV_TOGGLE_BARS, L"toggle_bars", L"nav.toggle_bars" },
    { IDM_NAV_TOGGLE_SIDEBAR, L"toggle_sidebar", L"nav.toggle_sidebar" },
    { IDM_NAV_TOGGLE_FILELIST, L"toggle_file_list", L"settings.hidefilelist" },
    { IDM_NAV_TOGGLE_VIEWER_TB, L"toggle_viewer_toolbar", L"nav.toggle_viewertb" },
    { IDM_NAV_SIMPLE_MODE, L"simple_mode", L"menu.simple_mode" },
    { IDM_NAV_SIMPLE_VIEWER_TB, L"simple_viewer_toolbar", L"nav.simple_viewertb" },
    { IDM_VIEW_FIRST, L"first_page", L"kb.first_page" },
    { IDM_VIEW_PREV, L"prev_page", L"kb.prev_page" },
    { IDM_VIEW_NEXT, L"next_page", L"kb.next_page" },
    { IDM_VIEW_LAST, L"last_page", L"kb.last_page" },
    { IDM_VIEW_FIT_WINDOW, L"fit_window", L"kb.fit_window" },
    { IDM_VIEW_FIT_WIDTH, L"fit_width", L"kb.fit_width" },
    { IDM_VIEW_FIT_HEIGHT, L"fit_height", L"kb.fit_height" },
    { IDM_VIEW_ORIGINAL, L"original_size", L"kb.original" },
    { IDM_VIEW_ZOOMIN, L"zoom_in", L"kb.zoom_in" },
    { IDM_VIEW_ZOOMOUT, L"zoom_out", L"kb.zoom_out" },
    { IDM_VIEW_AUTO, L"view_auto", L"kb.view_auto" },
    { IDM_VIEW_SINGLE, L"view_single", L"kb.view_single" },
    { IDM_VIEW_SPREAD, L"view_spread", L"kb.view_spread" },
    { IDM_VIEW_BINDING, L"toggle_binding", L"kb.binding" },
    { IDM_VIEW_ROTATE_CW, L"rotate_cw", L"kb.rotate" },
    { IDM_VIEW_KEEP_ZOOM, L"keep_zoom", L"settings.keepzoom" },
    { IDM_VIEW_ENLARGE, L"toggle_enlarge", L"settings.enlarge" },
    { IDM_VIEW_ARCHIVE_LIST, L"toggle_archive_list", L"settings.archivelist" },
    { IDM_VIEW_CLICK_ZONES, L"toggle_click_zones", L"settings.clickzones" },
    { IDM_VIEW_SLIDESHOW, L"slideshow", L"kb.slideshow" },
    { IDM_VIEW_CORRECTION, L"correction", L"corr.title" },
    { IDM_VIEW_DETACH, L"detach_viewer", L"viewer.detach" },
    { kToolbarPageId, L"page_number", L"toolbar.pagenumber" },
    { kToolbarZoomId, L"zoom_reset", L"toolbar.zoomnumber" }, // 押すと 100% に戻る数字
    { kToolbarRatingId, L"rate", L"ctx.rate" },
};

bool ToolbarItemName(UINT id, const wchar_t*& action, const wchar_t*& label)
{
    for (const auto& it : kItems)
        if (it.id == id) { action = it.action; label = it.label; return true; }
    return false;
}

UINT ToolbarCommand(UINT id)
{
    if (!GetCachedSettings().reversePageButtons) return id;
    switch (id)
    {
    case IDM_VIEW_FIRST: return IDM_VIEW_LAST;
    case IDM_VIEW_PREV:  return IDM_VIEW_NEXT;
    case IDM_VIEW_NEXT:  return IDM_VIEW_PREV;
    case IDM_VIEW_LAST:  return IDM_VIEW_FIRST;
    }
    return id;
}

static const wchar_t kSplit[] = L">"; // 並びの中で、ここから後ろが右の窓
static const std::vector<std::wstring> kHiddenAtFirst = { L"correction" }; // 使いたい人だけが編集で出すボタン

struct Group {
    HWND tb[2] = {}; // 左・右
    std::wstring AppSettings::* setting = nullptr;
    std::vector<std::wstring> defaults;
    std::vector<ToolbarSlot> slots; // 今の並び
    std::function<bool(UINT)> extraHidden;
};
static Group g_groups[2]; // ToolbarSet の順
static bool g_arranging = false;
static HWND g_dragBar = nullptr; // つかんだ窓（マウスはここに届き続ける）
static UINT g_dragId = 0;

static Group& Of(ToolbarSet set) { return g_groups[(int)set]; }

static Group* GroupOf(HWND tb)
{
    for (Group& g : g_groups) if (tb && (g.tb[0] == tb || g.tb[1] == tb)) return &g;
    return nullptr;
}

bool IsNavBar(HWND hwnd) { return GroupOf(hwnd) == &Of(ToolbarSet::Nav); }
bool IsViewerBar(HWND hwnd) { return GroupOf(hwnd) == &Of(ToolbarSet::Viewer); }

void NavBarCheck(UINT cmd, bool checked)
{
    for (HWND tb : { g_app.wnd.hwndNavBar, g_app.wnd.hwndNavBarRight, g_app.wnd.hwndSideNav })
        if (tb) SendMessageW(tb, TB_CHECKBUTTON, cmd, MAKELONG(checked, 0));
}

static UINT IdOf(const std::wstring& name)
{
    if (name[0] == L'|') return kToolbarSepId + _wtoi(name.c_str() + 1);
    for (const auto& it : kItems) if (name == it.action) return it.id;
    return 0; // 左右の境
}

static int SplitOf(const Group& g)
{
    for (int i = 0; i < (int)g.slots.size(); i++) if (g.slots[i].name == kSplit) return i;
    return (int)g.slots.size();
}

// 今そのボタンがある窓。無ければ nullptr
static HWND BarHolding(const Group& g, UINT id)
{
    for (HWND tb : g.tb) if (tb && SendMessageW(tb, TB_COMMANDTOINDEX, id, 0) >= 0) return tb;
    return nullptr;
}

static void AppendNames(HWND tb, std::vector<std::wstring>& names)
{
    const int count = (int)SendMessageW(tb, TB_BUTTONCOUNT, 0, 0);
    for (int i = 0; i < count; i++)
    {
        TBBUTTON b = {};
        SendMessageW(tb, TB_GETBUTTON, i, (LPARAM)&b);
        const wchar_t *action = L"", *label = L"";
        if (ToolbarItemName(b.idCommand, action, label)) names.push_back(action);
        else names.push_back(L"|" + std::to_wstring(b.idCommand - (int)kToolbarSepId));
    }
}

static std::vector<bool> VisibleFor(const Group& g, const std::function<bool(UINT)>& extraHidden)
{
    std::vector<bool> all;
    const int split = SplitOf(g), count = (int)g.slots.size();
    for (int side = 0; side < 2; side++) // 区切りは左右の窓ごとに決める
    {
        std::vector<bool> sep, shown;
        for (int i = side ? split + 1 : 0; i < (side ? count : split); i++)
        {
            const ToolbarSlot& s = g.slots[i];
            sep.push_back(s.name[0] == L'|');
            shown.push_back(!sep.back() && !s.hidden && !(extraHidden && extraHidden(IdOf(s.name))));
        }
        ResolveToolbarSeparators(sep, shown);
        all.insert(all.end(), shown.begin(), shown.end());
        if (!side) all.push_back(false); // 境
    }
    // つかんでいる区切りは、端に来ても見せておく
    if (g_dragId && GroupOf(g_dragBar) == &g)
        for (int i = 0; i < count; i++) if (IdOf(g.slots[i].name) == g_dragId) all[i] = true;
    return all;
}

static void ApplyVisible(const Group& g)
{
    const std::vector<bool> shown = VisibleFor(g, g.extraHidden);
    for (size_t i = 0; i < g.slots.size(); i++)
    {
        const UINT id = IdOf(g.slots[i].name);
        HWND tb = id ? BarHolding(g, id) : nullptr;
        if (tb && (SendMessageW(tb, TB_ISBUTTONHIDDEN, id, 0) == 0) != shown[i]) // 変わる物だけ（ちらつかせない）
            SendMessageW(tb, TB_HIDEBUTTON, id, MAKELONG(!shown[i], 0));
    }
}

void ToolbarApplyVisible(ToolbarSet set, std::function<bool(UINT)> extraHidden)
{
    Of(set).extraHidden = std::move(extraHidden);
    ApplyVisible(Of(set));
}

int ToolbarWidthFor(ToolbarSet set, const std::function<bool(UINT)>& extraHidden)
{
    const Group& g = Of(set);
    const std::vector<bool> shown = VisibleFor(g, extraHidden);
    int w = 0;
    for (size_t i = 0; i < g.slots.size(); i++)
    {
        const UINT id = IdOf(g.slots[i].name);
        HWND tb = shown[i] ? BarHolding(g, id) : nullptr;
        TBBUTTON b = {};
        if (!tb || !SendMessageW(tb, TB_GETBUTTON, SendMessageW(tb, TB_COMMANDTOINDEX, id, 0), (LPARAM)&b)) continue;
        w += (b.fsStyle & BTNS_SEP) ? b.iBitmap : LOWORD(SendMessageW(tb, TB_GETBUTTONSIZE, 0, 0));
    }
    return w;
}

RECT ToolbarVisibleRect(HWND tb)
{
    RECT all = {};
    const int count = (int)SendMessageW(tb, TB_BUTTONCOUNT, 0, 0);
    for (int i = 0; i < count; i++)
    {
        TBBUTTON b = {};
        RECT rc = {};
        SendMessageW(tb, TB_GETBUTTON, i, (LPARAM)&b);
        if (!(b.fsState & TBSTATE_HIDDEN) && SendMessageW(tb, TB_GETITEMRECT, i, (LPARAM)&rc)) UnionRect(&all, &all, &rc);
    }
    return all;
}

// 中の子の窓（拡大率の数字・星）も一緒に描き直す。ツールバーだけだと、背景で数字が消える
static void Redraw(const Group& g)
{
    for (HWND tb : g.tb) RedrawWindow(tb, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

// ボタンを並びの窓・順番に合わせる
static void PlaceButtons(Group& g)
{
    const int split = SplitOf(g);
    bool crossed = false;
    for (int i = 0; i < (int)g.slots.size(); i++)
    {
        if (i == split) continue;
        const UINT id = IdOf(g.slots[i].name);
        HWND to = g.tb[i > split], from = BarHolding(g, id);
        if (!from || from == to) continue;
        TBBUTTON b = {};
        const LRESULT index = SendMessageW(from, TB_COMMANDTOINDEX, id, 0);
        SendMessageW(from, TB_GETBUTTON, index, (LPARAM)&b); // 押された・灰色・隠れたの状態も一緒に移る
        SendMessageW(from, TB_DELETEBUTTON, index, 0);
        SendMessageW(to, TB_ADDBUTTONS, 1, (LPARAM)&b);
        crossed = true;
    }
    for (int i = 0; i < (int)g.slots.size(); i++)
    {
        if (i == split) continue;
        HWND tb = g.tb[i > split];
        const int to = i > split ? i - split - 1 : i;
        const int from = (int)SendMessageW(tb, TB_COMMANDTOINDEX, IdOf(g.slots[i].name), 0);
        if (from >= 0 && from != to) SendMessageW(tb, TB_MOVEBUTTON, from, to);
    }
    if (crossed && &g == &Of(ToolbarSet::Nav)) SizeNavBarButtons(); // ▼ のあるボタンが移ると、窓全体のボタンの大きさが変わる
}

static void Relayout(const Group& g)
{
    LayoutChildren(g_app.wnd.hwndMain);
    LayoutViewerToolbarLabels();
    Redraw(g);
}

static void ApplySlots(Group& g)
{
    PlaceButtons(g);
    ApplyVisible(g);
}

static void SaveSlots(const Group& g)
{
    AppSettings s;
    LoadSettings(s);
    s.*g.setting = SerializeToolbarLayout(g.slots, g.defaults, kHiddenAtFirst);
    SaveSettings(s);
    InvalidateSettingsCache();
}

void ToolbarCustomReload()
{
    for (Group& g : g_groups)
    {
        if (!g.setting) continue;
        g.slots = ParseToolbarLayout(GetCachedSettings().*g.setting, g.defaults, kHiddenAtFirst);
        ApplySlots(g);
    }
}

// === 編集中の説明の枠 ===
// 何をすればよいかと、終わり方を出しておく。ビューアー（Direct2D・動画）の上に確実に出るよう、メインの窓に付いた別の窓にする

static HWND g_help = nullptr;
static bool g_helpHot = false, g_helpDown = false; // 「編集を終える」のボタン
constexpr int kHelpPad = 18, kHelpGap = 12;

struct HelpLayout { SIZE size; RECT title, text, button; };

static HelpLayout MeasureHelp(HDC hdc)
{
    HelpLayout l = {};
    RECT title = {}, text = {}, done = {};
    HGDIOBJ old = SelectObject(hdc, g_uiFontBold);
    DrawTextW(hdc, I18nGet(L"toolbar.help.title").c_str(), -1, &title, DT_CALCRECT | DT_NOPREFIX);
    SelectObject(hdc, g_uiFont);
    DrawTextW(hdc, I18nGet(L"toolbar.help").c_str(), -1, &text, DT_CALCRECT | DT_NOPREFIX | DT_EXTERNALLEADING);
    DrawTextW(hdc, I18nGet(L"toolbar.done").c_str(), -1, &done, DT_CALCRECT | DT_NOPREFIX);
    SelectObject(hdc, old);
    const int bw = done.right + 40, bh = done.bottom + 12;
    const int w = std::max({ title.right, text.right, (LONG)bw });
    l.title = title;
    OffsetRect(&l.title, kHelpPad, kHelpPad);
    l.text = text;
    OffsetRect(&l.text, kHelpPad, l.title.bottom + kHelpGap);
    l.button = { kHelpPad + (w - bw) / 2, l.text.bottom + kHelpGap, kHelpPad + (w + bw) / 2, l.text.bottom + kHelpGap + bh };
    l.size = { w + 2 * kHelpPad, l.button.bottom + kHelpPad };
    return l;
}

static void PaintHelp(HWND hwnd, HDC hdc)
{
    const HelpLayout l = MeasureHelp(hdc);
    const bool dark = ThemeIsDark();
    const COLORREF back = dark ? ThemeColor(ThemeRole::Panel) : GetSysColor(COLOR_WINDOW);
    const COLORREF text = dark ? ThemeColor(ThemeRole::Text) : GetSysColor(COLOR_WINDOWTEXT);
    const COLORREF accent = dark ? ThemeColor(ThemeRole::Link) : GetSysColor(COLOR_HIGHLIGHT); // ツールバーの枠と同じ色
    RECT rc;
    GetClientRect(hwnd, &rc);
    HBRUSH backBrush = CreateSolidBrush(back), accentBrush = CreateSolidBrush(accent);
    FillRect(hdc, &rc, backBrush);
    for (int i = 0; i < 2; i++, InflateRect(&rc, -1, -1)) FrameRect(hdc, &rc, accentBrush);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, text);
    HGDIOBJ old = SelectObject(hdc, g_uiFontBold);
    RECT r = l.title;
    DrawTextW(hdc, I18nGet(L"toolbar.help.title").c_str(), -1, &r, DT_NOPREFIX);
    SelectObject(hdc, g_uiFont);
    r = l.text;
    DrawTextW(hdc, I18nGet(L"toolbar.help").c_str(), -1, &r, DT_NOPREFIX | DT_EXTERNALLEADING);
    r = l.button;
    if (g_helpHot || g_helpDown) FillRect(hdc, &r, accentBrush);
    else FrameRect(hdc, &r, accentBrush);
    SetTextColor(hdc, g_helpHot || g_helpDown ? (dark ? back : GetSysColor(COLOR_HIGHLIGHTTEXT)) : text);
    DrawTextW(hdc, I18nGet(L"toolbar.done").c_str(), -1, &r, DT_NOPREFIX | DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, old);
    DeleteObject(backBrush);
    DeleteObject(accentBrush);
}

static LRESULT CALLBACK HelpProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    auto onButton = [&] {
        HDC hdc = GetDC(hwnd);
        const RECT button = MeasureHelp(hdc).button;
        ReleaseDC(hwnd, hdc);
        return PtInRect(&button, { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) }) != FALSE;
    };
    switch (msg)
    {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE; // キー（Esc）はメインの窓に届くまま
    case WM_ERASEBKGND: return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        PaintHelp(hwnd, BeginPaint(hwnd, &ps));
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE:
    {
        TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
        const bool hot = onButton();
        if (hot != g_helpHot) { g_helpHot = hot; InvalidateRect(hwnd, nullptr, FALSE); }
        return 0;
    }
    case WM_MOUSELEAVE:
        g_helpHot = false;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_LBUTTONDOWN:
        g_helpDown = onButton();
        if (g_helpDown) { SetCapture(hwnd); InvalidateRect(hwnd, nullptr, FALSE); }
        return 0;
    case WM_LBUTTONUP:
    {
        const bool done = g_helpDown && onButton();
        if (GetCapture() == hwnd) ReleaseCapture();
        if (done) ToolbarArrangeEnd(); // この窓も閉じる
        return 0;
    }
    case WM_CAPTURECHANGED:
        g_helpDown = false;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_DESTROY:
        g_help = nullptr;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ツールバーのすぐ下の、メインの窓の左右の真ん中に置く
void ToolbarArrangeFollow()
{
    if (!g_help) return;
    HDC hdc = GetDC(g_help);
    const SIZE size = MeasureHelp(hdc).size;
    ReleaseDC(g_help, hdc);
    RECT rc;
    GetClientRect(g_app.wnd.hwndMain, &rc);
    MapWindowPoints(g_app.wnd.hwndMain, nullptr, (POINT*)&rc, 2);
    int top = rc.top;
    for (const Group& g : g_groups)
        for (HWND tb : g.tb)
        {
            RECT r;
            if (tb && IsWindowVisible(tb) && GetAncestor(tb, GA_ROOT) == g_app.wnd.hwndMain && GetWindowRect(tb, &r)) top = std::max(top, (int)r.bottom);
        }
    SetWindowPos(g_help, nullptr, (rc.left + rc.right - size.cx) / 2, top + 24, size.cx, size.cy, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void ShowHelp(bool show)
{
    if (!show)
    {
        if (g_help) DestroyWindow(g_help);
        return;
    }
    WNDCLASSW wc = {};
    wc.style = CS_DROPSHADOW;
    wc.lpfnWndProc = HelpProc;
    wc.hInstance = g_app.hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"KarikariToolbarHelp";
    RegisterClassW(&wc); // 2 回目からは失敗してよい（もう登録してある）
    g_helpHot = g_helpDown = false;
    g_help = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, wc.lpszClassName, I18nGet(L"toolbar.help.title").c_str(), WS_POPUP,
        0, 0, 0, 0, g_app.wnd.hwndMain, nullptr, g_app.hInstance, nullptr);
    if (!g_help) return;
    ToolbarArrangeFollow();
    ShowWindow(g_help, SW_SHOWNOACTIVATE);
    UpdateWindow(g_help); // 白いままの瞬間を見せない
}

// === 並べ替え ===

static void SetArranging(bool on)
{
    if (on == g_arranging) return;
    g_arranging = on;
    g_dragId = 0;
    g_dragBar = nullptr;
    for (const Group& g : g_groups) Redraw(g);
    ShowHelp(on);
}

bool ToolbarArranging() { return g_arranging; }
void ToolbarArrangeBegin()
{
    if (IsIconic(g_app.wnd.hwndMain)) ShowWindow(g_app.wnd.hwndMain, SW_RESTORE); // 切り離した窓から始めた時。案内はメインに出す
    SetArranging(true);
}
void ToolbarArrangeEnd() { SetArranging(false); }

bool ToolbarArrangeInput(const MSG& msg)
{
    if (!g_arranging) return false;
    if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE)
    {
        if (g_dragBar && GetCapture() == g_dragBar) ReleaseCapture();
        ToolbarArrangeEnd();
        return true;
    }
    return false;
}

// 出ている物のうち x の所にある物の番号（コマンド）。無ければ 0
static UINT ItemAt(HWND tb, int x)
{
    const int count = (int)SendMessageW(tb, TB_BUTTONCOUNT, 0, 0);
    for (int i = 0; i < count; i++)
    {
        RECT rc = {};
        TBBUTTON b = {};
        SendMessageW(tb, TB_GETBUTTON, i, (LPARAM)&b);
        if (!(b.fsState & TBSTATE_HIDDEN) && SendMessageW(tb, TB_GETITEMRECT, i, (LPARAM)&rc) && x >= rc.left && x < rc.right) return b.idCommand;
    }
    return 0;
}

// 左右の組の間の真ん中より右か（画面の x）
static bool OnRightSide(const Group& g, int screenX)
{
    RECT l, r;
    GetWindowRect(g.tb[0], &l);
    GetWindowRect(g.tb[1], &r);
    return screenX > (l.left + ToolbarVisibleRect(g.tb[0]).right + r.left) / 2;
}

// つかんだ物を x（画面の座標）の所へ動かす。隣の真ん中を越えたら入れ替わる
static void DragTo(Group& g, int screenX)
{
    const int count = (int)g.slots.size(), split = SplitOf(g);
    int from = 0;
    while (from < count && IdOf(g.slots[from].name) != g_dragId) from++;
    if (from == count) return;

    const bool right = OnRightSide(g, screenX);
    const bool cross = right != (from > split);
    HWND tb = g.tb[right];
    POINT pt = { screenX, 0 };
    ScreenToClient(tb, &pt);
    const int end = right ? count : split;
    int at = cross ? end : from; // この番号の前に入れる
    for (int i = right ? split + 1 : 0; i < end; i++)
    {
        RECT rc = {};
        const UINT id = IdOf(g.slots[i].name);
        if (i == from || SendMessageW(tb, TB_ISBUTTONHIDDEN, id, 0) || !SendMessageW(tb, TB_GETRECT, id, (LPARAM)&rc)) continue;
        const int mid = (rc.left + rc.right) / 2;
        if ((cross || i < from) && pt.x < mid) { at = i; break; }
        if (!cross && i > from && pt.x > mid) at = i + 1;
    }
    if (at == from) return;
    const ToolbarSlot moved = g.slots[from];
    g.slots.erase(g.slots.begin() + from);
    g.slots.insert(g.slots.begin() + (at > from ? at - 1 : at), moved);
    PlaceButtons(g);
    if (cross)
    {
        ApplyVisible(g);
        Relayout(g); // 左右の窓の幅が変わる
        return;
    }
    LayoutViewerToolbarLabels();
    Redraw(g);
}

static LRESULT CALLBACK ArrangeProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, ArrangeProc, id);
    Group* g = GroupOf(hwnd);
    if (!g_arranging || !g) return DefSubclassProc(hwnd, msg, wParam, lParam);
    switch (msg)
    {
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        if (const UINT item = ItemAt(hwnd, GET_X_LPARAM(lParam)))
        {
            g_dragBar = hwnd;
            g_dragId = item;
            SetCapture(hwnd);
            Redraw(*g);
        }
        return 0;
    case WM_MOUSEMOVE:
        if (g_dragBar == hwnd)
        {
            POINT pt = { GET_X_LPARAM(lParam), 0 };
            ClientToScreen(hwnd, &pt);
            DragTo(*g, pt.x);
        }
        return 0;
    case WM_LBUTTONUP:
        if (GetCapture() == hwnd) ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        if (g_dragBar == hwnd)
        {
            g_dragBar = nullptr;
            g_dragId = 0;
            // 区切りの番号を左から付け直す（設定に残す形と揃える）
            g->slots = ParseToolbarLayout(SerializeToolbarLayout(g->slots, g->defaults), g->defaults);
            ApplySlots(*g);
            SaveSlots(*g);
            Relayout(*g);
        }
        return 0;
    case WM_SETCURSOR:
        SetCursor(LoadCursorW(nullptr, IDC_SIZEALL));
        return TRUE;
    case WM_PAINT:
    {
        const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        // 並べ替え中の枠と、つかんでいる物の枠
        HDC hdc = GetDC(hwnd);
        HBRUSH brush = CreateSolidBrush(ThemeIsDark() ? ThemeColor(ThemeRole::Link) : GetSysColor(COLOR_HIGHLIGHT));
        RECT rc;
        GetClientRect(hwnd, &rc);
        FrameRect(hdc, &rc, brush);
        if (g_dragId && GroupOf(g_dragBar) == g && SendMessageW(hwnd, TB_GETRECT, g_dragId, (LPARAM)&rc))
            for (int i = 0; i < 2; i++, InflateRect(&rc, -1, -1)) FrameRect(hdc, &rc, brush);
        DeleteObject(brush);
        ReleaseDC(hwnd, hdc);
        return r;
    }
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

void ToolbarCustomAttach(ToolbarSet set, HWND left, HWND right)
{
    Group& g = Of(set);
    if (!left || !right || g.setting) return;
    g.tb[0] = left;
    g.tb[1] = right;
    g.setting = set == ToolbarSet::Nav ? &AppSettings::navBarButtons : &AppSettings::viewerToolbarButtons;
    AppendNames(left, g.defaults);
    g.defaults.push_back(kSplit);
    AppendNames(right, g.defaults);
    g.slots = ParseToolbarLayout(L"", g.defaults, kHiddenAtFirst);
    for (HWND tb : g.tb) SetWindowSubclass(tb, ArrangeProc, 0x7463, 0);
}

void ToolbarCustomMenu(POINT pt, ToolbarSet set)
{
    constexpr UINT kDone = 1, kReset = 2, kFirst = 10;
    Group& g = Of(set);

    // 続けて選べるよう、出す・隠すを選んだ後は同じ所にもう一度出す
    for (;;)
    {
        HMENU menu = CreatePopupMenu();
        std::vector<ToolbarSlot*> items;
        for (ToolbarSlot& s : g.slots)
        {
            if (s.name == kSplit && !items.empty()) AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
            const wchar_t *action, *label;
            const UINT id = IdOf(s.name);
            if (!ToolbarItemName(ToolbarCommand(id), action, label) || (id == kToolbarRatingId && !GetCachedSettings().starRating)) continue;
            AppendMenuW(menu, MF_STRING | (s.hidden ? 0u : MF_CHECKED), kFirst + items.size(), I18nGet(label).c_str());
            items.push_back(&s);
        }
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, kReset, I18nGet(L"toolbar.reset").c_str());
        AppendMenuW(menu, MF_STRING, kDone, I18nGet(L"toolbar.done").c_str());
        const UINT cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, g_app.wnd.hwndMain, nullptr);
        DestroyMenu(menu);

        if (cmd == kDone) ToolbarArrangeEnd();
        if (cmd != kReset && (cmd < kFirst || cmd >= kFirst + items.size())) return;
        if (cmd == kReset) g.slots = ParseToolbarLayout(L"", g.defaults, kHiddenAtFirst);
        else items[cmd - kFirst]->hidden = !items[cmd - kFirst]->hidden;
        ApplySlots(g);
        SaveSlots(g);
        Relayout(g);
        if (cmd == kReset) return;
    }
}
