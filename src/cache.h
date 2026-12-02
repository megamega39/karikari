#pragma once
#include "app.h"
#include <list>
#include <unordered_map>

void CacheInit(size_t maxBytes = 0, int maxEntries = 0); // maxBytes=0: 物理メモリベースの動的上限
ComPtr<ID2D1Bitmap> CacheGet(const std::wstring& key);
void CachePutPrefetched(const std::wstring& key, ComPtr<ID2D1Bitmap> bmp); // 近いページを追い出してまでは入れない
bool CacheAccepts(const std::wstring& key, size_t bytes);                // 先読みしたものが入るか
void CacheSetWindow(const std::vector<std::wstring>& keys, int must);    // 残したい順（先頭が表示中）。must 番目までは必ず入れる
bool CacheInWindow(const std::wstring& key);
size_t CacheMaxBytes();
unsigned CacheEpoch();   // 中身が変わった可能性があると進む。またいだ復号の結果は捨てる
void CacheBumpEpoch();
bool CacheContains(const std::wstring& key); // LRU更新なし、存在チェックのみ
void CachePut(const std::wstring& key, ComPtr<ID2D1Bitmap> bmp);
void CacheClear();
std::wstring CacheFindKey(ID2D1Bitmap* bmp); // その絵を入れた時の鍵（パス）。なければ空
void CachePurgePrefix(const std::wstring& prefix); // キーの先頭が一致するものを捨てる（大文字小文字は区別しない）
