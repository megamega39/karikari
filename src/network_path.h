#pragma once
#include <string>
#include <vector>

// ネットワークのパスの形の判断（Win32 に触らない。tests/test_network_path.cpp）

// \\名前 から始まる形か（\\?\ や \\.\ は違う）
inline bool IsUncPath(const std::wstring& p)
{
    return p.size() > 2 && p[0] == L'\\' && p[1] == L'\\' && p[2] != L'\\' && p[2] != L'?' && p[2] != L'.';
}

// \\名前 だけか（共有フォルダの一覧の場所。末尾の \ はあってもよい）
inline bool IsServerPath(const std::wstring& p)
{
    if (!IsUncPath(p)) return false;
    const size_t pos = p.find(L'\\', 2);
    return pos == std::wstring::npos || pos + 1 == p.size();
}

// \\名前\共有\... → \\名前
inline std::wstring ServerOf(const std::wstring& p) { return IsUncPath(p) ? p.substr(0, p.find(L'\\', 2)) : std::wstring(); }

// \\名前\共有\... → \\名前\共有（\\名前 だけなら \\名前）
inline std::wstring ShareRootOf(const std::wstring& p)
{
    if (!IsUncPath(p)) return {};
    if (IsServerPath(p)) return ServerOf(p);
    return p.substr(0, p.find(L'\\', p.find(L'\\', 2) + 1));
}

// 人が入れた文字（NAS、\\NAS、\\NAS\共有、//NAS、smb://NAS/共有）を \\ から始まる形にする。使えなければ空
inline std::wstring ParseNetworkInput(std::wstring s)
{
    const wchar_t* blank = L" \t\r\n\"";
    s.erase(0, s.find_first_not_of(blank)); // 全部空白なら npos で全部消える
    if (s.empty()) return {};
    s.erase(s.find_last_not_of(blank) + 1);
    if (s.size() > 4 && _wcsnicmp(s.c_str(), L"smb:", 4) == 0) s.erase(0, 4);
    for (auto& c : s) if (c == L'/') c = L'\\';
    s.erase(0, s.find_first_not_of(L'\\'));
    while (!s.empty() && s.back() == L'\\') s.pop_back();
    if (s.empty() || s[0] == L'.' || s[0] == L'?') return {};
    if (s.find_first_of(L":*?\"<>|") != std::wstring::npos) return {};
    if (s.substr(0, s.find(L'\\')).find(L' ') != std::wstring::npos) return {}; // 名前に空白は使えない（共有名には使える）
    return L"\\\\" + s;
}

// 設定に入れる形（| 区切り）との変換
inline std::vector<std::wstring> SplitServerList(const std::wstring& s)
{
    std::vector<std::wstring> out;
    for (size_t pos = 0; pos <= s.size();)
    {
        size_t next = s.find(L'|', pos);
        if (next == std::wstring::npos) next = s.size();
        const std::wstring one = s.substr(pos, next - pos);
        if (IsServerPath(one)) out.push_back(ServerOf(one));
        pos = next + 1;
    }
    return out;
}
inline std::wstring JoinServerList(const std::vector<std::wstring>& list)
{
    std::wstring s;
    for (auto& one : list) s += (s.empty() ? L"" : L"|") + one;
    return s;
}
