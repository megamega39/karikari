#pragma once
#include "app.h"
#include "theme_rule.h"

enum class ThemeRole { Bar, Panel, Hover, Select, Border, Text, DimText, Link, Count };

bool ThemeSetMode(int mode);   // 明暗が変わったら true
bool ThemeRefresh();           // ハイコントラストの状態を読み直す。明暗が変わったら true
bool ThemeIsDark();

// ダーク用の色とブラシ（ブラシは破棄しないこと）
COLORREF ThemeColor(ThemeRole role);
HBRUSH ThemeBrush(ThemeRole role);
COLORREF ThemeListBackground(); // 一覧の背景（ライトは水色）

// 部品への適用。現在の明暗に合わせる
void ThemeApplyTitleBar(HWND hwnd);
void ThemeApplyList(HWND hwnd, const wchar_t* lightTheme, COLORREF lightBk);
void ThemeApplyTree(HWND hwnd);
void ThemeApplyControl(HWND hwnd); // ボタン
void ThemeApplyEdit(HWND hwnd);
void ThemeApplyTooltip(HWND hwnd);

void ThemeAttachToolbar(HWND hwnd); // 上に置いた文字の背景を、ツールバーに合わせる（ライトでも）
void ThemeApplyToolbar(HWND hwnd);
void ThemeAttachFilter(HWND hwnd); // 入力欄の文字を上下の中央に置く（枠も描く）
void ThemeAttachScrollReserve(HWND hwnd); // 縦のスクロールバーが要らない時も、その場所に帯を残す
void ThemeAttachHeaderLabel(HWND hwnd); // 見出しの文字の左に余白を付ける
void ThemeApplyStatusBar(HWND hwnd);
void ThemeApplyDialog(HWND hDlg); // 部品を作り終えてから、表示する前に呼ぶ。開いたまま明暗を変えたときも呼ぶ

// 描画（ダークの時だけ使う）
LRESULT ThemeToolbarDraw(NMTBCUSTOMDRAW* cd);
LRESULT ThemeListDraw(NMLVCUSTOMDRAW* cd);
LRESULT ThemeTreeDraw(NMTVCUSTOMDRAW* cd);
void ThemeDrawBorder(HWND hwnd);                        // 枠線を塗り直す（WM_NCPAINT の後）
bool ThemeMenuBarMessage(HWND hwnd, UINT msg, LPARAM lParam); // メニューバーを描いたら true
void ThemeHideMenuLine(HWND hwnd);                      // メニューバーの下に残る白線を消す
LRESULT ThemeCtlColor(UINT msg, HDC hdc); // WM_CTLCOLOR* の応答（ダークの時だけ使う）
LRESULT ThemeGroupHeaderDraw(NMLVCUSTOMDRAW* cd); // 一覧のグループ見出し（ダークの時だけ使う）
