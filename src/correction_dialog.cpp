#include "correction_dialog.h"
#include "correction_view.h"
#include "command.h"
#include "context_menu.h"
#include "detach.h"
#include "i18n.h"
#include "theme.h"
#include <commctrl.h>
#include <uxtheme.h>
#include <windowsx.h>

extern HFONT g_uiFont;

enum : int {
    ID_ON = 100, ID_OWN, ID_PRESET, ID_SAVE, ID_DELETE, ID_TAB, ID_COMPARE, ID_RESET, ID_CLOSE,
    ID_GRAY, ID_TONE, ID_INVERT, ID_CHANNEL, ID_CURVE, ID_CURVE_RESET,
    ID_SLIDER = 200, ID_VALUE = 300,
};
enum TabPage { TabBasic, TabColor, TabTone, TabEdge, TabCount };
constexpr UINT WM_REBUILD = WM_APP + 1;
constexpr UINT_PTR kSyncTimer = 1, kSaveTimer = 2;

struct SliderDef { int tab; const wchar_t* key; int CorrectionParams::* member; int div; }; // div: 出す時に割る数
static const SliderDef kSliders[] = {
    { TabBasic, L"corr.auto", &CorrectionParams::autoLevel, 1 },
    { TabBasic, L"corr.brightness", &CorrectionParams::brightness, 1 },
    { TabBasic, L"corr.contrast", &CorrectionParams::contrast, 1 },
    { TabBasic, L"corr.sharpen", &CorrectionParams::sharpen, 1 },
    { TabColor, L"corr.paper", &CorrectionParams::paper, 1 },
    { TabColor, L"corr.temperature", &CorrectionParams::temperature, 1 },
    { TabColor, L"corr.saturation", &CorrectionParams::saturation, 1 },
    { TabTone, L"corr.gamma", &CorrectionParams::gamma, 100 },
    { TabTone, L"corr.inblack", &CorrectionParams::inBlack, 1 },
    { TabTone, L"corr.inwhite", &CorrectionParams::inWhite, 1 },
    { TabTone, L"corr.outblack", &CorrectionParams::outBlack, 1 },
    { TabTone, L"corr.outwhite", &CorrectionParams::outWhite, 1 },
    { TabEdge, L"corr.sharpen", &CorrectionParams::sharpen, 1 },
    { TabEdge, L"corr.radius", &CorrectionParams::sharpRadius, 10 },
    { TabEdge, L"corr.threshold", &CorrectionParams::sharpThreshold, 1 },
    { TabEdge, L"corr.blur", &CorrectionParams::blur, 10 },
};

static HWND g_dlg = nullptr;
static HFONT g_font = nullptr;
static int g_tab = TabBasic, g_channel = 0;
static POINT g_pos = { INT_MIN, INT_MIN }; // 前に閉じた所
static std::vector<HWND> g_pages[TabCount];
static int g_pageBottom[TabCount] = {};
static int g_unit = 16;                     // 文字の高さ
static int g_dragPoint = -1;
static int g_statsShown = -1;
static std::wstring g_keyShown;
static bool g_filling = false;

static const CorrectionField& FieldOf(int CorrectionParams::* m)
{
    for (const auto& f : kCorrectionFields) if (f.member == m) return f;
    return kCorrectionFields[0];
}

// ガンマは 1.0 を真ん中にし、左右で同じ倍率ずつ変わるようにする
static int ToPos(const SliderDef& s, int v)
{
    return s.member == &CorrectionParams::gamma ? (int)std::lround(100 * std::log(v / 100.0) / std::log(5.0)) : v;
}
static int FromPos(const SliderDef& s, int pos)
{
    return s.member == &CorrectionParams::gamma ? std::clamp((int)std::lround(100 * std::pow(5.0, pos / 100.0)), 20, 500) : pos;
}

static std::wstring ValueText(const SliderDef& s, int v)
{
    if (s.div == 1) return std::to_wstring(v);
    wchar_t buf[32];
    swprintf_s(buf, s.div == 10 ? L"%.1f" : L"%.2f", v / (double)s.div);
    return buf;
}

static void SetText(HWND h, const std::wstring& text)
{
    wchar_t old[64] = {};
    GetWindowTextW(h, old, 64);
    if (text != old) SetWindowTextW(h, text.c_str());
}

// === 値 → 窓 ===

static void FillPresets()
{
    HWND combo = GetDlgItem(g_dlg, ID_PRESET);
    SendMessageW(combo, WM_SETREDRAW, FALSE, 0);
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    auto add = [&](const std::wstring& s) { SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)s.c_str()); };
    add(I18nGet(L"corr.preset.custom"));
    add(I18nGet(L"corr.preset.none"));
    for (const auto& b : kBuiltinCorrections) add(I18nGet(b.nameKey));
    for (const auto& p : CorrectionPresets()) add(p.name);
    SendMessageW(combo, WM_SETREDRAW, TRUE, 0);
}

