#include "svg.h"
#include "svg_utils.h"
#include "archive.h"
#include "stream_cache.h"
#include <lunasvg.h>
#include <shlwapi.h>
#include <wrl/client.h>
#include <mutex>
#include <cstring>
#include <cmath>
#include <string>

using Microsoft::WRL::ComPtr;

// lunasvg（と plutovg の字形の置き場）を同時に使ってよいか分からないので、1 つずつ
static std::mutex g_svgMutex;
static constexpr unsigned kMaxSide = 8192;
static constexpr double kMaxPixels = 32.0e6; // 約128MB

bool IsSvgPath(const std::wstring& path)
{
    const wchar_t* ext = PathFindExtensionW(path.c_str());
    return ext && _wcsicmp(ext, L".svg") == 0;
}

bool IsSvgData(const BYTE* data, size_t size) { return LooksLikeSvg(data, size); }

bool ReadSvgBytes(const std::wstring& path, std::vector<BYTE>& out)
{
    std::wstring arcPath, entryPath;
    if (SplitArchivePath(path, arcPath, entryPath))
    {
        if (auto cached = StreamCacheGet(path)) { out.assign(cached->begin(), cached->end()); return true; }
        return ExtractToMemory(arcPath, entryPath, out);
    }
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(hFile, &sz) || sz.QuadPart == 0 || sz.QuadPart > 256LL * 1024 * 1024) { CloseHandle(hFile); return false; }
    out.resize((size_t)sz.QuadPart);
    DWORD read = 0;
    const BOOL ok = ReadFile(hFile, out.data(), (DWORD)out.size(), &read, nullptr);
    CloseHandle(hFile);
    return ok && read == (DWORD)out.size();
}

// 書体が指定されていない・見つからない時の予備に、日本語も出る書体を登録する（無いと日本語が □ になる）
static void AddFallbackFontOnce()
{
    static bool done = false;
    if (done) return;
    done = true;
    char dir[MAX_PATH] = {};
    if (!GetWindowsDirectoryA(dir, MAX_PATH)) return;
    for (const char* name : { "YuGothM.ttc", "meiryo.ttc", "msgothic.ttc" })
    {
        const std::string file = std::string(dir) + "\\Fonts\\" + name;
        if (GetFileAttributesA(file.c_str()) != INVALID_FILE_ATTRIBUTES &&
            lunasvg_add_font_face_from_file("", false, false, file.c_str()))
            return;
    }
}

static std::unique_ptr<lunasvg::Document> LoadDoc(const BYTE* data, size_t size)
{
    if (!data || size == 0 || !LooksLikeSvg(data, size)) return nullptr;
    AddFallbackFontOnce(); // g_svgMutex の中で呼ばれる
    return lunasvg::Document::loadFromData((const char*)data, size);
}

bool GetSvgSize(const BYTE* data, size_t size, UINT& w, UINT& h)
{
    std::lock_guard<std::mutex> lock(g_svgMutex);
    auto doc = LoadDoc(data, size);
    if (!doc || !(doc->width() > 0) || !(doc->height() > 0)) return false;
    w = (UINT)std::max(1.0f, std::round(doc->width()));
    h = (UINT)std::max(1.0f, std::round(doc->height()));
    return true;
}

bool GetSvgFileSize(const std::wstring& path, UINT& w, UINT& h)
{
    std::vector<BYTE> bytes;
    return ReadSvgBytes(path, bytes) && GetSvgSize(bytes.data(), bytes.size(), w, h);
}

HRESULT RenderSvgToWic(const BYTE* data, size_t size, IWICImagingFactory* factory,
                       UINT boxW, UINT boxH, UINT32 bgColor, IWICBitmap** ppBitmap)
{
    if (!factory || !ppBitmap) return E_INVALIDARG;
    *ppBitmap = nullptr;
    lunasvg::Bitmap bmp;
    double origW = 0, origH = 0;
    {
        std::lock_guard<std::mutex> lock(g_svgMutex);
        auto doc = LoadDoc(data, size);
        if (!doc) return E_FAIL;
        origW = doc->width();
        origH = doc->height();
        SvgDims d = SvgFitSize(origW, origH, boxW, boxH, kMaxSide);
        if (d.w == 0) return E_FAIL;
        const double pixels = (double)d.w * d.h;
        if (pixels > kMaxPixels)
        {
            const double s = std::sqrt(kMaxPixels / pixels);
            d = { std::max(1u, (unsigned)(d.w * s)), std::max(1u, (unsigned)(d.h * s)) };
        }
        bmp = doc->renderToBitmap((int)d.w, (int)d.h, bgColor);
    }
    if (bmp.isNull()) return E_FAIL;

    // lunasvg の絵は ARGB32（乗算済み、ネイティブの並び）＝ メモリ上は B,G,R,A の PBGRA と同じ
    const UINT w = (UINT)bmp.width(), h = (UINT)bmp.height();
    ComPtr<IWICBitmap> wic;
    HRESULT hr = factory->CreateBitmapFromMemory(w, h, GUID_WICPixelFormat32bppPBGRA, (UINT)bmp.stride(),
                                                 (UINT)bmp.stride() * h, bmp.data(), wic.GetAddressOf());
    if (FAILED(hr)) return hr;
    hr = wic->SetResolution(96.0 * w / origW, 96.0 * h / origH);
    if (FAILED(hr)) return hr;
    *ppBitmap = wic.Detach();
    return S_OK;
}
