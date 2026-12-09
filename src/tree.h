#pragma once
#include "app.h"

void InitFolderTree();
void ExpandTreeNode(HTREEITEM hItem);
// 人が ▶ を押した時。HDD・ネットワーク上なら「読み込み中」の仮の子を出して中身を裏で読み、WM_TREE_LISTED で戻す
constexpr UINT WM_TREE_LISTED = WM_APP + 69;
void ExpandTreeNodeAsync(HTREEITEM hItem);
void OnTreeListed(LPARAM lParam); // WM_TREE_LISTED を受けた時
std::wstring GetTreeItemPath(HTREEITEM hItem);
void SelectTreePath(const std::wstring& path);
void RefreshFavoritesInTree();
void SaveTreeCaches(); // アプリ終了時にアイコン/サブフォルダキャッシュを保存
void ShowBookshelfTree();  // 本棚（お気に入り）のみ表示
void ShowHistoryTree();    // 履歴のみ表示
void ShowStarsTree();      // ★の一覧のみ表示（履歴と同じ左の一覧を使う）
void ShowNormalTree();    // 通常のフォルダツリーに戻す
void SaveNormalTreeState(); // 通常ツリーの展開状態を保存（モード切替前に呼ぶ）
void RefreshTree();         // ツリーを再構築（展開状態+スクロール位置を保���）
void ForgetDriveNames();    // 覚えたドライブの名前を捨てる（F5。次に作る時に問い合わせ直す）
void RemoveTreeItemByPath(const std::wstring& path); // パス一致するツリーノードを削除
int GetTreeMode();         // 0=通常, 1=本棚, 2=履歴, 3=★
// ツリーを隠して左に一覧（履歴の ListView）を出すモードか（履歴・★）
inline bool IsListTreeMode(int mode) { return mode == 2 || mode == 3; }

// ツリーのフィルター（通常・本棚）。名前に text を含む項目だけ残す。空なら元に戻す
// モードを切り替えると空に戻る
void SetTreeFilter(const std::wstring& text);
bool IsTreeFilterActive();
bool IsFavoritesChild(HTREEITEM hItem); // お気に入り直下の子ノードか判定

// ツリーソート
enum TreeSortMode { SortByName, SortByDate, SortBySize, SortByType };
void SetTreeSortMode(TreeSortMode mode, bool descending);
TreeSortMode GetTreeSortMode();
bool GetTreeSortDescending();

// ツリーと同じ並び順で並べるための比べ方（右の画面もツリーに合わせる）
struct TreeSortItem {
    std::wstring name;
    std::wstring path;
    bool isDir;
    FILETIME lastWrite;
    ULONGLONG size;
};
TreeSortItem MakeTreeSortItem(const std::wstring& name, const std::wstring& path); // 日時・大きさを調べる
bool TreeSortLess(const TreeSortItem& a, const TreeSortItem& b);      // フォルダの中身
bool TreeShelfItemLess(const TreeSortItem& a, const TreeSortItem& b); // 棚の中の本
void UpdateTreePathInfo(const std::vector<std::wstring>& paths);
void ReloadBookshelfTree();
std::wstring ShelfIdOfTreeItem(HTREEITEM hItem);
void SelectBookshelfNode(const std::wstring& tag); // 本棚モードで "BOOKSHELF_ROOT" か "CAT:" + id の行を選ぶ（画面は切り替えない）
