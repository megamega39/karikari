#pragma once
// 画像の補正の保存（corrections.json）。共通の設定、自分のプリセット、本ごとの設定
#include "correction.h"
#include "json_scan.h"
#include "path_moved.h"
#include "utils.h"

struct CorrectionState {
    bool enabled = false;
    CorrectionParams params;
};
struct CorrectionPreset { std::wstring name; CorrectionParams params; };
struct BookCorrection { std::wstring path; CorrectionState state; };
constexpr size_t kMaxBookCorrections = 2000;

struct CorrectionData {
    CorrectionState common;
    std::vector<CorrectionPreset> presets;
    std::vector<BookCorrection> books; // 新しい物が先
};

inline BookCorrection* FindBookCorrection(CorrectionData& d, const std::wstring& path)
{
    if (path.empty()) return nullptr;
    for (auto& b : d.books) if (_wcsicmp(b.path.c_str(), path.c_str()) == 0) return &b;
    return nullptr;
}

inline bool RenameCorrectionPaths(CorrectionData& d, const std::wstring& oldPath, const std::wstring& newPath)
{
    bool any = false;
    for (auto& b : d.books) any |= ReplaceMovedPath(b.path, oldPath, newPath);
    return any;
}

inline std::wstring SerializeCorrections(const CorrectionData& d)
{
    auto state = [](const CorrectionState& s) {
        return std::wstring(L"\"enabled\": ") + (s.enabled ? L"true" : L"false") + L", \"value\": \"" + CorrectionToText(s.params) + L"\"";
    };
    std::wstring json = L"{\n  \"common\": { " + state(d.common) + L" },\n  \"presets\": [\n";
    for (size_t i = 0; i < d.presets.size(); i++)
        json += L"    { \"name\": \"" + EscapeJsonPath(d.presets[i].name) + L"\", \"value\": \"" + CorrectionToText(d.presets[i].params) + L"\" }"
              + (i + 1 < d.presets.size() ? L",\n" : L"\n");
    json += L"  ],\n  \"books\": [\n";
    const size_t books = (std::min)(d.books.size(), kMaxBookCorrections);
    for (size_t i = 0; i < books; i++)
        json += L"    { \"path\": \"" + EscapeJsonPath(d.books[i].path) + L"\", " + state(d.books[i].state) + L" }" + (i + 1 < books ? L",\n" : L"\n");
    return json + L"  ]\n}\n";
}

// 読めた分を out に入れる。形が壊れていれば false
inline bool ParseCorrections(const std::wstring& json, CorrectionData& out)
{
    out = {};
    const size_t root = JsonSkipSpace(json, 0);
    if (root >= json.size() || json[root] != L'{') return false;
    auto text = [&json](size_t obj, const wchar_t* key) {
        std::wstring raw;
        return JsonRawString(json, obj, key, raw) ? UnescapeJsonPath(raw) : std::wstring();
    };
    auto state = [&](size_t obj) {
        const size_t e = JsonField(json, obj, L"enabled");
        return CorrectionState{ e != std::wstring::npos && json.compare(e, 4, L"true") == 0, CorrectionFromText(text(obj, L"value")) };
    };
    const size_t common = JsonField(json, root, L"common");
    if (common != std::wstring::npos && json[common] == L'{') out.common = state(common);
    bool ok = JsonMatch(json, root) != std::wstring::npos;
    auto each = [&](const wchar_t* key, auto fn) {
        const size_t arr = JsonField(json, root, key);
        if (arr == std::wstring::npos || json[arr] != L'[') return;
        if (!JsonForEachObject(json, arr, [&](size_t obj, bool closed) { if (closed) fn(obj); })) ok = false;
    };
    each(L"presets", [&](size_t obj) {
        const std::wstring name = text(obj, L"name");
        if (!name.empty()) out.presets.push_back({ name, CorrectionFromText(text(obj, L"value")) });
    });
    each(L"books", [&](size_t obj) {
        const std::wstring path = text(obj, L"path");
        if (!path.empty() && !FindBookCorrection(out, path)) out.books.push_back({ path, state(obj) });
    });
    return ok;
}
