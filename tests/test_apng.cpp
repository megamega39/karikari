#include <gtest/gtest.h>
#include <string>
#include "apng.h"

namespace {
void PutU32(std::vector<uint8_t>& v, uint32_t x) { for (int i = 3; i >= 0; i--) v.push_back((uint8_t)(x >> (i * 8))); }
void PutU16(std::vector<uint8_t>& v, uint16_t x) { v.push_back((uint8_t)(x >> 8)); v.push_back((uint8_t)x); }
void Chunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& body) { ApngPutChunk(out, type, body.data(), body.size()); }

std::vector<uint8_t> Ihdr(uint32_t w, uint32_t h)
{
    std::vector<uint8_t> b; PutU32(b, w); PutU32(b, h);
    b.push_back(8); b.push_back(6); b.push_back(0); b.push_back(0); b.push_back(0); // 8bit RGBA
    return b;
}
std::vector<uint8_t> Fctl(uint32_t seq, uint32_t w, uint32_t h, uint32_t x, uint32_t y, uint16_t num, uint16_t den, uint8_t dispose, uint8_t blend)
{
    std::vector<uint8_t> b; PutU32(b, seq); PutU32(b, w); PutU32(b, h); PutU32(b, x); PutU32(b, y);
    PutU16(b, num); PutU16(b, den); b.push_back(dispose); b.push_back(blend);
    return b;
}
std::vector<uint8_t> Actl(uint32_t frames) { std::vector<uint8_t> b; PutU32(b, frames); PutU32(b, 0); return b; }

// 2 コマ: 1 コマ目は IDAT（4×3 全体）、2 コマ目は fdAT（2×2 を (1,1) に）
std::vector<uint8_t> MakeApng()
{
    std::vector<uint8_t> f(kPngSignature, kPngSignature + 8);
    Chunk(f, "IHDR", Ihdr(4, 3));
    Chunk(f, "acTL", Actl(2));
    Chunk(f, "PLTE", { 1, 2, 3 });
    Chunk(f, "fcTL", Fctl(0, 4, 3, 0, 0, 1, 10, 0, 0));
    Chunk(f, "IDAT", { 0xAA, 0xBB });
    Chunk(f, "fcTL", Fctl(1, 2, 2, 1, 1, 0, 0, 1, 1));
    Chunk(f, "fdAT", { 0, 0, 0, 2, 0xCC, 0xDD, 0xEE });
    Chunk(f, "IEND", {});
    return f;
}

// PNG の中から種類 type の最初のチャンクの中身
std::vector<uint8_t> FindChunk(const std::vector<uint8_t>& png, const char* type)
{
    size_t pos = 8;
    while (pos + 12 <= png.size())
    {
        const uint32_t len = ApngReadU32(png.data() + pos);
        if (memcmp(png.data() + pos + 4, type, 4) == 0)
        {
            // CRC も合っているか
            const uint32_t crc = PngCrc32(png.data() + pos + 4, len + 4) ^ 0xFFFFFFFFu;
            EXPECT_EQ(crc, ApngReadU32(png.data() + pos + 8 + len));
            return std::vector<uint8_t>(png.begin() + pos + 8, png.begin() + pos + 8 + len);
        }
        pos += 12 + len;
    }
    return {};
}
} // namespace

TEST(Apng, Crc32KnownValue)
{
    const char* s = "IEND";
    EXPECT_EQ(PngCrc32((const uint8_t*)s, 4) ^ 0xFFFFFFFFu, 0xAE426082u); // ふつうの PNG の IEND の CRC
}

TEST(Apng, DetectsAnimation)
{
    const auto f = MakeApng();
    EXPECT_TRUE(ApngIsAnimated(f.data(), f.size()));
    EXPECT_TRUE(ApngIsAnimated(f.data(), 60)); // 先頭だけでも分かる（acTL まで）
}

