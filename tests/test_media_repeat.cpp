#include <gtest/gtest.h>
#include <string>
#include "media_repeat.h"

static int Next(const std::string& files, int current, bool wrap) // m = 動画・音声、i = 画像
{
    return NextMediaIndex(current, (int)files.size(), wrap, [&](int n) { return files[n] == 'm'; });
}

TEST(MediaRepeat, SkipsImages)
{
    EXPECT_EQ(Next("miimm", 0, false), 3);
    EXPECT_EQ(Next("miimm", 3, false), 4);
}

TEST(MediaRepeat, EndStopsOrWraps)
{
    EXPECT_EQ(Next("imim", 3, false), -1);
    EXPECT_EQ(Next("imim", 3, true), 1);
}

TEST(MediaRepeat, NoOtherMedia)
{
    EXPECT_EQ(Next("imi", 1, true), -1);
    EXPECT_EQ(Next("mm", -1, true), -1); // 今のファイルが一覧に無い
    EXPECT_EQ(Next("mm", 2, true), -1);
}

TEST(MediaRepeat, ButtonCycles)
{
    EXPECT_EQ(NextMediaRepeat(MediaRepeat::Off), MediaRepeat::One);
    EXPECT_EQ(NextMediaRepeat(MediaRepeat::One), MediaRepeat::Next);
    EXPECT_EQ(NextMediaRepeat(MediaRepeat::Next), MediaRepeat::Off);
}
