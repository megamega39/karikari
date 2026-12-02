#include <gtest/gtest.h>
#include "archive_utils.h"

// === IsValidEntryPath: セキュリティ検証 ===

// 正常パス
TEST(IsValidEntryPath, NormalPath) {
    EXPECT_TRUE(IsValidEntryPath(L"images\\page1.jpg"));
}

TEST(IsValidEntryPath, NestedPath) {
    EXPECT_TRUE(IsValidEntryPath(L"folder1\\folder2\\page.jpg"));
}

TEST(IsValidEntryPath, ForwardSlashPath) {
    EXPECT_TRUE(IsValidEntryPath(L"images/page1.jpg"));
}

TEST(IsValidEntryPath, SimpleFilename) {
    EXPECT_TRUE(IsValidEntryPath(L"page1.jpg"));
}

TEST(IsValidEntryPath, DoubleDotInFilename) {
    // ファイル名に".."を含むが、パストラバーサルではない
    EXPECT_TRUE(IsValidEntryPath(L"file..name.txt"));
}

TEST(IsValidEntryPath, TripleDotInPath) {
    // "...\file.txt" は "..\\" を部分文字列として含むため拒否される
    EXPECT_FALSE(IsValidEntryPath(L"...\\file.txt"));
}

TEST(IsValidEntryPath, TripleDotForwardSlash) {
    // ".../file.txt" も "../" を含むため拒否される
    EXPECT_FALSE(IsValidEntryPath(L".../file.txt"));
}

TEST(IsValidEntryPath, DotsInMiddle) {
    // ファイル名にドットが多いがトラバーサルではない
    EXPECT_TRUE(IsValidEntryPath(L"folder\\file...name.txt"));
}

// パストラバーサル攻撃
TEST(IsValidEntryPath, BackslashDotDot) {
    EXPECT_FALSE(IsValidEntryPath(L"..\\secret.txt"));
}

TEST(IsValidEntryPath, ForwardSlashDotDot) {
    EXPECT_FALSE(IsValidEntryPath(L"../secret.txt"));
}

TEST(IsValidEntryPath, BareDotDot) {
    EXPECT_FALSE(IsValidEntryPath(L".."));
}

TEST(IsValidEntryPath, TrailingBackslashDotDot) {
    EXPECT_FALSE(IsValidEntryPath(L"folder\\.."));
}

TEST(IsValidEntryPath, TrailingForwardSlashDotDot) {
    EXPECT_FALSE(IsValidEntryPath(L"folder/.."));
}

TEST(IsValidEntryPath, MiddleDotDotTraversal) {
    EXPECT_FALSE(IsValidEntryPath(L"images\\..\\secret.txt"));
}

TEST(IsValidEntryPath, MiddleForwardSlashTraversal) {
    EXPECT_FALSE(IsValidEntryPath(L"images/../secret.txt"));
}

// 絶対パス
TEST(IsValidEntryPath, AbsolutePathWithDrive) {
    EXPECT_FALSE(IsValidEntryPath(L"C:\\windows\\system32"));
}

TEST(IsValidEntryPath, LeadingBackslash) {
    EXPECT_FALSE(IsValidEntryPath(L"\\secret.txt"));
}

TEST(IsValidEntryPath, LeadingForwardSlash) {
    EXPECT_FALSE(IsValidEntryPath(L"/secret.txt"));
}

TEST(IsValidEntryPath, DriveLetter) {
    EXPECT_FALSE(IsValidEntryPath(L"D:\\file"));
}

// === NormalizeArchivePath ===

TEST(NormalizeArchivePath, ForwardToBackslash) {
    EXPECT_EQ(NormalizeArchivePath(L"a/b/c"), L"a\\b\\c");
}

TEST(NormalizeArchivePath, UpperToLower) {
    EXPECT_EQ(NormalizeArchivePath(L"ABC"), L"abc");
}

TEST(NormalizeArchivePath, MixedSlashAndCase) {
    EXPECT_EQ(NormalizeArchivePath(L"Folder/SubDir\\FILE.TXT"), L"folder\\subdir\\file.txt");
}

