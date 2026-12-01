#include <gtest/gtest.h>
#include "decode_size.h"
#include "file_utils.h"
#include "nav_utils.h"
#include "orientation.h"

static void ExpectDims(DecodeDims d, unsigned w, unsigned h) { EXPECT_EQ(d.w, w); EXPECT_EQ(d.h, h); }

TEST(DecodeSize, KeepsNormalImages) {
    ExpectDims(DecodeSize(4000, 3000, 1000, 1000, 16384), 4000, 3000);
    ExpectDims(DecodeSize(800, 1200, 0, 0, 16384), 800, 1200);
    ExpectDims(DecodeSize(0, 0, 1000, 1000, 16384), 0, 0);
}

TEST(DecodeSize, LongImageStaysWide) { // 以前は 80x2000 になっていた
    ExpectDims(DecodeSize(800, 20000, 1000, 1000, 16384), 655, 16384);
    ExpectDims(DecodeSize(800, 10000, 1000, 1000, 16384), 800, 10000);
    ExpectDims(DecodeSize(20000, 800, 1000, 1000, 16384), 16384, 655);
}

TEST(DecodeSize, LargeImageIsReduced) {
    ExpectDims(DecodeSize(12000, 9000, 1000, 1000, 16384), 2666, 2000);
}

TEST(DecodeSize, AlwaysWithinLimits) {
    for (unsigned w : { 1u, 500u, 4001u, 20000u, 100000u })
        for (unsigned h : { 1u, 500u, 4001u, 20000u, 100000u })
            for (unsigned v : { 0u, 500u, 1000u, 3840u }) {
                const DecodeDims d = DecodeSize(w, h, v, v, 8192);
                EXPECT_GE(d.w, 1u); EXPECT_GE(d.h, 1u);
                EXPECT_LE(d.w, (std::min)(w, 8192u)); EXPECT_LE(d.h, (std::min)(h, 8192u));
            }
}

TEST(Orientation, Axes) {
    for (UINT o : { 0u, 1u, 2u, 3u, 4u, 9u }) EXPECT_FALSE(OrientationSwapsAxes(o));
    for (UINT o : { 5u, 6u, 7u, 8u }) EXPECT_TRUE(OrientationSwapsAxes(o));
    for (UINT o : { 0u, 1u, 9u }) EXPECT_EQ(OrientationTransform(o), WICBitmapTransformRotate0);
}

TEST(NavDirection, KeepsDirection) {
    EXPECT_EQ(ResolveDirection(5, 4, -1), 1);
    EXPECT_EQ(ResolveDirection(3, 4, 1), -1);
    EXPECT_EQ(ResolveDirection(4, 4, -1), -1);
    EXPECT_EQ(ResolveDirection(10, 9, 1), 1);  // 最後から先頭へループ
    EXPECT_EQ(ResolveDirection(-1, 0, -1), -1); // 先頭から最後へループ
}

TEST(ParentPath, Basics) {
    EXPECT_EQ(ParentPath(L"C:\\a\\b.jpg"), L"C:\\a");
    EXPECT_EQ(ParentPath(L"C:\\a"), L"C:\\");
    EXPECT_EQ(ParentPath(L"C:\\"), L"C:\\");
    EXPECT_EQ(ParentPath(L"C:\\a\\"), L"C:\\a");
    EXPECT_EQ(ParentPath(L"\\\\srv\\share\\x"), L"\\\\srv\\share");
    EXPECT_EQ(ParentPath(L"name"), L"");
    EXPECT_EQ(ParentPath(L"C:\\" + std::wstring(400, L'a') + L"\\b"), L"C:\\" + std::wstring(400, L'a'));
}
