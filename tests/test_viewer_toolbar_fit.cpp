#include <gtest/gtest.h>
#include "viewer_toolbar_fit.h"

static const int kGroups[kViewerHideGroups] = { 32, 72, 128, 32, 104 };

TEST(ViewerGroupsToHide, WideHidesNothing)
{
    EXPECT_EQ(ViewerGroupsToHide(1000, 200, 600, kGroups, 8), 0);
}

TEST(ViewerGroupsToHide, ExactFitHidesNothing)
{
    EXPECT_EQ(ViewerGroupsToHide(808, 200, 600, kGroups, 8), 0);
}

TEST(ViewerGroupsToHide, SlightlyNarrowHidesFirstGroup)
{
    EXPECT_EQ(ViewerGroupsToHide(807, 200, 600, kGroups, 8), 1);
}

TEST(ViewerGroupsToHide, HidesInOrderUntilFits)
{
    // 600 → 568 → 496 → 368: 200 + 368 + 8 = 576 なら3組
    EXPECT_EQ(ViewerGroupsToHide(576, 200, 600, kGroups, 8), 3);
    EXPECT_EQ(ViewerGroupsToHide(575, 200, 600, kGroups, 8), 4);
}

TEST(ViewerGroupsToHide, VeryNarrowStopsAtAll)
{
    EXPECT_EQ(ViewerGroupsToHide(100, 200, 600, kGroups, 8), kViewerHideGroups);
}
