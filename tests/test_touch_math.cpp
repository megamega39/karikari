#include <gtest/gtest.h>
#include "touch_math.h"

TEST(TouchMath, ZoomAroundCenterKeepsScroll)
{
    // 窓の真ん中で拡大しても、位置が 0 なら 0 のまま
    EXPECT_FLOAT_EQ(ZoomScrollAround(200, 400, 0, 2.0f), 0.0f);
}

TEST(TouchMath, ZoomAroundPointKeepsPointFixed)
{
    // 拡大前に point の下にある所（中心からの距離 d）は、拡大後も point の下にある
    const float view = 400, scroll = 30, point = 100, ratio = 1.5f;
    const float before = point - (view / 2 + scroll);          // 画像の中心から point まで
    const float s2 = ZoomScrollAround(point, view, scroll, ratio);
    const float after = point - (view / 2 + s2);
    EXPECT_NEAR(after, before * ratio, 1e-4);
}

TEST(TouchMath, ZoomOutAroundPoint)
{
    const float s2 = ZoomScrollAround(300, 400, -50, 0.5f);
    EXPECT_NEAR(300 - (200 + s2), (300 - (200 - 50)) * 0.5f, 1e-4);
}

TEST(TouchMath, SwipeNeedsDistance)
{
    EXPECT_EQ(SwipeDirection(-59, 0, 400, 1.0f), 0);
    EXPECT_EQ(SwipeDirection(-60, 0, 400, 1.0f), -1);
    EXPECT_EQ(SwipeDirection(60, 0, 400, 1.0f), 1);
    EXPECT_EQ(SwipeDirection(100, 0, 2000, 1.0f), 0);  // 広い画面では幅の 8%（160px）が要る
    EXPECT_EQ(SwipeDirection(160, 0, 2000, 1.0f), 1);
    EXPECT_EQ(SwipeDirection(-100, 0, 400, 2.0f), 0);  // 高い DPI では 120px
}

TEST(TouchMath, SwipeMustBeMostlyHorizontal)
{
    EXPECT_EQ(SwipeDirection(100, 50, 400, 1.0f), 1);
    EXPECT_EQ(SwipeDirection(100, 51, 400, 1.0f), 0);
    EXPECT_EQ(SwipeDirection(0, 200, 400, 1.0f), 0);
}
