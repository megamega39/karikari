#pragma once
#include "app.h"
#include <functional>

// ツールバーのボタンを選ぶ・並べ替える。設定画面の「編集」から入り、
// 編集中だけ、ドラッグで並べ替え・右クリックで出す・隠す。
// ナビバーとビューアーのツールバーは、どちらも左端と右端に寄せた 2 つの窓の組。並びは組で 1 つで、左右をまたいで動かせる

// 区切り・文字の場所の番号。区切りは作る時に左から kToolbarSepId, +1, ... を付ける
constexpr UINT kToolbarSepId = 9000;
constexpr UINT kToolbarRatingId = 9100; // 5 段階の星
constexpr UINT kToolbarZoomId = 9101;   // 拡大率の数字
constexpr UINT kToolbarPageId = 9102;   // ページ数

enum class ToolbarSet { Nav, Viewer };

void ToolbarCustomAttach(ToolbarSet set, HWND left, HWND right); // ボタンを足し終えた後に呼ぶ
void ToolbarCustomReload();         // 設定の並びを当てる（起動時）
void ToolbarCustomMenu(POINT screenPt, ToolbarSet set); // 編集中の右クリックのメニュー
void ToolbarArrangeBegin();         // 編集を始める
bool ToolbarArranging();            // 編集中
void ToolbarArrangeFollow();        // メインの窓が動いた・大きさが変わった時、編集中の説明の枠を合わせる
void ToolbarArrangeEnd();           // 編集を終える
bool ToolbarArrangeInput(const MSG& msg); // 編集中の Esc で終わる。true なら、その入力はここで使った

bool IsNavBar(HWND hwnd);    // ナビバーの左右どちらか
bool IsViewerBar(HWND hwnd); // ビューアーのツールバーの左右どちらか
void NavBarCheck(UINT cmd, bool checked); // ナビバー（とシンプルモードの小さなツールバー）のボタンの押された見た目

// ページ送りのボタンの働き。設定で左右逆なら、最初と最後・前と次を入れ替える（絵と場所は変えない）。ほかの番号はそのまま
UINT ToolbarCommand(UINT id);
// ボタンの操作の名前と、名前の文のキー。無ければ false
bool ToolbarItemName(UINT id, const wchar_t*& action, const wchar_t*& label);
// 出す・隠すを当てる。extraHidden(id) が true のボタンも隠す（窓が狭い時など。次に変えるまで効く）
void ToolbarApplyVisible(ToolbarSet set, std::function<bool(UINT)> extraHidden);
// その隠し方の時の、左右を足した幅
int ToolbarWidthFor(ToolbarSet set, const std::function<bool(UINT)>& extraHidden);
RECT ToolbarVisibleRect(HWND tb); // 出ているボタンを囲む範囲。無ければ空
