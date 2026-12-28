#pragma once
#include "app.h"

bool RegisterMainWindow(HINSTANCE hInst);
HWND CreateMainWindow(HINSTANCE hInst, int nCmdShow);
void LayoutChildren(HWND hwndParent);
void SelectOpenHistoryRowIfShown(); // 履歴モードなら、開いている書庫・動画の行を選ぶ
void ShowShelfLevel(const std::wstring& catId, bool updateHistory = true); // 本棚画面に棚の一覧（空）か棚の本を出す。今の場所を戻る記録に入れる
void ShowStarsScreen(bool updateHistory = true, int rating = -1); // 右に★の並びを出す（rating はその段だけ。0 = 未評価、-1 = 段の一覧）。今の場所を戻る記録に入れる
std::wstring StarsScreenName(int rating); // 「星マーク」「星マーク > ★★★」
void ShowHistoryScreen(bool updateHistory = true); // 右に履歴の並びを出す。今の場所を戻る記録に入れる
std::vector<std::wstring> MissingStarPaths(); // 見つからない★（まだ調べていない物は「ある」扱い）
void RemoveMissingStars(HWND hwnd);         // 確かめてから、見つからない★をまとめて外す
void OnStarsChanged(bool keepCovers = false); // 星を付けた・外した後に、ツールバー・左の一覧・右の並びを合わせる。keepCovers なら右の並びは印だけ描き直す（押した物がその場で消えないように）
void BuildHistoryList(); // 左の一覧（履歴か★）を作り直す
void RemoveHistoryRow(const std::wstring& path); // 履歴から1件消して保存し、一覧を同じ位置のまま作り直す
void AttachRedrawGuard(HWND hwnd); // 隠れている間の WM_SETREDRAW で表示されるのを防ぐ
void ToggleFullscreen(HWND hwnd);
void SetMainTitle(const std::wstring& path);
void ApplyFontSize(int fontSize);
void RebuildUI();
void ApplyThemeToMainWindow(); // 明暗を各部品に反映する
void UpdateSortButtonLabels();

void PlaceChild(HWND h, int x, int y, int w, int height); // 部品を配置する（LayoutChildren の中で使う）

// グローバルUIフォント（g_uiFontがnullptrでなければこちらを使用）
extern HFONT g_uiFont;
extern HFONT g_uiFontBold;
extern HTREEITEM g_treeRClickItem;
extern bool g_treeEditAllowed;
bool AnyToolbarInUse(); // ナビバーかビューアーのツールバーを使う配置か（カーソルを寄せた時だけ出す設定も含む）
