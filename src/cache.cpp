#include "cache.h"
#include "cache_policy.h"
#include <atomic>
#include <mutex>

static RankedCache<ComPtr<ID2D1Bitmap>> g_cache;
static std::atomic<unsigned> g_cacheEpoch{ 0 };
static std::mutex g_cacheMutex;

unsigned CacheEpoch() { return g_cacheEpoch.load(); }
void CacheBumpEpoch() { ++g_cacheEpoch; }

void CacheInit(size_t maxBytes, int /*maxEntries*/)
{
    std::lock_guard<std::mutex> lock(g_cacheMutex);

    if (maxBytes == 0)
    {
        // NeeView式: 物理メモリベースの動的上限
        MEMORYSTATUSEX ms = {}; ms.dwLength = sizeof(ms);
        if (GlobalMemoryStatusEx(&ms))
        {
            size_t totalPhys = (size_t)ms.ullTotalPhys;
            size_t half = totalPhys / 2;
            size_t minus2g = (totalPhys > 2ULL * 1024 * 1024 * 1024)
                ? totalPhys - 2ULL * 1024 * 1024 * 1024 : 256ULL * 1024 * 1024;
            // 上限2GB
            g_cache.SetMax(std::min(std::max(half, minus2g), (size_t)2ULL * 1024 * 1024 * 1024));
        }
    }
    else
    {
        g_cache.SetMax(maxBytes);
    }
}

static size_t EstimateBitmapSize(ID2D1Bitmap* bmp)
{
    if (!bmp) return 0;
    auto size = bmp->GetPixelSize();  // D2D1_SIZE_U (DPI非依存のピクセル単位)
    return (size_t)size.width * size.height * 4;
}

ComPtr<ID2D1Bitmap> CacheGet(const std::wstring& key)
{
    std::lock_guard<std::mutex> lock(g_cacheMutex);
    return g_cache.Get(key); // ComPtr コピー = AddRef 保証、ロック解放後も安全
}

void CachePut(const std::wstring& key, ComPtr<ID2D1Bitmap> bmp)
{
    if (!bmp) return;
    std::lock_guard<std::mutex> lock(g_cacheMutex);
    g_cache.Put(key, bmp, EstimateBitmapSize(bmp.Get()));
}

void CachePutPrefetched(const std::wstring& key, ComPtr<ID2D1Bitmap> bmp)
{
    if (!bmp) return;
    std::lock_guard<std::mutex> lock(g_cacheMutex);
    g_cache.PutPrefetched(key, bmp, EstimateBitmapSize(bmp.Get()));
}

bool CacheAccepts(const std::wstring& key, size_t bytes)
{
    std::lock_guard<std::mutex> lock(g_cacheMutex);
    return g_cache.Accepts(key, bytes);
}

void CacheSetWindow(const std::vector<std::wstring>& keys, int must)
{
    std::lock_guard<std::mutex> lock(g_cacheMutex);
    g_cache.SetWindow(keys, must);
}

bool CacheInWindow(const std::wstring& key)
{
    std::lock_guard<std::mutex> lock(g_cacheMutex);
    return g_cache.InWindow(key);
}

size_t CacheMaxBytes()
{
    std::lock_guard<std::mutex> lock(g_cacheMutex);
    return g_cache.Max();
}

bool CacheContains(const std::wstring& key)
{
    std::lock_guard<std::mutex> lock(g_cacheMutex);
    return g_cache.Contains(key);
}

void CacheClear()
{
    std::lock_guard<std::mutex> lock(g_cacheMutex);
    ++g_cacheEpoch;
    g_cache.Clear();
}

std::wstring CacheFindKey(ID2D1Bitmap* bmp)
{
    if (!bmp) return {};
    std::lock_guard<std::mutex> lock(g_cacheMutex);
    return g_cache.FindKeyIf([bmp](const ComPtr<ID2D1Bitmap>& v) { return v.Get() == bmp; });
}

void CachePurgePrefix(const std::wstring& prefix)
{
    std::lock_guard<std::mutex> lock(g_cacheMutex);
    ++g_cacheEpoch;
    g_cache.EraseIf([&](const std::wstring& key) { return _wcsnicmp(key.c_str(), prefix.c_str(), prefix.size()) == 0; });
}