TEST(Apng, PlainPngIsNotAnimated)
{
    std::vector<uint8_t> f(kPngSignature, kPngSignature + 8);
    Chunk(f, "IHDR", Ihdr(4, 3));
    Chunk(f, "IDAT", { 1 });
    Chunk(f, "acTL", Actl(2)); // IDAT より後の acTL は数えない
    Chunk(f, "IEND", {});
    EXPECT_FALSE(ApngIsAnimated(f.data(), f.size()));
    EXPECT_TRUE(ParseApng(f.data(), f.size()).frames.empty());
    const uint8_t junk[] = { 1, 2, 3 };
    EXPECT_FALSE(ApngIsAnimated(junk, 3));
}

TEST(Apng, SplitsFrames)
{
    const auto f = MakeApng();
    const ApngFile a = ParseApng(f.data(), f.size());
    ASSERT_EQ(a.frames.size(), 2u);
    EXPECT_EQ(a.width, 4u);
    EXPECT_EQ(a.height, 3u);

    const ApngFrame& f0 = a.frames[0];
    EXPECT_EQ(f0.delayMs, 100);
    EXPECT_EQ(ApngReadU32(FindChunk(f0.png, "IHDR").data()), 4u);
    EXPECT_EQ(FindChunk(f0.png, "IDAT"), (std::vector<uint8_t>{ 0xAA, 0xBB }));
    EXPECT_EQ(FindChunk(f0.png, "PLTE"), (std::vector<uint8_t>{ 1, 2, 3 }));

    const ApngFrame& f1 = a.frames[1];
    EXPECT_EQ(f1.x, 1u); EXPECT_EQ(f1.y, 1u); EXPECT_EQ(f1.w, 2u); EXPECT_EQ(f1.h, 2u);
    EXPECT_EQ(f1.delayMs, 20); // 0/0 は 0 秒 → 20ms
    EXPECT_EQ(f1.dispose, 1); EXPECT_EQ(f1.blend, 1);
    const auto ihdr = FindChunk(f1.png, "IHDR");
    EXPECT_EQ(ApngReadU32(ihdr.data()), 2u);
    EXPECT_EQ(ApngReadU32(ihdr.data() + 4), 2u);
    EXPECT_EQ(FindChunk(f1.png, "IDAT"), (std::vector<uint8_t>{ 0xCC, 0xDD, 0xEE })); // 連番は除く
}

TEST(Apng, FrameOutsideCanvasIsBroken)
{
    std::vector<uint8_t> f(kPngSignature, kPngSignature + 8);
    Chunk(f, "IHDR", Ihdr(4, 3));
    Chunk(f, "acTL", Actl(2));
    Chunk(f, "fcTL", Fctl(0, 4, 3, 0, 0, 1, 10, 0, 0));
    Chunk(f, "IDAT", { 1 });
    Chunk(f, "fcTL", Fctl(1, 4, 3, 1, 0, 1, 10, 0, 0)); // はみ出す
    Chunk(f, "fdAT", { 0, 0, 0, 2, 9 });
    Chunk(f, "IEND", {});
    EXPECT_TRUE(ParseApng(f.data(), f.size()).frames.empty());
}

TEST(Apng, BlendAndClear)
{
    // 2×1 の描く先。左は白（不透明）、右は透明
    uint8_t canvas[8] = { 255, 255, 255, 255, 0, 0, 0, 0 };
    // 半透明の黒（PBGRA なので色は 0、アルファ 128）を 2×1 に重ねる
    const uint8_t frame[8] = { 0, 0, 0, 128, 0, 0, 0, 128 };
    ApngBlend(canvas, 2, frame, 0, 0, 2, 1, 1);
    EXPECT_EQ(canvas[0], 127); EXPECT_EQ(canvas[3], 255); // 白の上に半分の黒
    EXPECT_EQ(canvas[4], 0); EXPECT_EQ(canvas[7], 128);   // 透明の上はそのまま
    ApngBlend(canvas, 2, frame, 0, 0, 2, 1, 0);            // 上書き
    EXPECT_EQ(canvas[0], 0); EXPECT_EQ(canvas[3], 128);
    ApngClear(canvas, 2, 1, 0, 1, 1);
    EXPECT_EQ(canvas[7], 0); EXPECT_EQ(canvas[3], 128);
}
