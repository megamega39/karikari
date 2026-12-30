#pragma once
// 入力割り当ての純粋関数（本体とテストで共用）
#include "settings.h"
#include "utils.h"
#include <algorithm>

constexpr int kKeyBindingsVersion = 7; // 2: マウス割り当て追加 3: 中ボタン+ホイールで拡大・縮小 4: マウスジェスチャー 5: ジェスチャーの初期値を見直し 6: 最初・最後のページのジェスチャー 7: それを ↓← ↓→ に

struct MouseCodeName { MouseCode code; const wchar_t* id; const wchar_t* fallback; };

// id は keybindings.json と i18n キー（input.<id>）の両方で使う
inline constexpr MouseCodeName kMouseCodeNames[] = {
    { MouseCode::Left,        L"left",       L"Left click" },
    { MouseCode::Right,       L"right",      L"Right click" },
    { MouseCode::Middle,      L"middle",     L"Middle button" },
    { MouseCode::X1,          L"x1",         L"Back button" },
    { MouseCode::X2,          L"x2",         L"Forward button" },
    { MouseCode::WheelUp,     L"wheel_up",   L"Wheel up" },
    { MouseCode::WheelDown,   L"wheel_down", L"Wheel down" },
    { MouseCode::TiltLeft,    L"tilt_left",  L"Tilt left" },
    { MouseCode::TiltRight,   L"tilt_right", L"Tilt right" },
    { MouseCode::DoubleClick, L"dblclick",   L"Double-click" },
    { MouseCode::MidWheelUp,  L"mid_wheel_up",   L"Middle + wheel up" },
    { MouseCode::MidWheelDown, L"mid_wheel_down", L"Middle + wheel down" },
    { MouseCode::Gesture,     L"gesture",    L"Gesture" },
};

// === マウスジェスチャー ===
// 向きの並びを 5 進の数にする（1画目が一番上の桁）。U=1 R=2 D=3 L=4、0 は「画なし」
constexpr int kGestureMaxStrokes = 4;
enum GestureDir { kGestureNone = 0, kGestureUp = 1, kGestureRight = 2, kGestureDown = 3, kGestureLeft = 4 };

inline int GestureStrokeCount(UINT code)
{
    int n = 0;
    for (; code; code /= 5) n++;
    return n;
}

inline int GestureLastDir(UINT code) { return (int)(code % 5); }

// "DR" → 数。知らない文字や長すぎる時は 0
inline UINT GestureFromString(const std::wstring& s)
{
    if (s.empty() || (int)s.size() > kGestureMaxStrokes) return 0;
    UINT code = 0;
    for (wchar_t c : s)
    {
        const int d = c == L'U' ? kGestureUp : c == L'R' ? kGestureRight : c == L'D' ? kGestureDown : c == L'L' ? kGestureLeft : 0;
        if (!d) return 0;
        code = code * 5 + d;
    }
    return code;
}

// 数 → 文字（JSON 用は "URDL"、表示用は矢印）
inline std::wstring GestureToChars(UINT code, const wchar_t* chars)
{
    std::wstring r;
    for (; code; code /= 5)
    {
        const int d = (int)(code % 5);
        if (!d) return L""; // 途中に 0 がある数は壊れている
        r.insert(r.begin(), chars[d - 1]);
    }
    return r;
}
inline std::wstring GestureToString(UINT code) { return GestureToChars(code, L"URDL"); }
inline std::wstring GestureArrows(UINT code) { return GestureToChars(code, L"↑→↓←"); }

inline bool IsValidGesture(UINT code)
{
    return code != 0 && GestureStrokeCount(code) <= kGestureMaxStrokes && !GestureToString(code).empty();
}

