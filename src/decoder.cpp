#include "decoder.h"
#include "viewer.h"
#include "decode_size.h"
#include "orientation.h"
#include "image_extra.h"
#include <d2d1_1.h>
#include <d2d1_3.h>
#include <d3d11.h>
#include <dxgi1_2.h>

static std::atomic<UINT> g_maxTexture{ 8192 }; // 先読みのスレッドからも読む

HRESULT InitD2D()
{
    // D2D 1.1 Factory (マルチスレッド対応)
    HRESULT hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_MULTI_THREADED,
                                   g_app.viewer.d2dFactory.GetAddressOf());
    if (FAILED(hr)) return hr;

    // D3D11デバイス作成
    D3D_FEATURE_LEVEL featureLevel;
    hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
                           D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                           nullptr, 0, D3D11_SDK_VERSION,
                           g_app.viewer.d3dDevice.GetAddressOf(),
                           &featureLevel, nullptr);
    if (FAILED(hr)) {
        // ハードウェア失敗時はWARPにフォールバック
        hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr,
                               D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                               nullptr, 0, D3D11_SDK_VERSION,
                               g_app.viewer.d3dDevice.GetAddressOf(),
                               &featureLevel, nullptr);
        if (FAILED(hr)) return hr;
    }

    // DXGI → D2D デバイス → DeviceContext
    ComPtr<IDXGIDevice> dxgiDevice;
    hr = g_app.viewer.d3dDevice.As(&dxgiDevice);
    if (FAILED(hr)) return hr;

    ComPtr<ID2D1Device> d2dDevice;
    hr = g_app.viewer.d2dFactory->CreateDevice(dxgiDevice.Get(), d2dDevice.GetAddressOf());
    if (FAILED(hr)) return hr;

    hr = d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE,
                                        g_app.viewer.deviceContext.GetAddressOf());
    if (FAILED(hr)) return hr;

    g_maxTexture = g_app.viewer.deviceContext->GetMaximumBitmapSize();

    // WIC Factory
    hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                          IID_PPV_ARGS(g_app.viewer.wicFactory.GetAddressOf()));
    return hr;
}

// 縮小・向き・画素形式をまとめて適用する。origW/H には、向きを反映した元の大きさが入る
// fit: 画面に出る大きさで読む（縦横で大きい方の比。元より大きくはしない）。表示を速く出すため
static HRESULT PrepareFrame(IWICBitmapFrameDecode* frame, IWICImagingFactory* factory, UINT viewW, UINT viewH,
                            ComPtr<IWICBitmapSource>& out, UINT& origW, UINT& origH, bool fit = false)
{
    UINT imgW = 0, imgH = 0;
    HRESULT hr = frame->GetSize(&imgW, &imgH);
    if (FAILED(hr)) return hr;
    if (imgW == 0 || imgH == 0) return E_FAIL;

    const UINT orientation = ReadOrientation(frame);
    const bool swapped = OrientationSwapsAxes(orientation);
    origW = swapped ? imgH : imgW;
    origH = swapped ? imgW : imgH;

    ComPtr<IWICBitmapSource> source = frame;
    const DecodeDims dst = fit ? FitDecodeSize(imgW, imgH, swapped ? viewH : viewW, swapped ? viewW : viewH, g_maxTexture.load())
                               : DecodeSize(imgW, imgH, swapped ? viewH : viewW, swapped ? viewW : viewH, g_maxTexture.load());
    if (dst.w != imgW || dst.h != imgH)
    {
        const double scale = (double)dst.w / imgW;
        const WICBitmapInterpolationMode mode = scale > 0.75 ? WICBitmapInterpolationModeHighQualityCubic
                                              : scale > 0.3  ? WICBitmapInterpolationModeLinear
                                                             : WICBitmapInterpolationModeFant;
        ComPtr<IWICBitmapScaler> scaler; // JPEG は、デコーダの縮小機能（1/2, 1/4, 1/8）が内部で使われる
        hr = factory->CreateBitmapScaler(scaler.GetAddressOf());
        if (FAILED(hr)) return hr;
        hr = scaler->Initialize(frame, dst.w, dst.h, mode);
        if (FAILED(hr)) return hr;
        source = scaler;
    }

    ComPtr<IWICFormatConverter> converter;
    hr = factory->CreateFormatConverter(converter.GetAddressOf());
    if (FAILED(hr)) return hr;
    hr = converter->Initialize(source.Get(), GUID_WICPixelFormat32bppPBGRA,
                               WICBitmapDitherTypeNone, nullptr, 0.0,
                               WICBitmapPaletteTypeCustom);
    if (FAILED(hr)) return hr;
    return ApplyOrientation(converter.Get(), orientation, factory, out);
}

