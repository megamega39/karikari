#pragma once
#include "app.h"

// 画像を AI で高画質にする（設定 aiUpscale）。処理は karikari_ai.dll（waifu2x + ncnn、GPU。ai/ に元がある）。
// 普段の絵をすぐ出し、裏で 1 枚ずつ縦横 2 倍の絵を作って、できたら上に重ねる。画面で拡大される絵だけ。
// 元のファイルは変えない。オンにするまで DLL は読み込まない。UI スレッドだけが呼ぶ

constexpr UINT WM_UPSCALE_DONE = WM_APP + 78; // ビューアーへ
constexpr UINT_PTR kUpscaleTimerId = 45;      // ページが落ち着いたら始める
constexpr UINT_PTR kUpscaleIdleTimerId = 46;  // オフにしてしばらくしたら GPU のメモリを返す

struct UpscalePage { ID2D1Bitmap* base; float scale; }; // scale = 元の 1 画素が画面の何画素か

ID2D1Bitmap* UpscaleFind(ID2D1Bitmap* base, float scale); // 重ねる絵。まだ無い・要らないなら nullptr
void UpscaleAfterPaint(HWND viewer, const UpscalePage* pages, int count);
bool UpscaleOnTimer(HWND viewer, WPARAM id);
void UpscaleOnDone(HWND viewer, LPARAM lParam);
void UpscaleSettingChanged();
void UpscaleToggle();                 // 設定を切り替えて保存する
void UpscaleMediaOpened();            // 動画・音声を開いた時（isMediaMode を立てた後）。途中の処理をやめ、しばらくしたらメモリを返す
void UpscaleDeviceLost();             // 作った絵を捨てる
void UpscaleShutdown();               // 実行中の処理が終わった後に呼ぶ
