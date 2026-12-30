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
    EXPECT_EQ(ArchivePathForDisplay(L"C:\\a.zip|d\\b.rar|1.jpg"), L"C:\\a.zip!d\\b.rar!1.jpg");
}

TEST(ArchiveEntryPath, UpgradesLegacyBangWithDiskCheck) {
    // ディスクにあるのは「C:\x!y.rar」という書庫だけ
    auto onDisk = [](const std::wstring& p) { return p == L"C:\\x!y.rar"; };
    EXPECT_EQ(UpgradeLegacyArchivePath(L"C:\\x!y.rar!中!？\\1.jpg", onDisk), L"C:\\x!y.rar|中!？\\1.jpg");
    EXPECT_EQ(UpgradeLegacyArchivePath(L"C:\\a.zip!b.jpg", onDisk), L"C:\\a.zip!b.jpg"); // 書庫がない → 普通のファイル
    EXPECT_EQ(UpgradeLegacyArchivePath(L"C:\\x!y.rar|1.jpg", onDisk), L"C:\\x!y.rar|1.jpg"); // 今の形はそのまま
    EXPECT_EQ(UpgradeLegacyArchivePath(L"C:\\folder\\pic.jpg", onDisk), L"C:\\folder\\pic.jpg");
}

// === 書庫の中の書庫・フォルダ ===
TEST(NestedArchivePath, SplitsAtInnermostArchive) {
    std::wstring a, e;
    ASSERT_TRUE(SplitNestedArchivePath(L"C:\\a.zip|1.jpg", a, e)); // 1段は今まで通り
    EXPECT_EQ(a, L"C:\\a.zip"); EXPECT_EQ(e, L"1.jpg");
    ASSERT_TRUE(SplitNestedArchivePath(L"C:\\a.zip|d\\b.rar|1.jpg", a, e));
    EXPECT_EQ(a, L"C:\\a.zip|d\\b.rar"); EXPECT_EQ(e, L"1.jpg");
    ASSERT_TRUE(SplitNestedArchivePath(L"C:\\a.zip|b.rar|c.7z|x\\1.jpg", a, e));
    EXPECT_EQ(a, L"C:\\a.zip|b.rar|c.7z"); EXPECT_EQ(e, L"x\\1.jpg");
    ASSERT_TRUE(SplitNestedArchivePath(L"C:\\a.zip|d\\b.rar", a, e)); // 中の書庫そのもの
    EXPECT_EQ(a, L"C:\\a.zip"); EXPECT_EQ(e, L"d\\b.rar");
    ASSERT_TRUE(SplitNestedArchivePath(L"C:\\a.zip|d\\", a, e)); // 中のフォルダ
    EXPECT_EQ(a, L"C:\\a.zip"); EXPECT_EQ(e, L"d\\");
    ASSERT_TRUE(SplitNestedArchivePath(L"C:\\x!y.zip|p|q!.jpg", a, e)); // 名前に | や !
    EXPECT_EQ(a, L"C:\\x!y.zip"); EXPECT_EQ(e, L"p|q!.jpg");
    EXPECT_FALSE(SplitNestedArchivePath(L"C:\\a.zip", a, e));
    EXPECT_FALSE(SplitNestedArchivePath(L"C:\\a.zip|", a, e));
    EXPECT_FALSE(SplitNestedArchivePath(L"C:\\a.txt|1.jpg", a, e));
}

TEST(NestedArchivePath, OuterAndArchiveOfPlace) {
    EXPECT_EQ(OuterArchivePath(L"C:\\a.zip|d\\b.rar|1.jpg"), L"C:\\a.zip");
    EXPECT_EQ(OuterArchivePath(L"C:\\dir\\1.jpg"), L"C:\\dir\\1.jpg");
    EXPECT_EQ(ArchiveOfPlace(L"C:\\a.zip"), L"C:\\a.zip");
    EXPECT_EQ(ArchiveOfPlace(L"C:\\a.zip|d\\"), L"C:\\a.zip");
    EXPECT_EQ(ArchiveOfPlace(L"C:\\a.zip|d\\b.rar"), L"C:\\a.zip|d\\b.rar");
    EXPECT_EQ(ArchiveOfPlace(L"C:\\a.zip|d\\b.rar|e\\"), L"C:\\a.zip|d\\b.rar");
    EXPECT_TRUE(IsInnerArchivePlace(L"C:\\a.zip|d\\"));
    EXPECT_TRUE(IsInnerArchivePlace(L"C:\\a.zip|d\\b.rar"));
    EXPECT_FALSE(IsInnerArchivePlace(L"C:\\a.zip"));
    EXPECT_FALSE(IsInnerArchivePlace(L"C:\\a.zip|1.jpg"));
    EXPECT_FALSE(IsInnerArchivePlace(L"C:\\dir\\"));
}

