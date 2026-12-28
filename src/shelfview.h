#pragma once
#include "app.h"

// 本棚画面: ビューアーの場所に絵を並べる。本棚モードでは棚の一覧（各棚の1冊目の表紙）か棚の本の表紙、
// 通常モードではフォルダの中身（ファイル一覧と同じ並び）。絵は見えている分だけ作る
constexpr UINT WM_SHELF_COVER_DONE = WM_APP + 65; // 表紙ができた（wParam = 世代、lParam = ShelfCoverResult*）

void ShelfViewOpen(HWND parent, const std::wstring& categoryId); // categoryId が空なら棚の一覧。配置は LayoutChildren
void ShelfViewOpenFolder(HWND parent, const std::wstring& folder); // 通常モードでフォルダの中身を並べる
void ShelfViewOpenArchive(HWND parent, const std::wstring& archive); // 書庫の中の画像を並べる（ツリーのモードによらず出す）
void ShelfViewOpenStars(HWND parent, int rating); // ★の付いた物を並べる。rating はその段だけ（0 = 未評価、-1 = 段の一覧）（★モードの間だけ出す）
void ShelfViewOpenHistory(HWND parent); // 履歴を新しい順に並べる（履歴モードの間だけ出す）
void ShelfViewRatingsChanged(); // 星が変わった。描き直す（並びは変えない）
bool ShelfViewRatingTarget(std::wstring& path); // 表紙の並び（書庫の中身以外）を出していれば true。path は選んでいる物（無ければ空）
void ShelfViewSyncFolder();
void ShelfViewResort(); // 左のツリーの並び替えが変わった時に呼ぶ（右の並びも合わせる） // ファイル一覧を描き直す時に呼ぶ。フォルダの中身を並べていれば合わせる
void ShelfViewClose(bool relayout = true); // 隠してビューアーに戻す。出ていなければ何もしない
void ShelfViewRefresh();  // 本棚を作り直した後に呼ぶ。中身が変わっていれば並べ直す（見ていた棚が消えれば一覧へ）
void ShelfViewGoUp();     // 棚の中を見ているなら、棚の一覧に戻る
bool ShelfViewReturnToFolder(); // 通常モードでフォルダの画像・動画を見ているなら、そのフォルダの並びに戻って true
bool ShelfViewReturnToShelf(); // 本棚モードで棚の本を開いているなら、その棚の表紙の並びに戻って true
bool ShelfViewIsOpen();
bool ShelfViewIsFolder();   // フォルダの中身を並べているか（書庫の中身も含む）
bool ShelfViewIsArchive();  // 書庫の中身を並べているか
// 右の一覧のサムネイルの大きさを steps 段（正で大きく）変える。screenPt の下のサムネイルが見える所に残る
void ShelfViewZoom(int steps, POINT screenPt);
void ShelfViewContextMenuAt(POINT screenPt); // screenPt の行の右クリックメニュー（マウスジェスチャーで右クリックを受けた時）
int ShelfViewCoverWidth();  // 今のサムネイルの幅（96 DPI で）。一度も並べていなければ 0
std::wstring ShelfViewListPath(); // 中身を並べているフォルダか書庫のパス（並べていなければ空）
// 書庫のページを見ているなら、その書庫の並びに戻って true（すでに並んでいても true）。
// force でなければ「書庫を開いたらサムネイル一覧」が ON の時だけ
bool ShelfViewReturnToArchive(bool force = false);
bool ShelfViewShouldShow(); // 今の配置で出すか（本棚は本棚モード、フォルダは通常モードの時だけ）
// 戻る・進むの記録に入れる本棚画面の場所: "SHELF:"（棚の一覧）か "SHELF:" + 棚の id
bool IsShelfPlace(const std::wstring& place);
bool IsStarsPlace(const std::wstring& place); // ★画面の場所 "STARS:"（段の一覧）・"STARS:5"（その段だけ。0 = 未評価）
int StarsPlaceRating(const std::wstring& place); // 段（0〜5）。段の一覧なら -1
bool IsHistoryPlace(const std::wstring& place); // 履歴画面の場所 "HISTORY:"
std::wstring ShelfViewPlace();                         // 出ている本棚画面の場所（出ていなければ空）
bool ShelfPlaceExists(const std::wstring& place);      // 棚が消えていたら false
std::wstring ShelfPlaceName(const std::wstring& place); // 「本棚」「本棚 > 棚の名前」
std::wstring ShelfViewCategory(); // 棚の中を見ているならその棚の id（棚の一覧や閉じている時は空）
HWND ShelfViewWindow();   // 出ていない時は nullptr のことがある
void ShelfViewOnCoverDone(WPARAM wParam, LPARAM lParam);
bool ShelfViewNotify(LPNMHDR pnm, LRESULT& result); // 本棚画面の通知なら処理して true
bool ShelfViewShutdown(DWORD timeoutMs); // 終了時: 表紙作りの完了を待つ。時間内に終われば true
