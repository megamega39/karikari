#pragma once
#include "app.h"

void HandleCommand(HWND hwnd, UINT cmd);
void HandleKeyDown(HWND hwnd, WPARAM wParam);

// メインループで TranslateMessage の前に呼ぶ。割り当てを実行したら true（配送不要）
bool PreDispatchInput(const MSG& msg);
// WM_APPCOMMAND しか送らない機器向け。実行したら true
bool HandleAppCommand(HWND hwnd, LPARAM lParam);
// ダブルクリックの割り当て（ウィンドウプロシージャを抜けてから実行するため Post する）
constexpr UINT WM_INPUT_DBLCLICK = WM_APP + 51;
void PostDoubleClick();
void HandleDoubleClick();
