#pragma once
#include "app.h"
#include "correction_store.h"

// 画像の補正。今の値を持ち、GPU（Direct2D のエフェクト）でビューアーの絵にかける。UI スレッドだけ。
// 効かせる範囲は 2 つ: 全部の本に共通か、「この本だけの設定」がある本ではその本の値（オン・オフも別）

void CorrectionLoad();
void CorrectionFlush();                 // 変わっていれば保存する
bool CorrectionRenamePath(const std::wstring& oldPath, const std::wstring& newPath);

// 今見ている本（または共通）の設定
std::wstring CorrectionBookKey();       // 今見ている本（書庫・PDF か、画像のあるフォルダ）。無ければ空
const CorrectionState& CorrectionCurrent();
void CorrectionSet(const CorrectionState& state);
bool CorrectionHasOwn();                // この本だけの設定があるか
void CorrectionSetOwn(bool own);        // 作る（今の値を写す）・消す
void CorrectionToggle();                // オン・オフ。何も設定していなければ窓を開く

const std::vector<CorrectionPreset>& CorrectionPresets();
void CorrectionSavePreset(const std::wstring& name, const CorrectionParams& params); // 同じ名前なら上書き
void CorrectionDeletePreset(const std::wstring& name);

void CorrectionPeekOriginal(bool on);   // 押している間、元の絵を見せる
void CorrectionWantStats(bool on);      // 分布のグラフのため、補正に要らなくてもページを調べる
const PageStats* CorrectionPageStats(int& version); // 今のページ（見開きなら先のページ）を調べた物。無ければ nullptr

// 描画（viewer.cpp から）。Prepare は BeginDraw の前。Begin が true なら、ページは別の面に描かれるので End で画面へ出す
struct CorrectionPage { ID2D1Bitmap* base; D2D1_RECT_F rect; };
bool CorrectionPrepare(ID2D1DeviceContext* dc);
bool CorrectionBegin(ID2D1DeviceContext* dc);
void CorrectionEnd(ID2D1DeviceContext* dc, const CorrectionPage* pages, int count);
void CorrectionDrawFailed();            // 補正のせいで描けなかった。以後は補正なしで出す
void CorrectionDeviceLost();
