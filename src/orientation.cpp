#include "orientation.h"
#include <propvarutil.h>
#include <utility>

using Microsoft::WRL::ComPtr;

UINT ReadOrientation(IWICBitmapFrameDecode* frame)
{
    ComPtr<IWICMetadataQueryReader> meta;
    GUID format = {};
    if (!frame || FAILED(frame->GetMetadataQueryReader(meta.GetAddressOf()))
        || FAILED(meta->GetContainerFormat(&format)))
        return 1;
    if (format != GUID_ContainerFormatJpeg && format != GUID_ContainerFormatTiff
        && format != GUID_ContainerFormatWebp) // PNG の向きは WIC が読めない（Windows 11 で確認）
        return 1;

    PROPVARIANT v;
    PropVariantInit(&v);
    UINT o = 1;
    if (SUCCEEDED(meta->GetMetadataByName(L"System.Photo.Orientation", &v)) && v.vt == VT_UI2
        && v.uiVal >= 1 && v.uiVal <= 8)
        o = v.uiVal;
    PropVariantClear(&v);
    return o;
}

HRESULT GetOrientedSize(IWICBitmapFrameDecode* frame, UINT* w, UINT* h)
{
    const HRESULT hr = frame->GetSize(w, h);
    if (SUCCEEDED(hr) && OrientationSwapsAxes(ReadOrientation(frame))) std::swap(*w, *h);
    return hr;
}

HRESULT ApplyOrientation(IWICBitmapSource* src, UINT orientation, IWICImagingFactory* factory,
                         ComPtr<IWICBitmapSource>& out)
{
    const WICBitmapTransformOptions transform = OrientationTransform(orientation);
    if (transform == WICBitmapTransformRotate0) { out = src; return S_OK; }

    ComPtr<IWICBitmap> bitmap; // デコーダから直接回すと、行ごとに読み直して遅い
    HRESULT hr = factory->CreateBitmapFromSource(src, WICBitmapCacheOnLoad, bitmap.GetAddressOf());
    if (FAILED(hr)) return hr;
    ComPtr<IWICBitmapFlipRotator> rotator;
    hr = factory->CreateBitmapFlipRotator(rotator.GetAddressOf());
    if (FAILED(hr)) return hr;
    hr = rotator->Initialize(bitmap.Get(), transform);
    if (SUCCEEDED(hr)) out = rotator;
    return hr;
}
