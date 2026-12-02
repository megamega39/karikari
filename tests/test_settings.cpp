#include <gtest/gtest.h>

// settings.cpp の非static関数をテストするために必要なヘッダ
#include "app.h"
#include "settings.h"
#include "input_utils.h"

// settings.cpp が参照するグローバル（test_main.cpp で定義済み）
extern AppState g_app;

// === KeyComboToString ===

TEST(KeyComboToString, SimpleArrowKey) {
    KeyCombo kc = { VK_LEFT, false, false, false };
    std::wstring result = KeyComboToString(kc);
    // VK_LEFT → "←"
    EXPECT_FALSE(result.empty());
    EXPECT_EQ(result.find(L"Ctrl"), std::wstring::npos); // Ctrlなし
}

TEST(KeyComboToString, CtrlPlusC) {
    KeyCombo kc = { 'C', true, false, false };
    std::wstring result = KeyComboToString(kc);
    EXPECT_NE(result.find(L"Ctrl+"), std::wstring::npos);
    EXPECT_NE(result.find(L"C"), std::wstring::npos);
}

TEST(KeyComboToString, CtrlShiftPlusR) {
    KeyCombo kc = { 'R', true, true, false };
    std::wstring result = KeyComboToString(kc);
    EXPECT_NE(result.find(L"Ctrl+"), std::wstring::npos);
    EXPECT_NE(result.find(L"Shift+"), std::wstring::npos);
    EXPECT_NE(result.find(L"R"), std::wstring::npos);
}

TEST(KeyComboToString, AltPlusArrow) {
    KeyCombo kc = { VK_LEFT, false, false, true };
    std::wstring result = KeyComboToString(kc);
    EXPECT_NE(result.find(L"Alt+"), std::wstring::npos);
}

TEST(KeyComboToString, FunctionKey) {
    KeyCombo kc = { VK_F11, false, false, false };
    std::wstring result = KeyComboToString(kc);
    EXPECT_EQ(result, L"F11");
}

TEST(KeyComboToString, F1Key) {
    KeyCombo kc = { VK_F1, false, false, false };
    std::wstring result = KeyComboToString(kc);
    EXPECT_EQ(result, L"F1");
}

TEST(KeyComboToString, F12Key) {
    KeyCombo kc = { VK_F12, false, false, false };
    std::wstring result = KeyComboToString(kc);
    EXPECT_EQ(result, L"F12");
}

TEST(KeyComboToString, SpaceKey) {
    KeyCombo kc = { VK_SPACE, false, false, false };
    EXPECT_EQ(KeyComboToString(kc), L"Space");
}

TEST(KeyComboToString, EnterKey) {
    KeyCombo kc = { VK_RETURN, false, false, false };
    EXPECT_EQ(KeyComboToString(kc), L"Enter");
}

TEST(KeyComboToString, DeleteKey) {
    KeyCombo kc = { VK_DELETE, false, false, false };
    EXPECT_EQ(KeyComboToString(kc), L"Delete");
}

TEST(KeyComboToString, HomeKey) {
    KeyCombo kc = { VK_HOME, false, false, false };
    EXPECT_EQ(KeyComboToString(kc), L"Home");
}

TEST(KeyComboToString, EndKey) {
    KeyCombo kc = { VK_END, false, false, false };
    EXPECT_EQ(KeyComboToString(kc), L"End");
}

TEST(KeyComboToString, AllModifiers) {
    KeyCombo kc = { 'A', true, true, true };
    std::wstring result = KeyComboToString(kc);
    EXPECT_NE(result.find(L"Ctrl+"), std::wstring::npos);
    EXPECT_NE(result.find(L"Shift+"), std::wstring::npos);
    EXPECT_NE(result.find(L"Alt+"), std::wstring::npos);
    EXPECT_NE(result.find(L"A"), std::wstring::npos);
}

// === KeyBindingToString ===

TEST(KeyBindingToString, SingleKey) {
    KeyBinding kb;
    kb.action = L"test";
    kb.label = L"Test";
    kb.keys = { { VK_F5, false, false, false } };
    std::wstring result = KeyBindingToString(kb);
    EXPECT_EQ(result, L"F5");
}

TEST(KeyBindingToString, MultipleKeys) {
    KeyBinding kb;
    kb.action = L"zoom_in";
    kb.label = L"Zoom In";
    kb.keys = { { VK_OEM_PLUS, true, false, false }, { VK_ADD, true, false, false } };
    std::wstring result = KeyBindingToString(kb);
    // "Ctrl++, Ctrl+Num+" のような形式
    EXPECT_NE(result.find(L", "), std::wstring::npos);
}

TEST(KeyBindingToString, EmptyKeys) {
    KeyBinding kb;
    kb.action = L"test";
    kb.label = L"Test";
    kb.keys = {};
    EXPECT_EQ(KeyBindingToString(kb), L"");
}

// === InitDefaultKeyBindings + FindAction ===

