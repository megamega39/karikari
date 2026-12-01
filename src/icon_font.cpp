#include "icon_font.h"
#include "app.h"
#include "utils.h"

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

std::wstring IconCacheName(const wchar_t* base)
{
    return MakeIconCacheName(base, IconFontName());
}

void DeleteLegacyIconCaches()
{
    for (const wchar_t* name : { L"navbar_icons.cache", L"navbar_right.cache", L"viewer_icons.cache" })
        DeleteFileW((GetDataDir() + L"\\" + name).c_str());
    for (const wchar_t* base : { L"navbar_right", L"navbar_right_dark" }) // 「S」の描き方が前のもの
        DeleteFileW((GetDataDir() + L"\\" + IconCacheName(base)).c_str());
}
