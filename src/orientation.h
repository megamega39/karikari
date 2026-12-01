#pragma once
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

// EXIF の向き（1〜8、1 = そのまま）

inline bool OrientationSwapsAxes(UINT o) { return o >= 5 && o <= 8; }

inline WICBitmapTransformOptions OrientationTransform(UINT o)
{
    switch (o)
    {
    case 2: return WICBitmapTransformFlipHorizontal;
    case 3: return WICBitmapTransformRotate180;
    case 4: return WICBitmapTransformFlipVertical;
    case 5: return (WICBitmapTransformOptions)(WICBitmapTransformRotate270 | WICBitmapTransformFlipHorizontal);
    case 6: return WICBitmapTransformRotate90;
    case 7: return (WICBitmapTransformOptions)(WICBitmapTransformRotate90 | WICBitmapTransformFlipHorizontal);
    case 8: return WICBitmapTransformRotate270;
    default: return WICBitmapTransformRotate0;
    }
}

// 画像に記録された向き（JPEG・TIFF・WebP）。AVIF/HEIC はデコーダが回すので 1 を返す
UINT ReadOrientation(IWICBitmapFrameDecode* frame);

// 向きを反映した大きさ
HRESULT GetOrientedSize(IWICBitmapFrameDecode* frame, UINT* w, UINT* h);

// src を向きに合わせて回す。回さないなら src をそのまま返す。
// 回すときは src をいったん実体化するので、縮小してから呼ぶ
HRESULT ApplyOrientation(IWICBitmapSource* src, UINT orientation, IWICImagingFactory* factory,
                         Microsoft::WRL::ComPtr<IWICBitmapSource>& out);