// ジェスチャーに使うボタン（設定 gestureButton）。左はビューアーの上だけで効く
enum GestureButtonSetting { kGestureButtonRight = 0, kGestureButtonLeft = 1, kGestureButtonBoth = 2 };
inline int SanitizeGestureButton(int v) { return v >= kGestureButtonRight && v <= kGestureButtonBoth ? v : kGestureButtonRight; }
inline bool GestureUsesRight(int v) { v = SanitizeGestureButton(v); return v == kGestureButtonRight || v == kGestureButtonBoth; }
inline bool GestureUsesLeft(int v) { v = SanitizeGestureButton(v); return v == kGestureButtonLeft || v == kGestureButtonBoth; }

// 軌跡の色（設定 gestureColor）。範囲外は赤（初期の色）
enum GestureColorSetting { kGestureColorOrange = 0, kGestureColorGreen, kGestureColorCyan, kGestureColorRed,
                           kGestureColorYellow, kGestureColorSystem, kGestureColorCount };
inline int SanitizeGestureColor(int v) { return v >= 0 && v < kGestureColorCount ? v : kGestureColorRed; }

// 動きから画を拾う。基点から縦か横に threshold 動いたら1画（斜めは大きい方の向き）。
// 同じ向きが続く間は1画のまま。画を拾うたびに基点をその点へ進める
struct GestureTracker
{
    POINT anchor = {};
    UINT code = 0;
    bool tooLong = false; // kGestureMaxStrokes を超えた（どの割り当てにも当たらない）

    void Start(POINT pt) { anchor = pt; code = 0; tooLong = false; }

    // 画が増えたら true
    bool Feed(POINT pt, int threshold)
    {
        const int dx = pt.x - anchor.x, dy = pt.y - anchor.y;
        const int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        if ((ax > ay ? ax : ay) < threshold) return false;
        const int dir = ax >= ay ? (dx > 0 ? kGestureRight : kGestureLeft) : (dy > 0 ? kGestureDown : kGestureUp);
        anchor = pt;
        if (code && GestureLastDir(code) == dir) return false;
        if (tooLong || GestureStrokeCount(code) >= kGestureMaxStrokes) { tooLong = true; return false; }
        code = code * 5 + dir;
        return true;
    }
    bool HasStroke() const { return code != 0 || tooLong; }
};

inline KeyCombo MakeGestureCombo(UINT code)
{
    KeyCombo kc;
    kc.type = InputType::Mouse;
    kc.mouse = MouseCode::Gesture;
    kc.vk = code;
    return kc;
}

inline const MouseCodeName* FindMouseCodeName(MouseCode code)
{
    for (auto& n : kMouseCodeNames)
        if (n.code == code) return &n;
    return nullptr;
}

inline MouseCode MouseCodeFromId(const std::wstring& id)
{
    for (auto& n : kMouseCodeNames)
        if (id == n.id) return n.code;
    return MouseCode::None;
}

inline KeyCombo MakeMouseCombo(MouseCode code, bool ctrl = false, bool shift = false, bool alt = false)
{
    KeyCombo kc;
    kc.ctrl = ctrl;
    kc.shift = shift;
    kc.alt = alt;
    kc.type = InputType::Mouse;
    kc.mouse = code;
    return kc;
}

inline bool SameCombo(const KeyCombo& a, const KeyCombo& b)
{
    return a.type == b.type && a.vk == b.vk && a.mouse == b.mouse
        && a.ctrl == b.ctrl && a.shift == b.shift && a.alt == b.alt;
}

// 割り当て可能か。左/右クリック単独は禁止、ダブルクリックは修飾なしのみ
inline bool IsAssignable(const KeyCombo& kc)
{
    if (kc.type == InputType::Key) return kc.vk != 0;
    bool mod = kc.ctrl || kc.shift || kc.alt;
    switch (kc.mouse)
    {
    case MouseCode::None:        return false;
    case MouseCode::Left:
    case MouseCode::Right:       return mod;
    case MouseCode::DoubleClick: return !mod;
    case MouseCode::Gesture:     return !mod && IsValidGesture(kc.vk);
    default:                     return true;
    }
}

