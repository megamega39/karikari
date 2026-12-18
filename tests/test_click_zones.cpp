#include <gtest/gtest.h>
#include "click_zones.h"

TEST(ClickZones, MiddleRowQuarterHalfQuarter)
{
    EXPECT_EQ(ClickZoneAt(0, 50, 400, 100), ClickZone::Left);
    EXPECT_EQ(ClickZoneAt(99, 50, 400, 100), ClickZone::Left);
    EXPECT_EQ(ClickZoneAt(100, 50, 400, 100), ClickZone::Center);
    EXPECT_EQ(ClickZoneAt(299, 50, 400, 100), ClickZone::Center);
    EXPECT_EQ(ClickZoneAt(300, 50, 400, 100), ClickZone::Right);
    EXPECT_EQ(ClickZoneAt(399, 50, 400, 100), ClickZone::Right);
}

TEST(ClickZones, TopRowFiveColumns)
{
    // 1/8・1/8・1/2・1/8・1/8（幅 400 で 50・50・200・50・50）
    EXPECT_EQ(ClickZoneAt(0, 0, 400, 100), ClickZone::TopFarLeft);
    EXPECT_EQ(ClickZoneAt(49, 0, 400, 100), ClickZone::TopFarLeft);
    EXPECT_EQ(ClickZoneAt(50, 0, 400, 100), ClickZone::TopLeft);
    EXPECT_EQ(ClickZoneAt(99, 0, 400, 100), ClickZone::TopLeft);
    EXPECT_EQ(ClickZoneAt(100, 0, 400, 100), ClickZone::Top);
    EXPECT_EQ(ClickZoneAt(299, 0, 400, 100), ClickZone::Top);
    EXPECT_EQ(ClickZoneAt(300, 0, 400, 100), ClickZone::TopRight);
    EXPECT_EQ(ClickZoneAt(349, 0, 400, 100), ClickZone::TopRight);
    EXPECT_EQ(ClickZoneAt(350, 0, 400, 100), ClickZone::TopFarRight);
    EXPECT_EQ(ClickZoneAt(399, 14, 400, 100), ClickZone::TopFarRight);
}

TEST(ClickZones, BottomRowFiveColumns)
{
    EXPECT_EQ(ClickZoneAt(0, 99, 400, 100), ClickZone::BottomFarLeft);
    EXPECT_EQ(ClickZoneAt(60, 85, 400, 100), ClickZone::BottomLeft);
    EXPECT_EQ(ClickZoneAt(200, 99, 400, 100), ClickZone::Bottom);
    EXPECT_EQ(ClickZoneAt(320, 99, 400, 100), ClickZone::BottomRight);
    EXPECT_EQ(ClickZoneAt(399, 99, 400, 100), ClickZone::BottomFarRight);
}

TEST(ClickZones, RowsFifteenPercent)
{
    EXPECT_EQ(ClickZoneAt(200, 14, 400, 100), ClickZone::Top);
    EXPECT_EQ(ClickZoneAt(200, 15, 400, 100), ClickZone::Center);
    EXPECT_EQ(ClickZoneAt(200, 84, 400, 100), ClickZone::Center);
    EXPECT_EQ(ClickZoneAt(200, 85, 400, 100), ClickZone::Bottom);
}

TEST(ClickZones, OutsideOrEmpty)
{
    EXPECT_EQ(ClickZoneAt(-1, 50, 400, 100), ClickZone::None);
    EXPECT_EQ(ClickZoneAt(400, 50, 400, 100), ClickZone::None);
    EXPECT_EQ(ClickZoneAt(10, 10, 0, 0), ClickZone::None);
}

TEST(ClickZones, DefaultsKeepOldBehavior)
{
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::Left, false), L"prev_page");
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::Right, false), L"next_page");
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::Left, true), L"next_page");
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::Right, true), L"prev_page");
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::TopFarLeft, false), L"first_page");
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::TopFarLeft, true), L"last_page");
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::TopFarRight, false), L"last_page");
    // 上下の段の内側と下の外側は、向きによらない操作
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::TopLeft, true), L"image_only");
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::TopRight, false), L"nav_up");
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::BottomFarLeft, true), L"bookshelf");
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::BottomLeft, false), L"history");
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::BottomRight, false), L"page_list");
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::BottomFarRight, true), L"stars");
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::Top, true), kZonePrevBook);
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::Bottom, false), kZoneNextBook);
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::Center, false), L"");
}

TEST(ClickZones, SettingOverridesDefault)
{
    EXPECT_EQ(ClickZoneActionFor(ClickZone::Left, L"", false), L"prev_page");
    EXPECT_EQ(ClickZoneActionFor(ClickZone::Left, L"none", false), L"");
    EXPECT_EQ(ClickZoneActionFor(ClickZone::Center, L"image_only", false), L""); // 真ん中は割り当てられない
    EXPECT_EQ(ClickZoneActionFor(ClickZone::None, L"image_only", false), L"");
}
