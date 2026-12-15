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
        if (n.code == MouseCode::Gesture)
            v[0].keys.push_back(MakeGestureCombo(GestureFromString(L"DRUL")));
        else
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
    ASSERT_EQ(back.size(), 2u); // 戻るボタンとジェスチャー ←
    EXPECT_TRUE(back[0].mouse == MouseCode::X1);
    EXPECT_TRUE(back[1].mouse == MouseCode::Gesture);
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

// === マウスジェスチャー ===
TEST(Gesture, StringRoundTrip) {
    EXPECT_EQ(GestureFromString(L"DR"), 3u * 5 + 2);
    EXPECT_EQ(GestureToString(GestureFromString(L"ULDR")), L"ULDR");
    EXPECT_EQ(GestureArrows(GestureFromString(L"DR")), L"↓→");
    EXPECT_EQ(GestureFromString(L""), 0u);
    EXPECT_EQ(GestureFromString(L"DX"), 0u);
    EXPECT_EQ(GestureFromString(L"UDUDU"), 0u); // 5画は長すぎる
    EXPECT_EQ(GestureStrokeCount(GestureFromString(L"LUR")), 3);
}

TEST(Gesture, TrackerStrokes) {
    GestureTracker t;
    t.Start({ 100, 100 });
    EXPECT_FALSE(t.Feed({ 110, 105 }, 20)); // しきい値まで動いていない
    EXPECT_FALSE(t.HasStroke());
    EXPECT_TRUE(t.Feed({ 100, 125 }, 20));  // 下
    EXPECT_FALSE(t.Feed({ 102, 160 }, 20)); // 下が続く間は1画
    EXPECT_TRUE(t.Feed({ 140, 170 }, 20));  // 斜めでも横が大きいので右
    EXPECT_EQ(GestureToString(t.code), L"DR");
    EXPECT_FALSE(t.tooLong);
}

TEST(Gesture, TrackerTooLong) {
    GestureTracker t;
    t.Start({ 0, 0 });
    POINT p = { 0, 0 };
    const int moves[5][2] = { { 0, -30 }, { 30, 0 }, { 0, 30 }, { -30, 0 }, { 0, -30 } };
    for (auto& m : moves) { p.x += m[0]; p.y += m[1]; t.Feed(p, 20); }
    EXPECT_TRUE(t.tooLong);
    EXPECT_TRUE(t.HasStroke());
    EXPECT_EQ(GestureToString(t.code), L"URDL");
}

TEST(Gesture, AssignableAndText) {
    EXPECT_TRUE(IsAssignable(MakeGestureCombo(GestureFromString(L"L"))));
    EXPECT_FALSE(IsAssignable(MakeGestureCombo(0)));
    KeyCombo withCtrl = MakeGestureCombo(GestureFromString(L"L"));
    withCtrl.ctrl = true;
    EXPECT_FALSE(IsAssignable(withCtrl));
    EXPECT_EQ(ComboToString(MakeGestureCombo(GestureFromString(L"DR"))), L"Gesture ↓→");
}

TEST(Gesture, Defaults) {
    auto v = DefaultKeyBindings();
    auto G = [](const wchar_t* s) { return MakeGestureCombo(GestureFromString(s)); };
    EXPECT_EQ(FindActionIn(v, G(L"L")), L"nav_back");
    EXPECT_EQ(FindActionIn(v, G(L"R")), L"nav_forward");
    EXPECT_EQ(FindActionIn(v, G(L"U")), L"prev_archive");
    EXPECT_EQ(FindActionIn(v, G(L"D")), L"next_archive");
    EXPECT_EQ(FindActionIn(v, G(L"UD")), L"nav_up");
    EXPECT_EQ(FindActionIn(v, G(L"DL")), L"last_page");  // 左が次の向きに合わせる
    EXPECT_EQ(FindActionIn(v, G(L"DR")), L"first_page");
    EXPECT_EQ(CollectGestures(v).size(), 7u); // 全画面・更新・↓→・↓← は付けない
}

// ジェスチャーのボタンの設定（範囲外は右）
TEST(Gesture, ButtonSetting) {
    EXPECT_TRUE(GestureUsesRight(kGestureButtonRight));
    EXPECT_FALSE(GestureUsesLeft(kGestureButtonRight));
    EXPECT_FALSE(GestureUsesRight(kGestureButtonLeft));
    EXPECT_TRUE(GestureUsesLeft(kGestureButtonLeft));
    EXPECT_TRUE(GestureUsesRight(kGestureButtonBoth));
    EXPECT_TRUE(GestureUsesLeft(kGestureButtonBoth));
    EXPECT_EQ(SanitizeGestureButton(7), kGestureButtonRight);
    EXPECT_EQ(SanitizeGestureButton(-1), kGestureButtonRight);
    EXPECT_TRUE(GestureUsesRight(7));
    EXPECT_FALSE(GestureUsesLeft(7));
}

