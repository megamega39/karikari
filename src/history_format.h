#pragma once
#include "history.h"
#include "json_scan.h"
#include "utils.h"
#include "archive_utils.h"

// 履歴のファイル形式（読み書き）

inline std::wstring SerializeHistory(const std::vector<HistoryEntry>& list)
{
    std::wstring json = L"[\n";
    for (size_t i = 0; i < list.size(); i++)
    {
        auto& e = list[i];
        ULARGE_INTEGER ul;
        ul.LowPart = e.accessTime.dwLowDateTime;
        ul.HighPart = e.accessTime.dwHighDateTime;
        json += L"  { \"path\": \"" + EscapeJsonPath(e.path) + L"\", ";
        json += L"\"name\": \"" + EscapeJsonPath(e.name) + L"\", ";
        json += L"\"type\": \"" + e.entryType + L"\", ";
        json += L"\"time\": " + std::to_wstring(ul.QuadPart) + L" }";
        json += (i + 1 < list.size()) ? L",\n" : L"\n";
    }
    json += L"]\n";
    return json;
}

// 読めた分を out に入れる。読めないものが1つでもあれば false
inline bool ParseHistory(const std::wstring& json, std::vector<HistoryEntry>& out)
{
    out.clear();
    const size_t root = JsonSkipSpace(json, 0);
    if (root >= json.size() || json[root] != L'[') return false;

    auto str = [&json](size_t obj, const wchar_t* key) {
        std::wstring raw;
        return JsonRawString(json, obj, key, raw) ? UnescapeJsonPath(raw) : std::wstring();
    };

    bool complete = true;
    const bool closed = JsonForEachObject(json, root, [&](size_t obj, bool ok) {
        HistoryEntry e = {};
        e.path = str(obj, L"path");
        if (!ok || e.path.empty()) { complete = false; return; }
        e.name = str(obj, L"name");
        e.entryType = str(obj, L"type");
        const size_t t = JsonField(json, obj, L"time");
        if (t != std::wstring::npos)
        {
            ULARGE_INTEGER ul;
            ul.QuadPart = _wcstoui64(json.c_str() + t, nullptr, 10);
            e.accessTime.dwLowDateTime = ul.LowPart;
            e.accessTime.dwHighDateTime = ul.HighPart;
        }
        if (e.name.empty())
        {
            const size_t sep = e.path.find(kArchiveSep); // 以前の形（!）の古いデータも読む
            std::wstring n = e.path.substr(0, sep != std::wstring::npos ? sep : e.path.find(L'!'));
            e.name = n.substr(n.find_last_of(L'\\') + 1);
        }
        if (e.entryType.empty()) e.entryType = L"archive";
        out.push_back(std::move(e));
    });
    return complete && closed;
}
