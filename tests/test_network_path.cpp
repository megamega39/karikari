#include <gtest/gtest.h>
#include <windows.h>
#include "network_path.h"
#include "file_utils.h"

TEST(NetworkPath, Kinds)
{
    EXPECT_TRUE(IsUncPath(L"\\\\nas\\a\\b"));
    EXPECT_FALSE(IsUncPath(L"\\\\?\\C:\\a"));
    EXPECT_FALSE(IsUncPath(L"\\\\.\\C:"));
    EXPECT_FALSE(IsUncPath(L"\\\\"));
    EXPECT_FALSE(IsUncPath(L"C:\\a"));
    EXPECT_TRUE(IsServerPath(L"\\\\nas"));
    EXPECT_TRUE(IsServerPath(L"\\\\nas\\"));
    EXPECT_FALSE(IsServerPath(L"\\\\nas\\a"));
}

TEST(NetworkPath, Parts)
{
    EXPECT_EQ(ServerOf(L"\\\\nas\\a\\b"), L"\\\\nas");
    EXPECT_EQ(ServerOf(L"\\\\nas\\"), L"\\\\nas");
    EXPECT_EQ(ServerOf(L"C:\\a"), L"");
    EXPECT_EQ(ShareRootOf(L"\\\\nas\\a\\b\\c"), L"\\\\nas\\a");
    EXPECT_EQ(ShareRootOf(L"\\\\nas\\a"), L"\\\\nas\\a");
    EXPECT_EQ(ShareRootOf(L"\\\\nas"), L"\\\\nas");
}

TEST(NetworkPath, UpStopsAtServer)
{
    EXPECT_EQ(ParentPath(L"\\\\nas\\a\\b"), L"\\\\nas\\a");
    EXPECT_EQ(ParentPath(L"\\\\nas\\a"), L"\\\\nas");
    EXPECT_EQ(ParentPath(L"\\\\nas"), L"\\\\nas");
}

TEST(NetworkPath, Input)
{
    EXPECT_EQ(ParseNetworkInput(L" NAS "), L"\\\\NAS");
    EXPECT_EQ(ParseNetworkInput(L"\\\\NAS\\"), L"\\\\NAS");
    EXPECT_EQ(ParseNetworkInput(L"\\\\NAS\\my comics"), L"\\\\NAS\\my comics");
    EXPECT_EQ(ParseNetworkInput(L"smb://192.168.1.5/a/"), L"\\\\192.168.1.5\\a");
    EXPECT_EQ(ParseNetworkInput(L"//nas"), L"\\\\nas");
    EXPECT_EQ(ParseNetworkInput(L""), L"");
    EXPECT_EQ(ParseNetworkInput(L"   "), L"");
    EXPECT_EQ(ParseNetworkInput(L"\\\\"), L"");
    EXPECT_EQ(ParseNetworkInput(L"C:\\a"), L"");
    EXPECT_EQ(ParseNetworkInput(L"my nas"), L"");
    EXPECT_EQ(ParseNetworkInput(L"a|b"), L"");
}

TEST(NetworkPath, SavedList)
{
    const std::vector<std::wstring> list = { L"\\\\nas", L"\\\\192.168.1.5" };
    EXPECT_EQ(SplitServerList(JoinServerList(list)), list);
    EXPECT_TRUE(SplitServerList(L"").empty());
    EXPECT_EQ(SplitServerList(L"x||\\\\nas").size(), 1u); // 壊れた物は捨てる
}