TEST(NormalizeArchivePath, EmptyString) {
    EXPECT_EQ(NormalizeArchivePath(L""), L"");
}

TEST(NormalizeArchivePath, AlreadyNormalized) {
    EXPECT_EQ(NormalizeArchivePath(L"folder\\file.txt"), L"folder\\file.txt");
}

TEST(NormalizeArchivePath, Idempotent) {
    std::wstring path = L"Folder/FILE.TXT";
    std::wstring normalized = NormalizeArchivePath(path);
    EXPECT_EQ(NormalizeArchivePath(normalized), normalized);
}

TEST(LegacyEntryCache, MatchesOnlyExactForm) {
    EXPECT_TRUE(IsLegacyEntryCacheName(L"arc_cache_10d65ca4307d3531.dat"));
    EXPECT_TRUE(IsLegacyEntryCacheName(L"arc_cache_2a1.dat"));
    for (auto n : { L"arc_cache_.dat", L"arc_cache_xyz.dat", L"arc_cache_12.dat.bak", L"my_arc_cache_12.dat",
                    L"arc_cache_12.txt", L"arc_cache_1 2.dat", L"arc_cache_10d65ca4307d35311.dat", L"settings.json" })
        EXPECT_FALSE(IsLegacyEntryCacheName(n));
}

// 書庫の中のページのパス（区切りは「|」）
TEST(ArchiveEntryPath, SplitsAtFirstSeparator) {
    std::wstring a, e;
    EXPECT_EQ(MakeArchiveEntryPath(L"C:\\本\\x!y.rar", L"中!？\\001.jpg"), L"C:\\本\\x!y.rar|中!？\\001.jpg");
    ASSERT_TRUE(SplitArchiveEntryPath(L"C:\\本\\x!y.rar|中!？\\001.jpg", a, e));
    EXPECT_EQ(a, L"C:\\本\\x!y.rar"); EXPECT_EQ(e, L"中!？\\001.jpg");
    ASSERT_TRUE(SplitArchiveEntryPath(L"C:\\a.zip|p|q:r*.jpg", a, e)); // 中の名前に | や Windows で使えない文字
    EXPECT_EQ(a, L"C:\\a.zip"); EXPECT_EQ(e, L"p|q:r*.jpg");
    EXPECT_FALSE(SplitArchiveEntryPath(L"C:\\本\\a.zip!b.jpg", a, e)); // 「!」は区切りではない（普通のファイル名）
    EXPECT_FALSE(SplitArchiveEntryPath(L"|x", a, e));
    EXPECT_FALSE(SplitArchiveEntryPath(L"C:\\a.zip|", a, e));
}

TEST(ArchiveEntryPath, DisplayUsesBang) {
    EXPECT_EQ(ArchivePathForDisplay(L"C:\\a.zip|p|q.jpg"), L"C:\\a.zip!p|q.jpg");
    EXPECT_EQ(ArchivePathForDisplay(L"C:\\a!b.jpg"), L"C:\\a!b.jpg");
}

TEST(ArchiveEntryPath, UpgradesLegacyBangWithDiskCheck) {
    // ディスクにあるのは「C:\x!y.rar」という書庫だけ
    auto onDisk = [](const std::wstring& p) { return p == L"C:\\x!y.rar"; };
    EXPECT_EQ(UpgradeLegacyArchivePath(L"C:\\x!y.rar!中!？\\1.jpg", onDisk), L"C:\\x!y.rar|中!？\\1.jpg");
    EXPECT_EQ(UpgradeLegacyArchivePath(L"C:\\a.zip!b.jpg", onDisk), L"C:\\a.zip!b.jpg"); // 書庫がない → 普通のファイル
    EXPECT_EQ(UpgradeLegacyArchivePath(L"C:\\x!y.rar|1.jpg", onDisk), L"C:\\x!y.rar|1.jpg"); // 今の形はそのまま
    EXPECT_EQ(UpgradeLegacyArchivePath(L"C:\\folder\\pic.jpg", onDisk), L"C:\\folder\\pic.jpg");
}
