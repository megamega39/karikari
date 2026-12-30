#include <gtest/gtest.h>
#include "utils.h"
#include "icon_font.h"
#include "view_scale.h"
#include "gif_blit.h"
#include "natural_sort.h"
#include "ui_visibility.h"
#include "startup_check.h"
#include "window_place.h"
#include <algorithm>
#include <random>

// === EnsureTrailingSlash ===

TEST(EnsureTrailingSlash, AddsSlashWhenMissing) {
    EXPECT_EQ(EnsureTrailingSlash(L"C:\\folder"), L"C:\\folder\\");
}

TEST(EnsureTrailingSlash, NoChangeWhenPresent) {
    EXPECT_EQ(EnsureTrailingSlash(L"C:\\folder\\"), L"C:\\folder\\");
}

TEST(EnsureTrailingSlash, EmptyString) {
    EXPECT_EQ(EnsureTrailingSlash(L""), L"");
}

TEST(EnsureTrailingSlash, RootPath) {
    EXPECT_EQ(EnsureTrailingSlash(L"C:\\"), L"C:\\");
}

TEST(EnsureTrailingSlash, DriveOnly) {
    EXPECT_EQ(EnsureTrailingSlash(L"C:"), L"C:\\");
}

// === StripTrailingSlash ===

TEST(StripTrailingSlash, RemovesSlash) {
    EXPECT_EQ(StripTrailingSlash(L"C:\\folder\\"), L"C:\\folder");
}

TEST(StripTrailingSlash, NoChangeWithoutSlash) {
    EXPECT_EQ(StripTrailingSlash(L"C:\\folder"), L"C:\\folder");
}

TEST(StripTrailingSlash, EmptyString) {
    EXPECT_EQ(StripTrailingSlash(L""), L"");
}

TEST(StripTrailingSlash, RootPathStripsToC) {
    EXPECT_EQ(StripTrailingSlash(L"C:\\"), L"C:");
}

// === PathBaseName ===

TEST(PathBaseName, NormalPath) {
    EXPECT_EQ(PathBaseName(L"C:\\folder\\file.jpg"), L"file.jpg");
}

TEST(PathBaseName, NoBackslash) {
    EXPECT_EQ(PathBaseName(L"file.jpg"), L"file.jpg");
}

TEST(PathBaseName, TrailingBackslash) {
    EXPECT_EQ(PathBaseName(L"C:\\folder\\"), L"");
}

TEST(PathBaseName, EmptyString) {
    EXPECT_EQ(PathBaseName(L""), L"");
}

TEST(PathBaseName, DeepPath) {
    EXPECT_EQ(PathBaseName(L"C:\\a\\b\\c\\d\\file.txt"), L"file.txt");
}

// === ToLowerW ===

TEST(ToLowerW, UppercaseAscii) {
    EXPECT_EQ(ToLowerW(L"HELLO"), L"hello");
}

TEST(ToLowerW, AlreadyLowercase) {
    EXPECT_EQ(ToLowerW(L"hello"), L"hello");
}

TEST(ToLowerW, MixedCase) {
    EXPECT_EQ(ToLowerW(L"HeLLo WoRLD"), L"hello world");
}

TEST(ToLowerW, EmptyString) {
    EXPECT_EQ(ToLowerW(L""), L"");
}

TEST(ToLowerW, NumbersAndSymbols) {
    EXPECT_EQ(ToLowerW(L"FILE123.TXT"), L"file123.txt");
}

TEST(ToLowerW, JapanesePassThrough) {
    EXPECT_EQ(ToLowerW(L"\x3042\x3044\x3046"), L"\x3042\x3044\x3046"); // あいう
}

// === HasExtension ===

TEST(HasExtension, MatchingExtension) {
    const wchar_t* exts[] = { L".jpg", L".png", L".gif" };
    EXPECT_TRUE(HasExtension(L"image.jpg", exts));
}

TEST(HasExtension, CaseInsensitive) {
    const wchar_t* exts[] = { L".jpg", L".png" };
    EXPECT_TRUE(HasExtension(L"image.JPG", exts));
    EXPECT_TRUE(HasExtension(L"image.Jpg", exts));
}

