#pragma once
// ビューアーのタッチ操作の計算（ピンチの中心を保つ位置、スワイプの判定）。Windows に頼らない
#include <cmath>

// 窓の大きさ view（その軸の長さ）、今の位置 scroll（描画の中心は view/2 + scroll）で、
// point を中心に ratio 倍した時に point の下の所が動かない新しい scroll
inline float ZoomScrollAround(float point, float view, float scroll, float ratio)
{
    const float c = view / 2.0f;
    return (point - c) - ratio * (point - c - scroll);
}

// 指を動かした量 (dx, dy) がスワイプか。-1＝左へ払った、+1＝右へ払った、0＝スワイプでない。
// 横に 60px（unit 倍。画面の幅の 8% の方が大きければそれ）以上、かつ縦の動きの 2 倍以上
inline int SwipeDirection(float dx, float dy, float viewWidth, float unit)
{
    const float need = std::fmax(60.0f * unit, viewWidth * 0.08f);
    if (std::fabs(dx) < need || std::fabs(dx) < std::fabs(dy) * 2.0f) return 0;
    return dx < 0 ? -1 : 1;
}
