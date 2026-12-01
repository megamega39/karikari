#pragma once

// 起動に必要な DLL が揃っているかの判定（zip の中から起動すると exe だけが取り出され、DLL がない）
enum class StartupNotice { None, ExtractZip, MissingFiles };

struct StartupFiles {
    bool archiveOk = true;  // 書庫機能が使える（PC の 7-Zip を使う場合も含む）
    bool has7z = true;      // exe の隣に 7z.dll がある
    bool hasMpv = true;     // exe の隣に libmpv がある
    bool inTemp = false;    // exe が一時フォルダの中にある
};

inline StartupNotice DecideStartupNotice(const StartupFiles& f)
{
    if (f.inTemp && (!f.has7z || !f.hasMpv)) return StartupNotice::ExtractZip;
    // libmpv だけがないのは、容量のために外している場合があるので知らせない（再生時に表示する）
    return f.archiveOk ? StartupNotice::None : StartupNotice::MissingFiles;
}

// path が dir の中にあるか（大文字小文字は区別しない。dir の末尾の区切りは任意）
inline bool IsUnderDir(const wchar_t* path, const wchar_t* dir)
{
    size_t n = wcslen(dir);
    while (n > 0 && dir[n - 1] == L'\\') n--;
    return n > 0 && _wcsnicmp(path, dir, n) == 0 && path[n] == L'\\';
}
