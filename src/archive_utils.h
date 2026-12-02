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

// === 書庫の中のページのパス: 「書庫のパス|中のパス」 ===
// 区切りは Windows のファイル名に使えない「|」。書庫の側は Windows のパスなので「|」を含まず、
// 最初の「|」で必ず正しく分けられる（中のパスは「!」や「|」を含んでもよい）。
// 以前は「!」で、書庫や中のフォルダの名前に「!」があると分けられなかった
constexpr wchar_t kArchiveSep = L'|';

inline std::wstring MakeArchiveEntryPath(const std::wstring& archivePath, const std::wstring& entryPath)
{
    return archivePath + kArchiveSep + entryPath;
}

// 最初の「|」で分ける（書庫かどうかは見ない）
inline bool SplitArchiveEntryPath(const std::wstring& fullPath, std::wstring& archivePath, std::wstring& entryPath)
{
    const size_t pos = fullPath.find(kArchiveSep);
    if (pos == std::wstring::npos || pos == 0 || pos + 1 >= fullPath.size()) return false;
    archivePath = fullPath.substr(0, pos);
    entryPath = fullPath.substr(pos + 1);
    return true;
}

// 表示用: 区切りを今まで通り「!」で見せる
inline std::wstring ArchivePathForDisplay(const std::wstring& path)
{
    std::wstring r = path;
    const size_t pos = r.find(kArchiveSep);
    if (pos != std::wstring::npos) r[pos] = L'!';
    return r;
}

// 以前の形（書庫のパス!中のパス）を今の形にする。保存データやアドレスバーの入力から来たものだけに使う。
// 区切りは、左から見て isArchiveOnDisk(手前の部分) が真になる最初の「!」（ディスクに書庫のファイルがあるもの）
template <class IsArchiveOnDisk>
inline std::wstring UpgradeLegacyArchivePath(const std::wstring& path, IsArchiveOnDisk isArchiveOnDisk)
{
    if (path.find(kArchiveSep) != std::wstring::npos) return path; // 今の形
    for (size_t pos = path.find(L'!'); pos != std::wstring::npos; pos = path.find(L'!', pos + 1))
    {
        if (pos == 0 || pos + 1 >= path.size()) continue;
        const std::wstring head = path.substr(0, pos);
        if (isArchiveOnDisk(head)) return head + kArchiveSep + path.substr(pos + 1);
    }
    return path;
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
