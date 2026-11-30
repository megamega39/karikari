#pragma once
// 表示倍率の純粋関数（本体とテストで共用）

// FitWindow の倍率上限。enlarge がオフなら等倍を超えない
inline float LimitFitScale(float scale, bool enlarge)
{
    return (!enlarge && scale > 1.0f) ? 1.0f : scale;
}

// ドット状（最近傍）で描くか。2倍超で使うが、自動拡大（ズーム操作なし）は滑らかに描く
inline bool UseSharpPixels(float scale, float zoom, bool autoEnlarge)
{
    return scale > 2.0f && !(autoEnlarge && zoom <= 1.0f);
}
