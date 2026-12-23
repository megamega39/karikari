#include <gtest/gtest.h>
#include "click_zones.h"

TEST(ClickZones, MiddleRowSidesSplitInThree)
{
    // 幅 400・高さ 100・一番広い 25: 左右の列は幅 100、真ん中の段は 15〜85 を 3 つ（15・38.3・61.7・85）
    EXPECT_EQ(ClickZoneAt(0, 20, 400, 100), ClickZone::LeftTop);
    EXPECT_EQ(ClickZoneAt(99, 38, 400, 100), ClickZone::LeftTop);
    EXPECT_EQ(ClickZoneAt(50, 39, 400, 100), ClickZone::Left);
    EXPECT_EQ(ClickZoneAt(50, 61, 400, 100), ClickZone::Left);
    EXPECT_EQ(ClickZoneAt(50, 62, 400, 100), ClickZone::LeftBottom);
    EXPECT_EQ(ClickZoneAt(50, 84, 400, 100), ClickZone::LeftBottom);
    EXPECT_EQ(ClickZoneAt(100, 50, 400, 100), ClickZone::Center);
    EXPECT_EQ(ClickZoneAt(299, 50, 400, 100), ClickZone::Center);
    EXPECT_EQ(ClickZoneAt(300, 20, 400, 100), ClickZone::RightTop);
    EXPECT_EQ(ClickZoneAt(399, 50, 400, 100), ClickZone::Right);
    EXPECT_EQ(ClickZoneAt(300, 80, 400, 100), ClickZone::RightBottom);
}

TEST(ClickZones, TopRowSevenColumns)
{
    // 1/8・1/8・1/8・1/4・1/8・1/8・1/8（幅 400 で 50・50・50・100・50・50・50）
    EXPECT_EQ(ClickZoneAt(0, 0, 400, 100), ClickZone::TopFarLeft);
    EXPECT_EQ(ClickZoneAt(49, 0, 400, 100), ClickZone::TopFarLeft);
    EXPECT_EQ(ClickZoneAt(50, 0, 400, 100), ClickZone::TopLeft);
    EXPECT_EQ(ClickZoneAt(100, 0, 400, 100), ClickZone::TopInnerLeft);
    EXPECT_EQ(ClickZoneAt(149, 0, 400, 100), ClickZone::TopInnerLeft);
    EXPECT_EQ(ClickZoneAt(150, 0, 400, 100), ClickZone::Top);
    EXPECT_EQ(ClickZoneAt(249, 0, 400, 100), ClickZone::Top);
    EXPECT_EQ(ClickZoneAt(250, 0, 400, 100), ClickZone::TopInnerRight);
    EXPECT_EQ(ClickZoneAt(300, 0, 400, 100), ClickZone::TopRight);
    EXPECT_EQ(ClickZoneAt(349, 0, 400, 100), ClickZone::TopRight);
    EXPECT_EQ(ClickZoneAt(350, 0, 400, 100), ClickZone::TopFarRight);
    EXPECT_EQ(ClickZoneAt(399, 14, 400, 100), ClickZone::TopFarRight);
}

