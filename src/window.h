#pragma once
#include "app.h"

bool RegisterMainWindow(HINSTANCE hInst);
HWND CreateMainWindow(HINSTANCE hInst, int nCmdShow);
void LayoutChildren(HWND hwndParent);
void AttachRedrawGuard(HWND hwnd); // 隠れている間の WM_SETREDRAW で表示されるのを防ぐ
void ToggleFullscreen(HWND hwnd);
void SetMainTitle(const std::wstring& path);
void ApplyFontSize(int fontSize);
void RebuildUI();
void UpdateSortButtonLabels();

// グローバルUIフォント（g_uiFontがnullptrでなければこちらを使用）
extern HFONT g_uiFont;
extern HFONT g_uiFontBold;
extern HTREEITEM g_treeRClickItem;
extern bool g_treeEditAllowed;

// シンプルモードのメニューバー自動表示タイマーID + 現在の表示状態
extern const UINT_PTR kSimpleMenuTimer;
extern bool g_simpleMenuShown;
