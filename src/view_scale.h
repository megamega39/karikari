#pragma once
// 表示倍率の純粋関数（本体とテストで共用）

// FitWindow の倍率上限。enlarge がオフなら等倍を超えない
inline float LimitFitScale(float scale, bool enlarge)
{
    return (!enlarge && scale > 1.0f) ? 1.0f : scale;
}

// 見開き2ページそれぞれの倍率（ズームは含まない）。mode は ScaleMode と同じ 0=ウィンドウ 1=幅 2=高さ 3=等倍
// 等倍以外は、まず両ページを画面の高さにそろえてから、モードに合わせて2ページまとめて伸縮する
inline void SpreadPageScales(int mode, float viewW, float viewH, float lw, float lh, float rw, float rh,
                             bool enlarge, float& sL, float& sR)
{
    if (mode == 3 || lw <= 0 || lh <= 0 || rw <= 0 || rh <= 0) { sL = sR = 1.0f; return; }
    sL = viewH / lh;
    sR = viewH / rh;
    const float totalW = lw * sL + rw * sR;
    float f = 1.0f;
    if (mode == 0)
    {
        if (totalW > viewW) f = viewW / totalW;
        // 拡大しない設定なら、どちらのページも等倍を超えない
        const float maxScale = (sL > sR ? sL : sR) * f;
        if (!enlarge && maxScale > 1.0f) f /= maxScale;
    }
    else if (mode == 1)
    {
        f = viewW / totalW;
    }
    sL *= f;
    sR *= f;
}

// ドット状（最近傍）で描くか。2倍超で使うが、自動拡大（ズーム操作なし）は滑らかに描く
inline bool UseSharpPixels(float scale, float zoom, bool autoEnlarge)
{
    return scale > 2.0f && !(autoEnlarge && zoom <= 1.0f);
}