TEST(FindAction, DefaultBindings_F11IsFullscreen) {
    InitDefaultKeyBindings();
    EXPECT_EQ(FindAction(VK_F11, false, false, false), L"fullscreen");
}

TEST(FindAction, DefaultBindings_CtrlCIsCopyImage) {
    InitDefaultKeyBindings();
    EXPECT_EQ(FindAction('C', true, false, false), L"copy_image");
}

TEST(FindAction, DefaultBindings_SpaceIsPlayPause) {
    InitDefaultKeyBindings();
    EXPECT_EQ(FindAction(VK_SPACE, false, false, false), L"play_pause");
}

TEST(FindAction, DefaultBindings_LeftArrowIsPrevPage) {
    InitDefaultKeyBindings();
    EXPECT_EQ(FindAction(VK_LEFT, false, false, false), L"prev_page");
}

TEST(FindAction, DefaultBindings_AltLeftIsNavBack) {
    InitDefaultKeyBindings();
    EXPECT_EQ(FindAction(VK_LEFT, false, false, true), L"nav_back");
}

TEST(FindAction, NoMatch) {
    InitDefaultKeyBindings();
    // Ctrl+Shift+Alt+F12 は登録されていない
    EXPECT_EQ(FindAction(VK_F12, true, true, true), L"");
}

TEST(FindAction, ModifierMismatch) {
    InitDefaultKeyBindings();
    // F11 は修飾キーなし。Ctrl+F11 は未登録
    EXPECT_EQ(FindAction(VK_F11, true, false, false), L"");
}

TEST(FindAction, DefaultBindings_F5IsRefresh) {
    InitDefaultKeyBindings();
    EXPECT_EQ(FindAction(VK_F5, false, false, false), L"refresh");
}

TEST(FindAction, DefaultBindings_F1IsHelp) {
    InitDefaultKeyBindings();
    EXPECT_EQ(FindAction(VK_F1, false, false, false), L"help");
}

// === マウス・特殊キー割り当て ===

static const KeyBinding& BindingOf(const std::vector<KeyBinding>& v, const wchar_t* action) {
    for (auto& kb : v) if (kb.action == action) return kb;
    static KeyBinding empty;
    return empty;
}

TEST(InputNames, SpecialKeysAndMouse) {
    EXPECT_EQ(VkToString(VK_F13), L"F13");
    EXPECT_EQ(VkToString(VK_F24), L"F24");
    EXPECT_EQ(VkToString(VK_NUMPAD5), L"Num5");
    EXPECT_EQ(VkToString(VK_MEDIA_PLAY_PAUSE), L"Media Play/Pause");
    EXPECT_NE(VkToString(0xFE), L"?");
    EXPECT_EQ(ComboToString(MakeMouseCombo(MouseCode::X1, true)), L"Ctrl+Back button");
}

TEST(InputMatch, MouseDefaults) {
    InitDefaultKeyBindings();
    EXPECT_EQ(FindAction(MakeMouseCombo(MouseCode::WheelUp)), L"prev_page");
    EXPECT_EQ(FindAction(MakeMouseCombo(MouseCode::WheelDown, true)), L"zoom_out_smooth");
    EXPECT_EQ(FindAction(MakeMouseCombo(MouseCode::X1)), L"nav_back");
    EXPECT_EQ(FindAction(MakeMouseCombo(MouseCode::DoubleClick)), L"fullscreen");
    EXPECT_EQ(FindAction(MakeMouseCombo(MouseCode::Middle)), L"");
}

TEST(InputMatch, DefaultsHaveNoDuplicates) {
    std::vector<KeyCombo> all;
    for (auto& kb : DefaultKeyBindings())
        for (auto& kc : kb.keys) {
            for (auto& other : all) EXPECT_FALSE(SameCombo(kc, other));
            all.push_back(kc);
        }
}

TEST(InputMatch, Assignable) {
    EXPECT_FALSE(IsAssignable(MakeMouseCombo(MouseCode::Left)));
    EXPECT_FALSE(IsAssignable(MakeMouseCombo(MouseCode::Right)));
    EXPECT_TRUE(IsAssignable(MakeMouseCombo(MouseCode::Left, true)));
    EXPECT_TRUE(IsAssignable(MakeMouseCombo(MouseCode::DoubleClick)));
    EXPECT_FALSE(IsAssignable(MakeMouseCombo(MouseCode::DoubleClick, true)));
    EXPECT_FALSE(IsAssignable(KeyCombo{}));
}

TEST(InputJson, RoundTripAllMouseCodes) {
    auto v = DefaultKeyBindings();
    v[0].keys.clear();
    for (auto& n : kMouseCodeNames)
        v[0].keys.push_back(MakeMouseCombo(n.code, n.code != MouseCode::DoubleClick));
    auto r = ParseKeyBindings(SerializeKeyBindings(v));
    ASSERT_EQ(r.size(), v.size());
    for (size_t i = 0; i < v.size(); i++) {
        ASSERT_EQ(r[i].keys.size(), v[i].keys.size());
        for (size_t j = 0; j < v[i].keys.size(); j++)
            EXPECT_TRUE(SameCombo(r[i].keys[j], v[i].keys[j]));
    }
}

