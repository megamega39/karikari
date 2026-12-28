#pragma once
#include <windows.h>

// 画像の補正の窓。開いたままページをめくれる（モーダルではない）
constexpr UINT WM_CORRECTION_SCOPE = WM_APP + 77; // ビューアーへ: 出ている本が替わった

void ShowCorrectionDialog();
void ToggleCorrectionDialog();
bool IsCorrectionDialogOpen();
void CorrectionDialogSync();                // 値がほかの所で変わった時、出し直す
void CorrectionDialogRebuild();             // 言語・明暗・文字の大きさが変わった時、作り直す
bool CorrectionDialogInput(MSG& msg);       // この窓のキー。true ならここで使った
