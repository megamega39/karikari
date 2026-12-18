#include <gtest/gtest.h>
#include "psd.h"

namespace {
struct Psd
{
    std::vector<uint8_t> b;
    void U16(uint32_t v) { b.push_back((uint8_t)(v >> 8)); b.push_back((uint8_t)v); }
    void U32(uint32_t v) { U16(v >> 16); U16(v & 0xFFFF); }
    void U64(uint64_t v) { U32((uint32_t)(v >> 32)); U32((uint32_t)v); }
    void Bytes(std::initializer_list<uint8_t> v) { b.insert(b.end(), v); }
};

// 頭・色の表・画像の情報・レイヤーの部分まで。layerCount を入れるとレイヤーの部分に数を書く
Psd Head(int version, uint16_t channels, uint32_t w, uint32_t h, uint16_t depth, uint16_t mode,
         int layerCount = 0, const std::vector<uint8_t>& palette = {})
{
    Psd p;
    p.Bytes({ '8', 'B', 'P', 'S' });
    p.U16(version);
    for (int i = 0; i < 6; i++) p.b.push_back(0);
    p.U16(channels); p.U32(h); p.U32(w); p.U16(depth); p.U16(mode);
    p.U32((uint32_t)palette.size()); p.b.insert(p.b.end(), palette.begin(), palette.end());
    p.U32(4); p.Bytes({ 1, 2, 3, 4 }); // 画像の情報（中身は読まない）
    const bool big = version == 2;
    if (layerCount == 0) { if (big) p.U64(0); else p.U32(0); }
    else
    {
        // レイヤーの部分: 長さ・中の長さ・数（それ以上は書かない）
        if (big) { p.U64(8 + 2); p.U64(2); } else { p.U32(4 + 2); p.U32(2); }
        p.U16((uint16_t)(int16_t)layerCount);
    }
    return p;
}

void ExpectPixel(const PsdImage& img, uint32_t x, uint32_t y, uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255)
{
    const uint8_t* p = img.pixels.data() + ((size_t)y * img.width + x) * 4;
    EXPECT_EQ(p[0], b); EXPECT_EQ(p[1], g); EXPECT_EQ(p[2], r); EXPECT_EQ(p[3], a);
}
} // namespace

TEST(Psd, RgbRaw)
{
    Psd p = Head(1, 3, 2, 1, 8, kPsdRgb);
    p.U16(0); // 圧縮なし
    p.Bytes({ 10, 20 }); p.Bytes({ 30, 40 }); p.Bytes({ 50, 60 }); // R・G・B の面
    PsdImage img;
    ASSERT_TRUE(ParsePsd(p.b.data(), p.b.size(), img));
    EXPECT_EQ(img.width, 2u); EXPECT_EQ(img.height, 1u);
    ExpectPixel(img, 0, 0, 10, 30, 50);
    ExpectPixel(img, 1, 0, 20, 40, 60);
}

TEST(Psd, RgbPackBits)
{
    Psd p = Head(1, 3, 4, 1, 8, kPsdRgb);
    p.U16(1);
    p.U16(2); p.U16(5); p.U16(2); // 行ごとのバイト数（R・G・B）
    p.Bytes({ 0xFD, 7 });               // R: 7 を 4 回
    p.Bytes({ 3, 1, 2, 3, 4 });         // G: そのまま 4 バイト
    p.Bytes({ 0xFD, 9 });               // B
    PsdImage img;
    ASSERT_TRUE(ParsePsd(p.b.data(), p.b.size(), img));
    ExpectPixel(img, 0, 0, 7, 1, 9);
    ExpectPixel(img, 3, 0, 7, 4, 9);
}

TEST(Psd, GraySixteenBit)
{
    Psd p = Head(1, 1, 2, 1, 16, kPsdGray);
    p.U16(0);
    p.U16(0xAB00); p.U16(0x1234);
    PsdImage img;
    ASSERT_TRUE(ParsePsd(p.b.data(), p.b.size(), img));
    ExpectPixel(img, 0, 0, 0xAB, 0xAB, 0xAB);
    ExpectPixel(img, 1, 0, 0x12, 0x12, 0x12);
}

