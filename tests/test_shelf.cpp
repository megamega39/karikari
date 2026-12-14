#include <gtest/gtest.h>
#include "bookshelf_format.h"
#include "history_format.h"
#include "stars_format.h"
#include "path_moved.h"

static const wchar_t* const kNames[] = {
    L"a.zip", L"{作者} b.zip", L"b} .zip", L"b{ .zip", L"[x] y.zip", L"] [.zip", L"a, b: c.zip", L"}{][", L"path", L"name",
    L"items", L"categories", L"id", L"quote\"in.zip", L"back\\slash", L"end\\", L"\"", L"\\\"", L"😀.zip",
};

static std::vector<BookshelfCategory> MakeShelves()
{
    std::vector<BookshelfCategory> cats;
    for (auto n : kNames)
    {
        BookshelfCategory c{ L"id-" + std::to_wstring(cats.size()), n, {} };
        for (auto m : kNames) c.items.push_back({ m, std::wstring(L"C:\\本\\") + m });
        cats.push_back(c);
    }
    cats.push_back({ L"empty", L"空の棚", {} });
    return cats;
}

static void ExpectSame(const std::vector<BookshelfCategory>& a, const std::vector<BookshelfCategory>& b)
{
    ASSERT_EQ(a.size(), b.size());
    for (size_t i = 0; i < a.size(); i++)
    {
        EXPECT_EQ(a[i].id, b[i].id);
        EXPECT_EQ(a[i].name, b[i].name);
        ASSERT_EQ(a[i].items.size(), b[i].items.size());
        for (size_t j = 0; j < a[i].items.size(); j++)
        {
            EXPECT_EQ(a[i].items[j].name, b[i].items[j].name);
            EXPECT_EQ(a[i].items[j].path, b[i].items[j].path);
        }
    }
}

TEST(Bookshelf, RoundTrip) {
    const auto cats = MakeShelves();
    std::vector<BookshelfCategory> back;
    EXPECT_TRUE(ParseBookshelf(SerializeBookshelf(cats), back));
    ExpectSame(cats, back);
    EXPECT_TRUE(ParseBookshelf(SerializeBookshelf({}), back));
    EXPECT_TRUE(back.empty());
}

TEST(Bookshelf, OtherWritersAndOrder) {
    std::vector<BookshelfCategory> c;
    EXPECT_TRUE(ParseBookshelf(L"{\"version\":{\"categories\":[1]},\"categories\":[{\"items\":[{\"path\":\"C:\\\\a\",\"name\":\"n\",\"x\":[{}]}],"
                               L"\"name\":\"s\",\"id\":\"1\"}]}", c));
    ASSERT_EQ(c.size(), 1u);
    EXPECT_EQ(c[0].name, L"s");
    ASSERT_EQ(c[0].items.size(), 1u);
    EXPECT_EQ(c[0].items[0].path, L"C:\\a");
}

// 途中で切れたファイル: 落ちない・余計なものを作らない・不完全だとわかる
TEST(Bookshelf, TruncatedAnywhere) {
    const std::wstring json = SerializeBookshelf({ { L"1", L"棚}", { { L"a{", L"C:\\a{" }, { L"b", L"C:\\b" } } }, { L"2", L"二", { { L"c", L"C:\\c" } } } });
    const size_t close = json.rfind(L']');
    size_t prev = 0;
    for (size_t n = 0; n <= close; n++)
    {
        std::vector<BookshelfCategory> c;
        EXPECT_FALSE(ParseBookshelf(json.substr(0, n), c)) << n;
        size_t items = 0;
        for (auto& x : c) items += x.items.size();
        EXPECT_GE(items, prev) << n; // 長く残っているほど、読める数は減らない
        prev = items;
    }
    EXPECT_EQ(prev, 3u);
}

