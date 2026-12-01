#pragma once
#include <windows.h>
#include <string>

// === 判定（通信なし） ===

// "v1.2.3" / "1.2.3" の形か（外から来た文字列をそのまま表示しないため）
inline bool IsVersionTag(const std::wstring& s)
{
    size_t i = (!s.empty() && (s[0] == L'v' || s[0] == L'V')) ? 1 : 0;
    if (i >= s.size() || s.size() > 20) return false;
    bool digit = false;
    for (; i < s.size(); i++) {
        if (s[i] >= L'0' && s[i] <= L'9') digit = true;
        else if (s[i] == L'.' && digit) digit = false;
        else return false;
    }
    return digit;
}

// 先頭の v を除く（表示の書式側で v を付けるため）
inline std::wstring StripVersionPrefix(const std::wstring& s)
{
    return (!s.empty() && (s[0] == L'v' || s[0] == L'V')) ? s.substr(1) : s;
}

// a > b なら正、a < b なら負、等しければ0
inline int CompareVersions(const std::wstring& a, const std::wstring& b)
{
    auto parse = [](const std::wstring& s, int parts[3]) {
        parts[0] = parts[1] = parts[2] = 0;
        const wchar_t* p = s.c_str();
        if (*p == L'v' || *p == L'V') p++;
        for (int idx = 0; *p && idx < 3; idx++) {
            parts[idx] = _wtoi(p);
            while (*p && *p != L'.') p++;
            if (*p == L'.') p++;
        }
    };
    int pa[3], pb[3];
    parse(a, pa);
    parse(b, pb);
    for (int i = 0; i < 3; i++)
        if (pa[i] != pb[i]) return (pa[i] > pb[i]) ? 1 : -1;
    return 0;
}

inline bool IsNewerVersion(const std::wstring& latest, const std::wstring& current)
{
    return IsVersionTag(latest) && CompareVersions(latest, current) > 0;
}

// 1日1回。時計が戻されていても確認が止まらないよう、日が違えば確認する
inline bool IsUpdateCheckDue(int lastDay, int today) { return lastDay != today; }

// === 通信 ===

struct UpdateResult {
    bool ok = false;
    std::wstring version; // "v1.2.1"
    std::wstring url;
};

// GitHub から最新版の情報を取る（時間がかかるので UI スレッドで呼ばない）
UpdateResult FetchLatestRelease(DWORD timeoutMs);

// 裏で確認し、終わったら hwnd へ msg を送る。結果は TakeUpdateResult で受け取る
void StartUpdateCheck(HWND hwnd, UINT msg, DWORD timeoutMs);
UpdateResult TakeUpdateResult(HWND hwnd);

// === 起動時の確認 ===
constexpr UINT WM_UPDATE_CHECKED = WM_APP + 61;
constexpr UINT_PTR kUpdateCheckTimer = 9701;

void ScheduleStartupUpdateCheck(HWND hwnd);  // ウィンドウ作成後に呼ぶ
void OnUpdateCheckTimer(HWND hwnd);
void OnStartupUpdateChecked(HWND hwnd);
void ApplyUpdateNotice(HWND hwnd);           // 設定に合わせてメニューの案内を出し入れする
