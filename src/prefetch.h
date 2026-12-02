#pragma once
#include "app.h"
#include <memory>
#include <string>

constexpr UINT WM_PREFETCH_DONE = WM_APP + 3;
constexpr UINT WM_PREFETCH_FLUSH = WM_APP + 14; // 取っておいた先読みを GPU へ送る続き

struct PrefetchDoneMsg {
    IWICBitmap* wicBmp;
    std::wstring path;
    unsigned epoch; // 復号を始めた時の CacheEpoch
    std::shared_ptr<void> decoding; // 復号中の印
};

void StorePrefetched(PrefetchDoneMsg* msg); // 受け取ってキャッシュに入れる（UI スレッド）

// 表示するページを最優先にする（UI スレッド）。そのページを読み込んでいる間は、
// 先読みが終わった画像を GPU に送らずに取っておき、表示した後で少しずつ送る
void PrefetchHoldForForeground(int asyncGeneration); // 表示するページの非同期の読み込みを始めた
void PrefetchForegroundDone(int asyncGeneration);    // その結果を受け取った（成否を問わない）
void PrefetchQueueDone(PrefetchDoneMsg* msg);        // WM_PREFETCH_DONE で受け取ったもの
void PrefetchFlushDone();                            // 取っておいたものを、短い時間ずつ送る
void PrefetchPromoteHeld(const std::wstring& path); // 表示するページが取っておいた中にあれば、すぐキャッシュに入れる
void PrefetchShutdown();
void PrefetchStart(int currentIndex, int direction);
void PrefetchIdleStart(int currentIndex, int direction); // アイドル時追加先読み
void PrefetchCancel();
void PrefetchResetSettings(); // 設定変更時に呼ぶ
void PrefetchSetFirstLoad();  // 書庫オープン直後の初回プリフェッチを少量にする
