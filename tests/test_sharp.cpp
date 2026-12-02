#include <gtest/gtest.h>
#include "sharp_region.h"

// ページ 0,0〜1000,1500 を、窓 800×600 に描いている（絵は 400 画素幅 → 2.5 倍に引き伸ばし）
TEST(SharpRegionTest, VisiblePartOfZoomedPage)
{
    SharpNeed n = ComputeSharpNeed(0, 0, 1000, 1500, 800, 600, 0, 400, 300, 1.0f, 400);
    ASSERT_TRUE(n.need);
    EXPECT_NEAR(n.rect.x, 0.0f, 1e-4); EXPECT_NEAR(n.rect.y, 0.0f, 1e-4);
    EXPECT_NEAR(n.rect.w, 0.8f, 1e-4); EXPECT_NEAR(n.rect.h, 0.4f, 1e-4);
    EXPECT_EQ(n.outW, 800u); EXPECT_EQ(n.outH, 600u);
}

TEST(SharpRegionTest, NotStretchedNoNeed)
{
    EXPECT_FALSE(ComputeSharpNeed(0, 0, 400, 600, 800, 600, 0, 400, 300, 1.0f, 400).need);
    EXPECT_FALSE(ComputeSharpNeed(0, 0, 450, 600, 800, 600, 0, 400, 300, 1.0f, 400).need); // 1.125 倍は描き直さない
    EXPECT_TRUE(ComputeSharpNeed(0, 0, 400, 600, 800, 600, 0, 400, 300, 1.5f, 400).need);  // 高 DPI では実画素で比べる
}

TEST(SharpRegionTest, ScrolledAndOffscreen)
{
    // ページが左上にはみ出している: 見えるのは右下の部分
    SharpNeed n = ComputeSharpNeed(-500, -900, 500, 600, 800, 600, 0, 0, 0, 1.0f, 300);
    ASSERT_TRUE(n.need);
    EXPECT_NEAR(n.rect.x, 0.5f, 1e-4); EXPECT_NEAR(n.rect.y, 0.6f, 1e-4);
    EXPECT_NEAR(n.rect.w, 0.5f, 1e-4); EXPECT_NEAR(n.rect.h, 0.4f, 1e-4);
    EXPECT_EQ(n.outW, 500u); EXPECT_EQ(n.outH, 600u);
    // 窓の外
    EXPECT_FALSE(ComputeSharpNeed(900, 0, 1900, 1500, 800, 600, 0, 400, 300, 1.0f, 300).need);
}

TEST(SharpRegionTest, Rotated90)
{
    // 回転前のページ 0,0〜2000,1000 を中心 400,300 で 90 度回す。窓 800×600 は回転前の座標で 100,-100〜700,700
    SharpNeed n = ComputeSharpNeed(0, 0, 2000, 1000, 800, 600, 90, 400, 300, 1.0f, 500);
    ASSERT_TRUE(n.need);
    EXPECT_NEAR(n.rect.x, 100.0f / 2000, 1e-4); EXPECT_NEAR(n.rect.y, 0.0f, 1e-4);
    EXPECT_NEAR(n.rect.w, 600.0f / 2000, 1e-4); EXPECT_NEAR(n.rect.h, 0.7f, 1e-4);
    EXPECT_EQ(n.outW, 600u); EXPECT_EQ(n.outH, 700u);
}

TEST(SharpRegionTest, CapsOutputSize)
{
    SharpNeed n = ComputeSharpNeed(0, 0, 100000, 100000, 20000, 10000, 0, 0, 0, 1.0f, 1000);
    ASSERT_TRUE(n.need);
    EXPECT_LE(std::max(n.outW, n.outH), 8192u);
    EXPECT_LE((double)n.outW * n.outH, 33.0e6 * 1.001);
}

TEST(SharpRegionTest, Covers)
{
    const SharpRect have{ 0.1f, 0.1f, 0.5f, 0.5f };
    EXPECT_TRUE(SharpCovers(have, 1000, { 0.2f, 0.2f, 0.3f, 0.3f }, 600));   // 内側で、細かさも足りる
    EXPECT_FALSE(SharpCovers(have, 1000, { 0.2f, 0.2f, 0.3f, 0.3f }, 1000)); // さらに拡大した
    EXPECT_FALSE(SharpCovers(have, 1000, { 0.5f, 0.2f, 0.3f, 0.3f }, 600));  // はみ出した（スクロール）
    EXPECT_FALSE(SharpCovers(SharpRect{}, 0, { 0.2f, 0.2f, 0.3f, 0.3f }, 600));
}
