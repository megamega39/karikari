#include <gtest/gtest.h>
#include "text_format.h"
#include <vector>

static std::wstring Get(const std::wstring& k) { return k == L"a" ? L"本棚" : k == L"b" ? L"{a}" : L""; }

TEST(TextFormatTest, ExpandKeys)
{
    EXPECT_EQ(ExpandTextKeys(L"「{a}」と{a}", Get), L"「本棚」と本棚");
    EXPECT_EQ(ExpandTextKeys(L"", Get), L"");
    EXPECT_EQ(ExpandTextKeys(L"{x} {a} {", Get), L"{x} 本棚 {");
    EXPECT_EQ(ExpandTextKeys(L"{b}", Get), L"{a}"); // 置き換えた中は見ない
    EXPECT_EQ(ExpandTextKeys(L"}{a}{}", Get), L"}本棚{}");
}

TEST(TextFormatTest, InsertNameIsNotAFormat)
{
    for (auto n : { L"a.zip", L"100%.zip", L"%s.zip", L"%n%d%s.zip", L"a&b.zip", L"" })
        EXPECT_EQ(InsertName(L"「%s」を削除しますか？", n), L"「" + std::wstring(n) + L"」を削除しますか？");
    EXPECT_EQ(InsertName(L"none", L"x"), L"none");
}

TEST(TextFormatTest, LabelWithKey)
{
    struct B { std::wstring action; std::vector<int> keys; };
    const std::vector<B> b = { { L"full", { 1, 2 } }, { L"none", {} } };
    auto text = [](const B& x) { return std::to_wstring(x.keys.size()); };
    EXPECT_EQ(LabelWithKeyIn(b, L"全画面", L"full", text), L"全画面\t2");
    EXPECT_EQ(LabelWithKeyIn(b, L"全画面", L"none", text), L"全画面");
    EXPECT_EQ(LabelWithKeyIn(b, L"全画面", L"missing", text), L"全画面");
}
