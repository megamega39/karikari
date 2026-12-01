#include "bookshelf.h"
#include "bookshelf_format.h"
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

void BookshelfAddItem(const std::wstring& categoryId, const std::wstring& name, const std::wstring& path)
{
    ChangeShelves([&] {
        for (auto& cat : g_categories)
        {
            if (cat.id != categoryId) continue;
            for (auto& item : cat.items)
                if (_wcsicmp(item.path.c_str(), path.c_str()) == 0) return;
            cat.items.push_back({ name, path });
            return;
        }
    });
}

void BookshelfRemoveItem(const std::wstring& path)
{
    ChangeShelves([&] {
        for (auto& cat : g_categories)
            cat.items.erase(
                std::remove_if(cat.items.begin(), cat.items.end(),
                    [&](const BookshelfItem& i) { return _wcsicmp(i.path.c_str(), path.c_str()) == 0; }),
                cat.items.end());
    });
}

void BookshelfUpdateItemPath(const std::wstring& oldPath, const std::wstring& newPath)
{
    const std::wstring newName = newPath.substr(newPath.find_last_of(L'\\') + 1);
    ChangeShelves([&] {
        for (auto& cat : g_categories)
            for (auto& item : cat.items)
                if (_wcsicmp(item.path.c_str(), oldPath.c_str()) == 0)
                {
                    item.path = newPath;
                    item.name = newName;
                }
    });
}

void BookshelfClear()
{
    ChangeShelves([] { g_categories.clear(); });
}

bool BookshelfContains(const std::wstring& path)
{
    for (auto& cat : g_categories)
        for (auto& item : cat.items)
            if (_wcsicmp(item.path.c_str(), path.c_str()) == 0) return true;
    return false;
}
