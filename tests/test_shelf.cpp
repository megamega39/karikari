#include <gtest/gtest.h>
#include "bookshelf_format.h"
#include "history_format.h"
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