constexpr int kFirstBuiltin = 2;
constexpr int kFirstUser = kFirstBuiltin + (int)(sizeof(kBuiltinCorrections) / sizeof(kBuiltinCorrections[0]));

static bool PresetAt(int index, CorrectionParams& p)
{
    if (index == 1) p = {};
    else if (index >= kFirstBuiltin && index < kFirstUser) p = CorrectionFromText(kBuiltinCorrections[index - kFirstBuiltin].value);
    else if (index >= kFirstUser && index - kFirstUser < (int)CorrectionPresets().size()) p = CorrectionPresets()[index - kFirstUser].params;
    else return false;
    return true;
}

static void Fill()
{
    if (!g_dlg) return;
    g_filling = true;
    const CorrectionState& s = CorrectionCurrent();
    const CorrectionParams& p = s.params;
    CheckDlgButton(g_dlg, ID_ON, s.enabled);
    CheckDlgButton(g_dlg, ID_OWN, CorrectionHasOwn());
    EnableWindow(GetDlgItem(g_dlg, ID_OWN), !CorrectionBookKey().empty());
    int preset = 0;
    CorrectionParams q;
    const int count = kFirstUser + (int)CorrectionPresets().size();
    // 自分のプリセットを先に見る（元からある物と同じ値で保存した時も、その名前を出す）
    for (int i = count - 1; i > 0 && !preset; i--) if (PresetAt(i, q) && q == p) preset = i;
    if ((int)SendDlgItemMessageW(g_dlg, ID_PRESET, CB_GETCURSEL, 0, 0) != preset) SendDlgItemMessageW(g_dlg, ID_PRESET, CB_SETCURSEL, preset, 0);
    EnableWindow(GetDlgItem(g_dlg, ID_DELETE), preset >= kFirstUser);
    EnableWindow(GetDlgItem(g_dlg, ID_RESET), p != CorrectionParams());
    for (int i = 0; i < (int)_countof(kSliders); i++)
    {
        const SliderDef& d = kSliders[i];
        HWND h = GetDlgItem(g_dlg, ID_SLIDER + i);
        if (SendMessageW(h, TBM_GETPOS, 0, 0) != ToPos(d, p.*d.member)) SendMessageW(h, TBM_SETPOS, TRUE, ToPos(d, p.*d.member));
        SetText(GetDlgItem(g_dlg, ID_VALUE + i), ValueText(d, p.*d.member));
    }
    CheckDlgButton(g_dlg, ID_GRAY, p.tone == ToneGray);
    CheckDlgButton(g_dlg, ID_INVERT, p.invert);
    SendDlgItemMessageW(g_dlg, ID_TONE, CB_SETCURSEL, p.tone, 0);
    EnableWindow(GetDlgItem(g_dlg, ID_CURVE_RESET), !p.curve[g_channel].empty());
    InvalidateRect(GetDlgItem(g_dlg, ID_CURVE), nullptr, FALSE);
    g_keyShown = CorrectionBookKey();
    g_filling = false;
}

void CorrectionDialogSync() { Fill(); }

// === 窓 → 値 ===

// 値を変える。オフのままだと動かしても何も起きないので、自動でオンにする
template <typename Fn> static void Edit(Fn fn)
{
    CorrectionState s = CorrectionCurrent();
    const CorrectionParams before = s.params;
    fn(s.params);
    if (s.params == before) return;
    s.enabled = true;
    CorrectionSet(s);
    Fill();
    SetTimer(g_dlg, kSaveTimer, 700, nullptr); // 動かすたびにファイルへ書かない
}

static void SetSlider(int i, int v)
{
    const SliderDef& d = kSliders[i];
    Edit([&](CorrectionParams& p) {
        p.*d.member = v;
        // 黒と白の基準が入れ替わらないように、相手を押していく
        if (d.member == &CorrectionParams::inBlack) p.inWhite = std::max(p.inWhite, p.inBlack + 1);
        if (d.member == &CorrectionParams::inWhite) p.inBlack = std::min(p.inBlack, p.inWhite - 1);
    });
}

// === トーンカーブ ===

static RECT CurveArea(HWND h)
{
    RECT rc;
    GetClientRect(h, &rc);
    InflateRect(&rc, -6, -6);
    return rc;
}

static POINT CurveToPx(const RECT& a, double x, double y) // 0〜255
{
    return { a.left + (LONG)std::lround(x * (a.right - a.left - 1) / 255), a.bottom - 1 - (LONG)std::lround(y * (a.bottom - a.top - 1) / 255) };
}

static CurvePoint PxToCurve(const RECT& a, int x, int y)
{
    return { std::clamp(MulDiv(x - a.left, 255, a.right - a.left - 1), 0, 255),
             std::clamp(MulDiv(a.bottom - 1 - y, 255, a.bottom - a.top - 1), 0, 255) };
}

// 何も置いていない時も、両端の 2 点は動かせる
static ToneCurve ShownCurve()
{
    ToneCurve c = CorrectionCurrent().params.curve[g_channel];
    if (c.empty()) c = { { 0, 0 }, { 255, 255 } };
    return c;
}