TEST(InputJson, V1KeepsKeysAndAddsMouse) {
    auto r = ParseKeyBindings(LR"({ "prev_page": [ { "vk": 65, "ctrl": true, "shift": false, "alt": false } ], "nav_back": [ ] })");
    auto& prev = BindingOf(r, L"prev_page").keys;
    ASSERT_EQ(prev.size(), 2u);
    EXPECT_EQ(prev[0].vk, 65u);
    EXPECT_TRUE(prev[0].ctrl);
    EXPECT_TRUE(prev[1].mouse == MouseCode::WheelUp);
    auto& back = BindingOf(r, L"nav_back").keys;
    ASSERT_EQ(back.size(), 1u);
    EXPECT_TRUE(back[0].mouse == MouseCode::X1);
}

TEST(InputJson, V2KeepsEmptyAndDropsInvalid) {
    auto r = ParseKeyBindings(LR"({ "_version": 2, "prev_page": [ ], "next_page": [ { "vk": 0, "mouse": "left" }, { "vk": 0, "mouse": "unknown" } ] })");
    EXPECT_TRUE(BindingOf(r, L"prev_page").keys.empty());
    EXPECT_TRUE(BindingOf(r, L"next_page").keys.empty());
}

TEST(InputWheel, AccumulatesHighResolution) {
    int acc = 0;
    EXPECT_EQ(TakeWheelSteps(acc, 60), 0);
    EXPECT_EQ(TakeWheelSteps(acc, 60), 1);
    EXPECT_EQ(TakeWheelSteps(acc, 250), 2);
    EXPECT_EQ(TakeWheelSteps(acc, -120), -1); // 反転時は端数を捨てる
    EXPECT_EQ(acc, 0);
}

// ホイールを押し込みながら回すと拡大・縮小
TEST(InputMatch, MiddleWheelZoomDefaults) {
    InitDefaultKeyBindings();
    EXPECT_EQ(FindAction(MakeMouseCombo(MouseCode::MidWheelUp)), L"zoom_in_smooth");
    EXPECT_EQ(FindAction(MakeMouseCombo(MouseCode::MidWheelDown)), L"zoom_out_smooth");
    EXPECT_EQ(FindAction(MakeMouseCombo(MouseCode::WheelUp, true)), L"zoom_in_smooth"); // Ctrl+ホイールも残る
}

// 版 2 のファイル: 自分で変えた割り当ては保ち、中ボタン+ホイールを補う
TEST(InputMatch, MiddleWheelMigratesFromV2) {
    const std::wstring json = L"{ \"_version\": 2, \"zoom_in_smooth\": [ { \"vk\": 0, \"mouse\": \"wheel_up\", \"ctrl\": true } ], "
                              L"\"zoom_out_smooth\": [ { \"vk\": 0, \"mouse\": \"wheel_down\", \"ctrl\": true } ], "
                              L"\"next_page\": [ { \"vk\": 39 } ] }";
    auto v = ParseKeyBindings(json);
    EXPECT_EQ(FindActionIn(v, MakeMouseCombo(MouseCode::MidWheelUp)), L"zoom_in_smooth");
    EXPECT_EQ(FindActionIn(v, MakeMouseCombo(MouseCode::MidWheelDown)), L"zoom_out_smooth");
    EXPECT_EQ(FindActionIn(v, MakeMouseCombo(MouseCode::WheelDown)), L""); // next_page は → だけにしてある
    // 保存し直すと版 3 になり、読み直しても同じ（補ったものが二重にならない）
    auto v2 = ParseKeyBindings(SerializeKeyBindings(v));
    for (size_t i = 0; i < v.size(); i++) EXPECT_EQ(v[i].keys.size(), v2[i].keys.size()) << i;
    // 版 3 で自分で外したら補わない
    auto v3 = ParseKeyBindings(L"{ \"_version\": 3, \"zoom_in_smooth\": [ ] }");
    EXPECT_EQ(FindActionIn(v3, MakeMouseCombo(MouseCode::MidWheelUp)), L"");
}

// 版 2 で、その操作を別の動作に割り当て済みなら足さない
TEST(InputMatch, MiddleWheelDoesNotStealOnMigrate) {
    const std::wstring json = L"{ \"_version\": 2, \"next_page\": [ { \"vk\": 0, \"mouse\": \"mid_wheel_down\" } ] }";
    auto v = ParseKeyBindings(json);
    EXPECT_EQ(FindActionIn(v, MakeMouseCombo(MouseCode::MidWheelDown)), L"next_page");
    EXPECT_EQ(FindActionIn(v, MakeMouseCombo(MouseCode::MidWheelUp)), L"zoom_in_smooth");
}
