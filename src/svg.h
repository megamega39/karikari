#pragma once
// SVG（lunasvg で描いて WIC のビットマップにする）。入口は image_extra.h
#include <windows.h>
#include <wincodec.h>

bool IsSvgData(const BYTE* data, size_t size);
// SVG の元の大きさ
bool GetSvgSize(const BYTE* data, size_t size, UINT& w, UINT& h);
// 箱 (boxW, boxH) に収まる大きさで描く（0 なら元の大きさ）。PBGRA。
// DPI は「96×描いた幅÷元の幅」。bgColor が 0 でなければ 0xRRGGBBAA の色で塗ってから描く
HRESULT RenderSvgToWic(const BYTE* data, size_t size, IWICImagingFactory* factory,
                       UINT boxW, UINT boxH, UINT32 bgColor, IWICBitmap** ppBitmap);