TEST(NestedArchivePath, ParentPlace) {
    EXPECT_EQ(ArchiveParentPlace(L"C:\\a.zip|d\\e\\b.rar"), L"C:\\a.zip|d\\e\\");
    EXPECT_EQ(ArchiveParentPlace(L"C:\\a.zip|d\\e\\"), L"C:\\a.zip|d\\");
    EXPECT_EQ(ArchiveParentPlace(L"C:\\a.zip|d\\"), L"C:\\a.zip");
    EXPECT_EQ(ArchiveParentPlace(L"C:\\a.zip|b.rar"), L"C:\\a.zip");
    EXPECT_EQ(ArchiveParentPlace(L"C:\\a.zip|b.rar|1.jpg"), L"C:\\a.zip|b.rar");
    EXPECT_EQ(ArchiveParentPlace(L"C:\\a.zip"), L""); // 外側はディスクのフォルダの話
}

TEST(NestedArchivePath, PlaceName) {
    EXPECT_EQ(ArchivePlaceName(L"C:\\x\\a.zip"), L"a.zip");
    EXPECT_EQ(ArchivePlaceName(L"C:\\x\\a.zip|b.rar"), L"b.rar");
    EXPECT_EQ(ArchivePlaceName(L"C:\\x\\a.zip|d\\e\\"), L"e");
    EXPECT_EQ(ArchivePlaceName(L"C:\\x\\a.zip|d\\"), L"d");
}

TEST(NestedArchiveList, DetectsInnerArchives) {
    EXPECT_FALSE(HasInnerArchive({ L"1.jpg", L"d\\2.jpg" }));
    EXPECT_TRUE(HasInnerArchive({ L"1.jpg", L"d\\b.rar" }));
    EXPECT_FALSE(HasInnerArchive({ L"1.jpg", L"__MACOSX\\d\\._b.zip" })); // Mac の付属ファイルは数えない
}

TEST(NestedArchiveList, ListsOneLevelOnly) {
    const std::vector<std::wstring> e = { L"d/e/b.rar", L"d/2.jpg", L"D/c.zip", L"0.jpg", L"x.zip", L"f\\g.txt", L"__MACOSX\\._x.zip" };
    auto show = [](const std::wstring& n) { return !HasExtensionCheck(n, kVideoExts) && n.find(L".txt") == std::wstring::npos; };
    auto root = ListArchiveFolder(e, L"", show);
    ASSERT_EQ(root.size(), 3u); // d・0.jpg・x.zip。見られる物の無い f は出さない
    EXPECT_EQ(root[0].name, L"d"); EXPECT_TRUE(root[0].isDir); EXPECT_EQ(root[0].path, L"d\\");
    EXPECT_EQ(root[1].path, L"0.jpg"); EXPECT_FALSE(root[1].isDir); EXPECT_EQ(root[1].index, 3u);
    EXPECT_EQ(root[2].path, L"x.zip");
    auto d = ListArchiveFolder(e, L"d\\", show); // 大文字小文字と / を区別しない
    ASSERT_EQ(d.size(), 3u);
    EXPECT_EQ(d[0].path, L"d\\e\\"); EXPECT_TRUE(d[0].isDir);
    EXPECT_EQ(d[1].name, L"2.jpg"); EXPECT_EQ(d[1].path, L"d\\2.jpg");
    EXPECT_EQ(d[2].name, L"c.zip");
    EXPECT_TRUE(ListArchiveFolder(e, L"none\\", show).empty());
}

// === ツリーで書庫の下に出す行 ===

static bool ShowAll(const std::wstring&) { return true; }

