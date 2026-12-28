#pragma once
#include "stars_format.h"
#include "bookshelf.h"

// 星の付いた物の一覧。新しく付けた物が先頭。星は 1〜5 で、前の版の★（1 種類だけ）は 0（未評価）として残す。
// 単位はファイル（画像・動画）。書庫・PDF は書庫まるごと1つ。保存先は stars.json

bool StarsHas(const std::wstring& path);     // 未評価の物も含む
int StarsRatingOf(const std::wstring& path); // 1〜5。未評価・付いていなければ 0
void StarsSetRating(const std::wstring& path, int rating); // 無ければ足す。0 なら未評価にする。保存もする
void StarsRemove(const std::wstring& path); // 保存もする
void StarsClear();                          // 全部外す。保存もする
void StarsRemoveMany(const std::vector<std::wstring>& paths); // まとめて外す。保存は1回
bool StarsRenamePath(const std::wstring& oldPath, const std::wstring& newPath); // 名前の変更に付いていく。変わったら true（保存もする）
const std::vector<StarEntry>& StarsGetAll(); // ★を付けた順
std::vector<const StarEntry*> StarsInDisplayOrder(int only = -1); // 出す順（★5 → ★1 → 未評価、中は付けた順）
std::vector<BookshelfCategory> StarsAsShelves(); // ★5 → ★1 → 未評価を棚の形で（空の段も。未評価は中身がある時だけ）
void StarsLoad();
void StarsSave();
void StarsMigrate(); // 起動時、本棚を読んだ後に。前の版のカテゴリーを本棚の棚へ移し、試作の版の本棚の星の棚をここへ移す
