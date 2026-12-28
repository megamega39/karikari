#include <gtest/gtest.h>
#include "correction_store.h"

static std::vector<unsigned char> Page(int n, int paperB, int paperG, int paperR, int ink, int inkEvery)
{
    std::vector<unsigned char> v;
    for (int i = 0; i < n; i++)
    {
        const bool line = i % inkEvery == 0;
        for (int c : { paperB, paperG, paperR }) v.push_back((unsigned char)(line ? ink : c));
        v.push_back(255);
    }
    return v;
}

TEST(Correction, NeutralChangesNothing)
{
    CorrectionParams p;
    EXPECT_TRUE(IsNeutralCorrection(p));
    const auto t = BuildToneTables(p, {});
    for (int c = 0; c < 3; c++) for (int i = 0; i < 256; i++) EXPECT_NEAR(t.t[c][i], i / 255.0f, 1e-5f);
    const auto m = BuildColorMix(p, {});
    for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) EXPECT_NEAR(m.m[a][b], a == b ? 1 : 0, 1e-6f);
    p.sharpRadius = 30;
    EXPECT_TRUE(IsNeutralCorrection(p)); // シャープを使わないなら半径は効かない
    p.sharpen = 1;
    EXPECT_FALSE(IsNeutralCorrection(p));
}

TEST(Correction, AutoMakesPaperWhiteAndInkBlack)
{
    const auto px = Page(10000, 200, 200, 200, 90, 10); // 灰色の紙に薄い線
    const PageStats s = AnalyzePage(px.data(), 100, 100, 400);
    ASSERT_TRUE(s.valid);
    EXPECT_TRUE(s.hasPaper);
    CorrectionParams p;
    p.autoLevel = 100;
    const auto t = BuildToneTables(p, s);
    EXPECT_FLOAT_EQ(t.t[0][200], 1.0f);
    EXPECT_NEAR(t.t[0][90], 0.0f, 0.01f);
}

TEST(Correction, PaperTurnsNeutral)
{
    const auto px = Page(10000, 160, 205, 230, 30, 10); // 黄ばんだ紙
    const PageStats s = AnalyzePage(px.data(), 100, 100, 400);
    ASSERT_TRUE(s.hasPaper);
    CorrectionParams p;
    p.paper = 100;
    const auto m = BuildColorMix(p, s);
    const double in[3] = { 230 / 255.0, 205 / 255.0, 160 / 255.0 };
    double out[3] = {};
    for (int o = 0; o < 3; o++) for (int i = 0; i < 3; i++) out[o] += m.m[o][i] * in[i];
    EXPECT_NEAR(out[0], out[1], 0.01);
    EXPECT_NEAR(out[1], out[2], 0.01);
}

// 真っ白・真っ黒・濃い色だけのページを、無理に引き伸ばさない
TEST(Correction, FlatPagesStayCalm)
{
    CorrectionParams p;
    p.autoLevel = p.paper = 100;
    const auto white = Page(10000, 255, 255, 255, 255, 10);
    EXPECT_FLOAT_EQ(BuildToneTables(p, AnalyzePage(white.data(), 100, 100, 400)).t[0][255], 1.0f);
    const auto black = Page(10000, 0, 0, 0, 0, 10);
    EXPECT_FLOAT_EQ(BuildToneTables(p, AnalyzePage(black.data(), 100, 100, 400)).t[0][0], 0.0f);
    const auto blue = Page(10000, 250, 120, 40, 10, 10);
    EXPECT_FALSE(AnalyzePage(blue.data(), 100, 100, 400).hasPaper);
    EXPECT_FALSE(AnalyzePage(nullptr, 0, 0, 0).valid);
}

TEST(Correction, CurvePassesPointsWithoutOvershoot)
{
    const ToneCurve c = NormalizeCurve({ { 128, 200 }, { 64, 40 } });
    ASSERT_EQ(c.size(), 4u);
    const CurveEval f(c);
    EXPECT_NEAR(f(64 / 255.0), 40 / 255.0, 1e-6);
    EXPECT_NEAR(f(128 / 255.0), 200 / 255.0, 1e-6);
    for (int i = 1; i < 256; i++) EXPECT_GE(f(i / 255.0) + 1e-9, f((i - 1) / 255.0));
    EXPECT_TRUE(NormalizeCurve({ { 0, 0 }, { 100, 100 }, { 255, 255 } }).empty());
}

TEST(Correction, SharpenTableIsSymmetricAndRespectsThreshold)
{
    const auto t = BuildSharpenTable(100, 10);
    for (int i = 0; i < 128; i++) EXPECT_NEAR(t[i] - 0.5f, 0.5f - t[255 - i], 1e-5f);
    EXPECT_FLOAT_EQ(t[129], 0.5f); // 差 3 は強調しない
    EXPECT_GT(t[160], 0.5f);
}

TEST(Correction, TextRoundTripAndBadValues)
{
    CorrectionParams p;
    p.contrast = -30; p.tone = ToneSepia; p.outWhite = 180;
    p.curve[0] = NormalizeCurve({ { 100, 150 } });
    p.curve[3] = NormalizeCurve({ { 0, 20 }, { 255, 230 } });
    EXPECT_TRUE(CorrectionFromText(CorrectionToText(p)) == p);
    EXPECT_EQ(CorrectionToText({}), L"");
    const auto bad = CorrectionFromText(L"contrast=9999;zzz=3;gamma=abc;;curve=1/2,;inblack=200;inwhite=100;auto");
    EXPECT_EQ(bad.contrast, 100);
    EXPECT_EQ(bad.gamma, 100);
    EXPECT_EQ(bad.inBlack, 0);
    EXPECT_TRUE(bad.curve[0].empty());
    for (const auto& b : kBuiltinCorrections) EXPECT_EQ(CorrectionToText(CorrectionFromText(b.value)).empty(), false);
}

TEST(Correction, StoreRoundTripAndRename)
{
    CorrectionData d;
    d.common = { true, CorrectionFromText(L"auto=50") };
    d.presets.push_back({ L"私の \"設定\"", CorrectionFromText(L"gamma=150") });
    d.books.push_back({ L"C:\\本\\{a}.zip", { false, CorrectionFromText(L"paper=80") } });
    CorrectionData r;
    ASSERT_TRUE(ParseCorrections(SerializeCorrections(d), r));
    EXPECT_TRUE(r.common.enabled);
    EXPECT_EQ(r.common.params.autoLevel, 50);
    ASSERT_EQ(r.presets.size(), 1u);
    EXPECT_EQ(r.presets[0].name, d.presets[0].name);
    ASSERT_NE(FindBookCorrection(r, L"c:\\本\\{A}.zip"), nullptr);
    EXPECT_TRUE(RenameCorrectionPaths(r, L"C:\\本", L"D:\\棚"));
    EXPECT_NE(FindBookCorrection(r, L"D:\\棚\\{a}.zip"), nullptr);
    EXPECT_FALSE(ParseCorrections(L"{ \"books\": [ { \"path\"", r));
    EXPECT_FALSE(ParseCorrections(L"", r));
}