static int PointAt(const ToneCurve& c, const RECT& a, int x, int y)
{
    int found = -1, best = std::max(9, g_unit * 2 / 3);
    for (int i = 0; i < (int)c.size(); i++)
    {
        const POINT p = CurveToPx(a, c[i].x, c[i].y);
        const int d = std::max(std::abs(p.x - x), std::abs(p.y - y));
        if (d < best) { best = d; found = i; }
    }
    return found;
}

static void StoreCurve(const ToneCurve& c)
{
    Edit([&](CorrectionParams& p) { p.curve[g_channel] = NormalizeCurve(c); });
}

static void PaintCurve(HWND h, HDC target)
{
    RECT rc;
    GetClientRect(h, &rc);
    HDC hdc = CreateCompatibleDC(target);
    HBITMAP bmp = CreateCompatibleBitmap(target, rc.right, rc.bottom);
    HGDIOBJ oldBmp = SelectObject(hdc, bmp);
    const bool dark = ThemeIsDark();
    const COLORREF back = dark ? ThemeColor(ThemeRole::Panel) : RGB(255, 255, 255);
    const COLORREF grid = dark ? RGB(0x48, 0x48, 0x48) : RGB(0xDD, 0xDD, 0xDD), bars = dark ? RGB(0x5A, 0x5A, 0x5A) : RGB(0xC4, 0xC8, 0xCE);
    static const COLORREF kLine[4] = { 0, RGB(0xE0, 0x4A, 0x4A), RGB(0x35, 0xA0, 0x50), RGB(0x3C, 0x82, 0xF0) };
    const COLORREF line = g_channel ? kLine[g_channel] : dark ? RGB(0xE8, 0xE8, 0xE8) : RGB(0x20, 0x20, 0x20);
    auto fill = [&](const RECT& r, COLORREF c) { SetDCBrushColor(hdc, c); FillRect(hdc, &r, (HBRUSH)GetStockObject(DC_BRUSH)); };
    fill(rc, back);
    const RECT a = CurveArea(h);

    // 今のページの明るさの分布。真っ白な紙の山だけが高くならないよう、平方根で出す
    int version = 0;
    if (const PageStats* s = CorrectionPageStats(version))
    {
        float top = 0;
        for (float v : s->histogram) top = std::max(top, std::sqrt(v));
        for (LONG x = a.left; top > 0 && x < a.right; x++)
        {
            const int i = std::min(255L, (x - a.left) * 256 / (a.right - a.left));
            const RECT bar = { x, a.bottom - (LONG)(std::sqrt(s->histogram[i]) / top * (a.bottom - a.top)), x + 1, a.bottom };
            fill(bar, bars);
        }
    }
    g_statsShown = version;
    SelectObject(hdc, GetStockObject(DC_PEN));
    SetDCPenColor(hdc, grid);
    for (int i = 0; i <= 4; i++)
    {
        const POINT p = CurveToPx(a, i * 255 / 4.0, i * 255 / 4.0);
        MoveToEx(hdc, p.x, a.top, nullptr); LineTo(hdc, p.x, a.bottom);
        MoveToEx(hdc, a.left, p.y, nullptr); LineTo(hdc, a.right, p.y);
    }
    const ToneCurve c = ShownCurve();
    const CurveEval f(c);
    HPEN pen = CreatePen(PS_SOLID, 2, line);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    for (int i = 0; i < 256; i++)
    {
        const POINT p = CurveToPx(a, i, f(i / 255.0) * 255);
        if (i) LineTo(hdc, p.x, p.y); else MoveToEx(hdc, p.x, p.y, nullptr);
    }
    for (int i = 0; i < (int)c.size(); i++)
    {
        const POINT p = CurveToPx(a, c[i].x, c[i].y);
        const RECT dot = { p.x - 4, p.y - 4, p.x + 5, p.y + 5 }, in = { p.x - 2, p.y - 2, p.x + 3, p.y + 3 };
        fill(dot, line);
        if (i != g_dragPoint) fill(in, back);
    }
    SelectObject(hdc, oldPen);
    DeleteObject(pen);
    SetDCBrushColor(hdc, dark ? ThemeColor(ThemeRole::Border) : RGB(0xB0, 0xB0, 0xB0));
    FrameRect(hdc, &rc, (HBRUSH)GetStockObject(DC_BRUSH));
    BitBlt(target, 0, 0, rc.right, rc.bottom, hdc, 0, 0, SRCCOPY);
    SelectObject(hdc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(hdc);
}

static LRESULT CALLBACK CurveProc(HWND h, UINT msg, WPARAM wParam, LPARAM lParam)
{
    const int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
    switch (msg)
    {
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        PaintCurve(h, BeginPaint(h, &ps));
        EndPaint(h, &ps);
        return 0;
    }
    case WM_PRINTCLIENT:
        PaintCurve(h, (HDC)wParam);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_LBUTTONDOWN:
    {
        const RECT a = CurveArea(h);
        ToneCurve c = ShownCurve();
        g_dragPoint = PointAt(c, a, x, y);
        if (g_dragPoint < 0)
        {
            const CurvePoint n = PxToCurve(a, x, y);
            if ((int)c.size() >= kMaxCurvePoints || n.x <= 0 || n.x >= 255) return 0;
            const auto it = std::find_if(c.begin(), c.end(), [&](const CurvePoint& p) { return p.x >= n.x; });
            if (it != c.end() && it->x == n.x) return 0;
            g_dragPoint = (int)(it - c.begin());
            c.insert(it, n);
            StoreCurve(c);
        }
        SetCapture(h);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    case WM_MOUSEMOVE:
        if (GetCapture() == h && g_dragPoint >= 0)
        {
            ToneCurve c = ShownCurve();
            CurvePoint n = PxToCurve(CurveArea(h), x, y);
            const int last = (int)c.size() - 1;
            if (g_dragPoint > last) return 0; // まっすぐの上に置いた点が、まとめて省かれた
            // 両端は上下だけ。間の点は隣を越えない
            n.x = g_dragPoint == 0 ? 0 : g_dragPoint == last ? 255 : std::clamp(n.x, c[g_dragPoint - 1].x + 1, c[g_dragPoint + 1].x - 1);
            c[g_dragPoint] = n;
            StoreCurve(c);
        }
        return 0;
    case WM_LBUTTONUP:
    case WM_CAPTURECHANGED:
        g_dragPoint = -1;
        if (msg == WM_LBUTTONUP && GetCapture() == h) ReleaseCapture();
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_RBUTTONUP:
    {
        ToneCurve c = ShownCurve();
        const int i = PointAt(c, CurveArea(h), x, y);
        if (i < 0) return 0;
        if (i == 0) c[i] = { 0, 0 };
        else if (i == (int)c.size() - 1) c[i] = { 255, 255 };
        else c.erase(c.begin() + i);
        StoreCurve(c);
        return 0;
    }
    }
    return DefWindowProcW(h, msg, wParam, lParam);
}

// === 部品 ===

// 押している間だけ元の絵（マウスでも Space でも、押された見た目の間）
static LRESULT CALLBACK CompareProc(HWND h, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    if (msg == BM_SETSTATE) CorrectionPeekOriginal(wParam != FALSE);
    if (msg == WM_NCDESTROY) { CorrectionPeekOriginal(false); RemoveWindowSubclass(h, CompareProc, id); }
    return DefSubclassProc(h, msg, wParam, lParam);
}

// つまみの右クリックで、その項目だけ初期の値に戻す
static LRESULT CALLBACK SliderProc(HWND h, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR index)
{
    if (msg == WM_RBUTTONUP) { SetSlider((int)index, CorrectionParams().*kSliders[index].member); return 0; }
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(h, SliderProc, id);
    return DefSubclassProc(h, msg, wParam, lParam);
}

static SIZE TextSize(const std::wstring& s)
{
    HDC hdc = GetDC(nullptr);
    HGDIOBJ old = SelectObject(hdc, g_font);
    SIZE size = {};
    GetTextExtentPoint32W(hdc, s.c_str(), (int)s.size(), &size);
    SelectObject(hdc, old);
    ReleaseDC(nullptr, hdc);
    return size;
}

static HWND Make(const wchar_t* cls, const std::wstring& text, DWORD style, int id, RECT r, int tab = -1)
{
    HWND h = CreateWindowExW(0, cls, text.c_str(), WS_CHILD | (tab < 0 ? WS_VISIBLE : 0) | style,
        r.left, r.top, r.right, r.bottom, g_dlg, (HMENU)(INT_PTR)id, g_app.hInstance, nullptr);
    SendMessageW(h, WM_SETFONT, (WPARAM)g_font, TRUE);
    if (tab >= 0) g_pages[tab].push_back(h);
    return h;
}

// タブを替える。中身の高さに合わせて窓も伸び縮みさせる（絵をなるべく隠さない）
static void ShowPage(int tab)
{
    g_tab = tab;
    const int bh = g_unit + 12, pad = g_unit * 3 / 4;
    RECT rc, t;
    HWND hTab = GetDlgItem(g_dlg, ID_TAB);
    GetWindowRect(hTab, &t);
    MapWindowPoints(nullptr, g_dlg, (POINT*)&t, 2);
    SetWindowPos(hTab, nullptr, 0, 0, t.right - t.left, g_pageBottom[tab] - t.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    for (int i = 0; i < TabCount; i++) for (HWND h : g_pages[i]) ShowWindow(h, i == tab ? SW_SHOWNA : SW_HIDE);
    const int y = g_pageBottom[tab] + pad;
    for (int id : { ID_COMPARE, ID_RESET, ID_CLOSE })
    {
        GetWindowRect(GetDlgItem(g_dlg, id), &rc);
        MapWindowPoints(nullptr, g_dlg, (POINT*)&rc, 2);
        SetWindowPos(GetDlgItem(g_dlg, id), nullptr, rc.left, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    RECT win = { 0, 0, t.right + pad, y + bh + pad };
    AdjustWindowRectEx(&win, GetWindowLongW(g_dlg, GWL_STYLE), FALSE, GetWindowLongW(g_dlg, GWL_EXSTYLE));
    SetWindowPos(g_dlg, nullptr, 0, 0, win.right - win.left, win.bottom - win.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    RedrawWindow(g_dlg, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW); // 描きかけを見せない
}

static void BuildControls()
{
    LOGFONTW lf = {};
    GetObjectW(g_uiFont, sizeof(lf), &lf);
    if (I18nGetLang() == L"ru") lf.lfCharSet = RUSSIAN_CHARSET; // 日本語の文字セットのままだと、説明が単語の途中で折り返す
    g_font = CreateFontIndirectW(&lf);
    g_unit = TextSize(L"Ag").cy;
    for (auto& p : g_pages) p.clear();

    const int pad = g_unit * 3 / 4, bh = g_unit + 12, row = g_unit + 14;
    auto T = [](const wchar_t* k) -> const std::wstring& { return I18nGet(k); };
    auto buttonW = [&](const wchar_t* k) { return (int)TextSize(T(k)).cx + g_unit * 3 / 2; };

    int labelW = 0;
    for (const auto& s : kSliders) labelW = std::max(labelW, (int)TextSize(T(s.key)).cx);
    for (const wchar_t* k : { L"corr.tone", L"corr.curve" }) labelW = std::max(labelW, (int)TextSize(T(k)).cx);
    const int valueW = TextSize(L"-1000").cx, sliderW = g_unit * 14;
    const int saveW = buttonW(L"corr.save"), delW = buttonW(L"corr.delete"), presetW = TextSize(T(L"corr.preset")).cx;
    const int compareW = buttonW(L"corr.compare"), resetW = buttonW(L"corr.reset"), closeW = buttonW(L"corr.close");
    const int inner = std::max({ labelW + sliderW + valueW + g_unit * 2 + pad * 2,
        presetW + g_unit * 12 + saveW + delW + pad * 3, compareW + resetW + closeW + pad * 3 });
    const int left = pad, right = pad + inner;

    int y = pad;
    auto check = [&](int id, const wchar_t* k, int x, int tab = -1) {
        Make(L"BUTTON", T(k), WS_TABSTOP | BS_AUTOCHECKBOX, id, { x, y, right - x - (tab < 0 ? 0 : pad), g_unit + 6 }, tab);
        y += g_unit + 10;
    };
    check(ID_ON, L"corr.on", left);
    check(ID_OWN, L"corr.own", left);
    y += 2;
    Make(L"STATIC", T(L"corr.preset"), 0, -1, { left, y + 6, presetW, g_unit + 2 });
    const int comboX = left + presetW + pad, comboR = right - saveW - delW - 12;
    Make(WC_COMBOBOXW, L"", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, ID_PRESET, { comboX, y + 2, comboR - comboX, g_unit * 24 });
    Make(L"BUTTON", T(L"corr.save"), WS_TABSTOP, ID_SAVE, { right - saveW - delW - 6, y, saveW, bh });
    Make(L"BUTTON", T(L"corr.delete"), WS_TABSTOP, ID_DELETE, { right - delW, y, delW, bh });
    y += bh + pad;

    HWND tab = Make(WC_TABCONTROLW, L"", WS_TABSTOP | WS_CLIPSIBLINGS, ID_TAB, { left, y, inner, 100 });
    const wchar_t* const tabKeys[TabCount] = { L"corr.tab.basic", L"corr.tab.color", L"corr.tab.tone", L"corr.tab.edge" };
    for (int i = 0; i < TabCount; i++)
    {
        TCITEMW item = {};
        item.mask = TCIF_TEXT;
        item.pszText = (LPWSTR)T(tabKeys[i]).c_str();
        SendMessageW(tab, TCM_INSERTITEMW, i, (LPARAM)&item);
    }
    RECT item = {};
    TabCtrl_GetItemRect(tab, 0, &item);
    const int top = y + item.bottom + pad, x0 = left + pad, sliderX = x0 + labelW + g_unit / 2, valueX = right - pad - valueW;

    auto label = [&](int t, const wchar_t* k) { Make(L"STATIC", T(k), SS_NOPREFIX, -1, { x0, y + 5, labelW + 2, g_unit + 2 }, t); };
    auto combo = [&](int t, int id, std::initializer_list<const wchar_t*> keys) {
        HWND h = Make(WC_COMBOBOXW, L"", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, id, { sliderX + 4, y + 1, g_unit * 9, g_unit * 14 }, t);
        for (const wchar_t* k : keys) SendMessageW(h, CB_ADDSTRING, 0, (LPARAM)T(k).c_str());
        return h;
    };
    for (int t = 0; t < TabCount; t++)
    {
        y = top;
        if (t == TabColor)
        {
            label(t, L"corr.tone");
            combo(t, ID_TONE, { L"corr.tone.color", L"corr.tone.gray", L"corr.tone.sepia" });
            y += row + 2;
        }
        for (int i = 0; i < (int)_countof(kSliders); i++)
        {
            const SliderDef& s = kSliders[i];
            if (s.tab != t) continue;
            label(t, s.key);
            HWND h = Make(TRACKBAR_CLASSW, T(s.key), WS_TABSTOP | TBS_NOTICKS | TBS_BOTH, ID_SLIDER + i, { sliderX, y, valueX - sliderX - 4, g_unit + 12 }, t);
            const CorrectionField& f = FieldOf(s.member);
            SendMessageW(h, TBM_SETRANGEMIN, FALSE, ToPos(s, f.lo));
            SendMessageW(h, TBM_SETRANGEMAX, FALSE, ToPos(s, f.hi));
            // 範囲を変えただけ・同じ値を入れただけでは、つまみの場所が前のまま。一度動かしてから入れる
            SendMessageW(h, TBM_SETPOS, FALSE, ToPos(s, f.hi));
            SendMessageW(h, TBM_SETPOS, TRUE, ToPos(s, f.lo));
            SendMessageW(h, TBM_SETPAGESIZE, 0, std::max(1, (ToPos(s, f.hi) - ToPos(s, f.lo)) / 20));
            SetWindowSubclass(h, SliderProc, 1, i);
            Make(L"STATIC", L"", SS_RIGHT, ID_VALUE + i, { valueX, y + 5, valueW, g_unit + 2 }, t);
            y += row;
        }
        if (t == TabBasic) { y += 4; check(ID_GRAY, L"corr.gray", x0, t); }
        if (t == TabColor) { y += 4; check(ID_INVERT, L"corr.invert", x0, t); }
        if (t == TabTone)
        {
            y += 4;
            label(t, L"corr.curve");
            SendMessageW(combo(t, ID_CHANNEL, { L"corr.ch.all", L"corr.ch.red", L"corr.ch.green", L"corr.ch.blue" }), CB_SETCURSEL, g_channel, 0);
            const int cw = buttonW(L"corr.curvereset");
            const int resetX = right - pad - cw;
            const bool below = resetX < sliderX + g_unit * 9 + 10; // 言葉が長くて横に入らない時は次の行へ
            if (below) y += row;
            Make(L"BUTTON", T(L"corr.curvereset"), WS_TABSTOP, ID_CURVE_RESET, { resetX, y, cw, bh }, t);
            y += row + 4;
            Make(L"KarikariToneCurve", L"", 0, ID_CURVE, { x0, y, right - pad - x0, g_unit * 11 }, t);
            y += g_unit * 11 + 4;
            RECT note = { 0, 0, right - pad - x0, 0 };
            HDC hdc = GetDC(g_dlg);
            HGDIOBJ old = SelectObject(hdc, g_font);
            DrawTextW(hdc, T(L"corr.curvenote").c_str(), -1, &note, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
            SelectObject(hdc, old);
            ReleaseDC(g_dlg, hdc);
            Make(L"STATIC", T(L"corr.curvenote"), SS_NOPREFIX, -1, { x0, y, right - pad - x0, note.bottom + 2 }, t);
            y += note.bottom + 2;
        }
        g_pageBottom[t] = y + pad;
    }
    SetWindowSubclass(Make(L"BUTTON", T(L"corr.compare"), WS_TABSTOP, ID_COMPARE, { left, 0, compareW, bh }), CompareProc, 1, 0);
    Make(L"BUTTON", T(L"corr.reset"), WS_TABSTOP, ID_RESET, { right - closeW - 6 - resetW, 0, resetW, bh });
    Make(L"BUTTON", T(L"corr.close"), WS_TABSTOP, ID_CLOSE, { right - closeW, 0, closeW, bh });
    FillPresets();
}

static void SavePreset()
{
    wchar_t name[256] = {};
    const int sel = (int)SendDlgItemMessageW(g_dlg, ID_PRESET, CB_GETCURSEL, 0, 0);
    const std::wstring initial = sel >= kFirstUser ? CorrectionPresets()[sel - kFirstUser].name : L"";
    HWND dlg = g_dlg;
    if (!ShowInputDialog(dlg, I18nGet(L"corr.title").c_str(), I18nGet(L"corr.savename").c_str(), name, _countof(name), initial.c_str())) return;
    if (!IsWindow(dlg)) return;
    CorrectionSavePreset(name, CorrectionCurrent().params);
    FillPresets();
    Fill();
}

static INT_PTR CALLBACK DlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    const int id = LOWORD(wParam), code = HIWORD(wParam);
    switch (msg)
    {
    case WM_HSCROLL:
    {
        const int i = GetDlgCtrlID((HWND)lParam) - ID_SLIDER;
        if (lParam && i >= 0 && i < (int)_countof(kSliders) && !g_filling)
        {
            const int pos = (int)SendMessageW((HWND)lParam, TBM_GETPOS, 0, 0);
            if (pos != ToPos(kSliders[i], CorrectionCurrent().params.*kSliders[i].member)) SetSlider(i, FromPos(kSliders[i], pos));
        }
        return TRUE;
    }
    case WM_NOTIFY:
        if (((NMHDR*)lParam)->code == NM_CUSTOMDRAW && ThemeIsDark() && ((NMHDR*)lParam)->idFrom >= ID_SLIDER)
        {
            // ダークでは、つまみの溝が白く目立つので暗く塗る
            auto* cd = (NMCUSTOMDRAW*)lParam;
            LRESULT r = CDRF_DODEFAULT;
            if (cd->dwDrawStage == CDDS_PREPAINT) r = CDRF_NOTIFYITEMDRAW;
            else if (cd->dwDrawStage == CDDS_ITEMPREPAINT && cd->dwItemSpec == TBCD_CHANNEL)
            {
                FillRect(cd->hdc, &cd->rc, ThemeBrush(ThemeRole::Border));
                r = CDRF_SKIPDEFAULT;
            }
            SetWindowLongPtrW(hDlg, DWLP_MSGRESULT, r);
            return TRUE;
        }
        if (((NMHDR*)lParam)->idFrom == ID_TAB && ((NMHDR*)lParam)->code == TCN_SELCHANGE)
            ShowPage(TabCtrl_GetCurSel(((NMHDR*)lParam)->hwndFrom));
        break;
    case WM_COMMAND:
        if (g_filling) break;
        if (id == ID_ON)
        {
            CorrectionState s = CorrectionCurrent();
            s.enabled = IsDlgButtonChecked(hDlg, ID_ON) == BST_CHECKED;
            CorrectionSet(s);
            CorrectionFlush();
        }
        else if (id == ID_OWN)
        {
            CorrectionSetOwn(IsDlgButtonChecked(hDlg, ID_OWN) == BST_CHECKED);
            CorrectionFlush();
            Fill();
        }
        else if (id == ID_PRESET && code == CBN_SELCHANGE)
        {
            CorrectionParams p;
            if (PresetAt((int)SendMessageW((HWND)lParam, CB_GETCURSEL, 0, 0), p)) Edit([&](CorrectionParams& now) { now = p; });
            Fill(); // 「手動で調整」を選んだ時は、今の値の名前に戻す
        }
        else if (id == ID_SAVE) SavePreset();
        else if (id == ID_DELETE)
        {
            const int i = (int)SendDlgItemMessageW(hDlg, ID_PRESET, CB_GETCURSEL, 0, 0) - kFirstUser;
            if (i >= 0 && i < (int)CorrectionPresets().size())
            {
                CorrectionDeletePreset(std::wstring(CorrectionPresets()[i].name)); // 今の値は残るので、押し間違えても保存し直せる
                FillPresets();
                Fill();
                SetFocus(GetDlgItem(hDlg, ID_PRESET));
            }
        }
        else if (id == ID_TONE && code == CBN_SELCHANGE)
        {
            const int tone = (int)SendMessageW((HWND)lParam, CB_GETCURSEL, 0, 0);
            Edit([&](CorrectionParams& p) { p.tone = tone; });
        }
        else if (id == ID_GRAY) Edit([&](CorrectionParams& p) { p.tone = IsDlgButtonChecked(hDlg, ID_GRAY) ? ToneGray : ToneColor; });
        else if (id == ID_INVERT) Edit([&](CorrectionParams& p) { p.invert = IsDlgButtonChecked(hDlg, ID_INVERT) ? 1 : 0; });
        else if (id == ID_CHANNEL && code == CBN_SELCHANGE)
        {
            g_channel = std::clamp((int)SendMessageW((HWND)lParam, CB_GETCURSEL, 0, 0), 0, 3);
            Fill();
        }
        else if (id == ID_CURVE_RESET) Edit([](CorrectionParams& p) { p.curve[g_channel].clear(); });
        else if (id == ID_RESET) { Edit([](CorrectionParams& p) { p = {}; }); SetFocus(GetDlgItem(hDlg, ID_CLOSE)); }
        else if (id == ID_CLOSE || id == IDCANCEL) DestroyWindow(hDlg);
        return TRUE;
    case WM_TIMER:
        if (wParam == kSaveTimer) { KillTimer(hDlg, kSaveTimer); CorrectionFlush(); }
        else if (wParam == kSyncTimer)
        {
            if (g_keyShown != CorrectionBookKey()) Fill(); // 別の本へ移った
            int version = 0;
            CorrectionPageStats(version);
            if (g_tab == TabTone && version != g_statsShown) InvalidateRect(GetDlgItem(hDlg, ID_CURVE), nullptr, FALSE);
        }
        return TRUE;
    case WM_REBUILD:
        DestroyWindow(hDlg);
        ShowCorrectionDialog();
        return TRUE;
    case WM_CLOSE:
        DestroyWindow(hDlg);
        return TRUE;
    case WM_DESTROY:
    {
        RECT rc;
        if (GetWindowRect(hDlg, &rc)) g_pos = { rc.left, rc.top };
        CorrectionFlush();
        CorrectionPeekOriginal(false);
        CorrectionWantStats(false);
        break;
    }
    case WM_NCDESTROY:
        g_dlg = nullptr;
        if (g_font) DeleteObject(g_font);
        g_font = nullptr;
        break;
    }
    return FALSE;
}

bool IsCorrectionDialogOpen() { return g_dlg != nullptr; }

void CorrectionDialogFollowViewer()
{
    if (g_dlg) SetWindowLongPtrW(g_dlg, GWLP_HWNDPARENT, (LONG_PTR)GetAncestor(g_app.wnd.hwndViewer, GA_ROOT));
}

void ShowCorrectionDialog()
{
    if (g_dlg) { SetForegroundWindow(g_dlg); return; }
    WNDCLASSW wc = {};
    wc.lpfnWndProc = CurveProc;
    wc.hInstance = g_app.hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_CROSS);
    wc.lpszClassName = L"KarikariToneCurve";
    RegisterClassW(&wc); // 2 回目からは失敗してよい

    HWND owner = GetAncestor(g_app.wnd.hwndViewer, GA_ROOT); // 切り離していれば、その窓の上に出す
    struct { DLGTEMPLATE dt; WORD menu, cls, title; } tmpl = {};
    tmpl.dt.style = DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    tmpl.dt.cx = tmpl.dt.cy = 1;
    g_dlg = CreateDialogIndirectW(g_app.hInstance, &tmpl.dt, owner, DlgProc);
    if (!g_dlg) return;
    SetWindowTextW(g_dlg, I18nGet(L"corr.title").c_str());
    EnableThemeDialogTexture(g_dlg, ETDT_ENABLETAB);
    BuildControls();
    TabCtrl_SetCurSel(GetDlgItem(g_dlg, ID_TAB), g_tab);
    ThemeApplyDialog(g_dlg);
    ShowPage(g_tab);
    CorrectionWantStats(true);
    Fill();

    // 前に閉じた所へ。初めてなら、絵の右上の隅
    RECT view, win;
    GetWindowRect(g_app.wnd.hwndViewer, &view);
    GetWindowRect(g_dlg, &win);
    const int w = win.right - win.left, h = win.bottom - win.top;
    POINT pt = g_pos.x != INT_MIN ? g_pos : POINT{ view.right - w - g_unit, view.top + g_unit };
    MONITORINFO mi = { sizeof(mi) };
    const RECT want = { pt.x, pt.y, pt.x + w, pt.y + h };
    if (GetMonitorInfoW(MonitorFromRect(&want, MONITOR_DEFAULTTONEAREST), &mi))
    {
        pt.x = std::max(mi.rcWork.left, std::min(pt.x, mi.rcWork.right - w));
        pt.y = std::max(mi.rcWork.top, std::min(pt.y, mi.rcWork.bottom - h));
    }
    SetWindowPos(g_dlg, nullptr, pt.x, pt.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    SetTimer(g_dlg, kSyncTimer, 250, nullptr);
    ShowWindow(g_dlg, SW_SHOW);
}

void ToggleCorrectionDialog()
{
    if (g_dlg) DestroyWindow(g_dlg);
    else ShowCorrectionDialog();
}

void CorrectionDialogRebuild()
{
    if (g_dlg) PostMessageW(g_dlg, WM_REBUILD, 0, 0); // 続けて変わっても、後でまとめて
}

bool CorrectionDialogInput(MSG& msg)
{
    if (!g_dlg || !IsWindowEnabled(g_dlg) || (msg.hwnd != g_dlg && !IsChild(g_dlg, msg.hwnd))) return false;
    if (msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN)
    {
        wchar_t cls[32] = {};
        GetClassNameW(msg.hwnd, cls, 32);
        const UINT vk = (UINT)msg.wParam;
        const bool move = vk >= VK_PRIOR && vk <= VK_DOWN; // PageUp〜矢印
        const bool uses = move && (!_wcsicmp(cls, TRACKBAR_CLASSW) || !_wcsicmp(cls, WC_COMBOBOXW) || !_wcsicmp(cls, WC_TABCONTROLW));
        const bool dialog = vk == VK_TAB || vk == VK_ESCAPE || vk == VK_RETURN || vk == VK_SPACE || vk == VK_DELETE || vk == VK_F2;
        // つまみで使わないキーは、ページ送りなどのいつもの割り当て。この窓を開いたまま読めるように
        if (!uses && !dialog && IsWindowEnabled(g_app.wnd.hwndMain) && RunBoundKey(vk)) return true;
    }
    return IsDialogMessageW(g_dlg, &msg) != FALSE;
}
