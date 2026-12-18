#pragma once
// PSD / PSB の「完成した 1 枚の絵」（レイヤーを全部重ねた絵。ファイルの最後にある）を読む。Windows に頼らない
// レイヤーは重ね直さない。「互換性を優先」をオフで保存した物は、ここが白一色などになっている
#include <cstdint>
#include <cstring>
#include <vector>

struct PsdImage
{
    uint32_t width = 0, height = 0;
    std::vector<uint8_t> pixels; // PBGRA、隙間なし
    bool hasAlpha = false;
};

struct PsdHeader
{
    int version = 0; // 1＝PSD、2＝PSB
    uint32_t channels = 0, width = 0, height = 0, depth = 0, mode = 0;
};

namespace psd_detail {
inline uint16_t U16(const uint8_t* p) { return (uint16_t)(p[0] << 8 | p[1]); }
inline uint32_t U32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
inline uint64_t U64(const uint8_t* p) { return (uint64_t)U32(p) << 32 | U32(p + 4); }

// 1 行の PackBits を out（len バイト）に戻す。足りない・余るなら false
inline bool UnpackBits(const uint8_t* src, size_t srcLen, uint8_t* out, size_t len)
{
    size_t i = 0, o = 0;
    while (i < srcLen && o < len)
    {
        const int8_t n = (int8_t)src[i++];
        if (n >= 0)
        {
            const size_t cnt = (size_t)n + 1;
            if (i + cnt > srcLen || o + cnt > len) return false;
            memcpy(out + o, src + i, cnt);
            i += cnt; o += cnt;
        }
        else if (n != -128)
        {
            const size_t cnt = (size_t)(1 - n);
            if (i >= srcLen || o + cnt > len) return false;
            memset(out + o, src[i++], cnt);
            o += cnt;
        }
    }
    return o == len;
}
} // namespace psd_detail

enum PsdMode { kPsdBitmap = 0, kPsdGray = 1, kPsdIndexed = 2, kPsdRgb = 3, kPsdCmyk = 4, kPsdMultichannel = 7, kPsdDuotone = 8 };

// 頭（26 バイト）だけ読む。大きさを速く知るため
inline bool ReadPsdHeader(const uint8_t* data, size_t size, PsdHeader& h)
{
    using namespace psd_detail;
    if (!data || size < 26 || memcmp(data, "8BPS", 4) != 0) return false;
    h.version = U16(data + 4);
    if (h.version != 1 && h.version != 2) return false;
    h.channels = U16(data + 12);
    h.height = U32(data + 14);
    h.width = U32(data + 18);
    h.depth = U16(data + 22);
    h.mode = U16(data + 24);
    const uint32_t maxSide = h.version == 1 ? 30000u : 300000u;
    return h.channels >= 1 && h.channels <= 56 && h.width >= 1 && h.height >= 1 &&
           h.width <= maxSide && h.height <= maxSide;
}

