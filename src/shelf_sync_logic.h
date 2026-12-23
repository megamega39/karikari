#pragma once
// 「フォルダを本棚として追加」で作った棚を、元のフォルダの中身に合わせる判断（Windows の画面に頼らない。試験 tests/test_shelf_sync.cpp）
#include "bookshelf.h"
#include <string>
#include <unordered_set>
#include <vector>
#include <cwctype>

inline std::wstring ShelfLower(const std::wstring& s)
{
    std::wstring r = s;
    for (auto& c : r) c = (wchar_t)towlower(c);
    return r;
}

// 末尾の \ を除く（C:\ はそのまま）
inline std::wstring ShelfTrimSlash(std::wstring p)
{
    while (p.size() > 3 && p.back() == L'\\') p.pop_back();
    return p;
}

// path の親フォルダ（\ が無ければ空）
inline std::wstring ShelfParentOf(const std::wstring& path)
{
    const std::wstring p = ShelfTrimSlash(path);
    const size_t pos = p.find_last_of(L'\\');
    if (pos == std::wstring::npos) return L"";
    return pos == 2 && p.size() > 1 && p[1] == L':' ? p.substr(0, 3) : p.substr(0, pos); // C:\x の親はドライブ直下（末尾の区切りを残す）
}

inline std::wstring ShelfJoin(const std::wstring& dir, const std::wstring& name)
{
    return (!dir.empty() && dir.back() == L'\\') ? dir + name : dir + L'\\' + name;
}

// 元のフォルダを覚えていない棚（前の版で作った棚）の元のフォルダを推し量る。
// 棚の名前がフォルダ名と同じで、中身が全部そのフォルダの直下にある時だけ。分からなければ空
inline std::wstring ShelfInferSource(const BookshelfCategory& cat)
{
    if (cat.items.empty()) return L"";
    const std::wstring parent = ShelfParentOf(cat.items[0].path);
    if (parent.size() <= 3) return L""; // ドライブ直下は名前と比べられない
    const std::wstring lp = ShelfLower(parent);
    for (const auto& it : cat.items)
        if (ShelfLower(ShelfParentOf(it.path)) != lp) return L"";
    const std::wstring folderName = parent.substr(parent.find_last_of(L'\\') + 1);
    return ShelfLower(folderName) == ShelfLower(cat.name) ? parent : L"";
}

// 棚の中身を元のフォルダに合わせる。names は元のフォルダの直下にある、棚に入れる物の名前（読めた時だけ呼ぶ）。
// 元のフォルダの直下の物で消えた物は外し、増えた物は最後に足す。別の場所から足した本は残す。変わったら true
inline bool ShelfSyncItems(std::vector<BookshelfItem>& items, const std::wstring& source, const std::vector<std::wstring>& names)
{
    const std::wstring src = ShelfLower(ShelfTrimSlash(source));
    std::unordered_set<std::wstring> present;
    for (const auto& n : names) present.insert(ShelfLower(n));

    bool changed = false;
    std::unordered_set<std::wstring> have; // 棚に残る物（小文字のパス）
    std::vector<BookshelfItem> kept;
    kept.reserve(items.size());
    for (auto& it : items)
    {
        const std::wstring lpath = ShelfLower(ShelfTrimSlash(it.path));
        const bool inSource = ShelfLower(ShelfParentOf(it.path)) == src;
        if (inSource && !present.count(lpath.substr(lpath.find_last_of(L'\\') + 1))) { changed = true; continue; }
        have.insert(lpath);
        kept.push_back(std::move(it));
    }
    for (const auto& n : names)
    {
        const std::wstring path = ShelfJoin(ShelfTrimSlash(source), n);
        if (have.insert(ShelfLower(path)).second)
        {
            kept.push_back({ n, path });
            changed = true;
        }
    }
    items = std::move(kept);
    return changed;
}
