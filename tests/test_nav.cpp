#include <gtest/gtest.h>
#include "nav_utils.h"
#include <vector>

// === ResolveNavIndex: ラップ有効 ===

TEST(ResolveNavIndex, WrapEnabled_NegativeWrapsToEnd) {
    EXPECT_EQ(ResolveNavIndex(-1, 10, true), 9);
}

TEST(ResolveNavIndex, WrapEnabled_OverMaxWrapsToStart) {
    EXPECT_EQ(ResolveNavIndex(10, 10, true), 0);
}

TEST(ResolveNavIndex, WrapEnabled_ValidIndexUnchanged) {
    EXPECT_EQ(ResolveNavIndex(5, 10, true), 5);
}

TEST(ResolveNavIndex, WrapEnabled_FirstIndex) {
    EXPECT_EQ(ResolveNavIndex(0, 10, true), 0);
}

TEST(ResolveNavIndex, WrapEnabled_LastIndex) {
    EXPECT_EQ(ResolveNavIndex(9, 10, true), 9);
}

// === ResolveNavIndex: ラップ無効 ===

TEST(ResolveNavIndex, WrapDisabled_NegativeReturnsInvalid) {
    EXPECT_EQ(ResolveNavIndex(-1, 10, false), -1);
}

TEST(ResolveNavIndex, WrapDisabled_OverMaxReturnsInvalid) {
    EXPECT_EQ(ResolveNavIndex(10, 10, false), -1);
}

TEST(ResolveNavIndex, WrapDisabled_ValidIndexUnchanged) {
    EXPECT_EQ(ResolveNavIndex(5, 10, false), 5);
}

TEST(ResolveNavIndex, WrapDisabled_FirstIndex) {
    EXPECT_EQ(ResolveNavIndex(0, 10, false), 0);
}

TEST(ResolveNavIndex, WrapDisabled_LastIndex) {
    EXPECT_EQ(ResolveNavIndex(9, 10, false), 9);
}

// === エッジケース ===

TEST(ResolveNavIndex, TotalZero) {
    EXPECT_EQ(ResolveNavIndex(0, 0, true), -1);
    EXPECT_EQ(ResolveNavIndex(0, 0, false), -1);
}

TEST(ResolveNavIndex, TotalOne_WrapEnabled) {
    EXPECT_EQ(ResolveNavIndex(0, 1, true), 0);
    EXPECT_EQ(ResolveNavIndex(-1, 1, true), 0);
    EXPECT_EQ(ResolveNavIndex(1, 1, true), 0);
}

TEST(ResolveNavIndex, TotalOne_WrapDisabled) {
    EXPECT_EQ(ResolveNavIndex(0, 1, false), 0);
    EXPECT_EQ(ResolveNavIndex(-1, 1, false), -1);
    EXPECT_EQ(ResolveNavIndex(1, 1, false), -1);
}

TEST(ResolveNavIndex, NegativeTotal) {
    EXPECT_EQ(ResolveNavIndex(0, -1, true), -1);
    EXPECT_EQ(ResolveNavIndex(0, -1, false), -1);
}

// === ResolveResumeIndex ===

TEST(ResolveResumeIndex, Rules) {
    std::unordered_map<std::wstring, int> m = { { L"a", 0 }, { L"b", 1 }, { L"c", 2 } };
    EXPECT_EQ(ResolveResumeIndex(m, 3, L"c", 0), 2);   // パス優先
    EXPECT_EQ(ResolveResumeIndex(m, 3, L"gone", 1), 1); // なければ番号
    EXPECT_EQ(ResolveResumeIndex(m, 3, L"gone", 3), -1); // 範囲外
    EXPECT_EQ(ResolveResumeIndex(m, 3, L"", -1), -1);
    EXPECT_EQ(ResolveResumeIndex(m, 2, L"c", 1), 1);   // 一覧より大きい番号は使わない
    EXPECT_EQ(ResolveResumeIndex({}, 0, L"a", 0), -1);
}