TEST(ArchiveTreeRows, NothingToChoose) {
    EXPECT_TRUE(BuildArchiveTreeRows({ L"1.jpg", L"2.jpg" }, ShowAll).empty());
    EXPECT_TRUE(BuildArchiveTreeRows({ L"本/1.jpg", L"本/2.jpg" }, ShowAll).empty());       // フォルダ1つに包んだだけ
    EXPECT_TRUE(BuildArchiveTreeRows({ L"a/b/1.jpg", L"cover.jpg" }, ShowAll).empty());
    EXPECT_TRUE(BuildArchiveTreeRows({ L"1.jpg", L"__MACOSX/a/._x.zip" }, ShowAll).empty());
}

TEST(ArchiveTreeRows, FoldersAndArchives) {
    const auto rows = BuildArchiveTreeRows({ L"A/1.jpg", L"a/2.jpg", L"b/x.zip", L"b/1.jpg", L"c.rar", L"b/d/1.jpg" }, ShowAll);
    ASSERT_EQ(rows.count(L""), 1u);
    const auto& top = rows.at(L"");
    ASSERT_EQ(top.size(), 3u); // A（大文字小文字だけの違いは同じ物）・b・c.rar
    EXPECT_EQ(top[0].path, L"A\\"); EXPECT_TRUE(top[0].isDir);
    EXPECT_EQ(top[2].path, L"c.rar"); EXPECT_FALSE(top[2].isDir);
    EXPECT_EQ(rows.count(L"a\\"), 0u); // 画像だけのフォルダに ▶ は付けない
    ASSERT_EQ(rows.at(L"b\\").size(), 2u);
}

TEST(ArchiveTreeRows, SkipsSingleWrapper) {
    const auto rows = BuildArchiveTreeRows({ L"本/1章/1.jpg", L"本/2章/1.jpg" }, ShowAll);
    ASSERT_EQ(rows.at(L"").size(), 2u);
    EXPECT_EQ(rows.at(L"")[0].path, L"本\\1章\\");
    EXPECT_EQ(BuildArchiveTreeRows({ L"本/x.zip" }, ShowAll).at(L"")[0].path, L"本\\x.zip");
}

TEST(ArchiveTreeRows, InsideRow) {
    EXPECT_TRUE(IsInsideArchiveRow(L"C:\\a.zip|d\\", L"C:\\A.zip"));
    EXPECT_TRUE(IsInsideArchiveRow(L"C:\\a.zip|d\\b.rar", L"C:\\a.zip|d\\"));
    EXPECT_FALSE(IsInsideArchiveRow(L"C:\\a.zip", L"C:\\a.zip"));
    EXPECT_FALSE(IsInsideArchiveRow(L"C:\\x\\a.zip", L"C:\\x\\")); // ディスクのフォルダは別の処理
    EXPECT_FALSE(IsInsideArchiveRow(L"C:\\a.zip|b.rar2", L"C:\\a.zip|b.rar"));
}

// === StreamEntryName: 圧縮しただけの入れ物の中身の名前 ===
TEST(StreamEntryName, CompressedTar) {
    EXPECT_EQ(StreamEntryName(L"book.tar.gz"), L"book.tar");
    EXPECT_EQ(StreamEntryName(L"book.tar.xz"), L"book.tar");
    EXPECT_EQ(StreamEntryName(L"book.tar.bz2"), L"book.tar");
}

TEST(StreamEntryName, ShortTarNames) {
    EXPECT_EQ(StreamEntryName(L"book.tgz"), L"book.tar");
    EXPECT_EQ(StreamEntryName(L"book.TBZ2"), L"book.tar");
    EXPECT_EQ(StreamEntryName(L"book.tbz"), L"book.tar");
    EXPECT_EQ(StreamEntryName(L"book.txz"), L"book.tar");
}

TEST(StreamEntryName, SingleFile) {
    EXPECT_EQ(StreamEntryName(L"page.jpg.gz"), L"page.jpg");
}

TEST(StreamEntryName, NotAStream) {
    EXPECT_EQ(StreamEntryName(L"book.zip"), L"");
    EXPECT_EQ(StreamEntryName(L"noext"), L"");
    EXPECT_EQ(StreamEntryName(L".gz"), L"");
}
