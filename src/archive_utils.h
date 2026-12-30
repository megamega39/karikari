#pragma once
#include <string>
#include <cwctype>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include "file_utils.h"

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

// 表示用: 区切りを今まで通り「!」で見せる（書庫の中の書庫の区切りも）
inline std::wstring ArchivePathForDisplay(const std::wstring& path)
{
    std::wstring r = path;
    bool first = true;
    for (size_t pos = path.find(kArchiveSep); pos != std::wstring::npos; pos = path.find(kArchiveSep, pos + 1))
    {
        if (first || IsArchiveFileCheck(path.substr(0, pos))) r[pos] = L'!';
        first = false;
    }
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

// === 書庫の中の書庫・フォルダ ===
// 中の書庫は「外.zip|dir\\中.rar」、そのページは「外.zip|dir\\中.rar|001.jpg」、中のフォルダは「外.zip|dir\\」（末尾が \\）。
// 書庫を見ている時の場所（currentArchive）は、外の書庫・中の書庫・中のフォルダのどれか

// いちばん内側の書庫と、その中のパスに分ける（左側が書庫の拡張子で終わる、いちばん右の「|」）
inline bool SplitNestedArchivePath(const std::wstring& fullPath, std::wstring& archivePath, std::wstring& entryPath)
{
    for (size_t pos = fullPath.rfind(kArchiveSep); pos != std::wstring::npos && pos > 0; pos = fullPath.rfind(kArchiveSep, pos - 1))
    {
        if (pos + 1 >= fullPath.size()) continue;
        const std::wstring head = fullPath.substr(0, pos);
        if (!IsArchiveFileCheck(head)) continue;
        entryPath = fullPath.substr(pos + 1); // fullPath と同じ変数を渡されてもよいように、使い終えてから入れる
        archivePath = head;
        return true;
    }
    return false;
}

// ディスクにあるファイル（いちばん外の書庫）。書庫の中でなければそのまま
inline std::wstring OuterArchivePath(const std::wstring& path) { return path.substr(0, path.find(kArchiveSep)); }

// 中の書庫か中のフォルダか（外の書庫・ページ・ディスクのフォルダは違う）
inline bool IsInnerArchivePlace(const std::wstring& path)
{
    return path.find(kArchiveSep) != std::wstring::npos && (path.back() == L'\\' || IsArchiveFileCheck(path));
}

// 場所が中のフォルダなら、それが入っている書庫。書庫ならそのまま
inline std::wstring ArchiveOfPlace(const std::wstring& place)
{
    std::wstring arc, entry;
    if (!place.empty() && place.back() == L'\\' && SplitNestedArchivePath(place, arc, entry)) return arc;
    return place;
}

// 1つ上の場所。外の書庫なら空（その上はディスクのフォルダ）
inline std::wstring ArchiveParentPlace(const std::wstring& place)
{
    std::wstring arc, entry;
    if (!SplitNestedArchivePath(place, arc, entry)) return L"";
    if (entry.back() == L'\\') entry.pop_back();
    const size_t pos = entry.find_last_of(L"\\/");
    return pos == std::wstring::npos ? arc : arc + kArchiveSep + entry.substr(0, pos + 1);
}

// 場所の名前（最後の部分）
inline std::wstring ArchivePlaceName(std::wstring place)
{
    if (!place.empty() && place.back() == L'\\') place.pop_back();
    const size_t pos = place.find_last_of(L"\\/|");
    return pos == std::wstring::npos ? place : place.substr(pos + 1);
}

// Mac が書庫に入れる付属ファイル（中身は画像でも書庫でもない）
inline bool IsMacResourceEntry(const std::wstring& entry) { return _wcsnicmp(entry.c_str(), L"__MACOSX", 8) == 0; }

// 中に書庫が入っているか（入っていれば、フォルダの形で見せる）
inline bool HasInnerArchive(const std::vector<std::wstring>& entries)
{
    for (auto& e : entries)
        if (!IsMacResourceEntry(e) && IsArchiveFileCheck(e)) return true;
    return false;
}

struct ArchiveChild {
    std::wstring name;  // 最後の部分
    std::wstring path;  // 書庫の中のパス（フォルダは末尾が \\）
    bool isDir = false;
    size_t index = 0;   // entries の番号（フォルダなら、中の最初の物）
};

// 書庫の中のフォルダ dir（「a\\b\\」。空なら一番上）の直下にある物。フォルダの項目が無い書庫でも、パスからフォルダを作る。
// show が偽の物は数えない（見られる物の無いフォルダも出さない）
template <class Show>
inline std::vector<ArchiveChild> ListArchiveFolder(const std::vector<std::wstring>& entries, const std::wstring& dir, Show show)
{
    std::vector<ArchiveChild> out;
    std::unordered_set<std::wstring> seen;
    const std::wstring prefix = NormalizeArchivePath(dir);
    for (size_t i = 0; i < entries.size(); i++)
    {
        if (IsMacResourceEntry(entries[i]) || !show(entries[i])) continue;
        std::wstring path = entries[i];
        for (auto& c : path) if (c == L'/') c = L'\\';
        if (path.size() <= prefix.size() || NormalizeArchivePath(path.substr(0, prefix.size())) != prefix) continue;
        const size_t pos = path.find(L'\\', prefix.size());
        ArchiveChild child;
        child.isDir = pos != std::wstring::npos;
        child.index = i;
        child.path = child.isDir ? path.substr(0, pos + 1) : path;
        child.name = child.isDir ? path.substr(prefix.size(), pos - prefix.size()) : path.substr(prefix.size());
        if (child.name.empty() || !seen.insert(NormalizeArchivePath(child.path)).second) continue;
        out.push_back(std::move(child));
    }
    return out;
}

// ツリーで書庫の下に出す行（中のフォルダと書庫だけ）。鍵は NormalizeArchivePath したフォルダ（空は一番上）。
// 選ぶ物が無い所は入れない: 画像だけの書庫や、フォルダ1つに画像を包んだだけの書庫は空になる。
// 書庫が無くてフォルダが1つだけの段は飛ばし、その中身を直接出す
using ArchiveTreeRows = std::unordered_map<std::wstring, std::vector<ArchiveChild>>;
template <class Show>
inline ArchiveTreeRows BuildArchiveTreeRows(const std::vector<std::wstring>& entries, Show show)
{
    ArchiveTreeRows all; // フォルダ → 直下のフォルダと書庫（飛ばす前）。項目を1回たどるだけで作る
    std::unordered_set<std::wstring> seen;
    for (size_t i = 0; i < entries.size(); i++)
    {
        if (IsMacResourceEntry(entries[i]) || !show(entries[i])) continue;
        std::wstring path = entries[i];
        for (auto& c : path) if (c == L'/') c = L'\\';
        const std::wstring key = NormalizeArchivePath(path);
        size_t start = 0;
        for (size_t pos = path.find(L'\\'); pos != std::wstring::npos; start = pos + 1, pos = path.find(L'\\', start))
            if (pos > start && seen.insert(key.substr(0, pos + 1)).second)
                all[key.substr(0, start)].push_back({ path.substr(start, pos - start), path.substr(0, pos + 1), true, i });
        if (start < path.size() && IsArchiveFileCheck(path) && seen.insert(key).second)
            all[key.substr(0, start)].push_back({ path.substr(start), path, false, i });
    }

    ArchiveTreeRows out;
    std::vector<std::wstring> todo = { L"" };
    while (!todo.empty())
    {
        const std::wstring dir = todo.back();
        todo.pop_back();
        auto it = all.find(dir);
        while (it != all.end() && it->second.size() == 1 && it->second[0].isDir)
            it = all.find(NormalizeArchivePath(it->second[0].path));
        if (it == all.end()) continue;
        out[dir] = it->second;
        for (auto& c : it->second)
            if (c.isDir) todo.push_back(NormalizeArchivePath(c.path));
    }
    return out;
}

// 場所 target が、ツリーの行 row（書庫か中のフォルダ）の中にあるか（row そのものは含めない）
inline bool IsInsideArchiveRow(const std::wstring& target, const std::wstring& row)
{
    if (row.empty() || target.size() <= row.size() || _wcsnicmp(target.c_str(), row.c_str(), row.size()) != 0) return false;
    return target[row.size()] == kArchiveSep || (row.back() == L'\\' && row.find(kArchiveSep) != std::wstring::npos);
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

// 圧縮しただけの入れ物（gzip・bzip2・xz）の中身の名前を、書庫の名前から作る（gzip は名前を持たないことがある）。
// 「x.tar.gz」→「x.tar」、「x.tgz」「x.tbz2」「x.tbz」「x.txz」→「x.tar」、「x.jpg.gz」→「x.jpg」。
// archiveName はファイル名（フォルダや書庫の区切りより後）。当てはまらなければ空
inline std::wstring StreamEntryName(const std::wstring& archiveName)
{
    const size_t dot = archiveName.find_last_of(L'.');
    if (dot == std::wstring::npos || dot == 0) return L"";
    std::wstring ext = archiveName.substr(dot);
    for (auto& c : ext) c = (wchar_t)std::towlower(c);
    const std::wstring stem = archiveName.substr(0, dot);
    if (ext == L".tgz" || ext == L".tbz2" || ext == L".tbz" || ext == L".txz") return stem + L".tar";
    if (ext == L".gz" || ext == L".bz2" || ext == L".xz") return stem;
    return L"";
}
