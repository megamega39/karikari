#pragma once
#include <string>

// 小さな JSON の走査。文字列の中の括弧や項目名を、区切りと間違えないためのもの
// （名前に { } を含むファイルが、本棚や履歴から消えていた）

// pos の " から始まる文字列の、閉じる " の位置。なければ npos
inline size_t JsonStringEnd(const std::wstring& s, size_t pos)
{
    for (size_t i = pos + 1; i < s.size(); i++)
    {
        if (s[i] == L'\\') i++;
        else if (s[i] == L'"') return i;
    }
    return std::wstring::npos;
}

// pos の { または [ に対応する閉じ括弧の位置。なければ npos
inline size_t JsonMatch(const std::wstring& s, size_t pos)
{
    int depth = 0;
    for (size_t i = pos; i < s.size(); i++)
    {
        const wchar_t c = s[i];
        if (c == L'"')
        {
            i = JsonStringEnd(s, i);
            if (i == std::wstring::npos) return i;
        }
        else if (c == L'{' || c == L'[') depth++;
        else if (c == L'}' || c == L']')
        {
            if (--depth == 0) return i;
        }
    }
    return std::wstring::npos;
}

inline size_t JsonSkipSpace(const std::wstring& s, size_t pos)
{
    while (pos < s.size() && (s[pos] == L' ' || s[pos] == L'\t' || s[pos] == L'\r' || s[pos] == L'\n')) pos++;
    return pos;
}

// pos の { の直下にある項目 key の、値の位置。なければ npos
inline size_t JsonField(const std::wstring& s, size_t pos, const wchar_t* key)
{
    const std::wstring want(key);
    int depth = 0;
    for (size_t i = pos; i < s.size(); i++)
    {
        const wchar_t c = s[i];
        if (c == L'"')
        {
            const size_t end = JsonStringEnd(s, i);
            if (end == std::wstring::npos) return end;
            const size_t colon = JsonSkipSpace(s, end + 1);
            if (depth == 1 && colon < s.size() && s[colon] == L':' && s.compare(i + 1, end - i - 1, want) == 0)
                return JsonSkipSpace(s, colon + 1);
            i = end;
        }
        else if (c == L'{' || c == L'[') depth++;
        else if (c == L'}' || c == L']')
        {
            if (--depth <= 0) return std::wstring::npos;
        }
    }
    return std::wstring::npos;
}

// 項目 key の文字列（エスケープされたまま）。文字列でなければ false
inline bool JsonRawString(const std::wstring& s, size_t obj, const wchar_t* key, std::wstring& out)
{
    const size_t v = JsonField(s, obj, key);
    if (v == std::wstring::npos || v >= s.size() || s[v] != L'"') return false;
    const size_t end = JsonStringEnd(s, v);
    if (end == std::wstring::npos) return false;
    out = s.substr(v + 1, end - v - 1);
    return true;
}

// pos の [ の直下にある { } を順に渡す。途中で切れていたら false（それまでの分は渡す）。
// fn(開始位置, 閉じているか)
template <typename Fn>
bool JsonForEachObject(const std::wstring& s, size_t pos, Fn fn)
{
    for (size_t i = pos + 1; i < s.size(); i++)
    {
        const wchar_t c = s[i];
        if (c == L']') return true;
        if (c == L'"')
        {
            i = JsonStringEnd(s, i);
            if (i == std::wstring::npos) return false;
        }
        else if (c == L'{' || c == L'[')
        {
            const size_t end = JsonMatch(s, i);
            if (c == L'{') fn(i, end != std::wstring::npos);
            if (end == std::wstring::npos) return false;
            i = end;
        }
    }
    return false;
}
