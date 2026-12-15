#include <gtest/gtest.h>
#include "click_zones.h"

TEST(ClickZones, LeftRightQuarters)
{
    EXPECT_EQ(ClickZoneAt(0, 50, 400, 100), ClickZone::Left);
    EXPECT_EQ(ClickZoneAt(99, 50, 400, 100), ClickZone::Left);
    EXPECT_EQ(ClickZoneAt(100, 50, 400, 100), ClickZone::None);
    EXPECT_EQ(ClickZoneAt(299, 50, 400, 100), ClickZone::None);
    EXPECT_EQ(ClickZoneAt(300, 50, 400, 100), ClickZone::Right);
    EXPECT_EQ(ClickZoneAt(399, 50, 400, 100), ClickZone::Right);
}

TEST(ClickZones, TopBottomInMiddleColumn)
{
    EXPECT_EQ(ClickZoneAt(200, 0, 400, 100), ClickZone::Top);
    EXPECT_EQ(ClickZoneAt(200, 14, 400, 100), ClickZone::Top);
    EXPECT_EQ(ClickZoneAt(200, 15, 400, 100), ClickZone::None);
    EXPECT_EQ(ClickZoneAt(200, 84, 400, 100), ClickZone::None);
    EXPECT_EQ(ClickZoneAt(200, 85, 400, 100), ClickZone::Bottom);
    EXPECT_EQ(ClickZoneAt(200, 99, 400, 100), ClickZone::Bottom);
}

TEST(ClickZones, TopCornersAndBottomCorners)
{
    // 上の角は左右の端の上 15%
    EXPECT_EQ(ClickZoneAt(0, 0, 400, 100), ClickZone::TopLeft);
    EXPECT_EQ(ClickZoneAt(99, 14, 400, 100), ClickZone::TopLeft);
    EXPECT_EQ(ClickZoneAt(99, 15, 400, 100), ClickZone::Left);
    EXPECT_EQ(ClickZoneAt(300, 14, 400, 100), ClickZone::TopRight);
    EXPECT_EQ(ClickZoneAt(300, 15, 400, 100), ClickZone::Right);
    // 下の角は左右の端のまま
    EXPECT_EQ(ClickZoneAt(0, 99, 400, 100), ClickZone::Left);
    EXPECT_EQ(ClickZoneAt(399, 99, 400, 100), ClickZone::Right);
}

TEST(ClickZones, CornerActionsFollowReversedButtons)
{
    EXPECT_EQ(ClickZoneActionOf(ClickZone::TopLeft, false), ClickZoneAction::FirstPage);
    EXPECT_EQ(ClickZoneActionOf(ClickZone::TopRight, false), ClickZoneAction::LastPage);
    EXPECT_EQ(ClickZoneActionOf(ClickZone::TopLeft, true), ClickZoneAction::LastPage);
    EXPECT_EQ(ClickZoneActionOf(ClickZone::TopRight, true), ClickZoneAction::FirstPage);
}

TEST(ClickZones, OutsideOrEmpty)
{
    EXPECT_EQ(ClickZoneAt(-1, 50, 400, 100), ClickZone::None);
    EXPECT_EQ(ClickZoneAt(400, 50, 400, 100), ClickZone::None);
    EXPECT_EQ(ClickZoneAt(10, 10, 0, 0), ClickZone::None);
}

TEST(ClickZones, ActionsFollowReversedButtons)
{
    EXPECT_EQ(ClickZoneActionOf(ClickZone::Left, false), ClickZoneAction::PrevPage);
    EXPECT_EQ(ClickZoneActionOf(ClickZone::Right, false), ClickZoneAction::NextPage);
    EXPECT_EQ(ClickZoneActionOf(ClickZone::Left, true), ClickZoneAction::NextPage);
    EXPECT_EQ(ClickZoneActionOf(ClickZone::Right, true), ClickZoneAction::PrevPage);
    EXPECT_EQ(ClickZoneActionOf(ClickZone::Top, true), ClickZoneAction::PrevBook);
    EXPECT_EQ(ClickZoneActionOf(ClickZone::Bottom, false), ClickZoneAction::NextBook);
    EXPECT_EQ(ClickZoneActionOf(ClickZone::None, false), ClickZoneAction::None);
}
