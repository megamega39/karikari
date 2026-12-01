#include "favorites.h"
#include "utils.h"
#include "path_moved.h"
#include <shlwapi.h>

static std::vector<std::wstring> g_favorites;

static std::wstring GetFavoritesPath()
{
    return GetDataDir() + L"\\favorites.json";
}

static bool g_favoritesDirty = false; // 保存に失敗した変更が残っている

// 変更の直前に読み直し（ほかの karikari の変更を消さないため）、すぐ保存する（異常終了でも失わないため）
template <typename Fn>
static void ChangeFavorites(Fn fn)
{
    const std::wstring path = GetFavoritesPath();
    DataFileLock lock(path);
    if (!g_favoritesDirty)
    {
        auto latest = LoadStringArray(path);
        // 読めない・なくなった・壊れたときは、手元の内容を使う
        const bool emptyFile = latest.empty() && !IsMarkedUnreadable(path)
            && ReadFileToWString(path).find_first_not_of(L" \t\r\n[]") == std::wstring::npos
            && GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
        if (!latest.empty() || emptyFile) g_favorites = std::move(latest);
    }
    fn();
    g_favoritesDirty = !SaveStringArray(path, g_favorites);
}

void FavoritesAdd(const std::wstring& path)
{
    if (path.empty()) return;
    ChangeFavorites([&] { if (!FavoritesContains(path)) g_favorites.push_back(path); });
}

void FavoritesRemove(const std::wstring& path)
{
    ChangeFavorites([&] {
        g_favorites.erase(
            std::remove_if(g_favorites.begin(), g_favorites.end(),
                [&](const std::wstring& p) { return _wcsicmp(p.c_str(), path.c_str()) == 0; }),
            g_favorites.end());
    });
}

bool FavoritesRename(const std::wstring& oldPath, const std::wstring& newPath)
{
    const bool any = std::any_of(g_favorites.begin(), g_favorites.end(),
        [&](std::wstring p) { return ReplaceMovedPath(p, oldPath, newPath); });
    if (!any) return false;
    ChangeFavorites([&] { for (auto& p : g_favorites) ReplaceMovedPath(p, oldPath, newPath); });
    return true;
}

bool FavoritesContains(const std::wstring& path)
{
    for (auto& f : g_favorites)
        if (_wcsicmp(f.c_str(), path.c_str()) == 0) return true;
    return false;
}

const std::vector<std::wstring>& FavoritesGetAll() { return g_favorites; }

void FavoritesSave()
{
    if (!g_favoritesDirty) return;
    DataFileLock lock(GetFavoritesPath());
    g_favoritesDirty = !SaveStringArray(GetFavoritesPath(), g_favorites);
}
void FavoritesLoad() { g_favorites = LoadStringArray(GetFavoritesPath()); }
