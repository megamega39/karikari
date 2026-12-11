#pragma once
// サムネイルをディスクに残す時の決まり（ファイル名と、上限を超えた時に消す物の選び方）。Windows に頼らない
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

// 鍵（ThumbCacheKey の形）から決まるファイル名。16桁の16進数 + ".jpg"
inline std::wstring ThumbDiskFileName(const std::wstring& key)
{
    uint64_t h = 1469598103934665603ull; // FNV-1a 64bit
    for (wchar_t c : key)
    {
        h ^= (uint64_t)(uint16_t)c;
        h *= 1099511628211ull;
    }
    static const wchar_t hex[] = L"0123456789abcdef";
    std::wstring name(16, L'0');
    for (int i = 15; i >= 0; i--) { name[i] = hex[h & 0xF]; h >>= 4; }
    return name + L".jpg";
}

struct ThumbDiskEntry {
    std::wstring name;
    unsigned long long bytes = 0;
    unsigned long long lastUsed = 0; // 大きいほど新しい
};

// 合計が上限を超えていたら、上限の 80% に収まるまで古い順に選ぶ（毎回少しずつ消す動きにしない）。
// 超えていなければ空
inline std::vector<std::wstring> PickFilesToTrim(std::vector<ThumbDiskEntry> entries, unsigned long long capBytes)
{
    unsigned long long total = 0;
    for (const auto& e : entries) total += e.bytes;
    std::vector<std::wstring> out;
    if (total <= capBytes) return out;
    const unsigned long long target = capBytes / 10 * 8;
    std::sort(entries.begin(), entries.end(), [](const ThumbDiskEntry& a, const ThumbDiskEntry& b) {
        if (a.lastUsed != b.lastUsed) return a.lastUsed < b.lastUsed;
        return a.name < b.name;
    });
    for (const auto& e : entries)
    {
        if (total <= target) break;
        out.push_back(e.name);
        total -= e.bytes;
    }
    return out;
}
