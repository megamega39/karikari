#pragma once
#include "stars_format.h"

// ★（星マーク）: 好きなファイルを登録しておく一覧。新しく付けた物が先頭。
// 単位はファイル（画像・動画）。書庫・PDF は書庫まるごと1つ。保存先は stars.json。
// カテゴリーに分けられる（1つのファイルは1つのカテゴリーだけ。空 = 未分類）。空のカテゴリーも消すまで残る

bool StarsToggle(const std::wstring& path); // 付けたら true（未分類に入る）、外したら false。保存もする
bool StarsHas(const std::wstring& path);
void StarsRemove(const std::wstring& path); // 保存もする
void StarsClear();                          // 全部外す。保存もする
void StarsRemoveMany(const std::vector<std::wstring>& paths); // まとめて外す。保存は1回
bool StarsRenamePath(const std::wstring& oldPath, const std::wstring& newPath); // 名前の変更に付いていく。変わったら true（保存もする）
const std::vector<StarEntry>& StarsGetAll(); // ★を付けた順
std::vector<const StarEntry*> StarsInDisplayOrder(); // 出す順（未分類 → カテゴリーの並び順）。左の一覧と右の並びで同じ
void StarsLoad();
void StarsSave();

// カテゴリー（どれも保存もする）
const std::vector<StarCategory>& StarsGetCategories();
std::wstring StarsCategoryOf(const std::wstring& path); // 入っているカテゴリーの id（未分類・★なしは空）
std::wstring StarsCategoryName(const std::wstring& id);
std::wstring StarsAddCategory(const std::wstring& name); // 作った id を返す（空のまま作る）
void StarsRenameCategory(const std::wstring& id, const std::wstring& name);
void StarsRemoveCategory(const std::wstring& id);       // 中身は未分類へ戻す
bool StarsMoveCategory(const std::wstring& id, const std::wstring& beforeId); // beforeId の前へ（空なら最後へ）。順番が変わったら true
void StarsMoveTo(const std::wstring& path, const std::wstring& catId);
