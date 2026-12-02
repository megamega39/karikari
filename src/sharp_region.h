#pragma once
#include <algorithm>
#include <cmath>

// PDF を拡大した時に、見えている部分だけを描き直すための計算（画面に依存しない純粋な関数）

struct SharpRect { float x = 0, y = 0, w = 0, h = 0; }; // ページ全体を 0〜1 とした割合

struct SharpNeed {
    bool need = false;       // 描き直しが要る
    SharpRect rect;          // 見えている範囲（ページ上の割合）
    unsigned outW = 0, outH = 0; // その範囲を描く実画素の大きさ
};

constexpr float kSharpStretch = 1.15f; // これより引き伸ばしていたら描き直す

// ページを dest（DIP、回転前の座標）に描き、中心 (cx, cy) で rotation 度回している。
// 窓は 0,0〜viewW,viewH（DIP）。dpiScale は DIP→実画素。pixW はページの絵の横の画素数
inline SharpNeed ComputeSharpNeed(float left, float top, float right, float bottom,
                                  float viewW, float viewH, int rotation, float cx, float cy,
                                  float dpiScale, unsigned pixW,
                                  unsigned maxSide = 8192, double maxPixels = 33.0e6)
{
    SharpNeed r;
    const float W = right - left, H = bottom - top;
    if (W <= 0 || H <= 0 || pixW == 0 || viewW <= 0 || viewH <= 0 || dpiScale <= 0) return r;
    if (W * dpiScale / pixW <= kSharpStretch) return r; // 引き伸ばしていない

    // 窓の四隅を、回転前の座標に戻す（90 度単位なので外接矩形がそのまま見える範囲）
    const double t = -rotation * 3.14159265358979 / 180.0;
    const double c = std::round(std::cos(t) * 1e6) / 1e6, s = std::round(std::sin(t) * 1e6) / 1e6;
    const float xs[4] = { 0, viewW, 0, viewW }, ys[4] = { 0, 0, viewH, viewH };
    float minX = 1e30f, minY = 1e30f, maxX = -1e30f, maxY = -1e30f;
    for (int i = 0; i < 4; i++)
    {
        const double dx = xs[i] - cx, dy = ys[i] - cy;
        const float x = (float)(cx + dx * c - dy * s), y = (float)(cy + dx * s + dy * c);
        minX = std::min(minX, x); maxX = std::max(maxX, x);
        minY = std::min(minY, y); maxY = std::max(maxY, y);
    }
    const float vl = std::max(minX, left), vt = std::max(minY, top);
    const float vr = std::min(maxX, right), vb = std::min(maxY, bottom);
    if (vr - vl < 1 || vb - vt < 1) return r; // 見えていない

    r.rect = { (vl - left) / W, (vt - top) / H, (vr - vl) / W, (vb - vt) / H };
    double ow = (vr - vl) * dpiScale, oh = (vb - vt) * dpiScale;
    double k = 1.0;
    if (std::max(ow, oh) > maxSide) k = maxSide / std::max(ow, oh);
    if (ow * k * oh * k > maxPixels) k *= std::sqrt(maxPixels / (ow * k * oh * k));
    r.outW = (unsigned)std::max(1.0, std::round(ow * k));
    r.outH = (unsigned)std::max(1.0, std::round(oh * k));
    r.need = true;
    return r;
}

// 持っている描き直し（have を haveW 画素で）が、欲しいもの（want を wantW 画素で）を満たすか
inline bool SharpCovers(const SharpRect& have, unsigned haveW, const SharpRect& want, unsigned wantW)
{
    constexpr float e = 1e-3f;
    if (have.w <= 0 || want.w <= 0) return false;
    if (want.x < have.x - e || want.y < have.y - e) return false;
    if (want.x + want.w > have.x + have.w + e || want.y + want.h > have.y + have.h + e) return false;
    return haveW / have.w >= 0.9f * (wantW / want.w); // ページ全体あたりの細かさ
}