// 軌跡の色の設定（初期と範囲外は赤）
TEST(Gesture, ColorSetting) {
    EXPECT_EQ(SanitizeGestureColor(kGestureColorOrange), kGestureColorOrange);
    EXPECT_EQ(SanitizeGestureColor(kGestureColorSystem), kGestureColorSystem);
    EXPECT_EQ(SanitizeGestureColor(kGestureColorCount), kGestureColorRed);
    EXPECT_EQ(SanitizeGestureColor(-1), kGestureColorRed);
    EXPECT_EQ(AppSettings{}.gestureColor, kGestureColorRed);
}

// 設定画面の一覧: 画の少ない順、同じ画数なら ↑→↓← の順
TEST(Gesture, CollectOrder) {
    auto v = DefaultKeyBindings();
    auto rows = CollectGestures(v);
    ASSERT_EQ(rows.size(), 7u);
    std::wstring order;
    for (auto& r : rows) order += GestureToString(r.code) + L" ";
    EXPECT_EQ(order, L"U R D L UD DR DL ");
    EXPECT_EQ(v[rows[0].binding].action, L"prev_archive");
}

// 付け替え・外す・初期値に戻す（キーの割り当ては残る）
TEST(Gesture, AssignRemoveReset) {
    auto v = DefaultKeyBindings();
    auto indexOf = [&v](const wchar_t* a) { for (size_t i = 0; i < v.size(); i++) if (v[i].action == a) return i; return (size_t)-1; };
    const size_t refresh = indexOf(L"refresh"), back = indexOf(L"nav_back");
    const size_t refreshKeys = v[refresh].keys.size();
    const UINT L_ = GestureFromString(L"L");

    AssignGesture(v, L_, refresh); // ← を「更新」へ
    EXPECT_EQ(FindGestureOwner(v, L_), (int)refresh);
    EXPECT_EQ(v[refresh].keys.size(), refreshKeys + 1);

    RemoveGesture(v, L_);
    EXPECT_EQ(FindGestureOwner(v, L_), -1);

    AssignGesture(v, GestureFromString(L"URDL"), back);
    ResetGestureBindings(v);
    EXPECT_EQ(FindGestureOwner(v, L_), (int)back);
    EXPECT_EQ(FindGestureOwner(v, GestureFromString(L"URDL")), -1);
    EXPECT_EQ(v[refresh].keys.size(), refreshKeys);
    EXPECT_EQ(CollectGestures(v).size(), 7u);
}

// 版 3 のファイル: ジェスチャーを補う。別の操作に付けたジェスチャーは取らない。保存し直しても二重にならない
TEST(Gesture, MigratesFromV3) {
    auto G = [](const wchar_t* s) { return MakeGestureCombo(GestureFromString(s)); };
    const std::wstring json = L"{ \"_version\": 3, \"refresh\": [ { \"vk\": 116 } ] }";
    auto v = ParseKeyBindings(json);
    EXPECT_EQ(FindActionIn(v, G(L"L")), L"nav_back");
    EXPECT_EQ(FindActionIn(v, G(L"UD")), L"nav_up");
    auto v2 = ParseKeyBindings(SerializeKeyBindings(v));
    for (size_t i = 0; i < v.size(); i++) EXPECT_EQ(v[i].keys.size(), v2[i].keys.size()) << i;
    EXPECT_EQ(FindActionIn(v2, G(L"D")), L"next_archive");

    // 今の版で自分で外したら補わない
    auto v4 = ParseKeyBindings(L"{ \"_version\": 5, \"nav_back\": [ ] }");
    EXPECT_EQ(FindActionIn(v4, G(L"L")), L"");

    // 版 3 で ← を別の操作に付けていれば、戻るには足さない
    auto v5 = ParseKeyBindings(L"{ \"_version\": 3, \"nav_back\": [ { \"vk\": 0, \"mouse\": \"x1\" } ], "
                               L"\"next_page\": [ { \"vk\": 0, \"mouse\": \"gesture\", \"gesture\": \"L\" } ] }");
    EXPECT_EQ(FindActionIn(v5, G(L"L")), L"next_page");
    size_t count = 0;
    for (auto& kb : v5) for (auto& k : kb.keys) count += SameCombo(k, G(L"L"));
    EXPECT_EQ(count, 1u);
}

