#pragma once
#include "app.h"

// メインメニューバーを構築する。言語変更時は再構築が必要。
HMENU BuildMainMenu();

// 現在のメニューハンドルを取得（シンプルモード解除時の再適用用）
HMENU GetMainMenu();

// 言語変更時にメニューを再構築して再適用
void RebuildMainMenu(HWND hwnd);

// 現在の app state に基づいてメニュー項目のチェック状態を更新
// WM_INITMENUPOPUP から呼ぶ
void UpdateMenuCheckStates(HMENU hMenu);
