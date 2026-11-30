#pragma once
#include <windows.h>
#include <shlwapi.h>
#include <string>

// 自然順（1, 2, 10）の比較。エクスプローラーと同じ StrCmpLogicalW を使う。
// 同順位でも必ず順序を決める（並びが毎回変わらないように、また sort の前提を守るため）
inline int NaturalCompare(const std::wstring& a, const std::wstring& b)
{
    int c = StrCmpLogicalW(a.c_str(), b.c_str());
    if (c == 0) c = _wcsicmp(a.c_str(), b.c_str());
    if (c == 0) c = wcscmp(a.c_str(), b.c_str());
    return c;
}

// パスの比較。区切りごとに自然順で比べるので、同じフォルダのページは必ず連続する。
// 同じ階層では、ファイルをサブフォルダより前に置く（先頭に置かれた表紙を最初にするため）
inline int NaturalPathCompare(const std::wstring& a, const std::wstring& b)
{
    size_t pa = 0, pb = 0;
    for (;;)
    {
        const size_t ea = a.find_first_of(L"\\/", pa);
        const size_t eb = b.find_first_of(L"\\/", pb);
        const bool lastA = (ea == std::wstring::npos);
        const bool lastB = (eb == std::wstring::npos);
        if (lastA != lastB) return lastA ? -1 : 1;
        if (lastA) // 区切りを含まないパス（通常のファイル名）はコピーせずに比べる
            return (pa == 0 && pb == 0) ? NaturalCompare(a, b) : NaturalCompare(a.substr(pa), b.substr(pb));
        const int c = NaturalCompare(a.substr(pa, ea - pa), b.substr(pb, eb - pb));
        if (c != 0) return c;
        pa = ea + 1;
        pb = eb + 1;
    }
}

inline bool NaturalPathLess(const std::wstring& a, const std::wstring& b)
{
    return NaturalPathCompare(a, b) < 0;
}
