#include <gtest/gtest.h>
#include "bookshelf_format.h"
#include "rating_logic.h"

static const BookshelfItem kBook{ L"a.zip", L"C:\\a.zip" };

static int RatingIn(const std::vector<BookshelfCategory>& cats, const std::wstring& path)
{
    int found = 0, n = 0;
    for (auto& c : cats)
        for (auto& i : c.items)
            if (RatingOfShelfId(c.id) && _wcsicmp(i.path.c_str(), path.c_str()) == 0) { found = RatingOfShelfId(c.id); n++; }
    EXPECT_LE(n, 1); // 星の棚は、いつも1つだけ
    return found;
}

TEST(Rating, CreatesShelvesOnFirstUseOnly) {
    std::vector<BookshelfCategory> cats{ { L"x", L"棚", { kBook }, L"" } };
    ApplyRating(cats, kBook, 0);
    EXPECT_EQ(cats.size(), 1u); // 外すだけなら作らない
    ApplyRating(cats, kBook, 4);
    EXPECT_EQ(cats.size(), 6u);
    EXPECT_EQ(RatingIn(cats, L"c:\\A.zip"), 4);
    EXPECT_EQ(cats[0].items.size(), 1u); // ふつうの棚には触らない
}

TEST(Rating, MovesAndRemoves) {
    std::vector<BookshelfCategory> cats;
    ApplyRating(cats, kBook, 5);
    ApplyRating(cats, kBook, 2);
    EXPECT_EQ(RatingIn(cats, kBook.path), 2);
    ApplyRating(cats, kBook, 2); // 重ねて入れない
    EXPECT_EQ(RatingIn(cats, kBook.path), 2);
    ApplyRating(cats, kBook, 0);
    EXPECT_EQ(RatingIn(cats, kBook.path), 0);
    EXPECT_EQ(cats.size(), 5u);
}

TEST(Rating, ShelvesComeFirstFromFive) {
    std::vector<BookshelfCategory> cats{ { L"x", L"あ", {}, L"" }, { L"y", L"い", {}, L"" } };
    ApplyRating(cats, kBook, 1);
    for (bool desc : { false, true })
    {
        std::stable_sort(cats.begin(), cats.end(), [&](auto& a, auto& b) { return ShelfCategoryLess(a, b, desc); });
        for (int i = 0; i < 5; i++) EXPECT_EQ(RatingOfShelfId(cats[i].id), 5 - i);
        EXPECT_EQ(cats[5].id, desc ? L"y" : L"x");
    }
}

TEST(Rating, SurvivesSaveAndLoad) {
    std::vector<BookshelfCategory> cats, back;
    ApplyRating(cats, kBook, 3);
    ASSERT_TRUE(ParseBookshelf(SerializeBookshelf(cats), back));
    EXPECT_EQ(RatingIn(back, kBook.path), 3);
}

TEST(Rating, StarAt) {
    EXPECT_EQ(StarAt(-5, 10, 20), 1);
    EXPECT_EQ(StarAt(10, 10, 20), 1);
    EXPECT_EQ(StarAt(29, 10, 20), 1);
    EXPECT_EQ(StarAt(30, 10, 20), 2);
    EXPECT_EQ(StarAt(109, 10, 20), 5);
    EXPECT_EQ(StarAt(500, 10, 20), 5);
}