inline std::wstring FindActionIn(const std::vector<KeyBinding>& bindings, const KeyCombo& target)
{
    for (auto& kb : bindings)
        for (auto& kc : kb.keys)
            if (SameCombo(kc, target)) return kb.action;
    return L"";
}

// 累積デルタから WHEEL_DELTA 単位の段数を取り出す（端数は accum に残す）
inline int TakeWheelSteps(int& accum, int delta)
{
    if ((accum > 0 && delta < 0) || (accum < 0 && delta > 0)) accum = 0;
    accum += delta;
    int steps = accum / WHEEL_DELTA;
    accum -= steps * WHEEL_DELTA;
    return steps;
}

inline UINT AppCommandToVk(int cmd)
{
    switch (cmd)
    {
    case APPCOMMAND_BROWSER_BACKWARD:    return VK_BROWSER_BACK;
    case APPCOMMAND_BROWSER_FORWARD:     return VK_BROWSER_FORWARD;
    case APPCOMMAND_BROWSER_REFRESH:     return VK_BROWSER_REFRESH;
    case APPCOMMAND_BROWSER_STOP:        return VK_BROWSER_STOP;
    case APPCOMMAND_BROWSER_SEARCH:      return VK_BROWSER_SEARCH;
    case APPCOMMAND_BROWSER_FAVORITES:   return VK_BROWSER_FAVORITES;
    case APPCOMMAND_BROWSER_HOME:        return VK_BROWSER_HOME;
    case APPCOMMAND_VOLUME_MUTE:         return VK_VOLUME_MUTE;
    case APPCOMMAND_VOLUME_DOWN:         return VK_VOLUME_DOWN;
    case APPCOMMAND_VOLUME_UP:           return VK_VOLUME_UP;
    case APPCOMMAND_MEDIA_NEXTTRACK:     return VK_MEDIA_NEXT_TRACK;
    case APPCOMMAND_MEDIA_PREVIOUSTRACK: return VK_MEDIA_PREV_TRACK;
    case APPCOMMAND_MEDIA_STOP:          return VK_MEDIA_STOP;
    case APPCOMMAND_MEDIA_PLAY_PAUSE:    return VK_MEDIA_PLAY_PAUSE;
    case APPCOMMAND_LAUNCH_MAIL:         return VK_LAUNCH_MAIL;
    case APPCOMMAND_LAUNCH_MEDIA_SELECT: return VK_LAUNCH_MEDIA_SELECT;
    case APPCOMMAND_LAUNCH_APP1:         return VK_LAUNCH_APP1;
    case APPCOMMAND_LAUNCH_APP2:         return VK_LAUNCH_APP2;
    default:                             return 0;
    }
}