TEST(ClickZones, BottomRowSevenColumns)
{
    EXPECT_EQ(ClickZoneAt(0, 99, 400, 100), ClickZone::BottomFarLeft);
    EXPECT_EQ(ClickZoneAt(60, 85, 400, 100), ClickZone::BottomLeft);
    EXPECT_EQ(ClickZoneAt(120, 99, 400, 100), ClickZone::BottomInnerLeft);
    EXPECT_EQ(ClickZoneAt(200, 99, 400, 100), ClickZone::Bottom);
    EXPECT_EQ(ClickZoneAt(270, 99, 400, 100), ClickZone::BottomInnerRight);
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

TEST(ClickZones, BoundsMatchHitTest)
{
    // 四角の真ん中を ClickZoneAt に通すと、同じマスになる（広さ・大きさを変えて）
    for (bool more : { false, true })
    for (int edge : { 5, 12, 20, 25 })
        for (int w : { 400, 1280, 1919 })
            for (int h : { 300, 1080 })
                for (int i = 0; i < kClickZoneCount; i++)
                {
                    const ClickZone z = static_cast<ClickZone>(i);
                    if (z != ClickZone::Center && !ClickZoneUsed(z, more)) continue;
                    const ClickZoneBox b = ClickZoneBounds(z, edge, more);
                    const int x = (int)((b.left + b.right) / 2 * w), y = (int)((b.top + b.bottom) / 2 * h);
                    EXPECT_EQ(ClickZoneAt(x, y, w, h, edge, more), z) << "more=" << more << " edge=" << edge << " w=" << w << " h=" << h << " zone=" << i;
                }
}

TEST(ClickZones, MigrateFrom13)
{
    // 前の版の 13 か所: 上 5・左・真ん中・右・下 5
    const std::vector<std::wstring> old = { L"a", L"b", L"c", L"d", L"e", L"L", L"", L"R", L"f", L"g", L"h", L"i", L"j" };
    std::wstring z[kClickZoneCount];
    ClickZoneMigrate(old, z);
    EXPECT_EQ(z[(int)ClickZone::TopFarLeft], L"a");
    EXPECT_EQ(z[(int)ClickZone::TopLeft], L"b");
    EXPECT_EQ(z[(int)ClickZone::TopInnerLeft], L"");
    EXPECT_EQ(z[(int)ClickZone::Top], L"c");
    EXPECT_EQ(z[(int)ClickZone::TopInnerRight], L"");
    EXPECT_EQ(z[(int)ClickZone::TopRight], L"d");
    EXPECT_EQ(z[(int)ClickZone::TopFarRight], L"e");
    EXPECT_EQ(z[(int)ClickZone::LeftTop], L"");
    EXPECT_EQ(z[(int)ClickZone::Left], L"L");
    EXPECT_EQ(z[(int)ClickZone::LeftBottom], L"");
    EXPECT_EQ(z[(int)ClickZone::Right], L"R");
    EXPECT_EQ(z[(int)ClickZone::BottomFarLeft], L"f");
    EXPECT_EQ(z[(int)ClickZone::BottomLeft], L"g");
    EXPECT_EQ(z[(int)ClickZone::Bottom], L"h");
    EXPECT_EQ(z[(int)ClickZone::BottomRight], L"i");
    EXPECT_EQ(z[(int)ClickZone::BottomFarRight], L"j");
    EXPECT_EQ(z[(int)ClickZone::BottomInnerLeft], L"");
}

TEST(ClickZones, MigrateFrom9And21)
{
    const std::vector<std::wstring> nine = { L"tl", L"t", L"tr", L"l", L"c", L"r", L"bl", L"b", L"br" };
    std::wstring z[kClickZoneCount];
    ClickZoneMigrate(nine, z);
    EXPECT_EQ(z[(int)ClickZone::TopFarLeft], L"tl");
    EXPECT_EQ(z[(int)ClickZone::TopLeft], L"tl");
    EXPECT_EQ(z[(int)ClickZone::Top], L"t");
    EXPECT_EQ(z[(int)ClickZone::TopFarRight], L"tr");
    EXPECT_EQ(z[(int)ClickZone::Left], L"l");
    EXPECT_EQ(z[(int)ClickZone::Right], L"r");
    EXPECT_EQ(z[(int)ClickZone::BottomRight], L"br");
    EXPECT_EQ(z[(int)ClickZone::BottomInnerRight], L"");

    std::vector<std::wstring> all;
    for (int i = 0; i < kClickZoneCount; i++) all.push_back(std::to_wstring(i));
    ClickZoneMigrate(all, z);
    for (int i = 0; i < kClickZoneCount; i++) EXPECT_EQ(z[i], std::to_wstring(i));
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
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::TopInnerLeft, false), L""); // 足した場所は初めは「なし」
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::LeftTop, false), L"");
    EXPECT_EQ(ClickZoneDefaultAction(ClickZone::RightBottom, true), L"");
}

TEST(ClickZones, SettingOverridesDefault)
{
    EXPECT_EQ(ClickZoneActionFor(ClickZone::Left, L"", false), L"prev_page");
    EXPECT_EQ(ClickZoneActionFor(ClickZone::Left, L"none", false), L"");
    EXPECT_EQ(ClickZoneActionFor(ClickZone::Center, L"image_only", false), L""); // 真ん中は割り当てられない
    EXPECT_EQ(ClickZoneActionFor(ClickZone::None, L"image_only", false), L"");
}

TEST(ClickZones, EdgeWidth)
{
    // 25（一番広い）は今までと同じ区切り
    EXPECT_EQ(ClickZoneAt(99, 50, 400, 100, 25), ClickZone::Left);
    EXPECT_EQ(ClickZoneAt(100, 50, 400, 100, 25), ClickZone::Center);
    EXPECT_EQ(ClickZoneAt(200, 14, 400, 100, 25), ClickZone::Top);
    EXPECT_EQ(ClickZoneAt(200, 15, 400, 100, 25), ClickZone::Center);
    // 10 にすると左右は 10%、上下は 6% に狭くなる
    EXPECT_EQ(ClickZoneAt(39, 50, 400, 100, 10), ClickZone::Left);
    EXPECT_EQ(ClickZoneAt(40, 50, 400, 100, 10), ClickZone::Center);
    EXPECT_EQ(ClickZoneAt(360, 50, 400, 100, 10), ClickZone::Right);
    EXPECT_EQ(ClickZoneAt(359, 50, 400, 100, 10), ClickZone::Center);
    EXPECT_EQ(ClickZoneAt(200, 5, 400, 100, 10), ClickZone::Top);
    EXPECT_EQ(ClickZoneAt(200, 6, 400, 100, 10), ClickZone::Center);
    EXPECT_EQ(ClickZoneAt(200, 94, 400, 100, 10), ClickZone::Bottom);
    EXPECT_EQ(ClickZoneAt(200, 93, 400, 100, 10), ClickZone::Center);
}