TEST(HasExtension, NoMatch) {
    const wchar_t* exts[] = { L".jpg", L".png" };
    EXPECT_FALSE(HasExtension(L"document.txt", exts));
}

TEST(HasExtension, NoExtension) {
    const wchar_t* exts[] = { L".jpg" };
    EXPECT_FALSE(HasExtension(L"README", exts));
}

TEST(HasExtension, EmptyPath) {
    const wchar_t* exts[] = { L".jpg" };
    EXPECT_FALSE(HasExtension(L"", exts));
}

TEST(HasExtension, FullPathWithExtension) {
    const wchar_t* exts[] = { L".jpg", L".png" };
    EXPECT_TRUE(HasExtension(L"C:\\photos\\vacation\\beach.png", exts));
}

TEST(HasExtension, DotOnly) {
    const wchar_t* exts[] = { L".jpg" };
    EXPECT_FALSE(HasExtension(L"file.", exts));
}

// === アイコンフォント ===

TEST(IconFont, SelectsFirstAvailable) {
    auto only = [](std::wstring have) { return SelectIconFont([have](const wchar_t* n) { return have == n; }); };
    EXPECT_STREQ(SelectIconFont([](const wchar_t*) { return true; }), L"Segoe Fluent Icons");
    EXPECT_STREQ(only(L"Segoe MDL2 Assets"), L"Segoe MDL2 Assets"); // Windows 10
    EXPECT_STREQ(only(L"Segoe UI Symbol"), L"Segoe UI Symbol");
    EXPECT_STREQ(only(L""), L"Segoe MDL2 Assets");
}

TEST(IconFont, CacheNameDependsOnFont) {
    EXPECT_EQ(MakeIconCacheName(L"navbar_icons", L"Segoe MDL2 Assets"), L"navbar_icons_v2_SegoeMDL2Assets.cache");
    EXPECT_NE(MakeIconCacheName(L"a", L"Segoe MDL2 Assets"), MakeIconCacheName(L"a", L"Segoe Fluent Icons"));
}

// === 表示倍率 ===

TEST(ViewScale, LimitFitScale) {
    EXPECT_FLOAT_EQ(LimitFitScale(0.5f, false), 0.5f);
    EXPECT_FLOAT_EQ(LimitFitScale(0.5f, true), 0.5f);  // 縮小は設定に関係しない
    EXPECT_FLOAT_EQ(LimitFitScale(3.0f, false), 1.0f);
    EXPECT_FLOAT_EQ(LimitFitScale(3.0f, true), 3.0f);
}

TEST(ViewScale, UseSharpPixels) {
    EXPECT_FALSE(UseSharpPixels(2.0f, 1.0f, false));
    EXPECT_TRUE(UseSharpPixels(2.1f, 1.0f, false));
    EXPECT_FALSE(UseSharpPixels(5.0f, 1.0f, true)); // 自動拡大は滑らか
    EXPECT_TRUE(UseSharpPixels(5.0f, 1.25f, true)); // ズーム操作時は従来どおり
}

TEST(ViewScale, SpreadFitWindow) {
    float l, r;
    SpreadPageScales(0, 1000, 800, 500, 1000, 500, 1000, false, l, r); // 高さに合わせて収まる
    EXPECT_FLOAT_EQ(l, 0.8f); EXPECT_FLOAT_EQ(r, 0.8f);
    SpreadPageScales(0, 1000, 800, 1000, 1000, 1000, 1000, false, l, r); // 幅がはみ出すので縮める
    EXPECT_FLOAT_EQ(l, 0.5f); EXPECT_FLOAT_EQ(r, 0.5f);
    SpreadPageScales(0, 2000, 1000, 400, 500, 400, 500, false, l, r); // 拡大しない
    EXPECT_FLOAT_EQ(l, 1.0f); EXPECT_FLOAT_EQ(r, 1.0f);
    SpreadPageScales(0, 2000, 1000, 400, 500, 400, 500, true, l, r);  // 拡大する
    EXPECT_FLOAT_EQ(l, 2.0f); EXPECT_FLOAT_EQ(r, 2.0f);
}

