#pragma once
#include "bookshelf.h"
#include "json_scan.h"
#include "utils.h"

// 本棚のファイル形式（読み書き）

inline std::wstring SerializeBookshelf(const std::vector<BookshelfCategory>& cats)
{
    std::wstring json = L"{\n  \"categories\": [\n";
    for (size_t ci = 0; ci < cats.size(); ci++)
    {
        auto& cat = cats[ci];
        json += L"    {\n";
        json += L"      \"id\": \"" + EscapeJsonPath(cat.id) + L"\",\n";
        json += L"      \"name\": \"" + EscapeJsonPath(cat.name) + L"\",\n";
        if (!cat.source.empty()) json += L"      \"source\": \"" + EscapeJsonPath(cat.source) + L"\",\n";
        json += L"      \"items\": [\n";
        for (size_t ii = 0; ii < cat.items.size(); ii++)
        {
            auto& item = cat.items[ii];
            json += L"        { \"name\": \"" + EscapeJsonPath(item.name) + L"\", ";
            json += L"\"path\": \"" + EscapeJsonPath(item.path) + L"\" }";
            json += (ii + 1 < cat.items.size()) ? L",\n" : L"\n";
        }
        json += L"      ]\n";
        json += L"    }";
        json += (ci + 1 < cats.size()) ? L",\n" : L"\n";
    }
    json += L"  ]\n}\n";
    return json;
}

// 読めた分を out に入れる。読めないものが1つでもあれば false
inline bool ParseBookshelf(const std::wstring& json, std::vector<BookshelfCategory>& out)
{
    out.clear();
    const size_t root = JsonSkipSpace(json, 0);
    if (root >= json.size() || json[root] != L'{') return false;
    const size_t arr = JsonField(json, root, L"categories");
    if (arr == std::wstring::npos || arr >= json.size() || json[arr] != L'[') return false;

    auto str = [&json](size_t obj, const wchar_t* key, std::wstring& value) {
        std::wstring raw;
        if (!JsonRawString(json, obj, key, raw)) return false;
        value = UnescapeJsonPath(raw);
        return true;
    };

    bool complete = true;
    const bool closed = JsonForEachObject(json, arr, [&](size_t obj, bool) {
        BookshelfCategory cat;
        if (!str(obj, L"id", cat.id) || cat.id.empty()) { complete = false; return; }
        if (!str(obj, L"name", cat.name)) complete = false;
        str(obj, L"source", cat.source); // 無くてよい（前の版の棚）
        const size_t items = JsonField(json, obj, L"items");
        if (items != std::wstring::npos && items < json.size() && json[items] == L'[')
        {
            const bool itemsClosed = JsonForEachObject(json, items, [&](size_t io, bool itemOk) {
                BookshelfItem item;
                if (!itemOk || !str(io, L"path", item.path) || item.path.empty()) { complete = false; return; }
                if (!str(io, L"name", item.name)) item.name = item.path.substr(item.path.find_last_of(L'\\') + 1);
                cat.items.push_back(std::move(item));
            });
            if (!itemsClosed) complete = false;
        }
        else complete = false;
        out.push_back(std::move(cat));
    });
    return complete && closed;
}
