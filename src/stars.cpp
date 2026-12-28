#include "stars.h"
#include "archive_utils.h"
#include "archive.h"
#include "media.h"
#include "utils.h"
#include "rating_logic.h"
#include "i18n.h"
#include <unordered_map>

static StarsData g_data;
static std::unordered_map<std::wstring, int> g_ratings; // 小文字のパス → 星の数（表紙を描く時に何度も聞くので控える）
static bool g_ratingsStale = true;

static std::wstring GetStarsPath()
{
    return GetDataDir() + L"\\stars.json";
}

static auto SamePath(const std::wstring& path)
{
    return [&path](const StarEntry& e) { return _wcsicmp(e.path.c_str(), path.c_str()) == 0; };
}

static StarEntry* Find(const std::wstring& path)
{
    auto it = std::find_if(g_data.items.begin(), g_data.items.end(), SamePath(path));
    return it != g_data.items.end() ? &*it : nullptr;
}

bool StarsHas(const std::wstring& path)
{
    return !path.empty() && Find(path) != nullptr;
}

void StarsRemove(const std::wstring& path)
{
    g_data.items.erase(std::remove_if(g_data.items.begin(), g_data.items.end(), SamePath(path)), g_data.items.end());
    StarsSave();
}

void StarsRemoveMany(const std::vector<std::wstring>& paths)
{
    for (const auto& p : paths)
        g_data.items.erase(std::remove_if(g_data.items.begin(), g_data.items.end(), SamePath(p)), g_data.items.end());
    StarsSave();
}

bool StarsRenamePath(const std::wstring& oldPath, const std::wstring& newPath)
{
    if (!RenameStarPaths(g_data, oldPath, newPath)) return false;
    StarsSave();
    return true;
}

void StarsClear()
{
    g_data = {};
    StarsSave();
}

int StarsRatingOf(const std::wstring& path)
{
    if (g_ratingsStale)
    {
        g_ratings.clear();
        for (const auto& e : g_data.items)
            if (e.rating > 0) g_ratings[ToLowerW(e.path)] = e.rating;
        g_ratingsStale = false;
    }
    if (path.empty() || g_ratings.empty()) return 0;
    const auto it = g_ratings.find(ToLowerW(path));
    return it == g_ratings.end() ? 0 : it->second;
}

static StarEntry NewEntry(const std::wstring& path, int rating)
{
    StarEntry e;
    e.rating = rating;
    e.path = path;
    e.name = IsInnerArchivePlace(path) ? ArchivePlaceName(path) : path.substr(path.find_last_of(L'\\') + 1);
    e.entryType = IsArchiveFile(path) ? L"archive" : IsMediaFile(path) ? L"media" : L"image";
    SYSTEMTIME st;
    GetSystemTime(&st);
    SystemTimeToFileTime(&st, &e.accessTime);
    return e;
}

void StarsSetRating(const std::wstring& path, int rating)
{
    if (path.empty() || rating < 0 || rating > kMaxRating) return;
    if (StarEntry* e = Find(path)) e->rating = rating;
    else g_data.items.insert(g_data.items.begin(), NewEntry(path, rating));
    StarsSave();
}

const std::vector<StarEntry>& StarsGetAll() { return g_data.items; }
std::vector<const StarEntry*> StarsInDisplayOrder(int only) { return StarsDisplayOrder(g_data, only); }

std::vector<BookshelfCategory> StarsAsShelves()
{
    std::vector<BookshelfCategory> shelves;
    for (int r = kMaxRating; r >= 0; r--)
    {
        BookshelfCategory c{ StarShelfId(r), r ? RatingText(r) : I18nGet(L"stars.unrated"), {}, L"" };
        for (const StarEntry* e : StarsInDisplayOrder(r)) c.items.push_back({ e->name, e->path });
        if (r > 0 || !c.items.empty()) shelves.push_back(std::move(c));
    }
    return shelves;
}

void StarsSave()
{
    g_ratingsStale = true;
    WriteWStringToFile(GetStarsPath(), SerializeStars(g_data));
}

void StarsLoad()
{
    g_data = {};
    g_ratingsStale = true;
    const std::wstring json = ReadFileToWString(GetStarsPath());
    if (json.empty()) return;
    const bool complete = ParseStars(json, g_data);
    BackupIfUnparsed(GetStarsPath(), json, !complete);
}

void StarsMigrate()
{
    const auto& shelves = BookshelfGetCategories();
    const bool ratingShelf = std::any_of(shelves.begin(), shelves.end(),
        [](const BookshelfCategory& c) { return RatingOfShelfId(c.id) > 0; });
    if (g_data.categories.empty() && !ratingShelf) return;

    // 移す前の控え（前からあれば上書きしない）
    for (const wchar_t* name : { L"stars", L"bookshelf" })
    {
        const std::wstring base = GetDataDir() + L"\\" + name;
        CopyFileW((base + L".json").c_str(), (base + L"-before-rating.json").c_str(), TRUE);
    }
    BookshelfChange([](std::vector<BookshelfCategory>& cats) {
        MigrateToRatings(g_data, cats, NewEntry);
        StarsSave(); // 棚から消すより先に、星をこちらへ残す（途中で落ちても無くならない）
    });
    g_data.categories.clear();
    PruneStarCategories(g_data);
    StarsSave();
}