TEST(ViewScale, SpreadFitWidth) {
    float l, r;
    SpreadPageScales(1, 1000, 800, 500, 1000, 300, 600, false, l, r);
    EXPECT_FLOAT_EQ(500 * l + 300 * r, 1000.0f);      // 2ページ合計が画面の幅
    EXPECT_FLOAT_EQ(1000 * l, 600 * r);               // 高さはそろう
}

TEST(ViewScale, SpreadFitHeight) {
    float l, r;
    SpreadPageScales(2, 1000, 800, 1000, 1000, 500, 500, false, l, r); // 幅がはみ出しても縮めない
    EXPECT_FLOAT_EQ(1000 * l, 800.0f);
    EXPECT_FLOAT_EQ(500 * r, 800.0f);
}

TEST(ViewScale, SpreadOriginal) {
    float l, r;
    SpreadPageScales(3, 1000, 800, 3000, 4000, 500, 600, false, l, r);
    EXPECT_FLOAT_EQ(l, 1.0f); EXPECT_FLOAT_EQ(r, 1.0f);
}

// === アニメーションの切り取り範囲 ===

TEST(GifBlit, NeverExceedsCanvas) {
    const uint32_t v[] = { 0, 1, 63, 64, 65, 1000, 60000, 65535, 0x7FFFFFFF, 0xFFFFFFFF };
    for (uint32_t cw : v) for (uint32_t ch : v) for (uint32_t l : v) for (uint32_t t : v)
        for (uint32_t w : v) for (uint32_t h : v) {
            BlitSize b = ClipToCanvas(cw, ch, l, t, w, h);
            if (b.w && b.h) {
                ASSERT_LE((uint64_t)l + b.w, cw);
                ASSERT_LE((uint64_t)t + b.h, ch);
            }
            ASSERT_LE(b.w, w);
            ASSERT_LE(b.h, h);
        }
    EXPECT_EQ(ClipToCanvas(64, 64, 60000, 0, 64, 64).w, 0u); // 以前は桁あふれして範囲外へ書き込んだ
    EXPECT_EQ(ClipToCanvas(64, 64, 10, 20, 100, 100).w, 54u);
    EXPECT_EQ(ClipToCanvas(64, 64, 10, 20, 100, 100).h, 44u);
}

TEST(GifBlit, AnimSizeLimit) {
    EXPECT_TRUE(IsAnimSizeAllowed(3840, 2160));
    EXPECT_FALSE(IsAnimSizeAllowed(0, 10));
    EXPECT_FALSE(IsAnimSizeAllowed(65535, 65535));
}

// === 安全な保存 ===

struct SafeFileTest : ::testing::Test {
    std::wstring dir, path;
    void SetUp() override {
        wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
        dir = std::wstring(tmp) + L"karikari_test_" + std::to_wstring(GetCurrentProcessId());
        CreateDirectoryW(dir.c_str(), nullptr);
        path = dir + L"\\data.json";
    }
    void TearDown() override {
        for (auto& f : Files()) DeleteFileW((dir + L"\\" + f).c_str());
        RemoveDirectoryW(dir.c_str());
        MarkUnreadable(path, false);
    }
    std::vector<std::wstring> Files() {
        std::vector<std::wstring> r; WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) return r;
        do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) r.push_back(fd.cFileName); } while (FindNextFileW(h, &fd));
        FindClose(h); return r;
    }
};

TEST_F(SafeFileTest, RoundTripAndNoTempLeft) {
    ASSERT_TRUE(WriteWStringToFile(path, L"日本語\nabc"));
    ASSERT_TRUE(WriteWStringToFile(path, L"二回目"));
    EXPECT_EQ(ReadFileToWString(path), L"二回目");
    EXPECT_EQ(Files().size(), 1u);
}

