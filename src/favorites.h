#pragma once
#include "app.h"

void FavoritesAdd(const std::wstring& path);
void FavoritesRemove(const std::wstring& path);
bool FavoritesContains(const std::wstring& path);
const std::vector<std::wstring>& FavoritesGetAll();
bool FavoritesRename(const std::wstring& oldPath, const std::wstring& newPath); // 変わったら true
void FavoritesLoad();
void FavoritesSave(); // 保存に失敗した変更が残っていれば、もう一度保存する