TEST(ClickZones, ClampEdge)
{
    EXPECT_EQ(ClickZoneClampEdge(0), 5);
    EXPECT_EQ(ClickZoneClampEdge(12), 12);
    EXPECT_EQ(ClickZoneClampEdge(80), 25);
    EXPECT_EQ(ClickZoneAt(30, 50, 400, 100, 0), ClickZoneAt(30, 50, 400, 100, 5)); // 範囲の外は収める
}

TEST(ClickZones, BasicLayoutIsTheOldOne)
{
    // 場所を増やさない形は前の 13 か所と同じ: 上下の段は 1/8・1/8・1/2・1/8・1/8、左右の列は 1 つ
    EXPECT_EQ(ClickZoneAt(49, 0, 400, 100, 25, false), ClickZone::TopFarLeft);
    EXPECT_EQ(ClickZoneAt(50, 0, 400, 100, 25, false), ClickZone::TopLeft);
    EXPECT_EQ(ClickZoneAt(99, 0, 400, 100, 25, false), ClickZone::TopLeft);
    EXPECT_EQ(ClickZoneAt(100, 0, 400, 100, 25, false), ClickZone::Top);
    EXPECT_EQ(ClickZoneAt(299, 0, 400, 100, 25, false), ClickZone::Top);
    EXPECT_EQ(ClickZoneAt(300, 0, 400, 100, 25, false), ClickZone::TopRight);
    EXPECT_EQ(ClickZoneAt(350, 0, 400, 100, 25, false), ClickZone::TopFarRight);
    EXPECT_EQ(ClickZoneAt(120, 99, 400, 100, 25, false), ClickZone::Bottom);
    EXPECT_EQ(ClickZoneAt(0, 20, 400, 100, 25, false), ClickZone::Left);
    EXPECT_EQ(ClickZoneAt(0, 80, 400, 100, 25, false), ClickZone::Left);
    EXPECT_EQ(ClickZoneAt(399, 20, 400, 100, 25, false), ClickZone::Right);
    EXPECT_EQ(ClickZoneAt(200, 50, 400, 100, 25, false), ClickZone::Center);
    EXPECT_FALSE(ClickZoneUsed(ClickZone::TopInnerLeft, false));
    EXPECT_FALSE(ClickZoneUsed(ClickZone::LeftTop, false));
    EXPECT_TRUE(ClickZoneUsed(ClickZone::LeftTop, true));
    EXPECT_TRUE(ClickZoneUsed(ClickZone::Left, false));
    EXPECT_FALSE(ClickZoneUsed(ClickZone::Center, true));
}

TEST(ClickZones, AddedAreasBelongToMiddleWhenEmpty)
{
    EXPECT_EQ(ClickZoneParent(ClickZone::TopInnerLeft), ClickZone::Top);
    EXPECT_EQ(ClickZoneParent(ClickZone::TopInnerRight), ClickZone::Top);
    EXPECT_EQ(ClickZoneParent(ClickZone::BottomInnerRight), ClickZone::Bottom);
    EXPECT_EQ(ClickZoneParent(ClickZone::LeftTop), ClickZone::Left);
    EXPECT_EQ(ClickZoneParent(ClickZone::RightBottom), ClickZone::Right);
    EXPECT_EQ(ClickZoneParent(ClickZone::TopLeft), ClickZone::TopLeft); // 元からある場所は自分
    EXPECT_EQ(ClickZoneParent(ClickZone::Center), ClickZone::Center);
    // 左の列の 3 つを合わせると、増やさない時の左の列と同じ四角
    ClickZoneBox b = ClickZoneBounds(ClickZone::Left, 20, true);
    b = ClickZoneUnion(b, ClickZoneBounds(ClickZone::LeftTop, 20, true));
    b = ClickZoneUnion(b, ClickZoneBounds(ClickZone::LeftBottom, 20, true));
    const ClickZoneBox basic = ClickZoneBounds(ClickZone::Left, 20, false);
    EXPECT_FLOAT_EQ(b.top, basic.top);
    EXPECT_FLOAT_EQ(b.bottom, basic.bottom);
    EXPECT_FLOAT_EQ(b.right, basic.right);
    // 上の真ん中と両脇を合わせると、増やさない時の上の真ん中と同じ幅
    ClickZoneBox t = ClickZoneBounds(ClickZone::Top, 20, true);
    t = ClickZoneUnion(t, ClickZoneBounds(ClickZone::TopInnerLeft, 20, true));
    t = ClickZoneUnion(t, ClickZoneBounds(ClickZone::TopInnerRight, 20, true));
    const ClickZoneBox tb = ClickZoneBounds(ClickZone::Top, 20, false);
    EXPECT_FLOAT_EQ(t.left, tb.left);
    EXPECT_FLOAT_EQ(t.right, tb.right);
}
