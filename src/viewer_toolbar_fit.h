#pragma once
// 窓が狭い時に、ビューアーのツールバー（右の組）のボタンを何組隠すか。Windows に頼らない
//
// 組は使う回数が少ない順に並べる: ①書庫を一覧から開く ②綴じ方向・回転 ③幅・高さ・等倍・小さい画像も拡大
// ④拡大率を保つ ⑤自動・単独・見開き。ページ送り・拡大縮小・★は隠さない
constexpr int kViewerHideGroups = 5;

// 左の組 + 右の組 + すき間 が available に入るまで、①から順に何組隠すか（0〜5）。
// 5 組隠しても入らなければ 5（それ以上は隠さない）
inline int ViewerGroupsToHide(int available, int leftW, int rightFullW, const int (&groupW)[kViewerHideGroups], int gap)
{
    int w = rightFullW, n = 0;
    while (n < kViewerHideGroups && leftW + w + gap > available)
        w -= groupW[n++];
    return n;
}