// 元の大きさは DPI に持たせる（GetSize() が元の大きさを返す）。キャッシュや先読みに別の値を渡さずに済む
static HRESULT CreateD2DBitmap(IWICBitmapSource* source, ID2D1RenderTarget* rt, double dpiX, double dpiY,
                               ID2D1Bitmap** ppBitmap)
{
    const D2D1_BITMAP_PROPERTIES props = D2D1::BitmapProperties(
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), (float)dpiX, (float)dpiY);
    return rt->CreateBitmapFromWicBitmap(source, &props, ppBitmap);
}

static HRESULT DecodeFrameToD2D(IWICBitmapFrameDecode* frame, ID2D1RenderTarget* rt,
                                IWICImagingFactory* factory, ID2D1Bitmap** ppBitmap)
{
    const auto rtSize = rt->GetSize(); // DIP単位 — viewerのCalcBaseScaleと同じ座標系
    ComPtr<IWICBitmapSource> source;
    UINT origW = 0, origH = 0, w = 0, h = 0;
    HRESULT hr = PrepareFrame(frame, factory, (UINT)rtSize.width, (UINT)rtSize.height, source, origW, origH);
    if (FAILED(hr)) return hr;
    hr = source->GetSize(&w, &h);
    if (FAILED(hr)) return hr;
    return CreateD2DBitmap(source.Get(), rt, 96.0 * w / origW, 96.0 * h / origH, ppBitmap);
}

// 共通: デコーダからフレーム0を取得
static HRESULT LoadFirstFrame(const std::wstring& path, IWICImagingFactory* factory,
                              IWICBitmapFrameDecode** ppFrame)
{
    ComPtr<IWICBitmapDecoder> decoder;
    HRESULT hr = factory->CreateDecoderFromFilename(
        path.c_str(), nullptr, GENERIC_READ,
        WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf());
    if (FAILED(hr)) return hr;
    return decoder->GetFrame(0, ppFrame);
}

// SVG・PSD（WIC で読めない画像）。箱は画面の大きさ
static HRESULT DecodeExtraToD2D(const BYTE* data, size_t size, ID2D1RenderTarget* rt, ID2D1Bitmap** ppBitmap)
{
    const auto rtSize = rt->GetSize();
    ComPtr<IWICBitmap> wic;
    HRESULT hr = DecodeExtraToWic(data, size, g_app.viewer.wicFactory.Get(), ExtraPurpose::View, (UINT)rtSize.width, (UINT)rtSize.height, 0, wic.GetAddressOf());
    if (FAILED(hr)) return hr;
    return WicBitmapToD2D(wic.Get(), rt, ppBitmap);
}

HRESULT DecodeImage(const std::wstring& path, ID2D1RenderTarget* rt, ID2D1Bitmap** ppBitmap)
{
    if (!g_app.viewer.wicFactory || !rt) return E_FAIL;
    if (IsExtraImagePath(path))
    {
        std::vector<BYTE> bytes;
        if (!ReadExtraImageBytes(path, bytes)) return E_FAIL;
        return DecodeExtraToD2D(bytes.data(), bytes.size(), rt, ppBitmap);
    }

    ComPtr<IWICBitmapFrameDecode> frame;
    HRESULT hr = LoadFirstFrame(path, g_app.viewer.wicFactory.Get(), frame.GetAddressOf());
    if (FAILED(hr)) return hr;

    return DecodeFrameToD2D(frame.Get(), rt, g_app.viewer.wicFactory.Get(), ppBitmap);
}