inline std::wstring VkToString(UINT vk)
{
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::wstring(1, (wchar_t)vk);
    if (vk >= VK_F1 && vk <= VK_F24) return L"F" + std::to_wstring(vk - VK_F1 + 1);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return L"Num" + std::to_wstring(vk - VK_NUMPAD0);

    static const struct { UINT vk; const wchar_t* name; } names[] = {
        { VK_LEFT, L"←" }, { VK_RIGHT, L"→" }, { VK_UP, L"↑" }, { VK_DOWN, L"↓" },
        { VK_HOME, L"Home" }, { VK_END, L"End" }, { VK_PRIOR, L"PageUp" }, { VK_NEXT, L"PageDown" },
        { VK_INSERT, L"Insert" }, { VK_DELETE, L"Delete" }, { VK_RETURN, L"Enter" },
        { VK_SPACE, L"Space" }, { VK_ESCAPE, L"Escape" }, { VK_TAB, L"Tab" }, { VK_BACK, L"Backspace" },
        { VK_PAUSE, L"Pause" }, { VK_SNAPSHOT, L"PrintScreen" }, { VK_SCROLL, L"ScrollLock" },
        { VK_APPS, L"Menu" }, { VK_OEM_PLUS, L"+" }, { VK_OEM_MINUS, L"-" },
        { VK_ADD, L"Num+" }, { VK_SUBTRACT, L"Num-" }, { VK_MULTIPLY, L"Num*" },
        { VK_DIVIDE, L"Num/" }, { VK_DECIMAL, L"Num." },
        { VK_BROWSER_BACK, L"Browser Back" }, { VK_BROWSER_FORWARD, L"Browser Forward" },
        { VK_BROWSER_REFRESH, L"Browser Refresh" }, { VK_BROWSER_STOP, L"Browser Stop" },
        { VK_BROWSER_SEARCH, L"Browser Search" }, { VK_BROWSER_FAVORITES, L"Browser Favorites" },
        { VK_BROWSER_HOME, L"Browser Home" }, { VK_VOLUME_MUTE, L"Volume Mute" },
        { VK_VOLUME_DOWN, L"Volume Down" }, { VK_VOLUME_UP, L"Volume Up" },
        { VK_MEDIA_NEXT_TRACK, L"Media Next" }, { VK_MEDIA_PREV_TRACK, L"Media Previous" },
        { VK_MEDIA_STOP, L"Media Stop" }, { VK_MEDIA_PLAY_PAUSE, L"Media Play/Pause" },
        { VK_LAUNCH_MAIL, L"Launch Mail" }, { VK_LAUNCH_MEDIA_SELECT, L"Launch Media" },
        { VK_LAUNCH_APP1, L"Launch App1" }, { VK_LAUNCH_APP2, L"Launch App2" },
    };
    for (auto& n : names)
        if (n.vk == vk) return n.name;

    wchar_t buf[64] = {};
    UINT sc = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    if (sc && GetKeyNameTextW((LONG)(sc << 16), buf, 64) > 0) return buf;
    swprintf_s(buf, L"VK 0x%02X", vk);
    return buf;
}

using InputLocalizer = const std::wstring& (*)(const std::wstring&);

inline std::wstring ComboToString(const KeyCombo& kc, InputLocalizer localize = nullptr)
{
    std::wstring r;
    if (kc.ctrl) r += L"Ctrl+";
    if (kc.shift) r += L"Shift+";
    if (kc.alt) r += L"Alt+";
    if (kc.type == InputType::Key) return r + VkToString(kc.vk);

    const MouseCodeName* n = FindMouseCodeName(kc.mouse);
    if (!n) return r + L"?";
    std::wstring name;
    if (localize) name = localize(std::wstring(L"input.") + n->id);
    if (name.empty()) name = n->fallback;
    if (kc.mouse == MouseCode::Gesture) return r + name + L" " + GestureArrows(kc.vk);
    return r + name;
}

