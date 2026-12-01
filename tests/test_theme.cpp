#include <gtest/gtest.h>
#include "settings.h"
#include "theme_rule.h"

TEST(Theme, DefaultIsLight) { EXPECT_EQ(AppSettings().theme, ThemeLight); }

TEST(Theme, OutOfRangeBecomesLight) {
    for (int m : { -1, 2, 3, 100, -2147483647 }) EXPECT_EQ(SanitizeThemeMode(m), ThemeLight) << m;
    for (int m : { 0, 1 }) EXPECT_EQ(SanitizeThemeMode(m), m);
}

TEST(Theme, ResolveDark) {
    EXPECT_FALSE(ResolveDark(ThemeLight, false));
    EXPECT_TRUE(ResolveDark(ThemeDark, false));
    for (int m : { 0, 1 }) EXPECT_FALSE(ResolveDark(m, true)); // ハイコントラスト
}
