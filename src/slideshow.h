#pragma once
#include <windows.h>

// 自動ページ送り（スライドショー）。ビューアーのツールバーのボタンと操作「slideshow」で始める・止める
constexpr UINT_PTR kSlideshowTimer = 0x5353;

void SlideshowToggle();
void SlideshowStop();
bool SlideshowIsRunning();
void SlideshowOnPageShown();  // ページを替えた時（自動でも手でも）。待ち時間を最初から
void SlideshowTick();         // WM_TIMER（kSlideshowTimer）
void SlideshowShowIntervalMenu(POINT screenPt); // 間隔を選ぶメニュー（ツールバーのボタンの右クリック）
void SlideshowToggleShuffle(); // シャッフル（ランダムに出す）の切り替え。設定に覚える
