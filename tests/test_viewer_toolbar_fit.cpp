#include <gtest/gtest.h>
#include "viewer_toolbar_fit.h"

static const int kGroups[kViewerHideGroups + 1] = { 800, 768, 696, 568, 536, 432 };

TEST(ViewerGroupsToHide, WideHidesNothing)
{
    EXPECT_EQ(ViewerGroupsToHide(1000, kGroups, 8), 0);
}

TEST(ViewerGroupsToHide, ExactFitHidesNothing)
{
    EXPECT_EQ(ViewerGroupsToHide(808, kGroups, 8), 0);
}

TEST(ViewerGroupsToHide, SlightlyNarrowHidesFirstGroup)
{
    EXPECT_EQ(ViewerGroupsToHide(807, kGroups, 8), 1);
}

TEST(ViewerGroupsToHide, HidesInOrderUntilFits)
{
    // 800 → 768 → 696 → 568: 568 + 8 = 576 なら3組
    EXPECT_EQ(ViewerGroupsToHide(576, kGroups, 8), 3);
    EXPECT_EQ(ViewerGroupsToHide(575, kGroups, 8), 4);
}

TEST(ViewerGroupsToHide, VeryNarrowStopsAtAll)
{
    EXPECT_EQ(ViewerGroupsToHide(100, kGroups, 8), kViewerHideGroups);
}