TEST_F(SafeFileTest, LargerThan1MB) {
    std::wstring big(3 * 1024 * 1024, L'x'); // 以前は 1MB を超えると読めなかった
    ASSERT_TRUE(WriteWStringToFile(path, big));
    EXPECT_EQ(ReadFileToWString(path).size(), big.size());
}

TEST_F(SafeFileTest, MissingFileIsWritable) {
    EXPECT_EQ(ReadFileToWString(path), L"");
    EXPECT_TRUE(WriteWStringToFile(path, L"new"));
}

TEST_F(SafeFileTest, UnreadableFileIsNotOverwritten) {
    ASSERT_TRUE(WriteWStringToFile(path, L"important"));
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr); // 共有なしで占有
    ASSERT_NE(h, INVALID_HANDLE_VALUE);
    EXPECT_EQ(ReadFileToWString(path), L"");
    CloseHandle(h);
    EXPECT_FALSE(WriteWStringToFile(path, L""));          // 読めなかったので上書きしない
    EXPECT_EQ(ReadFileToWString(path), L"important");     // 読めたら解除される
    EXPECT_TRUE(WriteWStringToFile(path, L"updated"));
}

TEST_F(SafeFileTest, FailedReplaceKeepsOriginal) {
    ASSERT_TRUE(WriteWStringToFile(path, L"original"));
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); // 置き換え不可
    EXPECT_FALSE(WriteWStringToFile(path, L"new"));
    CloseHandle(h);
    EXPECT_EQ(ReadFileToWString(path), L"original");
    EXPECT_EQ(Files().size(), 1u);
}

TEST_F(SafeFileTest, BackupOnlyWhenCorrupt) {
    ASSERT_TRUE(WriteWStringToFile(path, L"[\n]\n"));
    LoadStringArray(path);
    EXPECT_EQ(Files().size(), 1u);
    ASSERT_TRUE(WriteWStringToFile(path, L"broken content without quotes"));
    EXPECT_TRUE(LoadStringArray(path).empty());
    EXPECT_EQ(ReadFileToWString(path + L".bak"), L"broken content without quotes");
}

TEST_F(SafeFileTest, CleansOnlyOwnStaleTempFiles) {
    EXPECT_TRUE(IsOurTempName(L"settings.json.123-456.tmp"));
    for (auto n : { L"a.tmp", L"settings.json.tmp", L"x.1-.tmp", L"x.-1.tmp", L"x.1a-2.tmp", L"x.1-2.txt", L".1-2.tmp" })
        EXPECT_FALSE(IsOurTempName(n));
    auto touch = [&](const wchar_t* n) { HANDLE h = CreateFileW((dir + L"\\" + n).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); CloseHandle(h); };
    touch(L"data.json.1-2.tmp"); touch(L"other.tmp");
    CleanupStaleTempFiles(dir);            // 新しいものは消さない（別の起動が書き込み中かもしれない）
    EXPECT_EQ(Files().size(), 2u);
    CleanupStaleTempFiles(dir, 0);
    ASSERT_EQ(Files().size(), 1u);
    EXPECT_EQ(Files()[0], L"other.tmp");
}

// === 自然な並び順 ===

static std::vector<std::wstring> Sorted(std::vector<std::wstring> v) { std::sort(v.begin(), v.end(), NaturalPathLess); return v; }
using WS = std::vector<std::wstring>;

TEST(NaturalSort, Numbers) {
    EXPECT_EQ(Sorted({ L"20.png", L"3.png", L"10.png", L"1.png", L"11.png", L"2.png" }),
              (WS{ L"1.png", L"2.png", L"3.png", L"10.png", L"11.png", L"20.png" }));
    EXPECT_EQ(Sorted({ L"第10巻", L"第2巻", L"第1巻" }), (WS{ L"第1巻", L"第2巻", L"第10巻" }));
}