inline bool ParsePsd(const uint8_t* data, size_t size, PsdImage& img, uint64_t maxPixels = 200000000ull)
{
    using namespace psd_detail;
    PsdHeader h;
    if (!ReadPsdHeader(data, size, h)) return false;
    if (h.depth != 1 && h.depth != 8 && h.depth != 16) return false; // 32 ビット（浮動小数）は読まない
    if (h.depth == 1 && h.mode != kPsdBitmap) return false;
    const uint64_t pixelCount = (uint64_t)h.width * h.height;
    if (pixelCount > maxPixels) return false;
    const bool big = h.version == 2;

    size_t pos = 26;
    auto skipBlock4 = [&](const uint8_t** body, uint64_t* len) {
        if (pos + 4 > size) return false;
        const uint64_t n = U32(data + pos);
        pos += 4;
        if (n > size - pos) return false;
        if (body) *body = data + pos;
        if (len) *len = n;
        pos += (size_t)n;
        return true;
    };
    // 色の表
    const uint8_t* palette = nullptr;
    uint64_t paletteLen = 0;
    if (!skipBlock4(&palette, &paletteLen)) return false;
    if (h.mode == kPsdIndexed && paletteLen < 768) return false;
    // 画像の情報
    if (!skipBlock4(nullptr, nullptr)) return false;
    // レイヤーとマスクの情報（中のレイヤーの数が負なら、完成した絵の最初の余分なチャンネルが透明）
    bool layerAlpha = false;
    {
        const size_t lenSize = big ? 8 : 4;
        if (pos + lenSize > size) return false;
        const uint64_t n = big ? U64(data + pos) : U32(data + pos);
        pos += lenSize;
        if (n > size - pos) return false;
        if (n >= lenSize + 2)
        {
            const uint64_t layerLen = big ? U64(data + pos) : U32(data + pos);
            if (layerLen >= 2) layerAlpha = (int16_t)U16(data + pos + lenSize) < 0;
        }
        pos += (size_t)n;
    }
    // 完成した絵
    if (pos + 2 > size) return false;
    const uint16_t compression = U16(data + pos);
    pos += 2;
    if (compression > 1) return false;

    int colorCh = 1;
    if (h.mode == kPsdRgb) colorCh = 3;
    else if (h.mode == kPsdCmyk) colorCh = 4;
    else if (h.mode != kPsdGray && h.mode != kPsdIndexed && h.mode != kPsdBitmap &&
             h.mode != kPsdDuotone && h.mode != kPsdMultichannel) return false; // Lab など
    if ((int)h.channels < colorCh) return false;
    const bool alpha = layerAlpha && (h.mode == kPsdRgb || h.mode == kPsdGray) && (int)h.channels > colorCh;
    const int need = colorCh + (alpha ? 1 : 0);

    const size_t rowBytes = h.depth == 1 ? (h.width + 7) / 8 : (size_t)h.width * (h.depth / 8);
    std::vector<std::vector<uint8_t>> planes(need, std::vector<uint8_t>((size_t)pixelCount));
    std::vector<uint8_t> row(rowBytes);
    auto storeRow = [&](int ch, uint32_t y, const uint8_t* src) {
        uint8_t* dst = planes[ch].data() + (size_t)y * h.width;
        if (h.depth == 8) memcpy(dst, src, h.width);
        else if (h.depth == 16) for (uint32_t x = 0; x < h.width; x++) dst[x] = src[x * 2]; // 上の 8 ビット
        else for (uint32_t x = 0; x < h.width; x++) dst[x] = (src[x >> 3] >> (7 - (x & 7)) & 1) ? 0 : 255; // 1＝黒
    };

    if (compression == 0)
    {
        if ((uint64_t)rowBytes * h.height * need > size - pos) return false;
        for (int ch = 0; ch < need; ch++)
            for (uint32_t y = 0; y < h.height; y++, pos += rowBytes) storeRow(ch, y, data + pos);
    }
    else
    {
        const size_t countSize = big ? 4 : 2;
        const uint64_t rows = (uint64_t)h.channels * h.height;
        if (rows * countSize > size - pos) return false;
        const uint8_t* counts = data + pos;
        pos += (size_t)(rows * countSize);
        for (int ch = 0; ch < need; ch++)
            for (uint32_t y = 0; y < h.height; y++)
            {
                const size_t idx = (size_t)ch * h.height + y;
                const size_t len = big ? U32(counts + idx * 4) : U16(counts + idx * 2);
                if (len > size - pos) return false;
                if (!UnpackBits(data + pos, len, row.data(), rowBytes)) return false;
                pos += len;
                storeRow(ch, y, row.data());
            }
    }

    img.width = h.width;
    img.height = h.height;
    img.hasAlpha = alpha;
    img.pixels.resize((size_t)pixelCount * 4);
    uint8_t* out = img.pixels.data();
    for (size_t i = 0; i < (size_t)pixelCount; i++, out += 4)
    {
        uint8_t r, g, b;
        if (h.mode == kPsdRgb) { r = planes[0][i]; g = planes[1][i]; b = planes[2][i]; }
        else if (h.mode == kPsdCmyk)
        {
            // PSD の CMYK は反転して入っている（255＝インクなし）
            const unsigned k = planes[3][i];
            r = (uint8_t)(planes[0][i] * k / 255); g = (uint8_t)(planes[1][i] * k / 255); b = (uint8_t)(planes[2][i] * k / 255);
        }
        else if (h.mode == kPsdIndexed)
        {
            const uint8_t c = planes[0][i];
            r = palette[c]; g = palette[256 + c]; b = palette[512 + c];
        }
        else r = g = b = planes[0][i];

        uint8_t a = 255;
        if (alpha)
        {
            // 透明のある完成した絵は白に重ねた色で入っている。白を除いて乗算済みにする（色 − (255 − a)）
            a = planes[colorCh][i];
            auto un = [a](uint8_t c) { const int v = (int)c - (255 - a); return (uint8_t)(v < 0 ? 0 : v > a ? a : v); };
            r = un(r); g = un(g); b = un(b);
        }
        out[0] = b; out[1] = g; out[2] = r; out[3] = a;
    }
    return true;
}
