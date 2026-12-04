#pragma once
#include <string>
#include <shlwapi.h>
#include <shlobj.h>
#include <mutex>
#include <set>
#include <appmodel.h>

// Microsoft Store（MSIX）から入れたものとして動いているか。ストア版は更新をストアが配るので、
// 自前の更新確認や案内を出さない（ストアの決まり）
inline bool IsPackagedApp()
{
    static const bool packaged = []() {
        UINT32 len = 0;
        return GetCurrentPackageFullName(&len, nullptr) != APPMODEL_ERROR_NO_PACKAGE;
    }();
    return packaged;
}

// === データ保存先 ===

// 書き込みが「許可されていない」か。容量不足や一時的な失敗では true にしない
// （起動のたびに保存先が変わると、設定が行き来してしまう）
inline bool DirDeniesWrite(const std::wstring& dir)
{
    // 名前は IsOurTempName に合う形。実際の保存と同じく、作成と削除の権限が要る
    const std::wstring probe = dir + L"\\write_test." + std::to_wstring(GetCurrentProcessId()) + L"-"
                             + std::to_wstring(GetCurrentThreadId()) + L".tmp";
    HANDLE h = CreateFileW(probe.c_str(), GENERIC_WRITE | DELETE, 0, nullptr, CREATE_NEW,
                           FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (h != INVALID_HANDLE_VALUE) { CloseHandle(h); return false; }
    const DWORD e = GetLastError();
    return e == ERROR_ACCESS_DENIED || e == ERROR_WRITE_PROTECT || e == ERROR_NETWORK_ACCESS_DENIED;
}

// 書き込めない場所（禁止フォルダ、書き込み禁止の USB 等）なら fallback を使う。
// exe の横に設定があれば引き継ぐ。fallback に既にあるものは上書きしない
inline std::wstring ResolveDataDir(const std::wstring& exeDir, const std::wstring& fallback)
{
    if (fallback.empty() || !DirDeniesWrite(exeDir)) return exeDir;
    CreateDirectoryW(fallback.c_str(), nullptr);
    if (!PathIsDirectoryW(fallback.c_str()) || DirDeniesWrite(fallback)) return exeDir;

    for (const wchar_t* name : { L"settings.json", L"keybindings.json", L"favorites.json",
                                 L"bookshelf.json", L"history.json", L"nav_history.txt" })
    {
        const std::wstring dst = fallback + L"\\" + name;
        if (CopyFileW((exeDir + L"\\" + name).c_str(), dst.c_str(), TRUE))
            SetFileAttributesW(dst.c_str(), FILE_ATTRIBUTE_NORMAL); // 読み取り専用も写るため
    }
    return fallback;
}

// Program Files配下ならAppData、それ以外はexe横（ポータブル。書き込めなければAppData）
inline std::wstring GetDataDir()
{
    static const std::wstring cached = []() -> std::wstring {
        wchar_t exePath[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        PathRemoveFileSpecW(exePath);

        wchar_t pf[MAX_PATH] = {}, pf86[MAX_PATH] = {}, appdata[MAX_PATH] = {};
        SHGetFolderPathW(nullptr, CSIDL_PROGRAM_FILES, nullptr, 0, pf);
        SHGetFolderPathW(nullptr, CSIDL_PROGRAM_FILESX86, nullptr, 0, pf86);
        SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, appdata);

        const std::wstring exe(exePath);
        const std::wstring roaming = appdata[0] ? std::wstring(appdata) + L"\\karikari" : std::wstring();
        if (_wcsnicmp(exe.c_str(), pf, wcslen(pf)) == 0 ||
            _wcsnicmp(exe.c_str(), pf86, wcslen(pf86)) == 0)
        {
            CreateDirectoryW(roaming.c_str(), nullptr);
            return roaming;
        }
        return ResolveDataDir(exe, roaming);
    }();
    return cached;
}

// === パス正規化 ===
inline std::wstring EnsureTrailingSlash(std::wstring path) {
    if (!path.empty() && path.back() != L'\\') path += L'\\';
    return path;
}

inline std::wstring StripTrailingSlash(std::wstring path) {
    if (!path.empty() && path.back() == L'\\') path.pop_back();
    return path;
}

// === 拡張子チェック汎用テンプレート ===
template<size_t N>
bool HasExtension(const std::wstring& path, const wchar_t* const (&exts)[N]) {
    const wchar_t* ext = PathFindExtensionW(path.c_str());
    if (!ext || !*ext) return false;
    for (auto e : exts)
        if (_wcsicmp(ext, e) == 0) return true;
    return false;
}

// === JSON文字列エスケープ ===
inline std::wstring EscapeJsonPath(const std::wstring& path) {
    std::wstring result;
    for (auto c : path) {
        if (c == L'\\') result += L"\\\\";
        else if (c == L'"') result += L"\\\"";
        else result += c;
    }
    return result;
}

inline std::wstring UnescapeJsonPath(const std::wstring& s) {
    std::wstring result;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == L'\\' && i + 1 < s.size()) {
            if (s[i + 1] == L'\\') { result += L'\\'; i++; }
            else if (s[i + 1] == L'"') { result += L'"'; i++; }
            else result += s[i];
        } else {
            result += s[i];
        }
    }
    return result;
}