TEST(NaturalSort, ArchivePaths) {
    EXPECT_EQ(Sorted({ L"10\\1.png", L"2\\10.png", L"2\\2.png", L"cover.png", L"2\\sub\\1.png" }),
              (WS{ L"cover.png", L"2\\2.png", L"2\\10.png", L"2\\sub\\1.png", L"10\\1.png" }));
    // 記号を含む名前でも同じフォルダは連続する（単純な文字列比較では a\\ と a-1\\ が混ざり得る）
    EXPECT_EQ(Sorted({ L"a-1\\1.png", L"a\\2.png", L"a\\1.png", L"a-1\\2.png" }).size(), 4u);
    auto v = Sorted({ L"a-1\\1.png", L"a\\2.png", L"a\\1.png", L"a-1\\2.png" });
    EXPECT_EQ(v[0].substr(0, v[0].find(L'\\')), v[1].substr(0, v[1].find(L'\\')));
    EXPECT_EQ(v[2].substr(0, v[2].find(L'\\')), v[3].substr(0, v[3].find(L'\\')));
}

TEST(NaturalSort, TotalOrder) {
    EXPECT_NE(NaturalPathCompare(L"A.png", L"a.png"), 0); // 大文字小文字だけの違いも順序が決まる
    EXPECT_NE(NaturalPathCompare(L"01.png", L"1.png"), 0);
    EXPECT_EQ(NaturalPathCompare(L"x\\1.png", L"x\\1.png"), 0);
    std::mt19937 r(1);
    const wchar_t cs[] = L"0019aAbB -_.()[]!\\あア漢１２ｱー～";
    auto rnd = [&] { std::wstring s; int n = 1 + r() % 7; for (int i = 0; i < n; i++) s += cs[r() % (_countof(cs) - 1)]; return s; };
    auto sg = [](int x) { return (x > 0) - (x < 0); };
    int bad = 0;
    for (int i = 0; i < 300000; i++) {
        std::wstring a = rnd(), b = rnd(), c = rnd();
        if (sg(NaturalPathCompare(a, b)) != -sg(NaturalPathCompare(b, a))) bad++;
        if (NaturalPathLess(a, b) && NaturalPathLess(b, c) && !NaturalPathLess(a, c)) bad++;
        if ((NaturalPathCompare(a, b) == 0) != (a == b)) bad++;
    }
    EXPECT_EQ(bad, 0);
}

// === 部品の表示/非表示 ===

// ビューアーを切り離している時: 全画面になるのはビューアーの窓だけ。メインはサイドバーを必ず出し、仕切りは出さない
TEST(UiVisibility, Detached) {
    for (int m = 0; m < 64; m++) {
        UiState s;
        s.detached = true;
        s.fullscreen = m & 1; s.simple = m & 2; s.sidebar = m & 4; s.bars = m & 8; s.navBar = m & 16;
        s.simpleHideSideNav = m & 32;
        const UiVisibility v = ComputeUiVisibility(s);
        EXPECT_TRUE(v.sidebar);        // サイドバーを隠していても、全画面でも
        EXPECT_FALSE(v.mainSplitter);
        EXPECT_FALSE(v.sideNavOverlay); // サイドバーがあるので重ねない
        EXPECT_EQ(v.navBar, !s.simple && s.navBar); // メインの窓は全画面にならない
        EXPECT_EQ(v.sideNav, s.simple);
        EXPECT_EQ(v.viewerToolbar, !s.fullscreen && ((!s.simple && s.bars) || (s.simple && s.simpleViewerToolbar)));
    }
    UiState s; // 切り離していない時は、仕切りはサイドバーと一緒
    s.sidebar = true;
    EXPECT_TRUE(ComputeUiVisibility(s).mainSplitter);
    s.sidebar = false;
    EXPECT_FALSE(ComputeUiVisibility(s).mainSplitter);
}

