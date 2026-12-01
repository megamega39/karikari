#pragma once

// テーマの判定（Windows API に依存しない。単体テスト対象）
enum ThemeMode { ThemeLight = 0, ThemeDark = 1 };

inline int SanitizeThemeMode(int mode)
{
    return (mode >= ThemeLight && mode <= ThemeDark) ? mode : ThemeLight;
}

// ハイコントラスト中は利用者の配色を優先し、暗くしない
inline bool ResolveDark(int mode, bool highContrast)
{
    if (highContrast) return false;
    return mode == ThemeDark;
}
