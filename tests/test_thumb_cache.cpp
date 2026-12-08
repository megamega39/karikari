#include <gtest/gtest.h>
#include "../src/thumb_cache.h"
#include <vector>

namespace {
struct Released { std::vector<int> values; };
}

TEST(ThumbCache, GetReturnsStoredValue)
{
    LruByteCache<int> cache(100, nullptr);
    cache.Put(L"a", 1, 10);
    ASSERT_NE(cache.Get(L"a"), nullptr);
    EXPECT_EQ(*cache.Get(L"a"), 1);
    EXPECT_EQ(cache.Get(L"b"), nullptr);
}

TEST(ThumbCache, EvictsLeastRecentlyUsedOverBudget)
{
    Released r;
    LruByteCache<int> cache(30, [&](int& v) { r.values.push_back(v); });
    cache.Put(L"a", 1, 10);
    cache.Put(L"b", 2, 10);
    cache.Put(L"c", 3, 10);
    cache.Get(L"a");          // a を新しくする → 一番古いのは b
    cache.Put(L"d", 4, 10);   // 40 > 30 → b を捨てる
    EXPECT_EQ(cache.Get(L"b"), nullptr);
    EXPECT_NE(cache.Get(L"a"), nullptr);
    EXPECT_NE(cache.Get(L"d"), nullptr);
    EXPECT_EQ(cache.Bytes(), 30u);
    ASSERT_EQ(r.values.size(), 1u);
    EXPECT_EQ(r.values[0], 2);
}

TEST(ThumbCache, ReplacingKeyReleasesOldValue)
{
    Released r;
    LruByteCache<int> cache(100, [&](int& v) { r.values.push_back(v); });
    cache.Put(L"a", 1, 10);
    cache.Put(L"a", 2, 20);
    EXPECT_EQ(*cache.Get(L"a"), 2);
    EXPECT_EQ(cache.Count(), 1u);
    EXPECT_EQ(cache.Bytes(), 20u);
    ASSERT_EQ(r.values.size(), 1u);
    EXPECT_EQ(r.values[0], 1);
}

TEST(ThumbCache, KeepsJustInsertedEvenIfLargerThanBudget)
{
    LruByteCache<int> cache(10, nullptr);
    cache.Put(L"a", 1, 5);
    cache.Put(L"big", 2, 50);
    EXPECT_EQ(cache.Get(L"a"), nullptr);
    EXPECT_NE(cache.Get(L"big"), nullptr);
}

TEST(ThumbCache, ClearReleasesAll)
{
    Released r;
    LruByteCache<int> cache(100, [&](int& v) { r.values.push_back(v); });
    cache.Put(L"a", 1, 10);
    cache.Put(L"b", 2, 10);
    cache.Clear();
    EXPECT_EQ(cache.Count(), 0u);
    EXPECT_EQ(cache.Bytes(), 0u);
    EXPECT_EQ(r.values.size(), 2u);
}

TEST(ThumbCache, KeyChangesWithContentSizeAndBackground)
{
    const std::wstring base = ThumbCacheKey(L"E:\\Books\\A.zip", 100, 5, 192, 0);
    EXPECT_EQ(base, ThumbCacheKey(L"e:\\books\\a.ZIP", 100, 5, 192, 0)); // 大文字小文字は同じ
    EXPECT_NE(base, ThumbCacheKey(L"E:\\Books\\A.zip", 101, 5, 192, 0));
    EXPECT_NE(base, ThumbCacheKey(L"E:\\Books\\A.zip", 100, 6, 192, 0));
    EXPECT_NE(base, ThumbCacheKey(L"E:\\Books\\A.zip", 100, 5, 128, 0));
    EXPECT_NE(base, ThumbCacheKey(L"E:\\Books\\A.zip", 100, 5, 192, 0xFFFFFF));
}
