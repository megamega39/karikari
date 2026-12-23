#include <gtest/gtest.h>
#include "shelf_sync_logic.h"

TEST(ShelfSync, ParentOf)
{
    EXPECT_EQ(ShelfParentOf(L"C:\\a\\b.zip"), L"C:\\a");
    EXPECT_EQ(ShelfParentOf(L"C:\\a\\b\\"), L"C:\\a");
    EXPECT_EQ(ShelfParentOf(L"C:\\a"), L"C:\\");
    EXPECT_EQ(ShelfParentOf(L"x"), L"");
}

TEST(ShelfSync, InferSource)
{
    BookshelfCategory cat{ L"id", L"漫画", { { L"a.zip", L"D:\\本\\漫画\\a.zip" }, { L"b", L"D:\\本\\漫画\\b" } } };
    EXPECT_EQ(ShelfInferSource(cat), L"D:\\本\\漫画");
    cat.name = L"マンガ"; // 名前が違えば推し量らない
    EXPECT_EQ(ShelfInferSource(cat), L"");
    cat.name = L"漫画";
    cat.items.push_back({ L"c.zip", L"E:\\c.zip" }); // 別の場所の本が混ざっていれば推し量らない
    EXPECT_EQ(ShelfInferSource(cat), L"");
    BookshelfCategory empty{ L"id", L"漫画", {} };
    EXPECT_EQ(ShelfInferSource(empty), L"");
}

TEST(ShelfSync, SyncAddsAndRemoves)
{
    std::vector<BookshelfItem> items = {
        { L"a.zip", L"D:\\漫画\\a.zip" },
        { L"b.zip", L"D:\\漫画\\b.zip" },
        { L"x.zip", L"E:\\別\\x.zip" }, // 自分で足した本は残す
    };
    EXPECT_TRUE(ShelfSyncItems(items, L"D:\\漫画", { L"A.ZIP", L"c" })); // 大文字・小文字は区別しない
    ASSERT_EQ(items.size(), 3u);
    EXPECT_EQ(items[0].path, L"D:\\漫画\\a.zip");
    EXPECT_EQ(items[1].path, L"E:\\別\\x.zip");
    EXPECT_EQ(items[2].path, L"D:\\漫画\\c");
    EXPECT_EQ(items[2].name, L"c");
    EXPECT_FALSE(ShelfSyncItems(items, L"D:\\漫画\\", { L"a.zip", L"c" })); // 同じなら変えない
}

TEST(ShelfSync, SyncEmptyFolderRemovesAll)
{
    std::vector<BookshelfItem> items = { { L"a.zip", L"D:\\漫画\\a.zip" } };
    EXPECT_TRUE(ShelfSyncItems(items, L"D:\\漫画", {}));
    EXPECT_TRUE(items.empty());
}
