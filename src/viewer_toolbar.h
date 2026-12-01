#pragma once
#include "app.h"

void CreateViewerToolbars(HWND parent, HINSTANCE hInst);
void UpdateViewerToolbarState();
void LayoutViewerToolbarLabels();
void UpdatePageCounter(int current, int total);
void UpdateZoomLabel();
void ApplyViewerToolbarTheme(); // アイコンを明暗に合わせて作り直す
void ApplyPageButtonOrder(bool reverse); // ページ送りボタンの働きを左右で入れ替える（絵と場所は変えない）