HRESULT DecodeImageFromMemory(const BYTE* data, size_t size, ID2D1RenderTarget* rt, ID2D1Bitmap** ppBitmap)
{
    if (!g_app.viewer.wicFactory || !rt || !data || size == 0) return E_FAIL;
    if (size > MAXDWORD) return E_INVALIDARG; // 4GB超のデータはWICストリーム非対応
    if (IsExtraImageData(data, size)) return DecodeExtraToD2D(data, size, rt, ppBitmap);

    ComPtr<IWICStream> stream;
    HRESULT hr = g_app.viewer.wicFactory->CreateStream(stream.GetAddressOf());
    if (FAILED(hr)) return hr;

    hr = stream->InitializeFromMemory(const_cast<BYTE*>(data), (DWORD)size);
    if (FAILED(hr)) return hr;

    // マジックバイトでフォーマット判定 → コーデック検索スキップ
    const GUID* vendorGuid = nullptr;
    if (size >= 2)
    {
        if (data[0] == 0xFF && data[1] == 0xD8)
            vendorGuid = &GUID_ContainerFormatJpeg;
        else if (data[0] == 0x89 && data[1] == 0x50)
            vendorGuid = &GUID_ContainerFormatPng;
        else if (size >= 12 && data[0] == 'R' && data[1] == 'I' && data[2] == 'F' && data[3] == 'F'
                 && data[8] == 'W' && data[9] == 'E' && data[10] == 'B' && data[11] == 'P')
            vendorGuid = &GUID_ContainerFormatWebp;
    }

    ComPtr<IWICBitmapDecoder> decoder;
    hr = g_app.viewer.wicFactory->CreateDecoderFromStream(
        stream.Get(), vendorGuid, WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf());
    if (FAILED(hr)) return hr;

    ComPtr<IWICBitmapFrameDecode> frame;
    hr = decoder->GetFrame(0, frame.GetAddressOf());
    if (FAILED(hr)) return hr;

    hr = DecodeFrameToD2D(frame.Get(), rt, g_app.viewer.wicFactory.Get(), ppBitmap);
    return hr;
}

// === プリフェッチ用: WICBitmapまでデコード（スレッドセーフ） ===

static HRESULT DecodeFrameToWicBitmap(IWICBitmapFrameDecode* frame, IWICImagingFactory* factory, IWICBitmap** ppWicBmp,
                                      bool fit = false)
{
    // cachedViewW/Hはピクセル単位（window.cppで設定）、そのまま使用
    ComPtr<IWICBitmapSource> source;
    UINT origW = 0, origH = 0, w = 0, h = 0;
    HRESULT hr = PrepareFrame(frame, factory, g_app.viewer.cachedViewW.load(std::memory_order_relaxed),
                              g_app.viewer.cachedViewH.load(std::memory_order_relaxed), source, origW, origH, fit);
    if (FAILED(hr)) return hr;
    ComPtr<IWICBitmap> bitmap;
    hr = factory->CreateBitmapFromSource(source.Get(), WICBitmapCacheOnLoad, bitmap.GetAddressOf());
    if (FAILED(hr)) return hr;
    hr = bitmap->GetSize(&w, &h);
    if (FAILED(hr)) return hr;
    hr = bitmap->SetResolution(96.0 * w / origW, 96.0 * h / origH);
    if (FAILED(hr)) return hr;
    *ppWicBmp = bitmap.Detach();
    return S_OK;
}

size_t EstimateDecodedBytes(UINT w, UINT h)
{
    const DecodeDims d = DecodeSize(w, h, g_app.viewer.cachedViewW.load(std::memory_order_relaxed),
                                    g_app.viewer.cachedViewH.load(std::memory_order_relaxed), g_maxTexture.load());
    return (size_t)d.w * d.h * 4;
}

bool GetOriginalSize(IWICBitmapSource* bmp, UINT& w, UINT& h)
{
    double dpiX = 0, dpiY = 0;
    if (!bmp || FAILED(bmp->GetSize(&w, &h)) || FAILED(bmp->GetResolution(&dpiX, &dpiY)) || w == 0 || h == 0) return false;
    if (dpiX > 0 && dpiY > 0)
    {
        w = (UINT)std::lround(w * 96.0 / dpiX);
        h = (UINT)std::lround(h * 96.0 / dpiY);
    }
    return true;
}

// 速く読むか: JPEG（縮めて読むと速い）で、画面の大きさが普段の細かさより十分小さい時
static bool ShouldFitDecode(IWICBitmapDecoder* decoder, IWICBitmapFrameDecode* frame)
{
    GUID fmt = {};
    if (!decoder || FAILED(decoder->GetContainerFormat(&fmt)) || fmt != GUID_ContainerFormatJpeg) return false;
    UINT w = 0, h = 0;
    if (FAILED(frame->GetSize(&w, &h)) || w == 0 || h == 0) return false;
    const UINT vw = g_app.viewer.cachedViewW.load(std::memory_order_relaxed), vh = g_app.viewer.cachedViewH.load(std::memory_order_relaxed);
    if (vw == 0 || vh == 0) return false;
    // 向きで縦横が入れ替わっても、比べる値の大小は変わらないので、そのまま比べる
    const DecodeDims normal = DecodeSize(w, h, vw, vh, g_maxTexture.load());
    const DecodeDims fit = FitDecodeSize(w, h, vw, vh, g_maxTexture.load());
    return fit.w * 4 < normal.w * 3; // 4分の3未満
}