inline std::vector<KeyBinding> DefaultKeyBindings()
{
    std::vector<KeyBinding> v;
    auto Add = [&v](const wchar_t* action, const wchar_t* label, std::initializer_list<KeyCombo> keys) {
        v.push_back({ action, label, keys });
    };
    auto K = [](UINT vk, bool ctrl = false, bool shift = false, bool alt = false) -> KeyCombo {
        return { vk, ctrl, shift, alt };
    };
    auto M = [](MouseCode code, bool ctrl = false) { return MakeMouseCombo(code, ctrl); };
    auto G = [](const wchar_t* dirs) { return MakeGestureCombo(GestureFromString(dirs)); };
    // ナビゲーション
    Add(L"prev_page",      L"前のページ",        { K(VK_LEFT), M(MouseCode::WheelUp) });
    Add(L"next_page",      L"次のページ",        { K(VK_RIGHT), M(MouseCode::WheelDown) });
    Add(L"first_page",     L"最初のページ",      { K(VK_HOME), G(L"DR") }); // 左が次（初期の向き）に合わせ、右が最初
    Add(L"last_page",      L"最後のページ",      { K(VK_END), G(L"DL") });
    Add(L"prev_archive",   L"前の書庫",          { K(VK_UP), G(L"U") });
    Add(L"next_archive",   L"次の書庫",          { K(VK_DOWN), G(L"D") });
    Add(L"nav_back",       L"戻る",              { K(VK_LEFT, false, false, true), M(MouseCode::X1), G(L"L") });
    Add(L"nav_forward",    L"進む",              { K(VK_RIGHT, false, false, true), M(MouseCode::X2), G(L"R") });
    Add(L"nav_up",         L"親フォルダへ",      { K(VK_UP, false, false, true), G(L"UD") });
    Add(L"open_item",      L"開く/展開・折畳み", { K(VK_RETURN) });
    // 表示
    Add(L"fit_window",     L"ウィンドウに合わせる", { K('W') });
    Add(L"fit_width",      L"幅に合わせる",      {});
    Add(L"fit_height",     L"高さに合わせる",    {});
    Add(L"original_size",  L"等倍表示",          {});
    Add(L"toggle_enlarge", L"小さい画像も拡大",  {});
    Add(L"toggle_archive_list", L"書庫を一覧から開く", {});
    Add(L"page_list",      L"サムネイル一覧",    {});
    Add(L"toggle_click_zones", L"端のクリックでページを送る", {});
    Add(L"slideshow",      L"自動ページ送り",    { K('A') });
    Add(L"slideshow_shuffle", L"自動ページ送りのシャッフル", {});
    Add(L"correction",     L"画像の補正の窓",    { K('E') });
    Add(L"correction_toggle", L"画像の補正のオン・オフ", { K('E', false, true) });
    Add(L"ai_upscale",     L"AI で高画質にする", {});
    Add(L"page_gauge_always", L"ページゲージを常に表示", {});
    Add(L"search",         L"深い絞り込み",      { K('F', true, true) });
    Add(L"view_single",    L"単ページ表示",      { K('1') });
    Add(L"view_spread",    L"見開き表示",        { K('2') });
    Add(L"view_auto",      L"自動判定",          { K('3') });
    Add(L"toggle_binding", L"綴じ方向切替",      { K('B') });
    Add(L"fullscreen",     L"全画面切替",        { K(VK_F11), M(MouseCode::DoubleClick) });
    Add(L"detach_viewer",  L"ビューアーを切り離す・戻す", {});
    Add(L"detached_toolbar", L"切り離した窓のツールバーを常に表示", {});
    // ズーム
    Add(L"zoom_in",        L"拡大",              { K(VK_OEM_PLUS, true), K(VK_ADD, true) });
    Add(L"zoom_out",       L"縮小",              { K(VK_OEM_MINUS, true), K(VK_SUBTRACT, true) });
    Add(L"zoom_in_smooth",  L"なめらかに拡大",   { M(MouseCode::WheelUp, true), M(MouseCode::MidWheelUp) });
    Add(L"zoom_out_smooth", L"なめらかに縮小",   { M(MouseCode::WheelDown, true), M(MouseCode::MidWheelDown) });
    Add(L"zoom_reset",     L"ズームリセット",    { K('0', true), K(VK_NUMPAD0, true) });
    // 編集
    Add(L"copy_image",     L"画像コピー",        { K('C', true) });
    Add(L"rotate_cw",      L"時計回り回転",      { K('R', true) });
    Add(L"rotate_ccw",     L"反時計回り回転",    { K('R', true, true) });
    Add(L"rename",         L"名前変更",          { K(VK_F2) });
    Add(L"delete_file",    L"ファイル削除",      { K(VK_DELETE) });
    // メディア
    Add(L"play_pause",     L"再生/一時停止",     { K(VK_SPACE) });
    // その他
    Add(L"refresh",        L"更新",              { K(VK_F5) });
    Add(L"help",           L"ヘルプ",            { K(VK_F1) });
    Add(L"escape",         L"全画面解除",        { K(VK_ESCAPE) });
    // 新規アクション
    Add(L"bookshelf",      L"本棚切替",          { K('C') });
    Add(L"history",        L"履歴切替",          { K('H') });
    Add(L"stars",          L"★画面切替",        { K('F') }); // Favorite の F
    Add(L"rate_1",         L"星1",               { K('1', true) });
    Add(L"rate_2",         L"星2",               { K('2', true) });
    Add(L"rate_3",         L"星3",               { K('3', true) });
    Add(L"rate_4",         L"星4",               { K('4', true) });
    Add(L"rate_5",         L"星5",               { K('5', true) });
    Add(L"keep_zoom",      L"拡大率を保つ",      {});
    Add(L"simple_viewer_toolbar", L"ビューアーのツールバーを表示（シンプルモード）", {});
    Add(L"list_view",      L"リスト表示",        {});
    Add(L"grid_view",      L"グリッド表示",      { K('G') });
    Add(L"hover_preview",  L"ホバープレビュー",  { K('P') });
    Add(L"settings",       L"設定",              {});
    Add(L"view_cycle",     L"表示モード切替",    { K('V') });
    Add(L"bind_ltr",       L"左綴じ",            { K('L') });
    Add(L"bind_rtl",       L"右綴じ",            { K('R') });
    Add(L"toggle_bars",    L"バーを隠して広く表示", { K('T') });
    Add(L"toggle_sidebar", L"サイドバー表示切替", { K('S') });
    Add(L"toggle_file_list", L"ファイル一覧だけを隠す", {});
    Add(L"toggle_viewer_toolbar", L"右のツールバーだけを隠す", {});
    Add(L"toggle_navbar",  L"ナビバー非表示",     { K('N') });
    Add(L"toggle_addressbar", L"アドレスバー表示切替", {});
    Add(L"simple_mode",    L"シンプルモード",    { K('X') });
    Add(L"image_only",     L"画像だけ表示（シンプルモード＋サイドバーを隠す）", {});
    Add(L"file_open",      L"ファイルを開く",    { K('O', true) });
    Add(L"file_open_folder", L"フォルダを開く",  { K('O', true, true) });
    return v;
}

