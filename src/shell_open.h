#pragma once
#include <windows.h>
#include <string>

constexpr wchar_t kReleasesUrl[] = L"https://github.com/megamega39/karikari/releases/";

// 開いてよい URL か（このアプリの配布ページだけ）
inline bool IsReleaseUrl(const std::wstring& url)
{
    // 文字も制限する（コマンドラインに入れるため、空白や引用符を通さない）
    return url.rfind(kReleasesUrl, 0) == 0 && url.find(L"..") == std::wstring::npos
        && url.find_first_not_of(L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-._/:") == std::wstring::npos;
}

// 登録されたコマンド（例: "chrome.exe" --single-argument %1）に URL を入れる。入れる場所がなければ空
inline std::wstring BuildBrowserCommand(std::wstring command, const std::wstring& url)
{
    const size_t at = command.find(L"%1");
    if (at == std::wstring::npos) return {};
    return command.replace(at, 2, url);
}

// 配布ページを表示している窓のタイトルか（例: "Release v1.2.0 · megamega39/karikari · GitHub - Google Chrome"）
inline bool IsReleasePageTitle(const std::wstring& title)
{
    return title.find(L"megamega39/karikari") != std::wstring::npos;
}

// 配布ページを既定のブラウザで開く。UI スレッドから、操作を受けたその場で呼ぶ。
// 起動できなければ URL を表示する
void OpenReleasePage(const std::wstring& url);

constexpr UINT WM_OPEN_PAGE_FAILED = WM_APP + 62;
void OnOpenPageFailed(HWND hwnd); // メインウィンドウが受けて呼ぶ
