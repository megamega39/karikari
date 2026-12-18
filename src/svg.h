#pragma once
// SVG（lunasvg で描いて WIC のビットマップにする）
#include <windows.h>
#include <wincodec.h>
#include <string>
#include <vector>

bool IsSvgPath(const std::wstring& path);
bool IsSvgData(const BYTE* data, size_t size);
// ファイル、または書庫の中（path は 書庫|中のパス）のバイトを読む
bool ReadSvgBytes(const std::wstring& path, std::vector<BYTE>& out);
// SVG の元の大きさ
bool GetSvgSize(const BYTE* data, size_t size, UINT& w, UINT& h);
bool GetSvgFileSize(const std::wstring& path, UINT& w, UINT& h);
// 箱 (boxW, boxH) に収まる大きさで描く（0 なら元の大きさ）。PBGRA。
// DPI は「96×描いた幅÷元の幅」（GetOriginalSize で元の大きさに戻せる）。
// bgColor が 0 でなければ 0xRRGGBBAA の色で塗ってから描く
HRESULT RenderSvgToWic(const BYTE* data, size_t size, IWICImagingFactory* factory,
                       UINT boxW, UINT boxH, UINT32 bgColor, IWICBitmap** ppBitmap);