// === ResolvePrevIndex: 縦横の全組み合わせ ===

// mask の bit が立っている番号を縦長とみなす
static int PagesFor(unsigned mask, int total, bool coverSingle, int i) {
    if (i + 1 >= total || (coverSingle && i == 0)) return 1;
    return ((mask >> i) & 1) && ((mask >> (i + 1)) & 1) ? 2 : 1;
}

TEST(ResolvePrevIndex, ForwardThenBackIsExactReverse) {
    const int total = 8;
    for (int cover = 0; cover < 2; cover++)
        for (unsigned mask = 0; mask < (1u << total); mask++)
            for (int start = 0; start < total; start++) {
                auto pages = [&](int i) { return PagesFor(mask, total, cover != 0, i); };
                std::vector<int> views;
                std::unordered_map<int, int> history;
                for (int i = start; i < total; i += pages(i)) {
                    if (!views.empty()) history[i] = views.back();
                    views.push_back(i);
                }
                for (size_t k = views.size() - 1; k > 0; k--)
                    ASSERT_EQ(ResolvePrevIndex(views[k], history[views[k]], pages), views[k - 1])
                        << "mask=" << mask << " start=" << start;
            }
}

TEST(ResolvePrevIndex, NeverSkipsWithoutHistory) {
    const int total = 8;
    for (int cover = 0; cover < 2; cover++)
        for (unsigned mask = 0; mask < (1u << total); mask++)
            for (int start = 0; start < total; start++) {
                auto pages = [&](int i) { return PagesFor(mask, total, cover != 0, i); };
                for (int cur = start; cur > 0;) {
                    int prev = ResolvePrevIndex(cur, -1, pages);
                    ASSERT_GE(prev, 0);
                    ASSERT_LT(prev, cur);
                    ASSERT_GE(prev + pages(prev), cur) << "skipped: mask=" << mask << " cur=" << cur;
                    cur = prev;
                }
            }
}

TEST(ResolvePrevIndex, Edges) {
    auto two = [](int) { return 2; };
    auto one = [](int) { return 1; };
    EXPECT_EQ(ResolvePrevIndex(0, -1, two), -1);
    EXPECT_EQ(ResolvePrevIndex(1, -1, two), 0);  // 先頭を飛び越えない
    EXPECT_EQ(ResolvePrevIndex(4, 2, one), 3);   // つながらない記録は使わない
    EXPECT_EQ(ResolvePrevIndex(4, 6, one), 3);   // 後ろを指す記録は使わない
}

// === 一覧の中身が変わったときの現在位置 ===

TEST(ResolveResync, Rules) {
    auto eq = [](ResyncResult r, ResyncAction a, int i) { return r.action == a && r.index == i; };
    EXPECT_TRUE(eq(ResolveResync(false, -1, false, 3, 10), ResyncAction::None, -1));
    EXPECT_TRUE(eq(ResolveResync(true, 5, true, 3, 10), ResyncAction::Keep, 5));   // 前に増えた
    EXPECT_TRUE(eq(ResolveResync(true, 0, true, -1, 1), ResyncAction::Keep, 0));   // 隠れていたものが戻った
    EXPECT_TRUE(eq(ResolveResync(true, -1, true, 3, 0), ResyncAction::Hidden, -1));
    EXPECT_TRUE(eq(ResolveResync(true, -1, true, 3, 5), ResyncAction::Hidden, -1));
    EXPECT_TRUE(eq(ResolveResync(true, -1, false, 3, 10), ResyncAction::ShowOther, 3));
    EXPECT_TRUE(eq(ResolveResync(true, -1, false, 9, 9), ResyncAction::ShowOther, 8)); // 最後が消えた
    EXPECT_TRUE(eq(ResolveResync(true, -1, false, -1, 4), ResyncAction::ShowOther, 0));
    EXPECT_TRUE(eq(ResolveResync(true, -1, false, 0, 0), ResyncAction::Clear, -1));
}
