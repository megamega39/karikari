#include <gtest/gtest.h>
#include <string>
#include "svg_utils.h"

namespace {
bool Svg(const std::string& s) { return LooksLikeSvg((const uint8_t*)s.data(), s.size()); }
}

TEST(SvgUtils, PlainSvg)
{
    EXPECT_TRUE(Svg("<svg xmlns=\"http://www.w3.org/2000/svg\"/>"));
    EXPECT_TRUE(Svg("  \r\n<svg>"));
}

TEST(SvgUtils, WithPrologue)
{
    EXPECT_TRUE(Svg("\xEF\xBB\xBF<?xml version=\"1.0\"?>\n<!-- made by tool -->\n"
                    "<!DOCTYPE svg PUBLIC \"-//W3C//DTD SVG 1.1//EN\" \"x\">\n<svg width=\"1\">"));
}

TEST(SvgUtils, NotSvg)
{
    EXPECT_FALSE(Svg("<html><svg></svg></html>"));
    EXPECT_FALSE(Svg("<svgx>"));
    EXPECT_FALSE(Svg("\x89PNG\r\n\x1a\n"));
    EXPECT_FALSE(Svg("<!-- never closed"));
    EXPECT_FALSE(Svg(""));
    EXPECT_FALSE(LooksLikeSvg(nullptr, 10));
}

TEST(SvgUtils, FitSize)
{
    SvgDims d = SvgFitSize(24, 12, 1000, 1000, 8192); // 小さい絵は箱いっぱいに
    EXPECT_EQ(d.w, 1000u); EXPECT_EQ(d.h, 500u);
    d = SvgFitSize(4000, 2000, 1000, 1000, 8192);     // 大きい絵は縮める
    EXPECT_EQ(d.w, 1000u); EXPECT_EQ(d.h, 500u);
    d = SvgFitSize(120, 80, 0, 0, 8192);              // 箱なし → 元の大きさ
    EXPECT_EQ(d.w, 120u); EXPECT_EQ(d.h, 80u);
    d = SvgFitSize(100, 1, 100000, 100000, 8192);     // 上限
    EXPECT_EQ(d.w, 8192u); EXPECT_EQ(d.h, 82u);
    d = SvgFitSize(0, 10, 100, 100, 8192);
    EXPECT_EQ(d.w, 0u);
}
