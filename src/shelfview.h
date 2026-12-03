#pragma once
#include "app.h"

// 本棚画面: ビューアーの場所に絵を並べる。本棚モードでは棚の一覧（各棚の1冊目の表紙）か棚の本の表紙、
// 通常モードではフォルダの中身（ファイル一覧と同じ並び）。絵は見えている分だけ作る
constexpr UINT WM_SHELF_COVER_DONE = WM_APP + 65; // 表紙ができた（wParam = 世代、lParam = ShelfCoverResult*）

void ShelfViewOpen(HWND parent, const std::wstring& categoryId); // categoryId が空なら棚の一覧。配置は LayoutChildren
void ShelfViewOpenFolder(HWND parent, const std::wstring& folder); // 通常モードでフォルダの中身を並べる
void ShelfViewSyncFolder();
void ShelfViewResort(); // 左のツリーの並び替えが変わった時に呼ぶ（右の並びも合わせる） // ファイル一覧を描き直す時に呼ぶ。フォルダの中身を並べていれば合わせる
void ShelfViewClose(bool relayout = true); // 隠してビューアーに戻す。出ていなければ何もしない
void ShelfViewRefresh();  // 本棚を作り直した後に呼ぶ。中身が変わっていれば並べ直す（見ていた棚が消えれば一覧へ）
void ShelfViewGoUp();     // 棚の中を見ているなら、棚の一覧に戻る
bool ShelfViewReturnToFolder(); // 通常モードでフォルダの画像・動画を見ているなら、そのフォルダの並びに戻って true
bool ShelfViewReturnToShelf(); // 本棚モードで棚の本を開いているなら、その棚の表紙の並びに戻って true
bool ShelfViewIsOpen();
bool ShelfViewIsFolder();   // フォルダの中身を並べているか
bool ShelfViewShouldShow(); // 今の配置で出すか（本棚は本棚モード、フォルダは通常モードの時だけ）
// 戻る・進むの記録に入れる本棚画面の場所: "SHELF:"（棚の一覧）か "SHELF:" + 棚の id
bool IsShelfPlace(const std::wstring& place);
std::wstring ShelfViewPlace();                         // 出ている本棚画面の場所（出ていなければ空）
bool ShelfPlaceExists(const std::wstring& place);      // 棚が消えていたら false
std::wstring ShelfPlaceName(const std::wstring& place); // 「本棚」「本棚 > 棚の名前」
std::wstring ShelfViewCategory(); // 棚の中を見ているならその棚の id（棚の一覧や閉じている時は空）
HWND ShelfViewWindow();   // 出ていない時は nullptr のことがある
void ShelfViewOnCoverDone(WPARAM wParam, LPARAM lParam);
bool ShelfViewNotify(LPNMHDR pnm, LRESULT& result); // 本棚画面の通知なら処理して true
bool ShelfViewShutdown(DWORD timeoutMs); // 終了時: 表紙作りの完了を待つ。時間内に終われば true
