#pragma once
#include "rating_logic.h"

// 星を付ける（今と同じ数なら外す。0 も外す）。本棚・表紙の並び・ツールバーの星を合わせる
void RatePath(const std::wstring& path, int rating);
void RatingSettingChanged(); // 設定で星をオン・オフした後に、表紙の印とツールバーを合わせる
int RatingShownOf(const std::wstring& path); // 印に出す星の数。設定でオフなら 0
void RateCurrent(int rating); // キーで付ける時。表紙の並びを出していれば、選んでいる物。ほかは見ている物

// ビューアーのツールバーの星。乗せた所まで光り、クリックで付く
constexpr int kRatingBarWidth = 98;
HWND CreateRatingBar(HWND parent, HINSTANCE hInst);
void UpdateRatingBar(); // 見ている物の星に合わせる
