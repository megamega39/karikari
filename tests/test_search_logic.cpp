#include <gtest/gtest.h>
#include "search_logic.h"

TEST(SearchLogic, KindOf)
{
    EXPECT_EQ(SearchKindOf(L"abc", true), SearchKind::Folder);
    EXPECT_EQ(SearchKindOf(L"a.zip", false), SearchKind::Archive);
    EXPECT_EQ(SearchKindOf(L"a.PDF", false), SearchKind::Archive);
    EXPECT_EQ(SearchKindOf(L"a.JPG", false), SearchKind::Image);
    EXPECT_EQ(SearchKindOf(L"a.mp4", false), SearchKind::Media);
    EXPECT_EQ(SearchKindOf(L"a.flac", false), SearchKind::Media);
    EXPECT_EQ(SearchKindOf(L"a.txt", false), SearchKind::None);
    EXPECT_EQ(SearchKindOf(L"noext", false), SearchKind::None);
}

TEST(SearchLogic, Terms)
{
    auto t = SearchTerms(L"  Foo\x3000" L"bar  ");
    ASSERT_EQ(t.size(), 2u);
    EXPECT_EQ(t[0], L"foo");
    EXPECT_EQ(t[1], L"bar");
    EXPECT_TRUE(SearchTerms(L"   ").empty());
}

TEST(SearchLogic, Matches)
{
    const auto t = SearchTerms(L"vol 03");
    EXPECT_TRUE(SearchNameMatches(SearchLower(L"Book Vol.03.zip"), t));
    EXPECT_FALSE(SearchNameMatches(SearchLower(L"Book Vol.04.zip"), t));
    EXPECT_FALSE(SearchNameMatches(L"anything", {})); // 語が無ければ合わない
}

TEST(SearchLogic, RelativeParts)
{
    auto p = SearchRelativeParts(L"C:\\a", L"C:\\A\\b\\c.jpg");
    ASSERT_EQ(p.size(), 2u);
    EXPECT_EQ(p[0], L"b");
    EXPECT_EQ(p[1], L"c.jpg");

    p = SearchRelativeParts(L"C:\\", L"C:\\x\\y");
    ASSERT_EQ(p.size(), 2u);
    EXPECT_EQ(p[0], L"x");

    p = SearchRelativeParts(L"C:\\a\\", L"C:\\a\\b");
    ASSERT_EQ(p.size(), 1u);
    EXPECT_EQ(p[0], L"b");

    EXPECT_TRUE(SearchRelativeParts(L"C:\\a", L"C:\\ab\\c").empty()); // 名前の途中で一致しただけ
    EXPECT_TRUE(SearchRelativeParts(L"C:\\a", L"C:\\a").empty());     // root 自身
    EXPECT_TRUE(SearchRelativeParts(L"C:\\a", L"D:\\a\\b").empty());  // 外
}

TEST(SearchLogic, JoinPath)
{
    EXPECT_EQ(SearchJoinPath(L"C:\\", L"x"), L"C:\\x");
    EXPECT_EQ(SearchJoinPath(L"C:\\a", L"x"), L"C:\\a\\x");
}
