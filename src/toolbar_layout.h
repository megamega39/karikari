#pragma once
// ツールバーのボタンの並びと、出す・隠すの判断。Windows に頼らない
//
// 設定に残す形: 操作の名前を並びの順にカンマで区切る。隠すボタンは頭に "-"、区切りは "|"
//   例: fit_window,-fit_width,|,zoom_in
// 左右の窓の境（">"）も、ふつうの名前の 1 つとして扱う
#include <algorithm>
#include <string>
#include <vector>

struct ToolbarSlot {
    std::wstring name; // 操作の名前。区切りは "|0", "|1", ...（左から）
    bool hidden = false;
    bool operator==(const ToolbarSlot& o) const { return name == o.name && hidden == o.hidden; }
};

// 初めは隠しておくボタンか
inline bool IsHiddenAtFirst(const std::wstring& name, const std::vector<std::wstring>& hiddenAtFirst)
{
    return std::find(hiddenAtFirst.begin(), hiddenAtFirst.end(), name) != hiddenAtFirst.end();
}

// 保存した並びを読む。知らない名前と重なりは捨て、足りない物（新しい版で増えたボタンなど）は、初期の並びで前にある物の次に入れる
inline std::vector<ToolbarSlot> ParseToolbarLayout(const std::wstring& text, const std::vector<std::wstring>& defaults,
                                                  const std::vector<std::wstring>& hiddenAtFirst = {})
{
    std::vector<ToolbarSlot> out;
    auto find = [&out](const std::wstring& name) {
        return std::find_if(out.begin(), out.end(), [&](const ToolbarSlot& s) { return s.name == name; });
    };
    int seps = 0;
    for (size_t pos = 0; pos < text.size();)
    {
        size_t end = text.find(L',', pos);
        if (end == std::wstring::npos) end = text.size();
        ToolbarSlot slot{ text.substr(pos, end - pos) };
        pos = end + 1;
        if (!slot.name.empty() && slot.name[0] == L'-') { slot.hidden = true; slot.name.erase(0, 1); }
        if (slot.name == L"|") { slot.name += std::to_wstring(seps++); slot.hidden = false; }
        if (std::find(defaults.begin(), defaults.end(), slot.name) != defaults.end() && find(slot.name) == out.end())
            out.push_back(slot);
    }
    for (size_t i = 0; i < defaults.size(); i++)
        if (find(defaults[i]) == out.end())
            out.insert(i == 0 ? out.begin() : find(defaults[i - 1]) + 1, { defaults[i], IsHiddenAtFirst(defaults[i], hiddenAtFirst) });
    return out;
}

// 初期の並びと同じなら空（後の版で初期の並びが変わった時に、それに合わせるため）
inline std::wstring SerializeToolbarLayout(const std::vector<ToolbarSlot>& slots, const std::vector<std::wstring>& defaults,
                                          const std::vector<std::wstring>& hiddenAtFirst = {})
{
    std::wstring text;
    bool same = slots.size() == defaults.size();
    for (size_t i = 0; i < slots.size(); i++)
    {
        const bool sep = slots[i].name[0] == L'|';
        if (same && (slots[i].hidden != IsHiddenAtFirst(slots[i].name, hiddenAtFirst) || (sep ? defaults[i][0] != L'|' : slots[i].name != defaults[i]))) same = false;
        if (i) text += L',';
        text += sep ? L"|" : (slots[i].hidden ? L"-" : L"") + slots[i].name;
    }
    return same ? std::wstring() : text;
}

// 区切りを出すか: 前の区切りとの間に出ているボタンがあり、後にもある時だけ（端や、並んだ区切りは出さない）。
// shown はボタンの分を入れて渡し、区切りの分をここで決める
inline void ResolveToolbarSeparators(const std::vector<bool>& isSep, std::vector<bool>& shown)
{
    int pending = -1;
    bool any = false;
    for (int i = 0; i < (int)isSep.size(); i++)
    {
        if (isSep[i])
        {
            shown[i] = false;
            if (any && pending < 0) pending = i;
        }
        else if (shown[i])
        {
            if (pending >= 0) shown[pending] = true;
            pending = -1;
            any = true;
        }
    }
}