// 既定値に JSON の内容を重ねる
inline std::vector<KeyBinding> ParseKeyBindings(const std::wstring& json)
{
    std::vector<KeyBinding> result = DefaultKeyBindings();
    int version = 1;
    JsonGetInt(json, L"_version", version);

    for (auto& kb : result)
    {
        auto pos = json.find(L"\"" + kb.action + L"\"");
        if (pos == std::wstring::npos) continue;
        auto arrStart = json.find(L'[', pos);
        if (arrStart == std::wstring::npos) continue;
        auto arrEnd = json.find(L']', arrStart);
        if (arrEnd == std::wstring::npos) continue;

        std::vector<KeyCombo> keys;
        size_t cur = arrStart;
        while (cur < arrEnd)
        {
            auto braceStart = json.find(L'{', cur);
            if (braceStart == std::wstring::npos || braceStart >= arrEnd) break;
            auto braceEnd = json.find(L'}', braceStart);
            if (braceEnd == std::wstring::npos || braceEnd > arrEnd) break;

            std::wstring block = json.substr(braceStart, braceEnd - braceStart + 1);
            KeyCombo kc;
            std::wstring mouse;
            if (JsonGetString(block, L"mouse", mouse))
            {
                kc.type = InputType::Mouse;
                kc.mouse = MouseCodeFromId(mouse);
                std::wstring dirs;
                if (kc.mouse == MouseCode::Gesture && JsonGetString(block, L"gesture", dirs))
                    kc.vk = GestureFromString(dirs);
            }
            else
            {
                int vk = 0;
                if (JsonGetInt(block, L"vk", vk)) kc.vk = (UINT)vk;
            }
            JsonGetBool(block, L"ctrl", kc.ctrl);
            JsonGetBool(block, L"shift", kc.shift);
            JsonGetBool(block, L"alt", kc.alt);
            if (IsAssignable(kc)) keys.push_back(kc);

            cur = braceEnd + 1;
        }
        // v1 にはマウス割り当てがないので既定分だけ補う
        if (version < 2)
            for (auto& def : kb.keys)
                if (def.type == InputType::Mouse) keys.push_back(def);
        kb.keys = std::move(keys);
    }
    // v2 までには中ボタン+ホイールがないので既定分を補う（別の動作に割り当て済みなら足さない）
    if (version < 3)
    {
        const std::vector<KeyBinding> defs = DefaultKeyBindings();
        for (size_t bi = 0; bi < result.size() && bi < defs.size(); bi++)
            for (auto& def : defs[bi].keys)
            {
                if (def.type != InputType::Mouse || (def.mouse != MouseCode::MidWheelUp && def.mouse != MouseCode::MidWheelDown)) continue;
                bool used = false;
                for (auto& other : result)
                    for (auto& k : other.keys) used = used || SameCombo(k, def);
                if (!used) result[bi].keys.push_back(def);
            }
    }
    // v4・v6（開発中だけの版）の初期ジェスチャーが元の操作に付いたままなら外し、下で新しい初期値に入れ替える
    if (version == 4 || version == 6)
    {
        struct OldDefault { const wchar_t* action; const wchar_t* dirs; };
        static const OldDefault kOldDefaultsV4[] = {
            { L"fullscreen", L"D" }, { L"nav_up", L"U" }, { L"next_archive", L"DR" },
            { L"prev_archive", L"DL" }, { L"refresh", L"UD" },
        };
        static const OldDefault kOldDefaultsV6[] = { { L"first_page", L"UL" }, { L"last_page", L"UR" } };
        std::vector<OldDefault> olds;
        if (version == 4) olds.assign(std::begin(kOldDefaultsV4), std::end(kOldDefaultsV4));
        else olds.assign(std::begin(kOldDefaultsV6), std::end(kOldDefaultsV6));
        for (auto& old : olds)
        {
            const KeyCombo g = MakeGestureCombo(GestureFromString(old.dirs));
            for (auto& kb : result)
                if (kb.action == old.action)
                    kb.keys.erase(std::remove_if(kb.keys.begin(), kb.keys.end(),
                        [&g](const KeyCombo& k) { return SameCombo(k, g); }), kb.keys.end());
        }
    }
    // v6 まではジェスチャーの初期値が違う（v3 までは無い）ので補う（別の動作に同じジェスチャーを付けていれば足さない）
    if (version < 7)
    {
        const std::vector<KeyBinding> defs = DefaultKeyBindings();
        for (size_t bi = 0; bi < result.size() && bi < defs.size(); bi++)
            for (auto& def : defs[bi].keys)
            {
                if (def.type != InputType::Mouse || def.mouse != MouseCode::Gesture) continue;
                // v4〜v6 は前からある初期値をもう持っている（自分で外していたら戻さない）。その版の後で変わった所だけ足す
                const std::wstring& a = defs[bi].action;
                const bool pageEnds = a == L"first_page" || a == L"last_page"; // v6 で足し、v7 で ↓← ↓→ に
                const bool newIn5 = a == L"prev_archive" || a == L"next_archive" || a == L"nav_up";
                if ((version == 5 || version == 6) && !pageEnds) continue;
                if (version == 4 && !newIn5 && !pageEnds) continue;
                bool used = false;
                for (auto& other : result)
                    for (auto& k : other.keys) used = used || SameCombo(k, def);
                if (!used) result[bi].keys.push_back(def);
            }
    }
    return result;
}

