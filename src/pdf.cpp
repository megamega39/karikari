#include "pdf.h"
#include <shcore.h>
#include <shlwapi.h>
#include <mutex>
#include <atomic>
#include <thread>
#include <functional>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Data.Pdf.h>

namespace wf = winrt::Windows::Foundation;
namespace wss = winrt::Windows::Storage::Streams;
namespace wdp = winrt::Windows::Data::Pdf;

// 開いている PDF（1つだけ覚える）。更新日時と大きさが変われば開き直す
struct OpenPdf {
    std::wstring path;
    FILETIME time = {};
    ULONGLONG size = 0;
    wdp::PdfDocument doc{ nullptr };
};
static std::mutex g_pdfMutex;
static OpenPdf g_pdf;
static std::atomic<bool> g_rendered{ false };

bool PdfWasRendered() { return g_rendered.load(); }

bool IsPdfFile(const std::wstring& path)
{
    const wchar_t* ext = PathFindExtensionW(path.c_str());
    return ext && _wcsicmp(ext, L".pdf") == 0;
}

// STA のスレッドでは WinRT の完了を待てないので、別のスレッド（MTA）で実行して待つ
static void RunInMta(const std::function<void()>& fn)
{
    APTTYPE type; APTTYPEQUALIFIER q;
    const HRESULT hr = CoGetApartmentType(&type, &q);
    if (SUCCEEDED(hr) && type == APTTYPE_MTA) { fn(); return; }
    std::exception_ptr error;
    std::thread t([&] {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
        try { fn(); } catch (...) { error = std::current_exception(); }
        winrt::uninit_apartment();
    });
    t.join();
    if (error) std::rethrow_exception(error);
}

static bool FileStamp(const std::wstring& path, FILETIME& time, ULONGLONG& size)
{
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad)) return false;
    time = fad.ftLastWriteTime;
    size = ((ULONGLONG)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
    return true;
}

static bool IsPasswordError(winrt::hresult hr)
{
    return hr == HRESULT_FROM_WIN32(ERROR_WRONG_PASSWORD) || hr == HRESULT_FROM_WIN32(ERROR_INVALID_PASSWORD);
}

// g_pdfMutex を持って呼ぶ。MTA で呼ぶこと
static PdfStatus OpenLocked(const std::wstring& path)
{
    FILETIME time; ULONGLONG size;
    if (!FileStamp(path, time, size)) return PdfStatus::Failed;
    if (g_pdf.doc && _wcsicmp(g_pdf.path.c_str(), path.c_str()) == 0 &&
        CompareFileTime(&g_pdf.time, &time) == 0 && g_pdf.size == size)
        return PdfStatus::Ok;
    g_pdf = OpenPdf{};
    try
    {
        wss::IRandomAccessStream stream{ nullptr };
        winrt::check_hresult(CreateRandomAccessStreamOnFile(path.c_str(), 0 /* 読み取り */,
            winrt::guid_of<wss::IRandomAccessStream>(), winrt::put_abi(stream)));
        auto doc = wdp::PdfDocument::LoadFromStreamAsync(stream).get();
        if (doc.IsPasswordProtected()) return PdfStatus::Encrypted;
        g_pdf.path = path; g_pdf.time = time; g_pdf.size = size; g_pdf.doc = doc;
        return PdfStatus::Ok;
    }
    catch (const winrt::hresult_error& e)
    {
        return IsPasswordError(e.code()) ? PdfStatus::Encrypted : PdfStatus::Failed;
    }
    catch (...) { return PdfStatus::Failed; }
}

static std::wstring PageName(uint32_t i)
{
    wchar_t buf[32];
    swprintf_s(buf, L"%04u.bmp", i + 1);
    return buf;
}

static bool PageIndex(const std::wstring& entry, uint32_t& index)
{
    const wchar_t* s = entry.c_str();
    wchar_t* end = nullptr;
    const unsigned long n = wcstoul(s, &end, 10);
    if (end == s || n == 0 || _wcsicmp(end, L".bmp") != 0) return false;
    index = (uint32_t)(n - 1);
    return true;
}

