#include <gtest/gtest.h>
#include "slideshow_logic.h"

TEST(SlideshowLogic, Decide)
{
    EXPECT_EQ(SlideshowDecide(0, false, false, false), SlideshowStep::Stop);
    EXPECT_EQ(SlideshowDecide(10, false, false, false), SlideshowStep::Advance);
    EXPECT_EQ(SlideshowDecide(10, true, false, false), SlideshowStep::Wait);  // 一覧を出している
    EXPECT_EQ(SlideshowDecide(10, false, true, false), SlideshowStep::Wait);  // 動画・音声
    EXPECT_EQ(SlideshowDecide(10, false, false, true), SlideshowStep::Wait);  // 見つからない
}

TEST(SlideshowLogic, ReachedEnd)
{
    EXPECT_TRUE(SlideshowReachedEnd(9, 9));    // 最後でループなし: 動かなかった
    EXPECT_FALSE(SlideshowReachedEnd(9, 0));   // ループして最初へ
    EXPECT_FALSE(SlideshowReachedEnd(3, 5));   // 見開きで 2 枚進んだ
    EXPECT_FALSE(SlideshowReachedEnd(-1, -1)); // 位置が無い時は止めない
}

TEST(SlideshowLogic, ClampSeconds)
{
    EXPECT_EQ(SlideshowClampSeconds(0), 1);
    EXPECT_EQ(SlideshowClampSeconds(5), 5);
    EXPECT_EQ(SlideshowClampSeconds(99999), 600);
}