HRESULT DecodeToWicBitmap(const std::wstring& path, IWICImagingFactory* factory, IWICBitmap** ppWicBmp, bool* reduced)
{
    if (reduced) *reduced = false;
    if (!factory) return E_FAIL;
    if (IsExtraImagePath(path))
    {
        std::vector<BYTE> bytes;
        if (!ReadExtraImageBytes(path, bytes)) return E_FAIL;
        return DecodeExtraToWic(bytes.data(), bytes.size(), factory, ExtraPurpose::View, g_app.viewer.cachedViewW.load(std::memory_order_relaxed),
                              g_app.viewer.cachedViewH.load(std::memory_order_relaxed), 0, ppWicBmp);
    }

    ComPtr<IWICBitmapDecoder> decoder;
    HRESULT hr = factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                                                    WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf());
    if (FAILED(hr)) return hr;
    ComPtr<IWICBitmapFrameDecode> frame;
    hr = decoder->GetFrame(0, frame.GetAddressOf());
    if (FAILED(hr)) return hr;

    const bool fit = reduced && ShouldFitDecode(decoder.Get(), frame.Get());
    hr = DecodeFrameToWicBitmap(frame.Get(), factory, ppWicBmp, fit);
    if (SUCCEEDED(hr) && reduced) *reduced = fit;
    return hr;
}

HRESULT DecodeMemoryToWicBitmap(const BYTE* data, size_t size, IWICImagingFactory* factory, IWICBitmap** ppWicBmp, bool* reduced)
{
    if (reduced) *reduced = false;
    if (!factory || !data || size == 0) return E_FAIL;
    if (size > MAXDWORD) return E_INVALIDARG;
    if (IsExtraImageData(data, size))
        return DecodeExtraToWic(data, size, factory, ExtraPurpose::View, g_app.viewer.cachedViewW.load(std::memory_order_relaxed),
                              g_app.viewer.cachedViewH.load(std::memory_order_relaxed), 0, ppWicBmp);

    ComPtr<IWICStream> stream;
    HRESULT hr = factory->CreateStream(stream.GetAddressOf());
    if (FAILED(hr)) return hr;

    hr = stream->InitializeFromMemory(const_cast<BYTE*>(data), (DWORD)size);
    if (FAILED(hr)) return hr;

    // マジックバイトでフォーマット判定 → コーデック検索スキップ
    const GUID* vendorGuid = nullptr;
    if (size >= 2)
    {
        if (data[0] == 0xFF && data[1] == 0xD8)
            vendorGuid = &GUID_ContainerFormatJpeg;
        else if (data[0] == 0x89 && data[1] == 0x50)
            vendorGuid = &GUID_ContainerFormatPng;
        else if (size >= 12 && data[0] == 'R' && data[1] == 'I' && data[2] == 'F' && data[3] == 'F'
                 && data[8] == 'W' && data[9] == 'E' && data[10] == 'B' && data[11] == 'P')
            vendorGuid = &GUID_ContainerFormatWebp;
    }

    ComPtr<IWICBitmapDecoder> decoder;
    hr = factory->CreateDecoderFromStream(
        stream.Get(), vendorGuid, WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf());
    if (FAILED(hr)) return hr;

    ComPtr<IWICBitmapFrameDecode> frame;
    hr = decoder->GetFrame(0, frame.GetAddressOf());
    if (FAILED(hr)) return hr;

    const bool fit = reduced && ShouldFitDecode(decoder.Get(), frame.Get());
    hr = DecodeFrameToWicBitmap(frame.Get(), factory, ppWicBmp, fit);
    if (SUCCEEDED(hr) && reduced) *reduced = fit;
    return hr;
}

HRESULT WicBitmapToD2D(IWICBitmapSource* wicBmp, ID2D1RenderTarget* rt, ID2D1Bitmap** ppBitmap)
{
    if (!wicBmp || !rt) return E_FAIL;
    double dpiX = 96.0, dpiY = 96.0;
    wicBmp->GetResolution(&dpiX, &dpiY);
    return CreateD2DBitmap(wicBmp, rt, dpiX, dpiY, ppBitmap);
}
