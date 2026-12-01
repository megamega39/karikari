#include "bookshelf.h"
#include "bookshelf_format.h"
#include "path_moved.h"
#include <unordered_set>
#include "natural_sort.h"
#include "utils.h"
#include <shlwapi.h>
#include <objbase.h>
#include <algorithm>

static std::vector<BookshelfCategory> g_categories;

static std::wstring GetBookshelfPath()
{
    return GetDataDir() + L"\\bookshelf.json";
}

// GUID生成
static std::wstring GenerateId()
{
    GUID guid;
    CoCreateGuid(&guid);
    wchar_t buf[64];
    swprintf_s(buf, _countof(buf),
        L"%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        guid.Data1, guid.Data2, guid.Data3,
        guid.Data4[0], guid.Data4[1], guid.Data4[2], guid.Data4[3],
        guid.Data4[4], guid.Data4[5], guid.Data4[6], guid.Data4[7]);
    return buf;
}

// === 保存/読込 ===

static bool g_shelfDirty = false; // 保存に失敗した変更が残っている

static void SaveShelves()
{
    g_shelfDirty = !WriteWStringToFile(GetBookshelfPath(), SerializeBookshelf(g_categories));
}

void BookshelfSave()
{
    if (!g_shelfDirty) return;
    DataFileLock lock(GetBookshelfPath());
    SaveShelves();
}

void BookshelfLoad()
{
    g_categories.clear();
    const std::wstring json = ReadFileToWString(GetBookshelfPath());
    if (json.empty()) return;
    const bool complete = ParseBookshelf(json, g_categories);
    BackupIfUnparsed(GetBookshelfPath(), json, !complete);
}

// 変更の直前に読み直し（ほかの karikari の変更を消さないため）、すぐ保存する
template <typename Fn>
static void ChangeShelves(Fn fn)
{
    const std::wstring path = GetBookshelfPath();
    DataFileLock lock(path);
    if (!g_shelfDirty)
    {
        const std::wstring json = ReadFileToWString(path);
        std::vector<BookshelfCategory> latest;
        if (!json.empty())
        {
            // 壊れていたら控えを残し、手元の内容を使う
            if (ParseBookshelf(json, latest)) g_categories = std::move(latest);
            else BackupIfUnparsed(path, json, true);
        }
    }
    fn();
    SaveShelves();
}

// === CRUD操作 ===

const std::vector<BookshelfCategory>& BookshelfGetCategories() { return g_categories; }

std::wstring BookshelfAddCategory(const std::wstring& name)
{
    BookshelfCategory cat;
    cat.id = GenerateId();
    cat.name = name;
    const std::wstring id = cat.id;
    ChangeShelves([&] { g_categories.push_back(std::move(cat)); });
    return id;
}

void BookshelfRemoveCategory(const std::wstring& id)
{
    ChangeShelves([&] {
        g_categories.erase(
            std::remove_if(g_categories.begin(), g_categories.end(),
                [&](const BookshelfCategory& c) { return c.id == id; }),
            g_categories.end());
    });
}

void BookshelfRenameCategory(const std::wstring& id, const std::wstring& newName)
{
    ChangeShelves([&] {
        for (auto& cat : g_categories)
            if (cat.id == id) cat.name = newName;
    });
}

void BookshelfAddItems(const std::wstring& categoryId, const std::vector<BookshelfItem>& items)
{
    if (items.empty()) return;
    ChangeShelves([&] {
        for (auto& cat : g_categories)
        {
            if (cat.id != categoryId) continue;
            std::unordered_set<std::wstring> have;
            for (auto& item : cat.items) have.insert(ToLowerW(item.path));
            for (auto& item : items)
                if (have.insert(ToLowerW(item.path)).second) cat.items.push_back(item);
            return;
        }
    });
}

void BookshelfRemoveItem(const std::wstring& categoryId, const std::wstring& path)
{
    ChangeShelves([&] {
        for (auto& cat : g_categories)
        {
            if (cat.id != categoryId) continue;
            cat.items.erase(
                std::remove_if(cat.items.begin(), cat.items.end(),
                    [&](const BookshelfItem& i) { return _wcsicmp(i.path.c_str(), path.c_str()) == 0; }),
                cat.items.end());
        }
    });
}

bool BookshelfRenamePath(const std::wstring& oldPath, const std::wstring& newPath)
{
    auto baseName = [](const std::wstring& p) { return p.substr(p.find_last_of(L'\\') + 1); };
    auto rename = [&](std::vector<BookshelfCategory>& cats) {
        bool any = false;
        for (auto& cat : cats)
            for (auto& item : cat.items)
            {
                const bool sameName = item.name == baseName(item.path); // 表示名を変えている場合は、そのままにする
                if (!ReplaceMovedPath(item.path, oldPath, newPath)) continue;
                if (sameName) item.name = baseName(item.path);
                any = true;
            }
        return any;
    };
    auto copy = g_categories;
    if (!rename(copy)) return false;
    ChangeShelves([&] { rename(g_categories); });
    return true;
}

void BookshelfClear()
{
    ChangeShelves([] { g_categories.clear(); });
}

std::vector<std::wstring> BookshelfFindShelves(const std::wstring& path)
{
    std::vector<std::wstring> ids;
    for (auto& cat : g_categories)
        for (auto& item : cat.items)
            if (_wcsicmp(item.path.c_str(), path.c_str()) == 0) { ids.push_back(cat.id); break; }
    return ids;
}