// 描く高さ: いちばん大きいモニターの高さ（ページの縦横比は保つ）
static UINT TargetHeight()
{
    UINT best = 0;
    EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR m, HDC, LPRECT, LPARAM p) -> BOOL {
        MONITORINFO mi{ sizeof(mi) };
        if (GetMonitorInfoW(m, &mi)) { UINT h = (UINT)(mi.rcMonitor.bottom - mi.rcMonitor.top); UINT& b = *(UINT*)p; if (h > b) b = h; }
        return TRUE;
    }, (LPARAM)&best);
    return best ? best : 1080;
}

PdfStatus PdfGetPages(const std::wstring& path, std::vector<std::pair<std::wstring, ULONGLONG>>& pages)
{
    pages.clear();
    PdfStatus status = PdfStatus::Failed;
    try {
        RunInMta([&] {
            std::lock_guard<std::mutex> lock(g_pdfMutex);
            status = OpenLocked(path);
            if (status != PdfStatus::Ok) return;
            const uint32_t n = g_pdf.doc.PageCount();
            for (uint32_t i = 0; i < n; i++) pages.emplace_back(PageName(i), 0);
        });
    } catch (...) { status = PdfStatus::Failed; }
    if (status == PdfStatus::Ok && pages.empty()) status = PdfStatus::Failed;
    return status;
}

// ページ（region なら、その範囲だけ）を描く。region が null ならページ全体を画面の高さで
static PdfStatus Render(const std::wstring& path, const std::wstring& entry, const PdfRect* region,
                        UINT outW, UINT outH, std::vector<BYTE>& out)
{
    out.clear();
    uint32_t index;
    if (!PageIndex(entry, index)) return PdfStatus::Failed;
    PdfStatus status = PdfStatus::Failed;
    try {
        RunInMta([&] {
            std::lock_guard<std::mutex> lock(g_pdfMutex);
            status = OpenLocked(path);
            if (status != PdfStatus::Ok) return;
            status = PdfStatus::Failed;
            if (index >= g_pdf.doc.PageCount()) return;
            auto page = g_pdf.doc.GetPage(index);
            const auto size = page.Size(); // 回転を含む大きさ（DIP）
            if (size.Width <= 0 || size.Height <= 0) return;
            UINT h = outH, w = outW;
            wdp::PdfPageRenderOptions options;
            if (region)
            {
                options.SourceRect(wf::Rect{ region->x * size.Width, region->y * size.Height,
                                             region->w * size.Width, region->h * size.Height });
            }
            else
            {
                h = TargetHeight();
                w = (std::max)(1u, (UINT)(size.Width * h / size.Height + 0.5f));
            }
            if (w == 0 || h == 0) return;
            options.DestinationHeight(h);
            options.DestinationWidth(w);
            options.BitmapEncoderId(winrt::Windows::Graphics::Imaging::BitmapEncoder::BmpEncoderId());
            wss::InMemoryRandomAccessStream stream;
            g_rendered = true;
            page.RenderToStreamAsync(stream, options).get();
            page.Close();
            const uint64_t bytes = stream.Size();
            if (bytes == 0 || bytes > 512ull * 1024 * 1024) return;
            wss::DataReader reader(stream.GetInputStreamAt(0));
            reader.LoadAsync((uint32_t)bytes).get();
            out.resize((size_t)bytes);
            reader.ReadBytes(winrt::array_view<uint8_t>(out.data(), (uint32_t)bytes));
            status = PdfStatus::Ok;
        });
    } catch (...) { out.clear(); status = PdfStatus::Failed; }
    return status;
}

PdfStatus PdfRenderPage(const std::wstring& path, const std::wstring& entry, std::vector<BYTE>& out)
{
    return Render(path, entry, nullptr, 0, 0, out);
}

PdfStatus PdfRenderRegion(const std::wstring& path, const std::wstring& entry, const PdfRect& region,
                          UINT outW, UINT outH, std::vector<BYTE>& out)
{
    if (region.w <= 0 || region.h <= 0 || outW == 0 || outH == 0) return PdfStatus::Failed;
    return Render(path, entry, &region, outW, outH, out);
}

void PdfCloseAll()
{
    try {
        RunInMta([] {
            std::lock_guard<std::mutex> lock(g_pdfMutex);
            g_pdf = OpenPdf{};
        });
    } catch (...) {}
}