TEST(UiVisibility, AllCombinations) {
    for (int m = 0; m < 128; m++)
        for (int tree = 0; tree < 4; tree++) {
            UiState s;
            s.fullscreen = m & 1; s.simple = m & 2; s.sidebar = m & 4; s.bars = m & 8; s.navBar = m & 16; s.treeMode = tree;
            s.addressBar = m & 32;
            s.statusBar = m & 64;
            s.simpleViewerToolbar = (m + tree) & 1; // 組み合わせを散らす
            s.simpleHideSideNav = ((m >> 1) + tree) & 1;
            s.hideFileList = ((m >> 2) + (m >> 3) + tree) & 1;
            s.hideViewerToolbar = ((m >> 4) + tree) & 1;
            const UiVisibility v = ComputeUiVisibility(s);
            const bool chrome = !s.fullscreen && !s.simple;
            EXPECT_EQ(v.navBar, chrome && s.navBar);
            EXPECT_EQ(v.addressBar, chrome && s.bars && s.addressBar); // アドレスバー・ステータスバーは1つだけ隠せる
            EXPECT_EQ(v.statusBar, chrome && s.bars && s.statusBar);
            EXPECT_EQ(v.viewerToolbar, (chrome && s.bars && !s.hideViewerToolbar) || (!s.fullscreen && s.simple && s.simpleViewerToolbar));
            const bool side = !s.fullscreen && s.sidebar; // シンプルモードでも残る
            EXPECT_EQ(v.sidebar, side);
            EXPECT_EQ(v.fileList, side && !s.hideFileList); // 一覧だけを隠しても、ツリーは残る
            // ツリーか履歴のどちらか一方だけ
            EXPECT_EQ(v.tree + v.history, side ? 1 : 0);
            EXPECT_EQ(v.folderHeader + v.bookshelfHeader + v.history, side ? 1 : 0);
            EXPECT_EQ(v.bookshelfHeader, side && (tree == 1 || tree == 3)); // ★は本棚と同じ見出し
            EXPECT_EQ(v.sideNav, !s.fullscreen && s.simple); // シンプルモードなら、サイドバーが無くても出す（戻せなくならないように）
            EXPECT_EQ(v.sideNavOverlay, v.sideNav && !side && s.simpleHideSideNav); // 重ねるのはサイドバーが無い時だけ
        }
}

TEST(UiVisibility, ClampSplit) {
    EXPECT_EQ(ClampSplit(300, 1000, 100, 4), 300);
    EXPECT_EQ(ClampSplit(10, 1000, 100, 4), 100);
    EXPECT_EQ(ClampSplit(5000, 1000, 100, 4), 896);
    EXPECT_EQ(ClampSplit(300, 150, 100, 4), 100); // 狭すぎるときは最小幅
    EXPECT_EQ(ClampSplit(-2147483647, 1000, 100, 4), 100);
    EXPECT_EQ(ClampSplit(2147483647, 1000, 100, 4), 896);
}

// === 起動に必要な DLL ===

TEST(StartupCheck, Notice) {
    auto d = [](bool ok, bool z, bool m, bool t) { return DecideStartupNotice({ ok, z, m, t }); };
    // すべて揃っていれば、一時フォルダでも知らせない
    EXPECT_EQ(d(true, true, true, false), StartupNotice::None);
    EXPECT_EQ(d(true, true, true, true), StartupNotice::None);
    // zip の中から起動（7-Zip のある PC でも知らせる）
    EXPECT_EQ(d(false, false, false, true), StartupNotice::ExtractZip);
    EXPECT_EQ(d(true, false, false, true), StartupNotice::ExtractZip);
    EXPECT_EQ(d(true, true, false, true), StartupNotice::ExtractZip);
    // 通常のフォルダ
    EXPECT_EQ(d(false, false, true, false), StartupNotice::MissingFiles);
    EXPECT_EQ(d(false, true, true, false), StartupNotice::MissingFiles); // あるが壊れている
    EXPECT_EQ(d(false, true, true, true), StartupNotice::MissingFiles);
    EXPECT_EQ(d(true, true, false, false), StartupNotice::None);  // libmpv を意図して外した
    EXPECT_EQ(d(true, false, true, false), StartupNotice::None);  // PC の 7-Zip を使用
}

