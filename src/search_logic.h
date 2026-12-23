#pragma once
// 深い絞り込み（deep_search.cpp・tree.cpp）の判断。Windows の画面に頼らない。試験 tests/test_search_logic.cpp
#include <string>
#include <vector>
#include <cwctype>
#include "file_utils.h"

enum class SearchKind { None, Folder, Archive, Image, Media };

// 結果に出す種類。ビューアで開けないファイルは None（出さない）
inline SearchKind SearchKindOf(const std::wstring& name, bool isDir)
{
    if (isDir) return SearchKind::Folder;
    if (IsArchiveFileCheck(name)) return SearchKind::Archive; // PDF・EPUB も書庫の扱い
    if (IsImageFileCheck(name)) return SearchKind::Image;
    if (HasExtensionCheck(name, kVideoExts) || HasExtensionCheck(name, kAudioExts)) return SearchKind::Media;
    return SearchKind::None;
}

inline std::wstring SearchLower(const std::wstring& s)
{
    std::wstring r = s;
    for (auto& c : r) c = (wchar_t)std::towlower(c);
    return r;
}

// 検索語を空白で区切った語（小文字）。全角の空白も区切りにする
inline std::vector<std::wstring> SearchTerms(const std::wstring& query)
{
    std::vector<std::wstring> terms;
    std::wstring cur;
    for (wchar_t c : query)
    {
        if (c == L' ' || c == L'\t' || c == L'\x3000')
        {
            if (!cur.empty()) { terms.push_back(SearchLower(cur)); cur.clear(); }
        }
        else cur += c;
    }
    if (!cur.empty()) terms.push_back(SearchLower(cur));
    return terms;
}

// 名前（小文字にしたもの）が、すべての語を含むか（大文字小文字は区別しない。語が無ければ合わない）
inline bool SearchNameMatches(const std::wstring& lowerName, const std::vector<std::wstring>& terms)
{
    if (terms.empty()) return false;
    for (const auto& t : terms)
        if (lowerName.find(t) == std::wstring::npos) return false;
    return true;
}

// root の下にある path を、root からの名前の並びに分ける（root 自身・root の外なら空）
// 例: root=C:\a, path=C:\a\b\c.jpg → { b, c.jpg }。ドライブ直下（C:\）の root も扱う
inline std::vector<std::wstring> SearchRelativeParts(const std::wstring& root, const std::wstring& path)
{
    std::vector<std::wstring> parts;
    std::wstring base = root;
    while (base.size() > 3 && base.back() == L'\\') base.pop_back();
    if (path.size() <= base.size() || _wcsnicmp(path.c_str(), base.c_str(), base.size()) != 0) return parts;
    size_t pos = base.size();
    if (base.back() != L'\\')
    {
        if (path[pos] != L'\\') return parts; // C:\ab は C:\a の下ではない
        ++pos;
    }
    while (pos < path.size())
    {
        size_t next = path.find(L'\\', pos);
        if (next == std::wstring::npos) next = path.size();
        if (next > pos) parts.push_back(path.substr(pos, next - pos));
        pos = next + 1;
    }
    return parts;
}

// フォルダの下の名前をつなぐ（C:\ の後ろには \ を足さない）
inline std::wstring SearchJoinPath(const std::wstring& dir, const std::wstring& name)
{
    if (!dir.empty() && dir.back() == L'\\') return dir + name;
    return dir + L'\\' + name;
}
