#include "bookshelf.h"
#include "bookshelf_format.h"
#include "path_moved.h"
#include <unordered_set>
#include "natural_sort.h"
#include "utils.h"
#include <shlwapi.h>
#include <objbase.h>
#include <algorithm>
#include <memory>
#include "shelf_sync_logic.h"
#include "task_pool.h"
#include "archive.h"
#include "filelist.h"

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

void BookshelfChange(const std::function<void(std::vector<BookshelfCategory>&)>& fn) { ChangeShelves([&] { fn(g_categories); }); }

const std::vector<BookshelfCategory>& BookshelfGetCategories() { return g_categories; }

std::wstring BookshelfAddCategory(const std::wstring& name, const std::wstring& source)
{
    BookshelfCategory cat;
    cat.id = GenerateId();
    cat.name = name;
    cat.source = source;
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

// === 元のフォルダに合わせる ===

namespace {
struct ShelfSyncJob {
    struct Entry { std::wstring catId, source; bool ok = false; std::vector<std::wstring> names; };
    std::vector<Entry> entries;
};
bool g_syncRunning = false; // 裏で読んでいる（重ねて読まない）
bool g_syncHold = false;

// 元のフォルダの直下で、棚に入れる物（フォルダ・書庫・画像。隠しは除く）。作る時（CTX_SHELF_AS_CAT）と同じ選び方
bool ListShelfSource(const std::wstring& dir, std::vector<std::wstring>& names)
{
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileExW(ShelfJoin(ShelfTrimSlash(dir), L"*").c_str(), FindExInfoBasic, &fd,
        FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) return false; // 読めない（外したドライブなど）。棚は変えない
    do
    {
        const wchar_t* n = fd.cFileName;
        if (n[0] == L'.' && (n[1] == 0 || (n[1] == L'.' && n[2] == 0))) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) continue;
        const bool isDir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        if (isDir || IsArchiveFile(n) || IsImageFile(n)) names.push_back(n);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return true;
}
} // namespace

void BookshelfSyncHold(bool hold) { g_syncHold = hold; }

void BookshelfSyncStart(HWND notify)
{
    if (g_syncRunning || g_syncHold || !notify) return;
    auto job = std::make_unique<ShelfSyncJob>();
    for (const auto& cat : g_categories)
    {
        const std::wstring src = cat.source.empty() ? ShelfInferSource(cat) : cat.source;
        if (!src.empty()) job->entries.push_back({ cat.id, src });
    }
    if (job->entries.empty()) return;
    struct Ctx { HWND notify; std::unique_ptr<ShelfSyncJob> job; };
    auto* ctx = new Ctx{ notify, std::move(job) };
    g_syncRunning = true;
    const bool ok = TaskSubmit([](void* p) {
        std::unique_ptr<Ctx> c(static_cast<Ctx*>(p));
        for (auto& e : c->job->entries) e.ok = ListShelfSource(e.source, e.names); // 止まった HDD はここで待つ
        ShelfSyncJob* raw = c->job.release();
        if (!PostMessageW(c->notify, WM_SHELF_SYNCED, 0, (LPARAM)raw)) delete raw;
    }, ctx);
    if (!ok) { delete ctx; g_syncRunning = false; }
}

bool BookshelfSyncApply(LPARAM result)
{
    std::unique_ptr<ShelfSyncJob> job(reinterpret_cast<ShelfSyncJob*>(result));
    g_syncRunning = false;
    if (!job) return false;
    // ほかの karikari の変更を消さないよう、直前に読み直してから合わせ、変わった時だけ保存する
    const std::wstring path = GetBookshelfPath();
    DataFileLock lock(path);
    if (!g_shelfDirty)
    {
        const std::wstring json = ReadFileToWString(path);
        std::vector<BookshelfCategory> latest;
        if (!json.empty() && ParseBookshelf(json, latest)) g_categories = std::move(latest);
    }
    bool changed = false;
    for (const auto& e : job->entries)
        for (auto& cat : g_categories)
        {
            if (cat.id != e.catId) continue;
            if (cat.source.empty())
            {
                if (ShelfInferSource(cat) != e.source) break; // 読んでいる間に中身が変わった
                cat.source = e.source; // 推し量った元のフォルダを覚える
                changed = true;
            }
            if (e.ok && _wcsicmp(cat.source.c_str(), e.source.c_str()) == 0 && ShelfSyncItems(cat.items, e.source, e.names))
                changed = true;
            break;
        }
    if (changed) SaveShelves();
    return changed;
}
