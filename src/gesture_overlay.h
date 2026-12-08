#pragma once
// マウスジェスチャーを描いている間の表示（軌跡とカーソル近くの案内）
#include <windows.h>
#include <string>
#include <vector>

// trail: 押した所からの動き（スクリーン座標）。空なら軌跡は描かない。label はカーソルの近くに出す文
void GestureOverlayShow(HWND owner, const std::vector<POINT>& trail, POINT cursor, const std::wstring& label);
void GestureOverlayHide();

// 軌跡の色（設定 gestureColor）と描き方（設定画面の描く場所でも使う）
COLORREF GestureTrailColor(int colorSetting);
void GestureDrawTrail(HDC hdc, const POINT* pts, int count, UINT dpi, int colorSetting);
