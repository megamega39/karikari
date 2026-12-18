#pragma once
// ページゲージ（画像だけを表示している時、下にカーソルを寄せると出る帯）の位置の計算。Windows に頼らない
// レールは左右に margin を空けた [margin, w - margin]。1ページ目は左端（rtl では右端）、最後のページは反対の端

// y が窓（高さ h）の下から stripH の帯の中か
inline bool PageGaugeInStrip(int y, int h, int stripH)
{
    return h > 0 && stripH > 0 && y < h && y >= h - stripH;
}

// 位置 x に当たるページ（0 から count-1）。レールの外は近い方の端に丸める
inline int PageGaugeIndexAt(float x, float w, float margin, int count, bool rtl)
{
    if (count <= 1) return 0;
    const float len = w - margin * 2;
    float t = len > 0 ? (x - margin) / len : 0.0f;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    if (rtl) t = 1 - t;
    const int i = (int)(t * (count - 1) + 0.5f);
    return i < 0 ? 0 : i > count - 1 ? count - 1 : i;
}

// ページ index のつまみの位置（x）
inline float PageGaugeKnobX(int index, float w, float margin, int count, bool rtl)
{
    const float len = w - margin * 2;
    float t = count > 1 ? (float)index / (float)(count - 1) : 0.0f;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    if (rtl) t = 1 - t;
    return margin + (len > 0 ? len : 0) * t;
}