TEST(History, RoundTrip) {
    std::vector<HistoryEntry> list, back;
    for (auto n : kNames) list.push_back({ std::wstring(L"C:\\x\\") + n, n, L"archive", { 123, 31000000 } });
    EXPECT_TRUE(ParseHistory(SerializeHistory(list), back));
    ASSERT_EQ(list.size(), back.size());
    for (size_t i = 0; i < list.size(); i++)
    {
        EXPECT_EQ(list[i].path, back[i].path);
        EXPECT_EQ(list[i].name, back[i].name);
        EXPECT_EQ(list[i].entryType, back[i].entryType);
        EXPECT_EQ(list[i].accessTime.dwLowDateTime, back[i].accessTime.dwLowDateTime);
        EXPECT_EQ(list[i].accessTime.dwHighDateTime, back[i].accessTime.dwHighDateTime);
    }
}

TEST(History, MissingFieldsAndTruncated) {
    std::vector<HistoryEntry> h;
    EXPECT_TRUE(ParseHistory(L"[{\"path\":\"C:\\\\x\\\\a.zip!1.png\"}]", h));
    ASSERT_EQ(h.size(), 1u);
    EXPECT_EQ(h[0].name, L"a.zip");
    EXPECT_EQ(h[0].entryType, L"archive");
    EXPECT_TRUE(ParseHistory(L"[{\"path\":\"C:\\x\\a!b.zip|c!d\\1.png\"}]", h)); // 今の形: 名前に ! があってもよい
    ASSERT_EQ(h.size(), 1u);
    EXPECT_EQ(h[0].name, L"a!b.zip");
    const std::wstring json = SerializeHistory({ { L"C:\\a}", L"a}", L"archive", {} }, { L"C:\\b", L"b", L"media", {} } });
    for (size_t n = 0; n <= json.rfind(L']'); n++) EXPECT_FALSE(ParseHistory(json.substr(0, n), h)) << n;
    EXPECT_EQ(h.size(), 2u);
    for (auto bad : { L"", L"null", L"{", L"]", L"[[[[", L"\"", L"[\"", L"[{\"path\"", L"[{\"path\":" }) EXPECT_FALSE(ParseHistory(bad, h));
}

TEST(PathMoved, ReplacesSelfAndChildrenOnly) {
    auto moved = [](std::wstring p) { return ReplaceMovedPath(p, L"C:\\本\\a", L"C:\\本\\新") ? p : std::wstring(L"-"); };
    EXPECT_EQ(moved(L"C:\\本\\a"), L"C:\\本\\新");
    EXPECT_EQ(moved(L"c:\\本\\A"), L"C:\\本\\新");
    EXPECT_EQ(moved(L"C:\\本\\a\\1.zip"), L"C:\\本\\新\\1.zip");
    EXPECT_EQ(moved(L"C:\\本\\ab"), L"-");
    EXPECT_EQ(moved(L"C:\\本\\a.zip"), L"-");
    EXPECT_EQ(moved(L"C:\\本"), L"-");
    std::wstring p = L"C:\\x";
    EXPECT_FALSE(ReplaceMovedPath(p, L"", L"y"));
}

// 外の書庫の名前を変えたら、中の書庫を指す物も付いていく
TEST(PathMoved, FollowsIntoArchive) {
    auto moved = [](std::wstring p) { return ReplaceMovedPath(p, L"C:\\本\\外.zip", L"C:\\本\\新.zip") ? p : std::wstring(L"-"); };
    EXPECT_EQ(moved(L"C:\\本\\外.zip|中.rar"), L"C:\\本\\新.zip|中.rar");
    EXPECT_EQ(moved(L"C:\\本\\外.zip|dir\\中.rar"), L"C:\\本\\新.zip|dir\\中.rar");
    EXPECT_EQ(moved(L"C:\\本\\外.zipx"), L"-");

    StarsData d;
    StarEntry e;
    e.path = L"C:\\本\\外.zip|dir\\中.rar";
    e.name = L"中.rar";
    d.items = { e };
    EXPECT_TRUE(RenameStarPaths(d, L"C:\\本\\外.zip", L"C:\\本\\新.zip"));
    EXPECT_EQ(d.items[0].path, L"C:\\本\\新.zip|dir\\中.rar");
    EXPECT_EQ(d.items[0].name, L"中.rar");
}


