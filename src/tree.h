#pragma once
#include "app.h"
#include "archive_utils.h"

void InitFolderTree();
void ExpandTreeNode(HTREEITEM hItem);
// 人が ▶ を押した時。HDD・ネットワーク上なら「読み込み中」の仮の子を出して中身を裏で読み、WM_TREE_LISTED で戻す
constexpr UINT WM_TREE_LISTED = WM_APP + 69;
void ExpandTreeNodeAsync(HTREEITEM hItem);
void OnTreeListed(LPARAM lParam); // WM_TREE_LISTED を受けた時
std::wstring GetTreeItemPath(HTREEITEM hItem);

// ツリーの「ネットワーク」（ドライブの下）。開いた時に NAS・パソコンを裏で探す。
// 見出し・知らせ・追加の行は、パスの代わりに NETWORK_ で始まる印を持つ
inline bool IsNetworkTag(const std::wstring& tag) { return tag.compare(0, 8, L"NETWORK_") == 0; }
void OnNetworkFound(WPARAM partial, LPARAM lParam);       // WM_NETWORK_FOUND を受けた時
void ForgetNetwork();                     // 次に開いた時に探し直す（F5）
bool NetworkAddRowUnderCursor();          // カーソルが「NAS・共有フォルダを追加…」の行にあるか
void AddNetworkServer(HWND hwnd);         // 名前を聞いて足し、開く
void ShowNetworkMenu(HWND hwnd, const std::wstring& path, POINT pt); // 見出し・NAS の右クリック
void SelectTreePath(const std::wstring& path);
// 書庫の中のフォルダと書庫を、その書庫の行の下に出す（書庫を開いた時に読んだ中身から。ツリーのために書庫は開かない）
void TreeSetArchiveRows(const std::wstring& archivePath, const ArchiveTreeRows& rows); // 覚えて、出ている行の ▶ を合わせる
void TreeOpenArchiveRow(const std::wstring& place); // 選んでいる行がその場所なら、下を開いて見せる
// 選んである行 hItem が、今見ている場所を中に持つ書庫・フォルダなら、その場所（閉じて選択が上に移った後の、押し直し用）
std::wstring TreeOuterOfOpenPlace(HTREEITEM hItem);
void RefreshFavoritesInTree();
void SaveTreeCaches(); // アプリ終了時にアイコン/サブフォルダキャッシュを保存
void ShowBookshelfTree();  // 本棚（お気に入り）のみ表示
void ShowHistoryTree();    // 履歴のみ表示
void ShowStarsTree();      // ★のツリー（本棚と同じ形。棚の代わりに星の段）
void ShowNormalTree();    // 通常のフォルダツリーに戻す
void SaveNormalTreeState(); // 通常ツリーの展開状態を保存（モード切替前に呼ぶ）
void RefreshTree();         // ツリーを再構築（展開状態+スクロール位置を保���）
void ForgetDriveNames();    // 覚えたドライブの名前を捨てる（F5。次に作る時に問い合わせ直す）
void RemoveTreeItemByPath(const std::wstring& path); // パス一致するツリーノードを削除
int GetTreeMode();         // 0=通常, 1=本棚, 2=履歴, 3=★
// ツリーを隠して左に一覧（履歴の ListView）を出すモードか（履歴・★）
inline bool IsListTreeMode(int mode) { return mode == 2; }               // 履歴: ツリーの代わりに一覧
inline bool IsShelfTreeMode(int mode) { return mode == 1 || mode == 3; } // 本棚・★: 棚と中身のツリー

// ツリーのフィルター（通常・本棚）。名前に text を含む項目だけ残す。空なら元に戻す
// モードを切り替えると空に戻る
void SetTreeFilter(const std::wstring& text);
bool IsTreeFilterActive();
bool IsFavoritesChild(HTREEITEM hItem); // お気に入り直下の子ノードか判定

// 深い絞り込み（絞り込み欄の横のトグル）。オンの間、絞り込み欄は打つたびには絞らず、Enter で
// 「ツリーで選んでいるフォルダから下」を裏でたどって、ツリーを一致した物だけの形にする（通常モードだけ）
void SetTreeDeepSearch(bool on);   // 切り替えると欄を空にして、絞り込む前のツリーに戻す
bool IsTreeDeepSearch();
void SetTreeDeepScope(const std::wstring& folder); // 次に探す範囲（右クリックの「このフォルダ以下を検索…」）
void StartTreeDeepSearch(const std::wstring& text); // 欄で Enter
void StopTreeDeepSearch();         // 欄で Esc。見つけた分は残す
void OnTreeDeepResults();          // WM_DEEP_SEARCH_RESULTS
void OnTreeDeepDone(LPARAM serial); // WM_DEEP_SEARCH_DONE
std::wstring TreeFilterCue();      // 絞り込み欄の案内（深い絞り込みなら探す範囲も）
void RefreshTreeFilterCue();       // 範囲が変わったかもしれない時（欄に入った時）
void OnTreeSelectionForDeep();     // ツリーで選ぶ行が変わった時（範囲と案内を選んだ行に合わせる）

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
void SelectOpenStarNode(); // ★モードで、開いている物の行を選ぶ（画面は切り替えない。無ければ何もしない）
int TreeStarFolded(); // 終わる時に覚える、★の段の開け閉め（設定 starFolded）
std::wstring ShelfIdOfTreeItem(HTREEITEM hItem);
void SelectBookshelfNode(const std::wstring& tag); // 本棚モードで "BOOKSHELF_ROOT" か "CAT:" + id の行を選ぶ（画面は切り替えない）
