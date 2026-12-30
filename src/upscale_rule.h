#pragma once
#include <algorithm>
// AI で高画質にするかどうかの決まり（純粋関数。本体とテストで共用）

constexpr float kUpscaleMinScale = 1.05f;          // 画面上でこれより大きく引き伸ばされる物だけ
constexpr unsigned long long kUpscaleMaxPixels = 4200000; // 元がこれより大きい物はしない（結果は 4 倍の画素になる）

// 元の大きさ w×h の絵が、画面の画素で scale 倍に描かれる時
inline bool UpscaleWorth(unsigned w, unsigned h, float scale)
{
    return w >= 16 && h >= 16 && (unsigned long long)w * h <= kUpscaleMaxPixels && scale > kUpscaleMinScale;
}

// まだ出していないページが、出した時に何倍になるか（画面の画素。ズームは入れない）。mode は ScaleMode と同じ。
// 見開きの相手は分からないので、同じ大きさの 2 枚とみなす
inline float UpscaleExpectedScale(int mode, float viewW, float viewH, unsigned w, unsigned h,
                                  bool spread, bool enlarge, float dpiScale)
{
    if (!w || !h) return 0;
    if (mode == 3) return dpiScale;
    const float byW = viewW / (spread ? w * 2.0f : (float)w), byH = viewH / h;
    if (mode == 1) return byW;
    if (mode == 2) return byH;
    const float s = std::min(byW, byH);
    return enlarge ? s : std::min(s, dpiScale);
}
