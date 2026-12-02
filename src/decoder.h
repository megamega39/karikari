#pragma once
#include "app.h"

HRESULT InitD2D();
HRESULT DecodeImage(const std::wstring& path, ID2D1RenderTarget* rt, ID2D1Bitmap** ppBitmap);
HRESULT DecodeImageFromMemory(const BYTE* data, size_t size, ID2D1RenderTarget* rt, ID2D1Bitmap** ppBitmap);

// プリフェッチ用: WICBitmapまでデコード（スレッドセーフ、WICFactoryはスレッドごとに渡す）
HRESULT DecodeToWicBitmap(const std::wstring& path, IWICImagingFactory* factory, IWICBitmap** ppWicBmp);
// 復号した時の容量の見積もり（元の大きさから）
size_t EstimateDecodedBytes(UINT w, UINT h);
HRESULT DecodeMemoryToWicBitmap(const BYTE* data, size_t size, IWICImagingFactory* factory, IWICBitmap** ppWicBmp);
// デコード時に縮小した画像の、元の大きさ
bool GetOriginalSize(IWICBitmapSource* bmp, UINT& w, UINT& h);
HRESULT WicBitmapToD2D(IWICBitmapSource* wicBmp, ID2D1RenderTarget* rt, ID2D1Bitmap** ppBitmap);
