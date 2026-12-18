#pragma once
// 動く PNG（APNG）を、コマごとのふつうの PNG に分ける。重ね合わせの計算も。Windows に頼らない
// （コマの絵を読むのは WIC。ここでは中のチャンクを並べ直すだけ）
#include <cstdint>
#include <cstring>
#include <vector>

struct ApngFrame
{
    uint32_t x = 0, y = 0, w = 0, h = 0; // 画像全体の中の位置と大きさ
    int delayMs = 100;
    uint8_t dispose = 0; // 0＝そのまま、1＝消す、2＝前に戻す
    uint8_t blend = 0;   // 0＝上書き、1＝重ねる
    std::vector<uint8_t> png; // このコマだけのふつうの PNG
};

struct ApngFile
{
    uint32_t width = 0, height = 0;
    std::vector<ApngFrame> frames; // 空なら読めなかった
};

inline uint32_t ApngReadU32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
inline uint16_t ApngReadU16(const uint8_t* p) { return (uint16_t)(p[0] << 8 | p[1]); }

inline uint32_t PngCrc32(const uint8_t* data, size_t size, uint32_t crc = 0xFFFFFFFFu)
{
    static uint32_t table[256];
    static bool ready = false;
    if (!ready)
    {
        for (uint32_t n = 0; n < 256; n++)
        {
            uint32_t c = n;
            for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[n] = c;
        }
        ready = true;
    }
    for (size_t i = 0; i < size; i++) crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    return crc;
}

inline constexpr uint8_t kPngSignature[8] = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };

// チャンクを 1 つ書き足す（長さ・種類・中身・CRC）
inline void ApngPutChunk(std::vector<uint8_t>& out, const char type[4], const uint8_t* data, size_t size)
{
    const uint8_t len[4] = { (uint8_t)(size >> 24), (uint8_t)(size >> 16), (uint8_t)(size >> 8), (uint8_t)size };
    out.insert(out.end(), len, len + 4);
    const size_t start = out.size();
    out.insert(out.end(), type, type + 4);
    if (size) out.insert(out.end(), data, data + size);
    const uint32_t crc = PngCrc32(out.data() + start, size + 4) ^ 0xFFFFFFFFu;
    const uint8_t c[4] = { (uint8_t)(crc >> 24), (uint8_t)(crc >> 16), (uint8_t)(crc >> 8), (uint8_t)crc };
    out.insert(out.end(), c, c + 4);
}

// 最初の IDAT より前に acTL（コマが 2 つ以上）があるか。途中で切れたバイト（ファイルの先頭だけ）でもよい
inline bool ApngIsAnimated(const uint8_t* data, size_t size)
{
    if (size < 8 || memcmp(data, kPngSignature, 8) != 0) return false;
    size_t pos = 8;
    while (pos + 8 <= size)
    {
        const uint32_t len = ApngReadU32(data + pos);
        const uint8_t* type = data + pos + 4;
        if (memcmp(type, "IDAT", 4) == 0 || memcmp(type, "IEND", 4) == 0) return false;
        if (memcmp(type, "acTL", 4) == 0) return len >= 8 && pos + 16 <= size && ApngReadU32(data + pos + 8) >= 2;
        if (len > size) return false;
        pos += 12 + (size_t)len;
    }
    return false;
}

