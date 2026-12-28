#include <gtest/gtest.h>
#include "toolbar_layout.h"

static const std::vector<std::wstring> kDef = { L"a", L"b", L"|0", L"c", L"|1", L"d" };
static std::wstring Names(const std::vector<ToolbarSlot>& v)
{
    std::wstring s;
    for (auto& x : v) s += (x.hidden ? L"-" : L"") + x.name + L" ";
    return s;
}

TEST(ToolbarLayout, EmptyIsDefault)
{
    const auto v = ParseToolbarLayout(L"", kDef);
    EXPECT_EQ(Names(v), L"a b |0 c |1 d ");
    EXPECT_EQ(SerializeToolbarLayout(v, kDef), L"");
}

TEST(ToolbarLayout, RoundTrip)
{
    const std::wstring text = L"d,|,-b,a,c,|";
    const auto v = ParseToolbarLayout(text, kDef);
    EXPECT_EQ(Names(v), L"d |0 -b a c |1 ");
    EXPECT_EQ(SerializeToolbarLayout(v, kDef), text);
    // 隠しただけでも、初期の並びとは違う
    EXPECT_EQ(SerializeToolbarLayout(ParseToolbarLayout(L"a,-b,|,c,|,d", kDef), kDef), L"a,-b,|,c,|,d");
}

// 壊れた値・知らない名前・重なりは捨て、足りない物は初期の並びで前にある物の次へ
TEST(ToolbarLayout, UnknownAndMissing)
{
    EXPECT_EQ(Names(ParseToolbarLayout(L"d,zzz,a,,a,|,|,|,-", kDef)), L"d a b |0 c |1 ");
    EXPECT_EQ(Names(ParseToolbarLayout(L"c", kDef)), L"a b |0 c |1 d ");
}

TEST(ToolbarLayout, Separators)
{
    auto resolve = [](const std::wstring& s) { // 大文字 = 出ているボタン、小文字 = 隠れたボタン、| = 区切り
        std::vector<bool> sep, shown;
        for (wchar_t c : s) { sep.push_back(c == L'|'); shown.push_back(c >= L'A' && c <= L'Z'); }
        ResolveToolbarSeparators(sep, shown);
        std::wstring out;
        for (size_t i = 0; i < s.size(); i++) if (shown[i]) out += s[i];
        return out;
    };
    EXPECT_EQ(resolve(L"AB|C|D"), L"AB|C|D");
    EXPECT_EQ(resolve(L"AB|c|D"), L"AB|D");
    EXPECT_EQ(resolve(L"|A||B|"), L"A|B");
    EXPECT_EQ(resolve(L"a|B|c"), L"B");
    EXPECT_EQ(resolve(L"a|b"), L"");
}

// 初めは隠しておくボタン: 前の版の並びに足す時も隠れ、出したことは残る
TEST(ToolbarLayout, HiddenAtFirst)
{
    const std::vector<std::wstring> hide = { L"c" };
    const auto v = ParseToolbarLayout(L"", kDef, hide);
    EXPECT_EQ(Names(v), L"a b |0 -c |1 d ");
    EXPECT_EQ(SerializeToolbarLayout(v, kDef, hide), L"");
    EXPECT_EQ(Names(ParseToolbarLayout(L"b,a,|,|,d", kDef, hide)), L"b a |0 -c |1 d ");
    EXPECT_EQ(SerializeToolbarLayout(ParseToolbarLayout(L"a,b,|,c,|,d", kDef, hide), kDef, hide), L"a,b,|,c,|,d");
}