inline std::wstring SerializeKeyBindings(const std::vector<KeyBinding>& bindings)
{
    auto B = [](bool b) { return std::wstring(b ? L"true" : L"false"); };
    std::wstring json = L"{\n  \"_version\": " + std::to_wstring(kKeyBindingsVersion);
    for (auto& kb : bindings)
    {
        json += L",\n  \"" + kb.action + L"\": [\n";
        for (size_t j = 0; j < kb.keys.size(); j++)
        {
            auto& kc = kb.keys[j];
            json += L"    { \"vk\": " + std::to_wstring(kc.vk);
            if (kc.type == InputType::Mouse)
                if (auto* n = FindMouseCodeName(kc.mouse))
                {
                    json += std::wstring(L", \"mouse\": \"") + n->id + L"\"";
                    if (kc.mouse == MouseCode::Gesture) json += L", \"gesture\": \"" + GestureToString(kc.vk) + L"\"";
                }
            json += L", \"ctrl\": " + B(kc.ctrl) + L", \"shift\": " + B(kc.shift) + L", \"alt\": " + B(kc.alt) + L" }";
            json += (j + 1 < kb.keys.size()) ? L",\n" : L"\n";
        }
        json += L"  ]";
    }
    return json + L"\n}\n";
}

// === ジェスチャーの設定画面用 ===
inline bool IsGestureCombo(const KeyCombo& kc) { return kc.type == InputType::Mouse && kc.mouse == MouseCode::Gesture; }

