#pragma once
#include "app.h"

HWND CreateNavBar(HWND parent, HINSTANCE hInst);
HWND CreateNavBarRight(HWND parent, HINSTANCE hInst);
void NavUpdateButtons(); // 戻る/進むボタンの有効/無効を更新
void UpdateNavbarTooltips(); // ツールチップを現在の言語で更新
void ApplyNavBarTheme(); // アイコンを明暗に合わせて作り直す
// シンプルモードの時だけツリーの上に出す小さなツールバー（← → ↑ ｜ 本棚 履歴 ★）
HWND CreateSideNavBar(HWND parent, HINSTANCE hInst);
constexpr int kSideNavH = 30;
