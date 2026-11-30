#pragma once
#include <string>
#include <cwctype>

// パストラバーサル検証（書庫エントリのセキュリティチェック）
inline bool IsValidEntryPath(const std::wstring& path)
{
    if (path.find(L"..\\") != std::wstring::npos) return false;
    if (path.find(L"../") != std::wstring::npos) return false;
    if (path == L"..") return false;
    // 末尾が /.. or \.. で終わるケース
    if (path.size() >= 3) {
        auto tail = path.substr(path.size() - 3);
        if (tail == L"\\.." || tail == L"/..") return false;
    }
    if (path.size() >= 2 && path[1] == L':') return false; // 絶対パス
    if (!path.empty() && (path[0] == L'\\' || path[0] == L'/')) return false;
    return true;
}

// パス正規化: / → \、小文字化
inline void NormalizeArchivePathInPlace(std::wstring& p)
{
    for (auto& c : p) { if (c == L'/') c = L'\\'; c = towlower(c); }
}

inline std::wstring NormalizeArchivePath(const std::wstring& p)
{
    std::wstring r = p;
    NormalizeArchivePathInPlace(r);
    return r;
}

// 旧版の書庫一覧キャッシュのファイル名（arc_cache_<16進数>.dat）か
inline bool IsLegacyEntryCacheName(const std::wstring& name)
{
    const std::wstring pre = L"arc_cache_", ext = L".dat";
    if (name.size() <= pre.size() + ext.size() || name.size() > pre.size() + 16 + ext.size()) return false;
    if (name.compare(0, pre.size(), pre) != 0) return false;
    if (name.compare(name.size() - ext.size(), ext.size(), ext) != 0) return false;
    for (size_t i = pre.size(); i < name.size() - ext.size(); i++)
        if (!((name[i] >= L'0' && name[i] <= L'9') || (name[i] >= L'a' && name[i] <= L'f'))) return false;
    return true;
}
