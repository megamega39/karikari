#include "icon_font.h"
#include "app.h"
#include "utils.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

static bool FontExists(const wchar_t* name)
{
    LOGFONTW lf = {};
    lf.lfCharSet = DEFAULT_CHARSET;
    wcscpy_s(lf.lfFaceName, name);

    struct Ctx { const wchar_t* name; bool found; } ctx{ name, false };
    HDC hdc = GetDC(nullptr);
    EnumFontFamiliesExW(hdc, &lf, [](const LOGFONTW* f, const TEXTMETRICW*, DWORD, LPARAM p) -> int {
        auto* c = reinterpret_cast<Ctx*>(p);
        if (_wcsicmp(f->lfFaceName, c->name) == 0) { c->found = true; return 0; }
        return 1;
    }, reinterpret_cast<LPARAM>(&ctx), 0);
    ReleaseDC(nullptr, hdc);
    return ctx.found;
}

const wchar_t* IconFontName()
{
    static const wchar_t* name = SelectIconFont(FontExists);
    return name;
}

static constexpr int kIconOversample = 8;

// そのままの大きさで描くと、線がドットの境目にかかって灰色ににじむ。8 倍で描いてから、
// 縦と横のそれぞれで、線がドットに一番合う（濃い所と薄い所がはっきり分かれる）位置にずらして縮める。ずらすのは半ドットまで
// fontHeight: 8 倍の大きさでの、CreateFontW に渡す高さ。centerInk: 字の余白ではなく、見えている形の真ん中を中央に置く
static void RenderSnapped(const wchar_t* text, const wchar_t* fontName, int fontHeight, bool centerInk,
                          int cx, int cy, void* bits, COLORREF color)
{
    constexpr int K = kIconOversample;
    const int w = cx * K, h = cy * K;
    memset(bits, 0, (size_t)cx * cy * 4);
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    void* bigBits = nullptr;
    HBITMAP bmp = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &bigBits, nullptr, 0);
    if (!bmp) return;
    HDC dc = CreateCompatibleDC(nullptr);
    HGDIOBJ oldBmp = SelectObject(dc, bmp);
    HFONT font = CreateFontW(fontHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, fontName);
    HGDIOBJ oldFont = SelectObject(dc, font);
    memset(bigBits, 0, (size_t)w * h * 4);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    RECT rc = { 0, 0, w, h };
    DrawTextW(dc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    GdiFlush();

    struct Dot { short x, y; int v; }; // 絵のある所だけ集めておく（何度も縮めるので）
    std::vector<Dot> dots;
    const BYTE* p = (const BYTE*)bigBits;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++, p += 4)
            if (*p) dots.push_back({ (short)x, (short)y, *p });

    if (centerInk && !dots.empty())
    {
        int l = w, r = 0, tp = h, b = 0;
        for (const Dot& d : dots)
        {
            l = std::min<int>(l, d.x); r = std::max<int>(r, d.x);
            tp = std::min<int>(tp, d.y); b = std::max<int>(b, d.y);
        }
        const int mx = (w - 1 - l - r) / 2, my = (h - 1 - tp - b) / 2;
        for (Dot& d : dots) { d.x = (short)(d.x + mx); d.y = (short)(d.y + my); }
    }

    std::vector<int> cover((size_t)cx * cy);
    auto shrink = [&](int dx, int dy) { // 戻り値: はっきりしている度合い
        std::fill(cover.begin(), cover.end(), 0);
        for (const Dot& d : dots)
            if (const int X = d.x + dx, Y = d.y + dy; X >= 0 && X < w && Y >= 0 && Y < h)
                cover[(size_t)(Y / K) * cx + X / K] += d.v;
        int64_t sum = 0;
        for (int v : cover) sum += (int64_t)v * v;
        return sum;
    };
    auto best = [K](auto score) {
        int at = 0;
        int64_t top = score(0);
        for (int d = 1; d <= K / 2; d++) // 同じなら、ずらさない方・近い方
            for (int v : { -d, d })
                if (const int64_t s = score(v); s > top) { top = s; at = v; }
        return at;
    };
    const int dx = best([&](int v) { return shrink(v, 0); });
    const int dy = best([&](int v) { return shrink(dx, v); });
    shrink(dx, dy);

    BYTE* out = (BYTE*)bits;
    for (int v : cover)
    {
        // 薄い所を少しだけ濃くする（そのままだと、GDI で描く周りの文字より線が細く見える）
        const int a = (int)(std::pow(v / (255.0 * K * K), 0.6) * 255 + 0.5);
        out[0] = (BYTE)(GetBValue(color) * a / 255);
        out[1] = (BYTE)(GetGValue(color) * a / 255);
        out[2] = (BYTE)(GetRValue(color) * a / 255);
        out[3] = (BYTE)a;
        out += 4;
    }
    SelectObject(dc, oldFont);
    SelectObject(dc, oldBmp);
    DeleteObject(font);
    DeleteDC(dc);
    DeleteObject(bmp);
}

void RenderIconGlyph(const wchar_t* glyph, int height, int cx, int cy, void* bits, COLORREF color)
{
    RenderSnapped(glyph, IconFontName(), height * kIconOversample, false, cx, cy, bits, color);
}

void RenderIconText(const wchar_t* text, int capHeight, int cx, int cy, void* bits, COLORREF color)
{
    // Segoe UI の大文字と数字の高さは、文字の大きさの 0.7 倍
    RenderSnapped(text, L"Segoe UI", -(capHeight * kIconOversample * 10 / 7), true, cx, cy, bits, color);
}

std::wstring IconCacheName(const wchar_t* base)
{
    return MakeIconCacheName(base, IconFontName());
}

void DeleteLegacyIconCaches()
{
    for (const wchar_t* name : { L"navbar_icons.cache", L"navbar_right.cache", L"viewer_icons.cache" })
        DeleteFileW((GetDataDir() + L"\\" + name).c_str());
    for (const wchar_t* base : { L"navbar_right", L"navbar_right_dark", L"navbar_icons", L"navbar_icons_dark",
                                 L"navbar_icons3", L"navbar_icons3_dark", L"navbar_icons4", L"navbar_icons4_dark", L"navbar_icons5", L"navbar_icons5_dark", L"navbar_icons6", L"navbar_icons6_dark", L"viewer_icons", L"viewer_icons_dark",
                                 L"viewer_icons2", L"viewer_icons2_dark", L"viewer_icons3", L"viewer_icons3_dark" }) // 描き方が前のもの
        DeleteFileW((GetDataDir() + L"\\" + IconCacheName(base)).c_str());
}
