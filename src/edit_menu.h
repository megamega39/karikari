#pragma once
#include <windows.h>

// 入力欄の右クリックのメニューを、Windows の既定（IME・Unicode 制御文字など）から
// 「元に戻す・切り取り・コピー・貼り付け・削除・すべて選択」だけのものに替える
void AttachEditMenu(HWND hEdit);
