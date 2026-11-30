// settings.cpp からテスト可能な関数を抽出したテスト用ソース
// 本体の settings.cpp と同じロジックだが、テスト環境で独立動作する

#include "app.h"
#include "settings.h"
#include "input_utils.h"

static std::vector<KeyBinding> g_keyBindings;

std::vector<KeyBinding>& GetKeyBindings() { return g_keyBindings; }

std::wstring KeyComboToString(const KeyCombo& kc) { return ComboToString(kc); }

std::wstring KeyBindingToString(const KeyBinding& kb)
{
    std::wstring result;
    for (size_t i = 0; i < kb.keys.size(); i++)
    {
        if (i > 0) result += L", ";
        result += KeyComboToString(kb.keys[i]);
    }
    return result;
}

std::wstring FindAction(const KeyCombo& kc) { return FindActionIn(g_keyBindings, kc); }

std::wstring FindAction(UINT vk, bool ctrl, bool shift, bool alt)
{
    return FindAction(KeyCombo{ vk, ctrl, shift, alt });
}

void InitDefaultKeyBindings() { g_keyBindings = DefaultKeyBindings(); }

// テスト未使用だがリンクに必要なスタブ
void LoadKeyBindings() {}
void SaveKeyBindings() {}
bool LoadSettings(AppSettings&) { return false; }
bool SaveSettings(const AppSettings&) { return false; }
std::wstring GetSettingsPath() { return L""; }
void ShowSettingsDialog(HWND) {}
const AppSettings& GetCachedSettings() { static AppSettings s; return s; }
void InvalidateSettingsCache() {}
