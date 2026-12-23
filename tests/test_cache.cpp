#include <gtest/gtest.h>
#include "cache_policy.h"
#include "settings.h"
#include <mutex>
#include <random>
#include <thread>

using Cache = RankedCache<int>;
static std::vector<int> O(int c, int d, int n, int f, int r) { return PrefetchOrder(c, d, n, f, r); }
static std::wstring K(int i) { return std::to_wstring(i); }
static std::vector<std::wstring> Keys(const std::vector<int>& v) { std::vector<std::wstring> k; for (int i : v) k.push_back(K(i)); return k; }

TEST(CachePolicyTest, Order)
{
    EXPECT_EQ(O(10, 1, 100, 5, 3), (std::vector<int>{ 10, 11, 12, 13, 9, 8, 14, 15, 7 }));
    EXPECT_EQ(O(10, -1, 100, 5, 3), (std::vector<int>{ 10, 9, 8, 7, 11, 12, 6, 5, 13 }));
    EXPECT_EQ(O(0, 1, 100, 2, 4), (std::vector<int>{ 0, 1, 2 }));
    EXPECT_EQ(O(99, 1, 100, 2, 1), (std::vector<int>{ 99, 98 }));
    EXPECT_EQ(O(10, 0, 100, 1, 0), (std::vector<int>{ 10, 11 }));
    EXPECT_TRUE(O(-1, 1, 10, 3, 3).empty());
    EXPECT_TRUE(O(0, 1, 0, 3, 3).empty());
    for (int c = 0; c < 12; c++) for (int d : { 1, -1 }) for (int f = 0; f < 8; f++) for (int r = 0; r < 8; r++)
    {
        auto v = O(c, d, 12, f, r);
        ASSERT_FALSE(v.empty()); ASSERT_EQ(v[0], c);
        auto s = v; std::sort(s.begin(), s.end());
        ASSERT_TRUE(std::adjacent_find(s.begin(), s.end()) == s.end());
        ASSERT_TRUE(s.front() >= 0 && s.back() < 12);
    }
}

// 大きい画像で全部を先読みしても、近いページが残る（直す前は、次のページから追い出していた）
TEST(CachePolicyTest, NearPagesSurvive)
{
    for (size_t cap : { 1u, 3u, 5u, 15u, 62u }) for (int dir : { 1, -1 })
    {
        Cache c; c.SetMax(cap * 10);
        auto order = O(50, dir, 100, 32, 4);
        c.SetWindow(Keys(order), 1);
        c.Put(K(50), 50, 10);
        auto shuffled = order; std::shuffle(shuffled.begin(), shuffled.end(), std::mt19937(1)); // 復号の終わる順は決まらない
        for (int i : shuffled) c.PutPrefetched(K(i), i, 10);
        for (size_t i = 0; i < order.size() && i < cap; i++) EXPECT_TRUE(c.Contains(K(order[i]))) << cap << " " << i;
        EXPECT_TRUE(c.Contains(K(50 + dir))) << cap; // 上限より小さくても、次のページは入る
        EXPECT_LE(c.Total(), std::max<size_t>(cap * 10, 20));
    }
}

TEST(CachePolicyTest, ForcedAndOutside)
{
    Cache c; c.SetMax(30);
    c.SetWindow({ L"a", L"b", L"c" }, 0);
    EXPECT_TRUE(c.PutPrefetched(L"a", 1, 10)); EXPECT_TRUE(c.PutPrefetched(L"b", 2, 10)); EXPECT_TRUE(c.PutPrefetched(L"c", 3, 10));
    EXPECT_FALSE(c.PutPrefetched(L"x", 9, 1));          // 範囲の外は、空きがなければ入らない
    EXPECT_FALSE(c.PutPrefetched(L"a", 9, 1));          // 既にある
    c.Put(L"x", 9, 10);                                 // 表示するものは必ず入る。順位の低いものが出る
    EXPECT_TRUE(c.Contains(L"x")); EXPECT_FALSE(c.Contains(L"c")); EXPECT_TRUE(c.Contains(L"a"));
    c.Put(L"big", 1, 100); EXPECT_EQ(c.Count(), 1u);    // 上限より大きい1枚
    c.Put(L"big", 2, 5); EXPECT_EQ(c.Total(), 5u); EXPECT_EQ(c.Get(L"big"), 2);
    EXPECT_EQ(c.Get(L"none"), 0);
}

