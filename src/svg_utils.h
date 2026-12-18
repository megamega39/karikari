#pragma once
// SVG を見分ける・描く大きさを決める。Windows に頼らない
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

// 先頭 4KB の中で、XML 宣言・コメント・DOCTYPE・空白の後に最初に来る要素が <svg か
inline bool LooksLikeSvg(const uint8_t* data, size_t size)
{
    if (!data) return false;
    size_t n = std::min<size_t>(size, 4096), i = 0;
    if (n >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF) i = 3;
    auto startsWith = [&](const char* s) {
        const size_t len = strlen(s);
        return i + len <= n && memcmp(data + i, s, len) == 0;
    };
    while (i < n)
    {
        const uint8_t c = data[i];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { i++; continue; }
        if (c != '<') return false;
        if (startsWith("<?") || startsWith("<!"))
        {
            const char* end = startsWith("<!--") ? "-->" : ">";
            const size_t elen = strlen(end);
            size_t j = i + 2;
            while (j + elen <= n && memcmp(data + j, end, elen) != 0) j++;
            if (j + elen > n) return false;
            i = j + elen;
            continue;
        }
        if (!startsWith("<svg")) return false;
        if (i + 4 >= n) return false;
        const uint8_t next = data[i + 4];
        return next == ' ' || next == '>' || next == '\t' || next == '\r' || next == '\n' || next == '/';
    }
    return false;
}

struct SvgDims { unsigned w, h; };

// 元の大きさ (w, h) の絵を、箱 (boxW, boxH) に収まる大きさにする。小さい絵は大きくする。
// 箱が 0 なら元の大きさ。長い辺は maxSide まで
inline SvgDims SvgFitSize(double w, double h, unsigned boxW, unsigned boxH, unsigned maxSide)
{
    if (!(w > 0) || !(h > 0)) return { 0, 0 };
    double scale = (boxW > 0 && boxH > 0) ? std::min(boxW / w, boxH / h) : 1.0;
    if (maxSide > 0) scale = std::min(scale, maxSide / std::max(w, h));
    auto dim = [&](double v) { return (unsigned)std::max(1.0, std::floor(v * scale + 0.5)); };
    return { dim(w), dim(h) };
}
