#pragma once
#include "app.h"
#include "search_logic.h"
#include <string>
#include <vector>

// 深い絞り込み（ナビバーの検索ボタン）の裏の処理。root から下を 1 本のスレッドでたどり、
// 名前に合う物を溜めて notify へ WM_DEEP_SEARCH_RESULTS を送る。終われば WM_DEEP_SEARCH_DONE（lParam = 番号）
constexpr UINT WM_DEEP_SEARCH_RESULTS = WM_APP + 72;
constexpr UINT WM_DEEP_SEARCH_DONE = WM_APP + 73;

struct DeepHit { std::wstring path; SearchKind kind; };

void DeepSearchStart(HWND notify, const std::wstring& root, const std::vector<std::wstring>& terms); // 前の検索は止める
void DeepSearchStop();
bool DeepSearchRunning();
bool DeepSearchFinished(LPARAM serial);   // WM_DEEP_SEARCH_DONE を受けた時。今の検索のものなら終わりにして true
std::vector<DeepHit> DeepSearchTake();    // 溜まった結果を受け取る（今の検索の分だけ）
