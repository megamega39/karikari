#pragma once
#include <cstdint>

// アニメーションのキャンバス上限（これを超えるものは静止画として扱う）。1億画素 = 約400MB
constexpr uint64_t kMaxAnimPixels = 100ULL * 1000 * 1000;

inline bool IsAnimSizeAllowed(uint32_t w, uint32_t h)
{
    return w > 0 && h > 0 && (uint64_t)w * h <= kMaxAnimPixels;
}

struct BlitSize { uint32_t w, h; };

// (left, top) に置いた frameW×frameH のうち、キャンバス内に収まる大きさ。
// 引き算の桁あふれを避けるため、先に範囲外かを判定する（細工されたファイル対策）
inline BlitSize ClipToCanvas(uint32_t canvasW, uint32_t canvasH,
                             uint32_t left, uint32_t top, uint32_t frameW, uint32_t frameH)
{
    if (left >= canvasW || top >= canvasH) return { 0, 0 };
    uint32_t w = canvasW - left, h = canvasH - top;
    return { frameW < w ? frameW : w, frameH < h ? frameH : h };
}