// ★: 新しい形の書いて読む往復（カテゴリー・名前に変わった文字があっても）
TEST(StarsFormat, RoundTrip)
{
    StarsData d;
    d.categories = { { L"c1", L"好き \"x\"" }, { L"c2", L"back\\slash" } };
    int i = 0;
    for (auto n : kNames)
    {
        StarEntry e;
        e.path = std::wstring(L"C:\\本\\") + n;
        e.name = n;
        e.entryType = L"image";
        e.accessTime.dwLowDateTime = 1000u + i;
        e.accessTime.dwHighDateTime = 7;
        e.cat = (i % 3 == 0) ? L"" : (i % 3 == 1) ? L"c1" : L"c2";
        d.items.push_back(e);
        i++;
    }
    StarsData back;
    ASSERT_TRUE(ParseStars(SerializeStars(d), back));
    ASSERT_EQ(back.categories.size(), 2u);
    EXPECT_EQ(back.categories[0].name, L"好き \"x\"");
    EXPECT_EQ(back.categories[1].name, L"back\\slash");
    ASSERT_EQ(back.items.size(), d.items.size());
    for (size_t k = 0; k < d.items.size(); k++)
    {
        EXPECT_EQ(back.items[k].path, d.items[k].path);
        EXPECT_EQ(back.items[k].name, d.items[k].name);
        EXPECT_EQ(back.items[k].cat, d.items[k].cat);
        EXPECT_EQ(back.items[k].accessTime.dwLowDateTime, d.items[k].accessTime.dwLowDateTime);
        EXPECT_EQ(back.items[k].accessTime.dwHighDateTime, d.items[k].accessTime.dwHighDateTime);
    }
}

// ★: 以前の形（履歴と同じ配列）は全部が未分類になる
TEST(StarsFormat, ReadsOldArray)
{
    StarsData d;
    EXPECT_TRUE(ParseStars(L"[{\"path\":\"C:\\\\x\\\\a.png\",\"name\":\"a.png\",\"type\":\"image\",\"time\":5},"
                           L"{\"path\":\"C:\\\\x\\\\b.zip\",\"type\":\"archive\",\"time\":6}]", d));
    ASSERT_EQ(d.items.size(), 2u);
    EXPECT_TRUE(d.categories.empty());
    EXPECT_EQ(d.items[0].path, L"C:\\x\\a.png");
    EXPECT_EQ(d.items[0].cat, L"");
    EXPECT_EQ(d.items[1].name, L"b.zip");
}

// ★: 空のカテゴリーは残り（ドラッグで移す先）、無いカテゴリーを指す物は未分類になる
TEST(StarsFormat, PrunesCategories)
{
    StarsData d;
    d.categories = { { L"c1", L"A" }, { L"c2", L"空" } };
    d.items = { { L"C:\\1.png", L"1.png", L"image", {}, L"c1" }, { L"C:\\2.png", L"2.png", L"image", {}, L"c9" } };
    PruneStarCategories(d);
    ASSERT_EQ(d.categories.size(), 2u);
    EXPECT_EQ(d.items[0].cat, L"c1");
    EXPECT_EQ(d.items[1].cat, L"");
}

// ★: 空のカテゴリーも書いて読んで残る
TEST(StarsFormat, KeepsEmptyCategory)
{
    StarsData d;
    d.categories = { { L"c1", L"空" } };
    StarsData back;
    ASSERT_TRUE(ParseStars(SerializeStars(d), back));
    ASSERT_EQ(back.categories.size(), 1u);
    EXPECT_EQ(back.categories[0].name, L"空");
    EXPECT_TRUE(back.items.empty());
}

// ★: 出す順は 未分類 → カテゴリーの並び順。中は★を付けた順のまま
TEST(StarsFormat, DisplayOrder)
{
    StarsData d;
    d.categories = { { L"b", L"B" }, { L"a", L"A" } };
    d.items = {
        { L"C:\\1", L"1", L"image", {}, L"a" },
        { L"C:\\2", L"2", L"image", {}, L"" },
        { L"C:\\3", L"3", L"image", {}, L"b" },
        { L"C:\\4", L"4", L"image", {}, L"a" },
        { L"C:\\5", L"5", L"image", {}, L"" },
    };
    std::wstring order;
    for (const StarEntry* e : StarsDisplayOrder(d)) order += e->name;
    EXPECT_EQ(order, L"25314");
}

