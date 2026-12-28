#pragma once
#include "app.h"

struct BookshelfItem {
    std::wstring name;
    std::wstring path;
};

struct BookshelfCategory {
    std::wstring id;
    std::wstring name;
    std::vector<BookshelfItem> items;
    std::wstring source; // 「フォルダを本棚として追加」で作った棚の元のフォルダ（棚を出すたびに中身を合わせる）。無ければ空
};

void BookshelfLoad();
void BookshelfSave(); // 保存に失敗した変更が残っていれば、もう一度保存する
std::wstring BookshelfAddCategory(const std::wstring& name, const std::wstring& source = L""); // 作った棚の id を返す
void BookshelfRemoveCategory(const std::wstring& id);
void BookshelfRenameCategory(const std::wstring& id, const std::wstring& newName);
void BookshelfAddItems(const std::wstring& categoryId, const std::vector<BookshelfItem>& items); // 保存は1回
void BookshelfRemoveItem(const std::wstring& categoryId, const std::wstring& path);
bool BookshelfRenamePath(const std::wstring& oldPath, const std::wstring& newPath); // 変わったら true
std::vector<std::wstring> BookshelfFindShelves(const std::wstring& path); // 入っている棚の id
void BookshelfSetRating(const std::wstring& path, int rating); // 5 段階の星（0 = 外す）。星の棚へ入れる
int BookshelfRatingOf(const std::wstring& path); // 付いていなければ 0
void BookshelfClear(); // 全本棚を削除
const std::vector<BookshelfCategory>& BookshelfGetCategories();

// 元のフォルダのある棚を、裏で元のフォルダを読んで合わせる（本棚のツリーを作る時に呼ぶ）。
// 読み終えると notify へ WM_SHELF_SYNCED（lParam を BookshelfSyncApply に渡す）
constexpr UINT WM_SHELF_SYNCED = WM_APP + 74;
void BookshelfSyncStart(HWND notify);
bool BookshelfSyncApply(LPARAM result); // 棚が変わったら true（保存も済ませる）
void BookshelfSyncHold(bool hold);     // 合わせた結果で描き直す間は、もう一度読みに行かない