// === ファイルI/O ===

// 「存在するのに読めなかった」ファイル。空のデータで上書きしないよう、書き込みを拒否する
inline std::mutex& UnreadableFilesMutex() { static std::mutex m; return m; }
inline std::set<std::wstring>& UnreadableFiles() { static std::set<std::wstring> s; return s; }

inline void MarkUnreadable(const std::wstring& path, bool unreadable)
{
    std::lock_guard<std::mutex> lock(UnreadableFilesMutex());
    if (unreadable) UnreadableFiles().insert(path);
    else UnreadableFiles().erase(path);
}

inline bool IsMarkedUnreadable(const std::wstring& path)
{
    std::lock_guard<std::mutex> lock(UnreadableFilesMutex());
    return UnreadableFiles().count(path) != 0;
}

// 一時ファイルへ書いてから置き換える。途中で落ちても、新旧どちらかの完全な内容が残る
inline bool WriteWStringToFile(const std::wstring& path, const std::wstring& content)
{
    if (IsMarkedUnreadable(path)) return false;

    int len = (int)content.size();
    int u8len = WideCharToMultiByte(CP_UTF8, 0, content.c_str(), len, nullptr, 0, nullptr, nullptr);
    std::string u8(u8len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, content.c_str(), len, &u8[0], u8len, nullptr, nullptr);

    // 複数起動・複数スレッドで衝突しない名前
    const std::wstring tmp = path + L"." + std::to_wstring(GetCurrentProcessId()) + L"-"
                           + std::to_wstring(GetCurrentThreadId()) + L".tmp";
    HANDLE hFile = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    bool ok = WriteFile(hFile, u8.data(), (DWORD)u8.size(), &written, nullptr)
           && written == (DWORD)u8.size()
           && FlushFileBuffers(hFile);
    CloseHandle(hFile);
    if (ok) ok = MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
    if (!ok) DeleteFileW(tmp.c_str());
    return ok;
}

// 書き込み中に強制終了されると一時ファイル（<名前>.<PID>-<TID>.tmp）が残る。古いものだけ消す
inline bool IsOurTempName(const std::wstring& name)
{
    const std::wstring ext = L".tmp";
    if (name.size() <= ext.size() || name.compare(name.size() - ext.size(), ext.size(), ext) != 0) return false;
    const std::wstring stem = name.substr(0, name.size() - ext.size());
    const auto dot = stem.rfind(L'.');
    const auto dash = stem.rfind(L'-');
    if (dot == std::wstring::npos || dot == 0 || dash == std::wstring::npos || dash <= dot + 1 || dash + 1 >= stem.size()) return false;
    for (size_t i = dot + 1; i < stem.size(); i++)
        if (i != dash && (stem[i] < L'0' || stem[i] > L'9')) return false;
    return true;
}

