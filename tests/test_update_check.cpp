#include <gtest/gtest.h>
#include "shell_open.h"
#include "update_check.h"

TEST(UpdateCheck, CompareVersions) {
    EXPECT_GT(CompareVersions(L"v1.2.0", L"1.1.9"), 0);
    EXPECT_GT(CompareVersions(L"1.10.0", L"1.9.9"), 0);
    EXPECT_EQ(CompareVersions(L"v1.2", L"1.2.0"), 0);
    EXPECT_LT(CompareVersions(L"1.1.9", L"1.2.0"), 0);
}

TEST(UpdateCheck, NewerOnlyForValidTag) {
    EXPECT_TRUE(IsNewerVersion(L"v1.2.1", L"1.2.0"));
    EXPECT_FALSE(IsNewerVersion(L"v1.2.0", L"1.2.0"));
    EXPECT_FALSE(IsNewerVersion(L"", L"1.2.0"));
    EXPECT_FALSE(IsNewerVersion(L"v9</a>", L"1.2.0"));
}

TEST(UpdateCheck, VersionTag) {
    EXPECT_TRUE(IsVersionTag(L"v1.2.0"));
    EXPECT_TRUE(IsVersionTag(L"10.0"));
    for (auto s : { L"", L"v", L"1.", L".1", L"1..2", L"%s", L"1.2.0-beta", L"v<a>" })
        EXPECT_FALSE(IsVersionTag(s)) << s;
    EXPECT_EQ(StripVersionPrefix(L"v1.2.0"), L"1.2.0");
    EXPECT_EQ(StripVersionPrefix(L"1.2.0"), L"1.2.0");
}

TEST(UpdateCheck, DueOncePerDay) {
    EXPECT_TRUE(IsUpdateCheckDue(0, 100));
    EXPECT_FALSE(IsUpdateCheckDue(100, 100));
    EXPECT_TRUE(IsUpdateCheckDue(99, 100));
    EXPECT_TRUE(IsUpdateCheckDue(101, 100)); // 時計が戻された
}

TEST(ShellOpen, RecognizesReleasePageTitle) {
    EXPECT_TRUE(IsReleasePageTitle(L"Release v1.2.0 \u00b7 megamega39/karikari \u00b7 GitHub - Google Chrome"));
    EXPECT_FALSE(IsReleasePageTitle(L"karikari"));
    EXPECT_FALSE(IsReleasePageTitle(L""));
}

TEST(ShellOpen, BuildsBrowserCommand) {
    EXPECT_EQ(BuildBrowserCommand(L"\"C:\\b.exe\" --single-argument %1", L"https://x/"), L"\"C:\\b.exe\" --single-argument https://x/");
    EXPECT_EQ(BuildBrowserCommand(L"\"C:\\b.exe\" -url \"%1\"", L"https://x/"), L"\"C:\\b.exe\" -url \"https://x/\"");
    EXPECT_EQ(BuildBrowserCommand(L"\"C:\\b.exe\"", L"https://x/"), L"");
}

TEST(ShellOpen, AllowsOnlyReleasePages) {
    EXPECT_TRUE(IsReleaseUrl(L"https://github.com/megamega39/karikari/releases/latest"));
    EXPECT_TRUE(IsReleaseUrl(L"https://github.com/megamega39/karikari/releases/tag/v1.2.0"));
    for (auto s : { L"", L"C:\\Windows\\notepad.exe", L"http://github.com/megamega39/karikari/releases/latest",
                    L"https://github.com/other/app/releases/latest",
                    L"https://github.com/megamega39/karikari/releases/../../../evil",
                    L"https://github.com/megamega39/karikari/releases/a\" --flag",
                    L"https://github.com/megamega39/karikari/releases/a b",
                    L"https://github.com/megamega39/karikari/releases/%1" })
        EXPECT_FALSE(IsReleaseUrl(s)) << s;
}
