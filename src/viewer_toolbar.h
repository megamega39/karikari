#pragma once
#include "app.h"

void CreateViewerToolbars(HWND parent, HINSTANCE hInst);
void UpdateViewerToolbarState();
void UpdateStarButton();             // 見ている物が★付きかに合わせる（ページ・書庫が替わった時にも呼ぶ）
std::wstring CurrentStarTarget();    // ★を付ける相手（書庫を見ているなら書庫、それ以外は見ている画像・動画）
void LayoutViewerToolbarLabels();
void FitViewerToolbar(int available); // 狭い時は右の組のボタンを、使う回数が少ない組から隠す
void UpdatePageCounter(int current, int total);
void UpdateZoomLabel();
void ApplyViewerToolbarTheme(); // アイコンを明暗に合わせて作り直す
void ApplyPageButtonOrder(bool reverse); // ページ送りボタンの働きを左右で入れ替える（絵と場所は変えない）
