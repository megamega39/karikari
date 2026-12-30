#pragma once
#include "app.h"

bool IsVideoFile(const std::wstring& path);
bool IsAudioFile(const std::wstring& path);
bool IsMediaFile(const std::wstring& path);

bool MediaInit(HINSTANCE hInst);
// 起動の後、初めて動画を開く時に待たないよう、libmpv を裏で読み込んでおく（ウィンドウ作成後に呼ぶ。数秒後に始める）
constexpr UINT_PTR kMediaPreloadTimer = 9702;
void ScheduleMediaPreload(HWND hwnd);
void OnMediaPreloadTimer(HWND hwnd);
void MediaShutdown();
bool RegisterMediaPlayerClass(HINSTANCE hInst);
HWND CreateMediaPlayer(HWND parent, HINSTANCE hInst);

void MediaPlay(const std::wstring& path);
void MediaStop();
void MediaTogglePlayPause();
void MediaSeek(double seconds);
void MediaSetVolume(double vol);   // 0.0-1.0
void MediaSetSpeed(double speed);  // 0.5-2.0
void MediaCycleRepeat(); // 終わった後の動き: なし → 1 本を繰り返す → 次を続けて再生
double MediaGetPosition();
double MediaGetDuration();
bool MediaIsPlaying();
