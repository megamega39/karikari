#include "image_extra.h"
#include "svg.h"
#include "psd.h"
#include "decode_size.h"
#include "archive.h"
#include "stream_cache.h"
#include <shlwapi.h>
#include <wrl/client.h>
#include <algorithm>

using Microsoft::WRL::ComPtr;

static bool IsPsdPath(const std::wstring& path)
{
    const wchar_t* ext = PathFindExtensionW(path.c_str());
    return ext && (_wcsicmp(ext, L".psd") == 0 || _wcsicmp(ext, L".psb") == 0);
}

static bool IsPsdData(const BYTE* data, size_t size) { return data && size >= 4 && memcmp(data, "8BPS", 4) == 0; }

bool IsExtraImagePath(const std::wstring& path)
{
    const wchar_t* ext = PathFindExtensionW(path.c_str());
    return ext && (_wcsicmp(ext, L".svg") == 0 || IsPsdPath(path));
}

bool IsExtraImageData(const BYTE* data, size_t size) { return IsPsdData(data, size) || IsSvgData(data, size); }

// ファイルを先頭から max バイトまで読む（0 なら全部）
static bool ReadFileBytes(const std::wstring& path, std::vector<BYTE>& out, size_t max)
{
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(hFile, &sz) || sz.QuadPart == 0 || (max == 0 && sz.QuadPart > 2047LL * 1024 * 1024))
    { CloseHandle(hFile); return false; }
    size_t n = (size_t)sz.QuadPart;
    if (max > 0) n = std::min(n, max);
    out.resize(n);
    DWORD read = 0;
    const BOOL ok = ReadFile(hFile, out.data(), (DWORD)n, &read, nullptr);
    CloseHandle(hFile);
    return ok && read == (DWORD)n;
}

bool ReadExtraImageBytes(const std::wstring& path, std::vector<BYTE>& out)
{
    std::wstring arcPath, entryPath;
    if (SplitArchivePath(path, arcPath, entryPath))
    {
        if (auto cached = StreamCacheGet(path)) { out.assign(cached->begin(), cached->end()); return true; }
        return ExtractToMemory(arcPath, entryPath, out);
    }
    return ReadFileBytes(path, out, 0);
}

bool GetExtraImageSize(const BYTE* data, size_t size, UINT& w, UINT& h)
{
    if (IsPsdData(data, size))
    {
        PsdHeader hd;
        if (!ReadPsdHeader(data, size, hd)) return false;
        w = hd.width; h = hd.height;
        return true;
    }
    return GetSvgSize(data, size, w, h);
}

bool GetExtraImageFileSize(const std::wstring& path, UINT& w, UINT& h)
{
    std::vector<BYTE> bytes;
    std::wstring arcPath, entryPath;
    const bool head = IsPsdPath(path) && !SplitArchivePath(path, arcPath, entryPath); // PSD は頭だけでよい
    if (!(head ? ReadFileBytes(path, bytes, 64) : ReadExtraImageBytes(path, bytes))) return false;
    return GetExtraImageSize(bytes.data(), bytes.size(), w, h);
}

// 透明の所を色 (0xRRGGBBAA) で塗る（乗算済み）
static void FillBackground(std::vector<uint8_t>& px, UINT32 bg)
{
    const unsigned r = bg >> 24 & 0xFF, g = bg >> 16 & 0xFF, b = bg >> 8 & 0xFF;
    for (size_t i = 0; i + 3 < px.size(); i += 4)
    {
        const unsigned inv = 255 - px[i + 3];
        px[i] = (uint8_t)(px[i] + b * inv / 255);
        px[i + 1] = (uint8_t)(px[i + 1] + g * inv / 255);
        px[i + 2] = (uint8_t)(px[i + 2] + r * inv / 255);
        px[i + 3] = 255;
    }
}

static HRESULT DecodePsdToWic(const BYTE* data, size_t size, IWICImagingFactory* factory, ExtraPurpose purpose,
                              UINT boxW, UINT boxH, UINT32 bgColor, IWICBitmap** ppBitmap)
{
    PsdImage img;
    if (!ParsePsd(data, size, img)) return E_FAIL;
    if (bgColor != 0 && img.hasAlpha) FillBackground(img.pixels, bgColor);
    const UINT w = img.width, h = img.height;

    UINT dw = w, dh = h;
    if (purpose == ExtraPurpose::View)
    {
        const DecodeDims d = DecodeSize(w, h, boxW, boxH, 8192);
        dw = d.w; dh = d.h;
    }
    else if (purpose == ExtraPurpose::Thumb && boxW > 0 && boxH > 0)
    {
        const double s = std::min(1.0, std::min((double)boxW / w, (double)boxH / h));
        dw = std::max(1u, (UINT)(w * s)); dh = std::max(1u, (UINT)(h * s));
    }

    ComPtr<IWICBitmap> full;
    HRESULT hr = factory->CreateBitmapFromMemory(w, h, GUID_WICPixelFormat32bppPBGRA, w * 4, (UINT)img.pixels.size(),
                                                 img.pixels.data(), full.GetAddressOf());
    if (FAILED(hr)) return hr;
    ComPtr<IWICBitmap> result = full;
    if (dw != w || dh != h)
    {
        img.pixels.clear(); img.pixels.shrink_to_fit();
        ComPtr<IWICBitmapScaler> scaler;
        hr = factory->CreateBitmapScaler(scaler.GetAddressOf());
        if (FAILED(hr)) return hr;
        const double scale = (double)dw / w;
        hr = scaler->Initialize(full.Get(), dw, dh, scale > 0.5 ? WICBitmapInterpolationModeHighQualityCubic : WICBitmapInterpolationModeFant);
        if (FAILED(hr)) return hr;
        result.Reset();
        hr = factory->CreateBitmapFromSource(scaler.Get(), WICBitmapCacheOnLoad, result.GetAddressOf());
        if (FAILED(hr)) return hr;
    }
    hr = result->SetResolution(96.0 * dw / w, 96.0 * dh / h);
    if (FAILED(hr)) return hr;
    *ppBitmap = result.Detach();
    return S_OK;
}

HRESULT DecodeExtraToWic(const BYTE* data, size_t size, IWICImagingFactory* factory, ExtraPurpose purpose,
                         UINT boxW, UINT boxH, UINT32 bgColor, IWICBitmap** ppBitmap)
{
    if (!factory || !ppBitmap || !data || size == 0) return E_INVALIDARG;
    *ppBitmap = nullptr;
    if (purpose == ExtraPurpose::Original) boxW = boxH = 0;
    if (IsPsdData(data, size)) return DecodePsdToWic(data, size, factory, purpose, boxW, boxH, bgColor, ppBitmap);
    if (IsSvgData(data, size)) return RenderSvgToWic(data, size, factory, boxW, boxH, bgColor, ppBitmap);
    return E_FAIL;
}