inline void CleanupStaleTempFiles(const std::wstring& dir, ULONGLONG minAgeMs = 60ULL * 60 * 1000)
{
    FILETIME nowFt; GetSystemTimeAsFileTime(&nowFt);
    const ULONGLONG now = ((ULONGLONG)nowFt.dwHighDateTime << 32) | nowFt.dwLowDateTime;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*.tmp").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do
    {
        const ULONGLONG t = ((ULONGLONG)fd.ftLastWriteTime.dwHighDateTime << 32) | fd.ftLastWriteTime.dwLowDateTime;
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && IsOurTempName(fd.cFileName)
            && now >= t && (now - t) / 10000 >= minAgeMs)
            DeleteFileW((dir + L"\\" + fd.cFileName).c_str());
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

constexpr DWORD kMaxTextFileBytes = 64 * 1024 * 1024;

// 読めなければ空文字列。ファイルが存在するのに読めなかった場合は、上書きを防ぐ印を付ける
inline std::wstring ReadFileToWString(const std::wstring& path)
{
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                               nullptr, OPEN_EXISTING, 0, nullptr);
    if (hFile == INVALID_HANDLE_VALUE)
    {
        DWORD err = GetLastError();
        MarkUnreadable(path, err != ERROR_FILE_NOT_FOUND && err != ERROR_PATH_NOT_FOUND);
        return L"";
    }
    LARGE_INTEGER size = {};
    std::string buf;
    DWORD read = 0;
    bool ok = GetFileSizeEx(hFile, &size) && size.QuadPart <= kMaxTextFileBytes;
    if (ok && size.QuadPart > 0)
    {
        buf.resize((size_t)size.QuadPart);
        ok = ReadFile(hFile, &buf[0], (DWORD)buf.size(), &read, nullptr) && read == (DWORD)buf.size();
    }
    CloseHandle(hFile);
    MarkUnreadable(path, !ok);
    if (!ok || read == 0) return L"";

    int wlen = MultiByteToWideChar(CP_UTF8, 0, buf.c_str(), (int)read, nullptr, 0);
    std::wstring wbuf(wlen, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, buf.c_str(), (int)read, &wbuf[0], wlen);
    return wbuf;
}

// 中身があるのに解析結果が空（＝壊れている可能性）なら .bak を残す。[] や {} だけなら何もしない
inline void BackupIfUnparsed(const std::wstring& path, const std::wstring& text, bool parsedEmpty)
{
    if (!parsedEmpty || text.find_first_not_of(L" \t\r\n[]{}") == std::wstring::npos) return;
    CopyFileW(path.c_str(), (path + L".bak").c_str(), FALSE);
}

// === JSON 文字列配列の保存/読み込み ===
inline bool SaveStringArray(const std::wstring& path, const std::vector<std::wstring>& items)
{
    std::wstring json = L"[\n";
    for (size_t i = 0; i < items.size(); i++)
    {
        json += L"  \"" + EscapeJsonPath(items[i]) + L"\"";
        if (i + 1 < items.size()) json += L",";
        json += L"\n";
    }
    json += L"]\n";
    return WriteWStringToFile(path, json);
}

inline std::vector<std::wstring> LoadStringArray(const std::wstring& path)
{
    std::vector<std::wstring> result;
    std::wstring json = ReadFileToWString(path);
    if (json.empty()) return result;
    size_t pos = 0;
    while ((pos = json.find(L'"', pos)) != std::wstring::npos)
    {
        pos++;
        auto end = json.find(L'"', pos);
        if (end == std::wstring::npos) break;
        result.push_back(UnescapeJsonPath(json.substr(pos, end - pos)));
        pos = end + 1;
    }
    BackupIfUnparsed(path, json, result.empty());
    return result;
}

// === パス操作 ===
// メニューに名前をそのまま出す（「&」が下線の印として消えないように二重にする）
inline std::wstring EscapeMenuText(const std::wstring& text)
{
    std::wstring r;
    r.reserve(text.size());
    for (wchar_t c : text) { if (c == L'&') r += L'&'; r += c; }
    return r;
}

inline std::wstring PathBaseName(const std::wstring& path)
{
    auto pos = path.find_last_of(L'\\');
    return (pos != std::wstring::npos) ? path.substr(pos + 1) : path;
}

// === 小文字変換 ===
inline std::wstring ToLowerW(const std::wstring& s) {
    std::wstring result = s;
    for (auto& c : result) c = towlower(c);
    return result;
}