// ★: カテゴリーの並べ替え。前へ・後ろへ・最後へ。同じ場所と無い id は変えない。中の★と空のカテゴリーはそのまま
TEST(StarsFormat, MoveCategory)
{
    StarsData d;
    d.categories = { { L"a", L"A" }, { L"b", L"B" }, { L"c", L"C" } }; // B は空
    d.items = {
        { L"C:\\1", L"1", L"image", {}, L"a" },
        { L"C:\\2", L"2", L"image", {}, L"" },
        { L"C:\\3", L"3", L"image", {}, L"c" },
    };
    auto order = [](const StarsData& x) { std::wstring s; for (auto& c : x.categories) s += c.id; return s; };

    EXPECT_FALSE(MoveStarCategory(d, L"b", L"b")); // 自分の前
    EXPECT_FALSE(MoveStarCategory(d, L"b", L"c")); // 今の場所
    EXPECT_FALSE(MoveStarCategory(d, L"c", L""));  // もう最後
    EXPECT_FALSE(MoveStarCategory(d, L"x", L"a"));
    EXPECT_FALSE(MoveStarCategory(d, L"a", L"x"));
    EXPECT_EQ(order(d), L"abc");

    EXPECT_TRUE(MoveStarCategory(d, L"c", L"a")); // 前へ
    EXPECT_EQ(order(d), L"cab");
    EXPECT_TRUE(MoveStarCategory(d, L"c", L"b")); // 後ろへ
    EXPECT_EQ(order(d), L"acb");
    EXPECT_TRUE(MoveStarCategory(d, L"a", L""));  // 最後へ
    EXPECT_EQ(order(d), L"cba");

    StarsData back;
    ASSERT_TRUE(ParseStars(SerializeStars(d), back));
    EXPECT_EQ(order(back), L"cba");
    std::wstring items;
    for (const StarEntry* e : StarsDisplayOrder(back)) items += e->name;
    EXPECT_EQ(items, L"231");
}

// ★: 名前の変更に付いていく。フォルダなら中の★も。名前の途中まで同じ物と、表示名を変えた物の表示名はそのまま
TEST(StarsFormat, RenamePaths)
{
    StarsData d;
    d.items = {
        { L"C:\\a\\1.png", L"1.png", L"image", {}, L"" },
        { L"C:\\a\\sub\\2.png", L"好き", L"image", {}, L"" },
        { L"C:\\ab\\3.png", L"3.png", L"image", {}, L"" },
    };
    EXPECT_TRUE(RenameStarPaths(d, L"C:\\a\\1.png", L"C:\\a\\x.png"));
    EXPECT_EQ(d.items[0].path, L"C:\\a\\x.png");
    EXPECT_EQ(d.items[0].name, L"x.png");
    EXPECT_TRUE(RenameStarPaths(d, L"C:\\a", L"C:\\b"));
    EXPECT_EQ(d.items[0].path, L"C:\\b\\x.png");
    EXPECT_EQ(d.items[1].path, L"C:\\b\\sub\\2.png");
    EXPECT_EQ(d.items[1].name, L"好き");
    EXPECT_EQ(d.items[2].path, L"C:\\ab\\3.png");
    EXPECT_FALSE(RenameStarPaths(d, L"C:\\none", L"C:\\other"));
}

// ★: カテゴリーを消すと並びから消え、中の★は未分類で残る。他のカテゴリーはそのまま
TEST(StarsFormat, RemoveCategory)
{
    StarsData d;
    d.categories = { { L"c1", L"A" }, { L"c2", L"B" } };
    d.items = { { L"C:\\1.png", L"1.png", L"image", {}, L"c1" }, { L"C:\\2.png", L"2.png", L"image", {}, L"c2" } };
    RemoveStarCategory(d, L"c1");
    ASSERT_EQ(d.categories.size(), 1u);
    EXPECT_EQ(d.categories[0].id, L"c2");
    ASSERT_EQ(d.items.size(), 2u);
    EXPECT_EQ(d.items[0].cat, L"");
    EXPECT_EQ(d.items[1].cat, L"c2");
}
