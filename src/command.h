#pragma once
#include "app.h"

void HandleCommand(HWND hwnd, UINT cmd);
void HandleKeyDown(HWND hwnd, WPARAM wParam);

// メインループで TranslateMessage の前に呼ぶ。割り当てを実行したら true（配送不要）
bool PreDispatchInput(const MSG& msg);
bool RunBoundKey(UINT vk); // そのキーに割り当てた操作を行う。無ければ false
// WM_APPCOMMAND しか送らない機器向け。実行したら true
bool HandleAppCommand(HWND hwnd, LPARAM lParam);
// ダブルクリックの割り当て（ウィンドウプロシージャを抜けてから実行するため Post する）
constexpr UINT WM_INPUT_DBLCLICK = WM_APP + 51;
void PostDoubleClick();
void HandleDoubleClick();
// 画像のクリック（click_zones.h の場所）に割り当てた操作を実行する。ビューアーにフォーカスがあるものとして
void RunViewerAction(const std::wstring& action);
// 深い絞り込みをオンにして、ツリーの絞り込み欄に入る（通常モードでなければ戻す）。scope が空ならツリーで選んでいるフォルダから下
void BeginDeepSearchAt(const std::wstring& scope);

void FileListHiddenChanged(); // ファイル一覧だけを隠す設定（hideFileList）が替わった後に呼ぶ
