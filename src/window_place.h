#pragma once
#include <windows.h>
#include <vector>

// 保存された位置が使える値か（壊れた値や、位置が未保存のときの値を除く）
inline bool IsSaneWindowPlace(int x, int y, int w, int h)
{
    auto pos = [](int v) { return v >= -32768 && v <= 32767; };
    return pos(x) && pos(y) && w > 0 && h > 0 && w <= 32767 && h <= 32767;
}

// タイトルバーをどこかの画面で掴めるか
inline bool IsTitleReachable(const RECT& r, const std::vector<RECT>& works)
{
    constexpr int kTitleH = 32, kMinW = 80, kMinH = 12;
    for (const RECT& m : works)
    {
        const int w = (r.right < m.right ? r.right : m.right) - (r.left > m.left ? r.left : m.left);
        const int bottom = r.top + kTitleH;
        const int h = (bottom < m.bottom ? bottom : m.bottom) - (r.top > m.top ? r.top : m.top);
        if (w >= kMinW && h >= kMinH) return true;
    }
    return false;
}

// 画面外のウィンドウを、最も近い画面の中へ移す（別の PC や、外したモニターの位置を復元したとき）。
// 掴める位置なら何も変えない。works は各モニターの作業領域
inline RECT FitWindowToScreens(RECT r, const std::vector<RECT>& works)
{
    if (works.empty() || IsTitleReachable(r, works)) return r;

    const RECT* best = nullptr;
    long long bestDist = 0;
    const long long cx = (r.left + (long long)r.right) / 2, cy = (r.top + (long long)r.bottom) / 2;
    for (const RECT& m : works)
    {
        const long long dx = cx < m.left ? m.left - cx : cx > m.right ? cx - m.right : 0;
        const long long dy = cy < m.top ? m.top - cy : cy > m.bottom ? cy - m.bottom : 0;
        const long long d = dx * dx + dy * dy;
        if (!best || d < bestDist) { best = &m; bestDist = d; }
    }
    auto fit = [](LONG& a, LONG& b, LONG lo, LONG hi) {
        const LONG size = (b - a < hi - lo) ? b - a : hi - lo;
        if (a > hi - size) a = hi - size;
        if (a < lo) a = lo;
        b = a + size;
    };
    fit(r.left, r.right, best->left, best->right);
    fit(r.top, r.bottom, best->top, best->bottom);
    return r;
}

inline std::vector<RECT> GetWorkAreas()
{
    std::vector<RECT> works;
    EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR m, HDC, LPRECT, LPARAM p) -> BOOL {
        MONITORINFO mi = {};
        mi.cbSize = sizeof(mi);
        if (GetMonitorInfoW(m, &mi)) ((std::vector<RECT>*)p)->push_back(mi.rcWork);
        return TRUE;
    }, (LPARAM)&works);
    return works;
}
