#pragma once
#include "history_format.h"
#include "json_scan.h"
#include "path_moved.h"
#include "utils.h"

// ★のデータとファイル形式（読み書き）。形は {"categories":[{id,name}], "items":[{path,name,type,time,cat}]}
// 5 段階の星は items の rating。カテゴリーは前の版の物で、起動した時に本棚の棚へ移す（rating_logic.h）。
// 以前の形（履歴と同じ配列）も読み、全部を未評価とする

struct StarEntry {
    std::wstring path;
    std::wstring name;       // 表示名
    std::wstring entryType;  // "image" | "media" | "archive"
    FILETIME accessTime = {}; // ★を付けた時（UTC）
    std::wstring cat;        // 前の版のカテゴリーの id。空 = 無し
    int rating = 0;          // 星の数（1〜5）。0 = 未評価（前の版の★）
};

struct StarCategory {
    std::wstring id;
    std::wstring name;
};

struct StarsData {
    std::vector<StarCategory> categories; // 前の版の物だけ
    std::vector<StarEntry> items;         // ★を付けた順（新しい物が先）
};

// 無いカテゴリーを指す物は、カテゴリー無しにする
inline void PruneStarCategories(StarsData& d)
{
    for (auto& e : d.items)
    {
        if (e.cat.empty()) continue;
        const bool known = std::any_of(d.categories.begin(), d.categories.end(),
            [&e](const StarCategory& c) { return c.id == e.cat; });
        if (!known) e.cat.clear();
    }
}

// oldPath（ファイルかフォルダ）の名前が newPath に変わった時、★のパスを置き換える（フォルダなら中の★も）。
// 表示名がファイル名のままなら、表示名も新しい名前に。変わった物があれば true
inline bool RenameStarPaths(StarsData& d, const std::wstring& oldPath, const std::wstring& newPath)
{
    auto baseName = [](const std::wstring& p) { return p.substr(p.find_last_of(L'\\') + 1); };
    bool any = false;
    for (auto& e : d.items)
    {
        const bool sameName = e.name == baseName(e.path);
        if (!ReplaceMovedPath(e.path, oldPath, newPath)) continue;
        if (sameName) e.name = baseName(e.path);
        any = true;
    }
    return any;
}

// 出す順: ★5 → ★1 → 未評価。それぞれの中は★を付けた順（新しい物が先）。only が 0〜5 ならその段だけ（0 = 未評価）
inline std::vector<const StarEntry*> StarsDisplayOrder(const StarsData& d, int only = -1)
{
    std::vector<const StarEntry*> out;
    for (int r = 5; r >= 0; r--)
        if (only < 0 || only == r)
            for (auto& e : d.items) if (e.rating == r) out.push_back(&e);
    return out;
}

inline std::wstring SerializeStars(const StarsData& d)
{
    std::wstring json = L"{\n  \"categories\": [\n";
    for (size_t i = 0; i < d.categories.size(); i++)
    {
        auto& c = d.categories[i];
        json += L"    { \"id\": \"" + EscapeJsonPath(c.id) + L"\", \"name\": \"" + EscapeJsonPath(c.name) + L"\" }";
        json += (i + 1 < d.categories.size()) ? L",\n" : L"\n";
    }
    json += L"  ],\n  \"items\": [\n";
    for (size_t i = 0; i < d.items.size(); i++)
    {
        auto& e = d.items[i];
        ULARGE_INTEGER ul;
        ul.LowPart = e.accessTime.dwLowDateTime;
        ul.HighPart = e.accessTime.dwHighDateTime;
        json += L"    { \"path\": \"" + EscapeJsonPath(e.path) + L"\", ";
        json += L"\"name\": \"" + EscapeJsonPath(e.name) + L"\", ";
        json += L"\"type\": \"" + EscapeJsonPath(e.entryType) + L"\", ";
        json += L"\"time\": " + std::to_wstring(ul.QuadPart) + L", ";
        json += L"\"rating\": " + std::to_wstring(e.rating) + L", ";
        json += L"\"cat\": \"" + EscapeJsonPath(e.cat) + L"\" }";
        json += (i + 1 < d.items.size()) ? L",\n" : L"\n";
    }
    json += L"  ]\n}\n";
    return json;
}

// 読めた分を out に入れる。読めないものが1つでもあれば false
inline bool ParseStars(const std::wstring& json, StarsData& out)
{
    out = {};
    const size_t root = JsonSkipSpace(json, 0);
    if (root >= json.size()) return false;

    if (json[root] == L'[')
    {
        // 以前の形（履歴と同じ配列）。全部を未分類に
        std::vector<HistoryEntry> old;
        const bool ok = ParseHistory(json, old);
        for (auto& h : old)
            out.items.push_back({ h.path, h.name, h.entryType, h.accessTime, L"" });
        return ok;
    }
    if (json[root] != L'{') return false;

    auto str = [&json](size_t obj, const wchar_t* key, std::wstring& value) {
        std::wstring raw;
        if (!JsonRawString(json, obj, key, raw)) return false;
        value = UnescapeJsonPath(raw);
        return true;
    };

    bool complete = true;
    const size_t cats = JsonField(json, root, L"categories");
    if (cats != std::wstring::npos && cats < json.size() && json[cats] == L'[')
    {
        if (!JsonForEachObject(json, cats, [&](size_t obj, bool ok) {
            StarCategory c;
            if (!ok || !str(obj, L"id", c.id) || c.id.empty()) { complete = false; return; }
            str(obj, L"name", c.name);
            out.categories.push_back(std::move(c));
        })) complete = false;
    }
    else complete = false;

    const size_t items = JsonField(json, root, L"items");
    if (items != std::wstring::npos && items < json.size() && json[items] == L'[')
    {
        if (!JsonForEachObject(json, items, [&](size_t obj, bool ok) {
            StarEntry e;
            if (!ok || !str(obj, L"path", e.path) || e.path.empty()) { complete = false; return; }
            if (!str(obj, L"name", e.name) || e.name.empty()) e.name = e.path.substr(e.path.find_last_of(L'\\') + 1);
            str(obj, L"type", e.entryType);
            str(obj, L"cat", e.cat);
            const size_t r = JsonField(json, obj, L"rating"); // 無くてよい（前の版）
            if (r != std::wstring::npos) e.rating = std::clamp(_wtoi(json.c_str() + r), 0, 5);
            const size_t t = JsonField(json, obj, L"time");
            if (t != std::wstring::npos)
            {
                ULARGE_INTEGER ul;
                ul.QuadPart = _wcstoui64(json.c_str() + t, nullptr, 10);
                e.accessTime.dwLowDateTime = ul.LowPart;
                e.accessTime.dwHighDateTime = ul.HighPart;
            }
            out.items.push_back(std::move(e));
        })) complete = false;
    }
    else complete = false;

    PruneStarCategories(out);
    return complete;
}
