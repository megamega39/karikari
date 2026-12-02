#include "history.h"
#include "history_format.h"
#include "archive.h"
#include "media.h"
#include "utils.h"
#include <shlwapi.h>

static std::vector<HistoryEntry> g_history;
static const int kMaxHistory = 500;

static std::wstring GetHistoryPath()
{
    return GetDataDir() + L"\\history.json";
}

static FILETIME GetCurrentFileTime()
{
    SYSTEMTIME st;
    GetSystemTime(&st); // UTC
    FILETIME ft;
    SystemTimeToFileTime(&st, &ft);
    return ft;
}

void HistoryAdd(const std::wstring& path)
{
    if (path.empty()) return;

    // 記録対象: 書庫・メディアのみ（フォルダ・画像は除外）
    std::wstring entryType;
    std::wstring arcTmp, entTmp;
    if (SplitArchivePath(path, arcTmp, entTmp) || IsArchiveFile(path))
        entryType = L"archive";
    else if (IsMediaFile(path))
        entryType = L"media";
    else
        return; // フォルダ・画像は記録しない

    // 表示名（パスの最後の部分）
    std::wstring name = path;
    // 書庫内パスの場合は書庫ファイル名を使う
    std::wstring arcPath, entryPath;
    if (SplitArchivePath(path, arcPath, entryPath))
        name = arcPath;
    auto slashPos = name.find_last_of(L'\\');
    if (slashPos != std::wstring::npos) name = name.substr(slashPos + 1);

    // 重複を除去（同じパスなら時刻更新のため先に削除）
    g_history.erase(
        std::remove_if(g_history.begin(), g_history.end(),
            [&](const HistoryEntry& e) { return _wcsicmp(e.path.c_str(), path.c_str()) == 0; }),
        g_history.end());

    // 先頭に追加
    HistoryEntry entry;
    entry.path = path;
    entry.name = name;
    entry.entryType = entryType;
    entry.accessTime = GetCurrentFileTime();
    g_history.insert(g_history.begin(), entry);

    if ((int)g_history.size() > kMaxHistory)
        g_history.resize(kMaxHistory);
}

void HistoryRemoveEntry(const std::wstring& path)
{
    g_history.erase(
        std::remove_if(g_history.begin(), g_history.end(),
            [&](const HistoryEntry& e) { return _wcsicmp(e.path.c_str(), path.c_str()) == 0; }),
        g_history.end());
}

const std::vector<HistoryEntry>& HistoryGetAll() { return g_history; }

void HistoryClear()
{
    g_history.clear();
    HistorySave();
}

// === JSON保存/読込（時刻付き） ===

void HistorySave()
{
    WriteWStringToFile(GetHistoryPath(), SerializeHistory(g_history));
}

void HistoryLoad()
{
    g_history.clear();
    const std::wstring json = ReadFileToWString(GetHistoryPath());
    if (json.empty()) return;
    const bool complete = ParseHistory(json, g_history);
    BackupIfUnparsed(GetHistoryPath(), json, !complete);
    for (auto& e : g_history) e.path = UpgradeArchivePath(e.path); // 以前の形（書庫!中）を今の形（|）に

    // フォルダは履歴に含めない（書庫・動画の拡張子なら、確かめるまでもない）
    g_history.erase(std::remove_if(g_history.begin(), g_history.end(), [](const HistoryEntry& e) {
        if (IsArchiveFile(e.path) || IsMediaFile(e.path)) return false;
        const DWORD attr = GetFileAttributesW(e.path.c_str());
        return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }), g_history.end());
}