TEST(StartupCheck, IsUnderDir) {
    EXPECT_TRUE(IsUnderDir(L"C:\\Temp\\a\\k.exe", L"c:\\temp\\"));
    EXPECT_TRUE(IsUnderDir(L"C:\\Temp\\k.exe", L"C:\\Temp"));
    EXPECT_FALSE(IsUnderDir(L"C:\\Temporary\\k.exe", L"C:\\Temp"));
    EXPECT_FALSE(IsUnderDir(L"C:\\Temp", L"C:\\Temp"));
    EXPECT_FALSE(IsUnderDir(L"D:\\k.exe", L""));
}

// === ウィンドウの復元位置 ===

TEST(WindowPlace, ReachableIsUntouched) {
    const std::vector<RECT> two = { { 0, 0, 1920, 1040 }, { 1920, 0, 3840, 1040 } };
    for (RECT r : { RECT{ 80, 60, 1280, 900 }, RECT{ -8, -8, 1928, 1048 }, RECT{ 2000, 10, 3200, 800 }, RECT{ 1800, 500, 3000, 1300 },
                    RECT{ 0, 0, 9000, 6000 }, RECT{ -1120, 100, 80, 900 }, RECT{ 3760, 100, 4960, 900 }, RECT{ 100, 1028, 1300, 1800 } }) {
        const RECT f = FitWindowToScreens(r, two);
        EXPECT_TRUE(EqualRect(&r, &f)) << r.left << "," << r.top;
    }
    const RECT r = { 9000, 0, 9100, 100 }, f = FitWindowToScreens(r, {});
    EXPECT_TRUE(EqualRect(&r, &f)); // 画面の情報がない
}

TEST(WindowPlace, OffscreenMovesInside) {
    const std::vector<RECT> works = { { 0, 0, 1920, 1040 }, { -1280, 200, 0, 1224 }, { 1920, -500, 4480, 900 } };
    std::mt19937 rng(5);
    std::uniform_int_distribution<int> pos(-32768, 32767), size(1, 32767);
    int moved = 0;
    for (int i = 0; i < 200000; i++) {
        RECT r; r.left = pos(rng); r.top = pos(rng); r.right = r.left + size(rng) % 5000 + 400; r.bottom = r.top + size(rng) % 4000 + 300;
        const RECT f = FitWindowToScreens(r, works);
        if (IsTitleReachable(r, works)) { ASSERT_TRUE(EqualRect(&r, &f)); continue; }
        moved++;
        ASSERT_TRUE(IsTitleReachable(f, works));
        bool inside = false;
        for (const RECT& m : works) inside |= f.left >= m.left && f.top >= m.top && f.right <= m.right && f.bottom <= m.bottom;
        ASSERT_TRUE(inside);
        ASSERT_LE(f.right - f.left, r.right - r.left);
    }
    EXPECT_GT(moved, 100000);
    const RECT f = FitWindowToScreens({ 9000, 200, 10200, 1000 }, works); // 最も近い画面へ
    EXPECT_EQ(f.right, 4480); EXPECT_EQ(f.right - f.left, 1200); EXPECT_EQ(f.bottom - f.top, 800);
}

TEST(WindowPlace, Sane) {
    EXPECT_TRUE(IsSaneWindowPlace(0, 0, 400, 300));
    EXPECT_TRUE(IsSaneWindowPlace(-32768, 32767, 1, 32767));
    EXPECT_FALSE(IsSaneWindowPlace((int)0x80000000, (int)0x80000000, 1200, 800));
    EXPECT_FALSE(IsSaneWindowPlace(0, 0, 0, 300));
    EXPECT_FALSE(IsSaneWindowPlace(0, 0, 400, -1));
    EXPECT_FALSE(IsSaneWindowPlace(0, 0, 2147483647, 300));
}

// === 保存先 ===

