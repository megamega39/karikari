#include <gtest/gtest.h>
#include "page_gauge.h"

TEST(PageGauge, StripAtBottom)
{
    EXPECT_FALSE(PageGaugeInStrip(51, 100, 48));
    EXPECT_TRUE(PageGaugeInStrip(52, 100, 48));
    EXPECT_TRUE(PageGaugeInStrip(99, 100, 48));
    EXPECT_FALSE(PageGaugeInStrip(100, 100, 48));
    EXPECT_FALSE(PageGaugeInStrip(50, 0, 48));
}

TEST(PageGauge, IndexAtEndsAndClamp)
{
    // レールは 20 から 420（幅 400）、11 ページ
    EXPECT_EQ(PageGaugeIndexAt(20, 440, 20, 11, false), 0);
    EXPECT_EQ(PageGaugeIndexAt(420, 440, 20, 11, false), 10);
    EXPECT_EQ(PageGaugeIndexAt(220, 440, 20, 11, false), 5);
    EXPECT_EQ(PageGaugeIndexAt(-50, 440, 20, 11, false), 0);
    EXPECT_EQ(PageGaugeIndexAt(1000, 440, 20, 11, false), 10);
}

TEST(PageGauge, RightToLeft)
{
    EXPECT_EQ(PageGaugeIndexAt(420, 440, 20, 11, true), 0);
    EXPECT_EQ(PageGaugeIndexAt(20, 440, 20, 11, true), 10);
    EXPECT_FLOAT_EQ(PageGaugeKnobX(0, 440, 20, 11, true), 420.0f);
    EXPECT_FLOAT_EQ(PageGaugeKnobX(10, 440, 20, 11, true), 20.0f);
}

TEST(PageGauge, SinglePage)
{
    EXPECT_EQ(PageGaugeIndexAt(300, 440, 20, 1, false), 0);
    EXPECT_FLOAT_EQ(PageGaugeKnobX(0, 440, 20, 1, false), 20.0f);
}

TEST(PageGauge, KnobRoundTrip)
{
    for (int rtl = 0; rtl < 2; rtl++)
        for (int i = 0; i < 200; i++)
            EXPECT_EQ(PageGaugeIndexAt(PageGaugeKnobX(i, 1000, 24, 200, rtl != 0), 1000, 24, 200, rtl != 0), i);
}
