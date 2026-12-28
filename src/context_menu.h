#pragma once
#include "app.h"
#include <string>

// コンテキストメニューコマンドID
enum ContextCmd {
    CTX_OPEN_EXPLORER = 1000, CTX_COPY_PATH, CTX_COPY_PARENT_PATH, CTX_COPY_IMAGE, CTX_FULLSCREEN,
    CTX_OPEN_ASSOC, CTX_PROPERTIES,
    CTX_ADD_FAV, CTX_REMOVE_FAV, CTX_REMOVE_SHELF, CTX_SHELF_AS_CAT, CTX_RENAME, CTX_DELETE,
    CTX_REMOVE_HISTORY, CTX_REMOVE_STAR,
    CTX_STAR_CAT_NEW, CTX_STAR_CAT_RENAME, CTX_STAR_CAT_DELETE, // ★のカテゴリー
    CTX_REMOVE_MISSING_STARS, // 見つからない★をまとめて外す
    CTX_SEARCH_HERE,          // このフォルダ以下を深い絞り込みで探す
    CTX_RATE_BASE = 1150,     // 星を外す（+0）・★1〜5（+1〜+5）
    CTX_SHELF_NEW = 1199,
    CTX_SHELF_BASE = 20000,        // 追加する棚（20000 個まで）
    CTX_SHELF_REMOVE_BASE = 40000, // 解除する棚
    CTX_STAR_CAT_BASE = 60000      // ★を移すカテゴリー（+0 = 未分類、+1〜 = カテゴリーの並びの番号 + 1）
};

// shelfId: 本棚の中で押したときの棚。fromHistory: 履歴の一覧で押した時（先頭に「履歴から削除」を出す）
void ShowFileContextMenu(HWND hwnd, const std::wstring& path, POINT pt, const std::wstring& shelfId = L"", bool fromHistory = false);
// ★の一覧の見出し・空きを右クリックした時（新しいカテゴリー。catId があれば名前の変更・削除も）
void ShowStarCategoryMenu(HWND hwnd, const std::wstring& catId, POINT pt);
void ShowInExplorer(const std::wstring& path);
void ShowContextMenu(HWND hwnd, int x, int y, bool isViewer);
void CopyToClipboard(HWND hwnd, const std::wstring& text);
void CopyImageToClipboard(HWND hwnd);
void DeleteFileWithUI(HWND hwnd, const std::wstring& path); // 確認してからごみ箱へ
bool ShowInputDialog(HWND hwndParent, const wchar_t* title, const wchar_t* prompt,
                     wchar_t* buf, int bufSize, const wchar_t* defaultText = L"");