// 版 4（開発中の初期値）: 元の操作に付いたままの古い初期値は新しい初期値に入れ替える。
// 自分で付け替えたものは残し、自分で外した ← は戻さない
TEST(Gesture, MigratesFromV4) {
    auto G = [](const wchar_t* s) { return MakeGestureCombo(GestureFromString(s)); };
    auto g = [](const wchar_t* s) {
        return std::wstring(L"{ \"vk\": 0, \"mouse\": \"gesture\", \"gesture\": \"") + s + L"\" }";
    };
    const std::wstring json = L"{ \"_version\": 4, "
        L"\"nav_back\": [ ], "
        L"\"nav_up\": [ " + g(L"U") + L" ], "
        L"\"fullscreen\": [ " + g(L"D") + L" ], "
        L"\"next_archive\": [ " + g(L"DR") + L" ], "
        L"\"prev_archive\": [ " + g(L"DL") + L" ], "
        L"\"refresh\": [ " + g(L"UD") + L" ], "
        L"\"zoom_in\": [ " + g(L"RL") + L" ] }";
    auto v = ParseKeyBindings(json);
    EXPECT_EQ(FindActionIn(v, G(L"U")), L"prev_archive");
    EXPECT_EQ(FindActionIn(v, G(L"D")), L"next_archive");
    EXPECT_EQ(FindActionIn(v, G(L"UD")), L"nav_up");
    EXPECT_EQ(FindActionIn(v, G(L"DR")), L"first_page");  // 次の書庫の古い初期値から入れ替わる
    EXPECT_EQ(FindActionIn(v, G(L"DL")), L"last_page");
    EXPECT_EQ(FindActionIn(v, G(L"L")), L"");        // 自分で外した
    EXPECT_EQ(FindActionIn(v, G(L"R")), L"nav_forward");
    EXPECT_EQ(FindActionIn(v, G(L"RL")), L"zoom_in"); // 自分で付けた

    // ↑ を自分で別の操作に付け替えていたら、前の書庫には足さない
    // （版 4 のファイルはどの操作も書いてあるので、前の書庫も書いておく）
    auto v2 = ParseKeyBindings(L"{ \"_version\": 4, \"zoom_in\": [ " + g(L"U") + L" ], "
                               L"\"prev_archive\": [ { \"vk\": 38 }, " + g(L"DL") + L" ] }");
    EXPECT_EQ(FindActionIn(v2, G(L"U")), L"zoom_in");
}

// 版 5: 最初・最後のページのジェスチャーだけ足す。自分で外した ← は戻さず、↓← を別の操作に付けていれば取らない
TEST(Gesture, MigratesFromV5) {
    auto G = [](const wchar_t* s) { return MakeGestureCombo(GestureFromString(s)); };
    auto v = ParseKeyBindings(L"{ \"_version\": 5, \"nav_back\": [ ], "
                              L"\"zoom_in\": [ { \"vk\": 0, \"mouse\": \"gesture\", \"gesture\": \"DL\" } ], "
                              L"\"first_page\": [ { \"vk\": 36 } ], \"last_page\": [ { \"vk\": 35 } ] }");
    EXPECT_EQ(FindActionIn(v, G(L"L")), L"");
    EXPECT_EQ(FindActionIn(v, G(L"DL")), L"zoom_in");
    EXPECT_EQ(FindActionIn(v, G(L"DR")), L"first_page");
}

// 版 6: 最初・最後のページの ↑← ↑→ が元のままなら ↓← ↓→ に替える。自分で付け替えた方は残す
TEST(Gesture, MigratesFromV6) {
    auto G = [](const wchar_t* s) { return MakeGestureCombo(GestureFromString(s)); };
    auto g = [](const wchar_t* s) {
        return std::wstring(L"{ \"vk\": 0, \"mouse\": \"gesture\", \"gesture\": \"") + s + L"\" }";
    };
    auto v = ParseKeyBindings(L"{ \"_version\": 6, "
                              L"\"first_page\": [ { \"vk\": 36 }, " + g(L"UL") + L" ], "
                              L"\"last_page\": [ { \"vk\": 35 }, " + g(L"LR") + L" ] }");
    EXPECT_EQ(FindActionIn(v, G(L"UL")), L"");
    EXPECT_EQ(FindActionIn(v, G(L"DR")), L"first_page");
    EXPECT_EQ(FindActionIn(v, G(L"LR")), L"last_page"); // 自分で付けた
    EXPECT_EQ(FindActionIn(v, G(L"DL")), L"last_page");
}

// 版 2 で、その操作を別の動作に割り当て済みなら足さない
TEST(InputMatch, MiddleWheelDoesNotStealOnMigrate) {
    const std::wstring json = L"{ \"_version\": 2, \"next_page\": [ { \"vk\": 0, \"mouse\": \"mid_wheel_down\" } ] }";
    auto v = ParseKeyBindings(json);
    EXPECT_EQ(FindActionIn(v, MakeMouseCombo(MouseCode::MidWheelDown)), L"next_page");
    EXPECT_EQ(FindActionIn(v, MakeMouseCombo(MouseCode::MidWheelUp)), L"zoom_in_smooth");
}