// コマごとに分ける。壊れている・動かない（コマが 1 つ以下）なら frames が空
inline ApngFile ParseApng(const uint8_t* data, size_t size)
{
    ApngFile out;
    if (!ApngIsAnimated(data, size)) return out;
    std::vector<uint8_t> ihdr, shared; // shared: PLTE・tRNS など、各コマの PNG にそのまま入れるチャンク（長さ〜CRC）
    struct Pending { ApngFrame f; std::vector<uint8_t> idat; bool open = false; } cur;
    bool seenIdat = false, broken = false;

    auto finish = [&]() {
        if (!cur.open) return;
        cur.open = false;
        if (cur.idat.empty()) { broken = true; return; }
        std::vector<uint8_t>& png = cur.f.png;
        png.assign(kPngSignature, kPngSignature + 8);
        uint8_t h[13];
        memcpy(h, ihdr.data(), 13);
        const uint32_t w = cur.f.w, hh = cur.f.h;
        const uint8_t dims[8] = { (uint8_t)(w >> 24), (uint8_t)(w >> 16), (uint8_t)(w >> 8), (uint8_t)w,
                                  (uint8_t)(hh >> 24), (uint8_t)(hh >> 16), (uint8_t)(hh >> 8), (uint8_t)hh };
        memcpy(h, dims, 8);
        ApngPutChunk(png, "IHDR", h, 13);
        png.insert(png.end(), shared.begin(), shared.end());
        ApngPutChunk(png, "IDAT", cur.idat.data(), cur.idat.size());
        ApngPutChunk(png, "IEND", nullptr, 0);
        out.frames.push_back(std::move(cur.f));
        cur = Pending();
    };

    size_t pos = 8;
    while (pos + 12 <= size && !broken)
    {
        const uint32_t len = ApngReadU32(data + pos);
        if ((size_t)len > size - pos - 12) { broken = true; break; }
        const uint8_t* type = data + pos + 4;
        const uint8_t* body = data + pos + 8;
        if (memcmp(type, "IHDR", 4) == 0)
        {
            if (len != 13) { broken = true; break; }
            ihdr.assign(body, body + 13);
            out.width = ApngReadU32(body);
            out.height = ApngReadU32(body + 4);
        }
        else if (memcmp(type, "fcTL", 4) == 0)
        {
            if (len < 26) { broken = true; break; }
            finish();
            ApngFrame f;
            f.w = ApngReadU32(body + 4);
            f.h = ApngReadU32(body + 8);
            f.x = ApngReadU32(body + 12);
            f.y = ApngReadU32(body + 16);
            const uint16_t num = ApngReadU16(body + 20), den = ApngReadU16(body + 22);
            f.delayMs = (int)((uint32_t)num * 1000u / (den ? den : 100u));
            if (f.delayMs < 20) f.delayMs = 20;
            f.dispose = body[24] <= 2 ? body[24] : 0;
            f.blend = body[25] <= 1 ? body[25] : 0;
            if (f.w == 0 || f.h == 0 || (uint64_t)f.x + f.w > out.width || (uint64_t)f.y + f.h > out.height) { broken = true; break; }
            cur.f = f;
            cur.open = true;
        }
        else if (memcmp(type, "IDAT", 4) == 0)
        {
            seenIdat = true;
            if (cur.open) cur.idat.insert(cur.idat.end(), body, body + len); // fcTL の後の IDAT は 1 コマ目（前なら動かない既定の絵）
        }
        else if (memcmp(type, "fdAT", 4) == 0)
        {
            if (len < 4 || !cur.open) { broken = true; break; }
            cur.idat.insert(cur.idat.end(), body + 4, body + len); // 頭の 4 バイトは連番
        }
        else if (memcmp(type, "IEND", 4) == 0)
            break;
        else if (!seenIdat && memcmp(type, "acTL", 4) != 0)
            shared.insert(shared.end(), data + pos, data + pos + 12 + len); // IDAT より前の他のチャンク
        pos += 12 + (size_t)len;
    }
    if (!broken) finish();
    if (broken || ihdr.empty() || out.frames.size() < 2) out.frames.clear();
    return out;
}

// 描く先（幅 cw、PBGRA）に、コマの絵（幅 fw・高さ fh、PBGRA、隙間なし）を (fx, fy) に置く。blend 1 なら重ねる、0 なら上書き
inline void ApngBlend(uint8_t* canvas, uint32_t cw, const uint8_t* frame, uint32_t fx, uint32_t fy, uint32_t fw, uint32_t fh, uint8_t blend)
{
    for (uint32_t y = 0; y < fh; y++)
    {
        uint8_t* d = canvas + ((size_t)(fy + y) * cw + fx) * 4;
        const uint8_t* s = frame + (size_t)y * fw * 4;
        if (!blend) { memcpy(d, s, (size_t)fw * 4); continue; }
        for (uint32_t x = 0; x < fw; x++, d += 4, s += 4)
        {
            const uint32_t inv = 255u - s[3];
            for (int c = 0; c < 4; c++) d[c] = (uint8_t)(s[c] + (d[c] * inv + 127) / 255);
        }
    }
}

// 描く先の (x, y, w, h) を透明にする
inline void ApngClear(uint8_t* canvas, uint32_t cw, uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    for (uint32_t r = 0; r < h; r++) memset(canvas + ((size_t)(y + r) * cw + x) * 4, 0, (size_t)w * 4);
}
