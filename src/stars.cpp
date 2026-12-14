#include "stars.h"
#include "archive_utils.h"
#include "archive.h"
#include "media.h"
#include "utils.h"

static StarsData g_data;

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
    PruneStarCategories(g_data);
    StarsSave();
}

void StarsRemoveMany(const std::vector<std::wstring>& paths)
{
    for (const auto& p : paths)
        g_data.items.erase(std::remove_if(g_data.items.begin(), g_data.items.end(), SamePath(p)), g_data.items.end());
    PruneStarCategories(g_data);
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

bool StarsToggle(const std::wstring& path)
{
    if (path.empty()) return false;
    if (StarsHas(path)) { StarsRemove(path); return false; }

    StarEntry e;
    e.path = path;
    e.name = IsInnerArchivePlace(path) ? ArchivePlaceName(path) : path.substr(path.find_last_of(L'\\') + 1);
    e.entryType = IsArchiveFile(path) ? L"archive" : IsMediaFile(path) ? L"media" : L"image";
    SYSTEMTIME st;
    GetSystemTime(&st);
    SystemTimeToFileTime(&st, &e.accessTime);
    g_data.items.insert(g_data.items.begin(), std::move(e)); // 未分類に入る
    StarsSave();
    return true;
}

const std::vector<StarEntry>& StarsGetAll() { return g_data.items; }
std::vector<const StarEntry*> StarsInDisplayOrder() { return StarsDisplayOrder(g_data); }
const std::vector<StarCategory>& StarsGetCategories() { return g_data.categories; }

std::wstring StarsCategoryOf(const std::wstring& path)
{
    const StarEntry* e = Find(path);
    return e ? e->cat : L"";
}

std::wstring StarsCategoryName(const std::wstring& id)
{
    for (auto& c : g_data.categories)
        if (c.id == id) return c.name;
    return L"";
}

std::wstring StarsAddCategory(const std::wstring& name)
{
    // 重ならない id（作った順の番号）
    int n = 1;
    for (;;)
    {
        std::wstring id = L"c" + std::to_wstring(n++);
        if (std::none_of(g_data.categories.begin(), g_data.categories.end(), [&id](const StarCategory& c) { return c.id == id; }))
        {
            g_data.categories.push_back({ id, name });
            StarsSave();
            return id;
        }
    }
}

void StarsRenameCategory(const std::wstring& id, const std::wstring& name)
{
    for (auto& c : g_data.categories)
        if (c.id == id) c.name = name;
    StarsSave();
}

void StarsRemoveCategory(const std::wstring& id)
{
    RemoveStarCategory(g_data, id);
    StarsSave();
}

bool StarsMoveCategory(const std::wstring& id, const std::wstring& beforeId)
{
    if (!MoveStarCategory(g_data, id, beforeId)) return false;
    StarsSave();
    return true;
}

void StarsMoveTo(const std::wstring& path, const std::wstring& catId)
{
    if (StarEntry* e = Find(path)) e->cat = catId;
    PruneStarCategories(g_data);
    StarsSave();
}

void StarsSave()
{
    WriteWStringToFile(GetStarsPath(), SerializeStars(g_data));
}

void StarsLoad()
{
    g_data = {};
    const std::wstring json = ReadFileToWString(GetStarsPath());
    if (json.empty()) return;
    const bool complete = ParseStars(json, g_data);
    BackupIfUnparsed(GetStarsPath(), json, !complete);
}
