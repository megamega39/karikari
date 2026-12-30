#include <gtest/gtest.h>
#include "upscale_rule.h"

// 画面で拡大される絵だけを、AI で高画質にする
TEST(Upscale, OnlyWhenEnlargedOnScreen)
{
    EXPECT_TRUE(UpscaleWorth(640, 480, 2.0f));
    EXPECT_FALSE(UpscaleWorth(640, 480, 1.0f));
    EXPECT_FALSE(UpscaleWorth(640, 480, 0.5f));
    EXPECT_FALSE(UpscaleWorth(8, 8, 10.0f));        // 小さすぎる
    EXPECT_FALSE(UpscaleWorth(4000, 6000, 2.0f));   // 結果が大きくなりすぎる
    EXPECT_TRUE(UpscaleWorth(1500, 2200, 1.2f));
}

// 先のページが何倍で出るか
TEST(Upscale, ExpectedScale)
{
    EXPECT_FLOAT_EQ(UpscaleExpectedScale(0, 1920, 1080, 640, 480, false, true, 1), 2.25f);
    EXPECT_FLOAT_EQ(UpscaleExpectedScale(0, 1920, 1080, 640, 480, true, true, 1), 1.5f);   // 見開きは幅が半分
    EXPECT_FLOAT_EQ(UpscaleExpectedScale(0, 1920, 1080, 640, 480, false, false, 1), 1.0f); // 小さい画像を拡大しない設定
    EXPECT_FLOAT_EQ(UpscaleExpectedScale(0, 1920, 1080, 640, 480, false, false, 1.5f), 1.5f); // 画面の拡大率の分
    EXPECT_FLOAT_EQ(UpscaleExpectedScale(1, 1920, 1080, 640, 480, false, true, 1), 3.0f);
    EXPECT_FLOAT_EQ(UpscaleExpectedScale(2, 1920, 1080, 640, 480, false, true, 1), 2.25f);
    EXPECT_FLOAT_EQ(UpscaleExpectedScale(3, 1920, 1080, 640, 480, false, true, 1.25f), 1.25f);
    EXPECT_FLOAT_EQ(UpscaleExpectedScale(0, 1920, 1080, 0, 0, false, true, 1), 0.0f);
}
