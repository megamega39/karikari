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
};

void BookshelfLoad();
void BookshelfSave(); // 保存に失敗した変更が残っていれば、もう一度保存する
std::wstring BookshelfAddCategory(const std::wstring& name); // 作った棚の id を返す
void BookshelfRemoveCategory(const std::wstring& id);
void BookshelfRenameCategory(const std::wstring& id, const std::wstring& newName);
void BookshelfAddItems(const std::wstring& categoryId, const std::vector<BookshelfItem>& items); // 保存は1回
void BookshelfRemoveItem(const std::wstring& categoryId, const std::wstring& path);
bool BookshelfRenamePath(const std::wstring& oldPath, const std::wstring& newPath); // 変わったら true
std::vector<std::wstring> BookshelfFindShelves(const std::wstring& path); // 入っている棚の id
void BookshelfClear(); // 全本棚を削除
const std::vector<BookshelfCategory>& BookshelfGetCategories();
