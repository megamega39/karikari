#pragma once
#include <cwctype>
#include <string>

// 対応している言語のコード（i18n.cpp の一覧と同じ）
inline const wchar_t* const kLanguageCodes[] = {
    L"ja", L"en", L"zh-CN", L"zh-TW", L"ko", L"es", L"pt-BR", L"fr", L"de", L"ru", L"vi", L"th"
};

inline bool IsLanguageCode(const std::wstring& code)
{
    for (auto c : kLanguageCodes)
        if (code == c) return true;
    return false;
}

// Windows のロケール名（"ja-JP"、"zh-Hant-HK" など）を、対応している言語に対応付ける。なければ英語
inline std::wstring MatchLanguage(const std::wstring& locale)
{
    std::wstring s;
    for (wchar_t c : locale) s += (c == L'_') ? L'-' : (wchar_t)towlower(c);
    const std::wstring lang = s.substr(0, s.find(L'-'));
    auto has = [&s](const wchar_t* part) { return (s + L"-").find(std::wstring(L"-") + part + L"-") != std::wstring::npos; };

    if (lang == L"zh")
    {
        if (has(L"hans")) return L"zh-CN";
        return (has(L"hant") || has(L"tw") || has(L"hk") || has(L"mo")) ? L"zh-TW" : L"zh-CN";
    }
    if (lang == L"pt") return L"pt-BR";
    return IsLanguageCode(lang) ? lang : L"en";
}
