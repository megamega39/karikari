#include <gtest/gtest.h>
#include "thumb_disk_policy.h"

TEST(ThumbDiskFileName, SameKeySameName)
{
    EXPECT_EQ(ThumbDiskFileName(L"c:\\a.zip|1|2|192|0"), ThumbDiskFileName(L"c:\\a.zip|1|2|192|0"));
}

TEST(ThumbDiskFileName, DifferentKeyDifferentName)
{
    EXPECT_NE(ThumbDiskFileName(L"c:\\a.zip|1|2|192|0"), ThumbDiskFileName(L"c:\\a.zip|1|3|192|0"));
}

TEST(ThumbDiskFileName, Shape)
{
    const std::wstring n = ThumbDiskFileName(L"x");
    ASSERT_EQ(n.size(), 20u);
    EXPECT_EQ(n.substr(16), L".jpg");
    for (int i = 0; i < 16; i++)
        EXPECT_TRUE((n[i] >= L'0' && n[i] <= L'9') || (n[i] >= L'a' && n[i] <= L'f'));
}

TEST(PickFilesToTrim, UnderCapNothing)
{
    std::vector<ThumbDiskEntry> e = { { L"a", 40, 1 }, { L"b", 50, 2 } };
    EXPECT_TRUE(PickFilesToTrim(e, 100).empty());
}

TEST(PickFilesToTrim, OldestFirstDownTo80Percent)
{
    // 合計 130、上限 100 → 80 以下まで。古い順に c(10) → a(30) → 残り 90 なので d(20) も → 70
    std::vector<ThumbDiskEntry> e = { { L"a", 30, 2 }, { L"b", 50, 9 }, { L"c", 10, 1 }, { L"d", 20, 3 }, { L"e", 20, 8 } };
    const auto picked = PickFilesToTrim(e, 100);
    ASSERT_EQ(picked.size(), 3u);
    EXPECT_EQ(picked[0], L"c");
    EXPECT_EQ(picked[1], L"a");
    EXPECT_EQ(picked[2], L"d");
}