TEST(CachePolicyTest, LruOutsideWindowAndLowerMax)
{
    Cache c; c.SetMax(40);
    for (int i = 0; i < 4; i++) c.Put(K(i), i, 10);
    c.Get(K(0));
    c.Put(K(9), 9, 10);                                 // 使っていない 1 が出る
    EXPECT_FALSE(c.Contains(K(1))); EXPECT_TRUE(c.Contains(K(0)));
    c.SetWindow({ K(2), K(3) }, 0);
    c.SetMax(20);                                       // 下げたらすぐ減る。範囲の中が残る
    EXPECT_LE(c.Total(), 20u); EXPECT_TRUE(c.Contains(K(2))); EXPECT_TRUE(c.Contains(K(3)));
    c.SetMax(1); EXPECT_TRUE(c.Contains(K(2)));         // 表示中は残す
    c.EraseIf([](const std::wstring& k) { return k == L"2"; }); EXPECT_EQ(c.Total(), 0u);
    c.Put(L"a", 1, 1); c.Clear(); EXPECT_EQ(c.Count(), 0u); EXPECT_EQ(c.Total(), 0u);
}

TEST(CachePolicyTest, AcceptsMatchesPut)
{
    std::mt19937 rnd(7);
    Cache c; c.SetMax(100);
    for (int n = 0; n < 20000; n++)
    {
        const int cur = rnd() % 60;
        if (n % 5 == 0) c.SetWindow(Keys(O(cur, rnd() % 2 ? 1 : -1, 60, 12, 4)), rnd() % 4);
        const int k = rnd() % 60; const size_t b = 1 + rnd() % 40;
        if (rnd() % 4 == 0) c.Put(K(k), k, b);
        else { const bool a = c.Accepts(K(k), b); ASSERT_EQ(c.PutPrefetched(K(k), k, b), a); }
        if (rnd() % 500 == 0) c.SetMax(50 + rnd() % 100);
        size_t sum = 0, cnt = 0;
        c.EraseIf([&](const std::wstring&) { cnt++; return false; });
        ASSERT_EQ(cnt, c.Count()); (void)sum;
        ASSERT_LE(c.Total(), c.Max() + 4 * 40 + 40); // 必ず入れる分だけ超えうる
    }
}

TEST(CacheDefaultTest, Migrate)
{
    EXPECT_EQ(AppSettings().cacheSizeMB, 1024);
    EXPECT_EQ(MigrateCacheMB(512, 0), 1024);
    EXPECT_EQ(MigrateCacheMB(512, 1), 512);  // 印の後に自分で選んだ
    for (int v : { 50, 256, 300, 511, 513, 1000, 2000 }) { EXPECT_EQ(MigrateCacheMB(v, 0), v); EXPECT_EQ(MigrateCacheMB(v, 1), v); }
}

// 一番上の列のボタンの大きさ（settings.h の ScaleNavBar）
TEST(NavBarScaleTest, Scale)
{
    EXPECT_EQ(AppSettings().navBarScale, 100);
    EXPECT_EQ(ScaleNavBar(52, 100), 52); // 100% は元の大きさのまま
    EXPECT_EQ(ScaleNavBar(36, 100), 36);
    EXPECT_EQ(ScaleNavBar(52, 50), 26);
    EXPECT_EQ(ScaleNavBar(27, 50), 14);  // 13.5 は四捨五入
    EXPECT_EQ(ScaleNavBar(58, 75), 44);  // 43.5
    EXPECT_EQ(ScaleNavBar(1, 1), 1);     // 1 より小さくしない
}

TEST(CachePolicyTest, Threads)
{
    Cache c; std::mutex m; c.SetMax(200);
    std::vector<std::thread> ts;
    for (int t = 0; t < 8; t++) ts.emplace_back([&, t] {
        std::mt19937 r(t);
        for (int i = 0; i < 4000; i++)
        {
            std::lock_guard<std::mutex> lock(m);
            switch (r() % 6)
            {
            case 0: c.Put(K(r() % 50), 1, 10); break;
            case 1: c.SetWindow(Keys(O(r() % 50, 1, 50, 10, 4)), 1); break;
            case 2: c.Get(K(r() % 50)); break;
            case 3: if (r() % 100 == 0) c.Clear(); break;
            default: c.PutPrefetched(K(r() % 50), 1, 10);
            }
        }
    });
    for (auto& t : ts) t.join();
    EXPECT_EQ(c.Total(), c.Count() * 10);
}
