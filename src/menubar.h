#pragma once
#include "app.h"
#include <string>

// メニューの文言に、今の割り当てを付ける
std::wstring LabelWithKey(const std::wstring& label, const wchar_t* actionName);

// メインメニューバーを構築する。言語変更時は再構築が必要。
HMENU BuildMainMenu();

// 現在のメニューハンドルを取得（全画面解除時の再適用用）
HMENU GetMainMenu();

// 言語変更時にメニューを再構築して再適用
void RebuildMainMenu(HWND hwnd);

// 新しい版の案内をメニューバーに出す（空なら消す）
void SetMenuUpdateNotice(HWND hwnd, const std::wstring& version);
bool MenuHasUpdateNotice(); // 新しい版の案内を出しているか（出している間はメニューバーを隠さない）

// 現在の app state に基づいてメニュー項目のチェック状態を更新
// WM_INITMENUPOPUP から呼ぶ
void UpdateMenuCheckStates(HMENU hMenu);
