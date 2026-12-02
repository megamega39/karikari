#pragma once
#include <string>
#include <vector>
#include <windows.h>

// PDF を書庫と同じ「本」として扱う（Windows.Data.Pdf で1ページずつ画像に描く）。
// archive.cpp の入口から呼ばれ、呼ぶ側は g_archiveMutex を持っている

enum class PdfStatus { Ok, Encrypted, Failed };

bool IsPdfFile(const std::wstring& path);

// ページごとの仮の名前（0001.bmp …）と、おおよその大きさ
PdfStatus PdfGetPages(const std::wstring& path, std::vector<std::pair<std::wstring, ULONGLONG>>& pages);

// entry（PdfGetPages の名前）のページを描き、BMP のバイト列で返す
PdfStatus PdfRenderPage(const std::wstring& path, const std::wstring& entry, std::vector<BYTE>& out);

// ページ上の範囲（ページ全体を 0〜1 とした割合）
struct PdfRect { float x = 0, y = 0, w = 1, h = 1; };

// ページの region の範囲だけを outW×outH で描く（拡大した時に見えている部分を描き直す）
PdfStatus PdfRenderRegion(const std::wstring& path, const std::wstring& entry, const PdfRect& region,
                          UINT outW, UINT outH, std::vector<BYTE>& out);

// 開いている PDF を閉じる（削除・改名の前、終了時）
void PdfCloseAll();

// このプロセスで PDF を描いたか。描いた後は、終了時に PDF 機能の後片付けで
// 終了コードが 0 にならない（2170）ため、最後の後片付けを飛ばして終える
bool PdfWasRendered();
