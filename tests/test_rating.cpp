#include <gtest/gtest.h>
#include "rating_logic.h"

static StarEntry Entry(const std::wstring& path, int rating) { return { path, path.substr(path.find_last_of(L'\\') + 1), L"archive", {}, L"", rating }; }

// 前の版のカテゴリー → 同じ名前の棚。★は残る。本棚の星の棚 → ★。2 回やっても増えない
TEST(Rating, MigratesOldData) {
    StarsData d;
    d.categories = { { L"c1", L"好き" }, { L"c2", L"空" } };
    d.items = { Entry(L"C:\\a.zip", 0), Entry(L"C:\\b.zip", 0), Entry(L"C:\\o.zip|in.zip", 0) };
    d.items[0].cat = d.items[2].cat = L"c1";
    std::vector<BookshelfCategory> shelves{
        { L"x", L"ふつう", { { L"b.zip", L"C:\\b.zip" } }, L"" },
        { L"rating-5", L"★★★★★", { { L"B.zip", L"C:\\B.zip" }, { L"n.zip", L"C:\\n.zip" } }, L"" },
        { L"rating-1", L"★", {}, L"" } };
    for (int i = 0; i < 2; i++)
    {
        MigrateToRatings(d, shelves, Entry);
        ASSERT_EQ(shelves.size(), 3u);
        EXPECT_EQ(shelves[0].items.size(), 1u);
        EXPECT_EQ(shelves[1].name, L"好き");
        ASSERT_EQ(shelves[1].items.size(), 1u); // 書庫の中の物は棚に入れない
        EXPECT_EQ(shelves[1].items[0].path, L"C:\\a.zip");
        EXPECT_EQ(shelves[2].name, L"空");
        ASSERT_EQ(d.items.size(), 4u);
        EXPECT_EQ(d.items[0].path, L"C:\\n.zip");
        EXPECT_EQ(d.items[0].rating, 5);
        EXPECT_EQ(d.items[1].rating, 0);
        EXPECT_EQ(d.items[2].rating, 5); // 未評価だった★に星が付く
    }
}

TEST(Rating, Folding) {
    int f = kStarFoldAll;
    for (int r = 0; r <= kMaxRating; r++) EXPECT_TRUE(IsStarFolded(f, r));
    f = SetStarFolded(f, 5, false);
    EXPECT_FALSE(IsStarFolded(f, 5));
    EXPECT_TRUE(IsStarFolded(f, 0));
    EXPECT_EQ(SetStarFolded(f, 5, true), kStarFoldAll);
}

TEST(Rating, StarAt) {
    EXPECT_EQ(StarAt(-5, 10, 20), 1);
    EXPECT_EQ(StarAt(10, 10, 20), 1);
    EXPECT_EQ(StarAt(29, 10, 20), 1);
    EXPECT_EQ(StarAt(30, 10, 20), 2);
    EXPECT_EQ(StarAt(109, 10, 20), 5);
    EXPECT_EQ(StarAt(500, 10, 20), 5);
}
