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
void BookshelfAddItem(const std::wstring& categoryId, const std::wstring& name, const std::wstring& path);
void BookshelfRemoveItem(const std::wstring& path);
void BookshelfUpdateItemPath(const std::wstring& oldPath, const std::wstring& newPath);
bool BookshelfContains(const std::wstring& path);
void BookshelfClear(); // 全本棚を削除
const std::vector<BookshelfCategory>& BookshelfGetCategories();