// === 簡易JSONパーサー（共通） ===
inline bool JsonGetInt(const std::wstring& json, const wchar_t* key, int& out)
{
    std::wstring search = L"\""; search += key; search += L"\"";
    auto pos = json.find(search);
    if (pos == std::wstring::npos) return false;
    pos = json.find(L':', pos);
    if (pos == std::wstring::npos) return false;
    pos++;
    while (pos < json.size() && (json[pos] == L' ' || json[pos] == L'\t')) pos++;
    out = _wtoi(&json[pos]);
    return true;
}

inline bool JsonGetBool(const std::wstring& json, const wchar_t* key, bool& out)
{
    std::wstring search = L"\""; search += key; search += L"\"";
    auto pos = json.find(search);
    if (pos == std::wstring::npos) return false;
    pos = json.find(L':', pos);
    if (pos == std::wstring::npos) return false;
    pos++;
    while (pos < json.size() && json[pos] == L' ') pos++;
    out = (json.substr(pos, 4) == L"true");
    return true;
}

inline bool JsonGetString(const std::wstring& json, const wchar_t* key, std::wstring& out)
{
    std::wstring search = L"\""; search += key; search += L"\"";
    auto pos = json.find(search);
    if (pos == std::wstring::npos) return false;
    pos = json.find(L':', pos);
    if (pos == std::wstring::npos) return false;
    pos = json.find(L'"', pos + 1);
    if (pos == std::wstring::npos) return false;
    pos++;
    auto end = json.find(L'"', pos);
    if (end == std::wstring::npos) return false;
    out = UnescapeJsonPath(json.substr(pos, end - pos));
    return true;
}

inline bool JsonGetFloat(const std::wstring& json, const wchar_t* key, float& out)
{
    std::wstring search = L"\""; search += key; search += L"\"";
    auto pos = json.find(search);
    if (pos == std::wstring::npos) return false;
    pos = json.find(L':', pos);
    if (pos == std::wstring::npos) return false;
    pos++;
    while (pos < json.size() && (json[pos] == L' ' || json[pos] == L'\t')) pos++;
    out = (float)_wtof(&json[pos]);
    return true;
}

inline bool JsonGetIntArray(const std::wstring& json, const wchar_t* key, std::vector<int>& out)
{
    std::wstring search = L"\""; search += key; search += L"\"";
    auto pos = json.find(search);
    if (pos == std::wstring::npos) return false;
    pos = json.find(L'[', pos);
    if (pos == std::wstring::npos) return false;
    auto end = json.find(L']', pos);
    if (end == std::wstring::npos) return false;
    out.clear();
    pos++;
    while (pos < end)
    {
        while (pos < end && (json[pos] == L' ' || json[pos] == L',' || json[pos] == L'\t')) pos++;
        if (pos >= end) break;
        out.push_back(_wtoi(&json[pos]));
        while (pos < end && json[pos] != L',') pos++;
    }
    return !out.empty();
}

// === 定数 ===
constexpr float kZoomMin = 0.25f;  // 25%
constexpr float kZoomMax = 16.0f;  // 1600%
constexpr float kZoomStep = 1.1f;
constexpr size_t kDefaultCacheBytes = 300ULL * 1024 * 1024;
constexpr int kDefaultCacheEntries = 50;

// 同じデータを使うほかの karikari と、読み直し〜保存が重ならないようにする（待っても取れなければ進む）
class DataFileLock {
    HANDLE h_ = nullptr;
    bool owned_ = false;
public:
    explicit DataFileLock(const std::wstring& path)
    {
        size_t hash = std::hash<std::wstring>{}(ToLowerW(path));
        h_ = CreateMutexW(nullptr, FALSE, (L"Local\\karikari-data-" + std::to_wstring(hash)).c_str());
        if (!h_) return;
        const DWORD r = WaitForSingleObject(h_, 2000);
        owned_ = r == WAIT_OBJECT_0 || r == WAIT_ABANDONED;
    }
    ~DataFileLock()
    {
        if (owned_) ReleaseMutex(h_);
        if (h_) CloseHandle(h_);
    }
    DataFileLock(const DataFileLock&) = delete;
    DataFileLock& operator=(const DataFileLock&) = delete;
};
