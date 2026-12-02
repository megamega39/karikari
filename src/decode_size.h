#pragma once
#include <algorithm>
#include <cmath>

struct DecodeDims { unsigned w, h; };

// デコード時に縮小する大きさ。縮小しないなら元の大きさを返す。
// 表示領域の4倍を超える画像だけを縮める。短い側も領域の2倍を保つので、縦長や横長でも細くならない。
// ただし GPU のテクスチャ上限と画素数の上限には必ず収める
// 画面に出る大きさ（縦横で大きい方の比。元より大きくはしない）。表示を速く出す時に使う
inline DecodeDims FitDecodeSize(unsigned imgW, unsigned imgH, unsigned viewW, unsigned viewH, unsigned maxTexture)
{
    if (imgW == 0 || imgH == 0 || viewW == 0 || viewH == 0) return { imgW, imgH };
    double scale = std::min(1.0, std::max((double)viewW / imgW, (double)viewH / imgH));
    if (maxTexture > 0) scale = std::min(scale, (double)maxTexture / std::max(imgW, imgH));
    return { std::max(1u, (unsigned)std::lround(imgW * scale)), std::max(1u, (unsigned)std::lround(imgH * scale)) };
}

inline DecodeDims DecodeSize(unsigned imgW, unsigned imgH, unsigned viewW, unsigned viewH, unsigned maxTexture)
{
    constexpr double kMaxPixels = 32.0e6; // 約128MB。先読みで何枚も持つため
    if (imgW == 0 || imgH == 0) return { imgW, imgH };

    double scale = 1.0;
    if (viewW > 0 && viewH > 0 && (imgW / 4.0 > viewW || imgH / 4.0 > viewH))
    {
        scale = std::min(1.0, std::max(viewW * 2.0 / imgW, viewH * 2.0 / imgH));
        const double pixels = scale * imgW * scale * imgH;
        if (pixels > kMaxPixels)
            scale *= std::sqrt(kMaxPixels / pixels);
    }
    if (maxTexture > 0)
        scale = std::min(scale, (double)maxTexture / std::max(imgW, imgH));
    if (scale >= 1.0) return { imgW, imgH };
    auto dim = [&](unsigned v) { return std::max(1u, (unsigned)(v * scale + 1e-6)); };
    return { dim(imgW), dim(imgH) };
}
