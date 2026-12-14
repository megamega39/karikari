#pragma once
#include <string>
#include <wchar.h>
#include "archive_utils.h"

// path が oldPath そのもの、またはその中のもの（フォルダの中か、書庫の中）なら、newPath に置き換えて true
inline bool ReplaceMovedPath(std::wstring& path, const std::wstring& oldPath, const std::wstring& newPath)
{
    if (oldPath.empty() || path.size() < oldPath.size()) return false;
    if (_wcsnicmp(path.c_str(), oldPath.c_str(), oldPath.size()) != 0) return false;
    if (path.size() > oldPath.size() && path[oldPath.size()] != L'\\' && path[oldPath.size()] != kArchiveSep)
        return false; // 名前の途中まで同じなだけ
    path = newPath + path.substr(oldPath.size());
    return true;
}