struct GestureEntry { size_t binding; UINT code; };

// ジェスチャーの付いた割り当てを、画の少ない順・同じ画数なら ↑→↓← の順に並べる
inline std::vector<GestureEntry> CollectGestures(const std::vector<KeyBinding>& bindings)
{
    std::vector<GestureEntry> r;
    for (size_t i = 0; i < bindings.size(); i++)
        for (auto& k : bindings[i].keys)
            if (IsGestureCombo(k) && IsValidGesture(k.vk)) r.push_back({ i, k.vk });
    std::stable_sort(r.begin(), r.end(), [](const GestureEntry& a, const GestureEntry& b) {
        const int na = GestureStrokeCount(a.code), nb = GestureStrokeCount(b.code);
        return na != nb ? na < nb : a.code < b.code;
    });
    return r;
}

// このジェスチャーを付けている割り当ての位置（なければ -1）
inline int FindGestureOwner(const std::vector<KeyBinding>& bindings, UINT code)
{
    const KeyCombo g = MakeGestureCombo(code);
    for (size_t i = 0; i < bindings.size(); i++)
        for (auto& k : bindings[i].keys)
            if (SameCombo(k, g)) return (int)i;
    return -1;
}

inline void RemoveGesture(std::vector<KeyBinding>& bindings, UINT code)
{
    const KeyCombo g = MakeGestureCombo(code);
    for (auto& kb : bindings)
        kb.keys.erase(std::remove_if(kb.keys.begin(), kb.keys.end(),
            [&g](const KeyCombo& k) { return SameCombo(k, g); }), kb.keys.end());
}

// ジェスチャーを target の割り当てに付ける（ほかに付いていれば外す）
inline void AssignGesture(std::vector<KeyBinding>& bindings, UINT code, size_t target)
{
    if (target >= bindings.size() || !IsValidGesture(code)) return;
    RemoveGesture(bindings, code);
    bindings[target].keys.push_back(MakeGestureCombo(code));
}

// ジェスチャーだけ初期値に戻す（キーやほかのマウスの割り当てはそのまま）
inline void ResetGestureBindings(std::vector<KeyBinding>& bindings)
{
    for (auto& kb : bindings)
        kb.keys.erase(std::remove_if(kb.keys.begin(), kb.keys.end(), IsGestureCombo), kb.keys.end());
    for (auto& def : DefaultKeyBindings())
        for (auto& kb : bindings)
            if (kb.action == def.action)
                for (auto& k : def.keys)
                    if (IsGestureCombo(k)) kb.keys.push_back(k);
}