TEST(Psd, BitmapOneBit)
{
    Psd p = Head(1, 1, 3, 1, 1, kPsdBitmap);
    p.U16(0);
    p.Bytes({ 0xA0 }); // 1 0 1 → 黒 白 黒
    PsdImage img;
    ASSERT_TRUE(ParsePsd(p.b.data(), p.b.size(), img));
    ExpectPixel(img, 0, 0, 0, 0, 0);
    ExpectPixel(img, 1, 0, 255, 255, 255);
}

TEST(Psd, PsbPackBits)
{
    Psd p = Head(2, 1, 2, 1, 8, kPsdGray);
    p.U16(1);
    p.U32(2); // PSB は行のバイト数が 4 バイト
    p.Bytes({ 0xFF, 77 });
    PsdImage img;
    ASSERT_TRUE(ParsePsd(p.b.data(), p.b.size(), img));
    ExpectPixel(img, 1, 0, 77, 77, 77);
}

TEST(Psd, AlphaOnlyWhenLayerCountNegative)
{
    for (int layers : { -1, 1 })
    {
        Psd p = Head(1, 4, 1, 1, 8, kPsdRgb, layers);
        p.U16(0);
        p.Bytes({ 255 }); p.Bytes({ 191 }); p.Bytes({ 127 }); p.Bytes({ 128 }); // 白に重ねた色・アルファ 128
        PsdImage img;
        ASSERT_TRUE(ParsePsd(p.b.data(), p.b.size(), img));
        if (layers < 0) { EXPECT_TRUE(img.hasAlpha); ExpectPixel(img, 0, 0, 128, 64, 0, 128); }
        else { EXPECT_FALSE(img.hasAlpha); ExpectPixel(img, 0, 0, 255, 191, 127); }
    }
}

TEST(Psd, CmykAndIndexed)
{
    Psd c = Head(1, 4, 1, 1, 8, kPsdCmyk);
    c.U16(0);
    c.Bytes({ 0 }); c.Bytes({ 255 }); c.Bytes({ 255 }); c.Bytes({ 255 }); // シアン 100%（反転）
    PsdImage img;
    ASSERT_TRUE(ParsePsd(c.b.data(), c.b.size(), img));
    ExpectPixel(img, 0, 0, 0, 255, 255);

    std::vector<uint8_t> pal(768, 0);
    pal[5] = 200; pal[256 + 5] = 100; pal[512 + 5] = 50;
    Psd x = Head(1, 1, 1, 1, 8, kPsdIndexed, 0, pal);
    x.U16(0);
    x.Bytes({ 5 });
    ASSERT_TRUE(ParsePsd(x.b.data(), x.b.size(), img));
    ExpectPixel(img, 0, 0, 200, 100, 50);
}

TEST(Psd, BrokenInput)
{
    Psd p = Head(1, 3, 2, 1, 8, kPsdRgb);
    p.U16(0);
    p.Bytes({ 1, 2, 3 }); // 足りない
    PsdImage img;
    EXPECT_FALSE(ParsePsd(p.b.data(), p.b.size(), img));
    EXPECT_FALSE(ParsePsd(p.b.data(), 10, img));
    const uint8_t png[] = { 0x89, 'P', 'N', 'G', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    EXPECT_FALSE(ParsePsd(png, sizeof(png), img));
    PsdHeader h;
    EXPECT_TRUE(ReadPsdHeader(p.b.data(), 26, h));
    EXPECT_EQ(h.width, 2u);
    Psd z = Head(1, 3, 2, 1, 8, kPsdRgb);
    z.U16(2); // ZIP 圧縮は読まない
    EXPECT_FALSE(ParsePsd(z.b.data(), z.b.size(), img));
}
