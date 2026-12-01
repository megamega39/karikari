#include <gtest/gtest.h>
#include "initial_language.h"

TEST(InitialLanguage, SupportedLanguages) {
    const wchar_t* const cases[][2] = {
        { L"ja-JP", L"ja" }, { L"en-US", L"en" }, { L"en-GB", L"en" }, { L"ko-KR", L"ko" }, { L"es-ES", L"es" },
        { L"es-MX", L"es" }, { L"pt-BR", L"pt-BR" }, { L"pt-PT", L"pt-BR" }, { L"fr-CA", L"fr" }, { L"de-AT", L"de" },
        { L"ru-RU", L"ru" }, { L"vi-VN", L"vi" }, { L"th-TH", L"th" }, { L"ja", L"ja" }, { L"JA_jp", L"ja" },
    };
    for (auto& c : cases) EXPECT_EQ(MatchLanguage(c[0]), c[1]) << c[0];
}

TEST(InitialLanguage, Chinese) {
    for (auto s : { L"zh-CN", L"zh-SG", L"zh", L"zh-Hans", L"zh-Hans-HK" }) EXPECT_EQ(MatchLanguage(s), L"zh-CN") << s;
    for (auto s : { L"zh-TW", L"zh-HK", L"zh-MO", L"zh-Hant", L"zh-Hant-TW" }) EXPECT_EQ(MatchLanguage(s), L"zh-TW") << s;
}

TEST(InitialLanguage, FallsBackToEnglish) {
    for (auto s : { L"", L"-", L"it-IT", L"nl", L"jap", L"x-ja", L"\x3042" }) EXPECT_EQ(MatchLanguage(s), L"en") << s;
}

TEST(InitialLanguage, CodesAreExact) {
    for (auto c : kLanguageCodes) EXPECT_TRUE(IsLanguageCode(c));
    for (auto s : { L"", L"JA", L"zh", L"ja ", L"../ja" }) EXPECT_FALSE(IsLanguageCode(s)) << s;
}