TEST(DataDir, WritableStays) {
    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
    const std::wstring base = std::wstring(tmp) + L"karikari_dd_" + std::to_wstring(GetCurrentProcessId());
    CreateDirectoryW(base.c_str(), nullptr);
    EXPECT_FALSE(DirDeniesWrite(base));
    EXPECT_EQ(ResolveDataDir(base, base + L"_fb"), base);
    EXPECT_FALSE(PathFileExistsW((base + L"_fb").c_str()));   // 切り替えないなら作らない
    EXPECT_TRUE(PathIsDirectoryEmptyW(base.c_str()));         // 確認用のファイルを残さない
    EXPECT_FALSE(DirDeniesWrite(base + L"\\missing"));        // 拒否ではない失敗では切り替えない
    EXPECT_EQ(ResolveDataDir(L"Q:\\nowhere", L""), L"Q:\\nowhere");
    EXPECT_TRUE(IsOurTempName(L"write_test.123-456.tmp"));    // 残っても起動時の掃除の対象になる
    RemoveDirectoryW(base.c_str());
}

TEST(UiVisibility, TreeButtons) {
    EXPECT_EQ(TreeButtonsFit(-1), 0);
    EXPECT_EQ(TreeButtonsFit(23), 0);
    EXPECT_EQ(TreeButtonsFit(24), 1);
    EXPECT_EQ(TreeButtonsFit(71), 2);
    EXPECT_EQ(TreeButtonsFit(72), 3);
    EXPECT_EQ(TreeButtonsFit(1000), 3);
    const int want[4][3] = { { -1, -1, -1 }, { -1, 0, -1 }, { 0, -1, 1 }, { 0, 1, 2 } };
    for (int n = 0; n < 4; n++)
        for (int i = 0; i < 3; i++) EXPECT_EQ(TreeButtonSlot(n, i), want[n][i]) << n << i;
}

TEST(UiVisibility, HeaderNeverOverlaps) {
    for (int w = 0; w <= 600; w++)
        for (int label : { 40, 71, 89 })
            for (int clear : { 52, 96 })
                for (int right : { 60, 80 }) {
                    const HeaderLayout h = ComputeHeader(w, label, clear, right, true);
                    if (h.clear) { EXPECT_LE(h.clearX + h.clearW, w - right); }
                    if (h.label) { EXPECT_EQ(h.clearX, kHeaderIconRight + label + kHeaderGap); }
                    if (h.label) { EXPECT_EQ(h.clearW, clear); } // 見出しを出すなら、全削除は縮めない
                    if (h.buttons) { EXPECT_TRUE(h.label && h.used + kTreeScrollBtnW * h.buttons + right <= w); }
                }
}

TEST(UiVisibility, HeaderHidesInOrder) {
    // 日本語の幅。広い → 全部、狭める → 一番上へ・一番下へ、見出し の順に消える
    EXPECT_EQ(ComputeHeader(280, 40, 52, 80, true).buttons, 3);
    EXPECT_EQ(ComputeHeader(260, 40, 52, 80, true).buttons, 2);
    EXPECT_EQ(ComputeHeader(280, 40, 52, 80, false).buttons, 0);
    const HeaderLayout mid = ComputeHeader(210, 40, 52, 80, true);
    EXPECT_TRUE(mid.label && mid.buttons == 0);
    const HeaderLayout narrow = ComputeHeader(190, 40, 52, 80, true);
    EXPECT_TRUE(!narrow.label && narrow.clear && narrow.clearX == kHeaderIconRight);
    EXPECT_FALSE(ComputeHeader(100, 40, 52, 80, true).clear);
}

TEST(UiVisibility, TreeSortNameWidth) {
    EXPECT_EQ(TreeSortNameW(24, 280), 56);  // 名前
    EXPECT_EQ(TreeSortNameW(48, 280), 62);  // 更新日時
    EXPECT_EQ(TreeSortNameW(200, 280), 96); // 長い名前
    EXPECT_EQ(TreeSortNameW(200, 100), 76); // 狭くても、昇順・降順の場所は残す
    EXPECT_EQ(TreeSortNameW(24, 10), 0);
}

TEST(MenuText, EscapesAmpersand) {
    EXPECT_EQ(EscapeMenuText(L"A&B"), L"A&&B");
    EXPECT_EQ(EscapeMenuText(L"&&x&"), L"&&&&x&&");
    EXPECT_EQ(EscapeMenuText(L"no amp 😀"), L"no amp 😀");
}
