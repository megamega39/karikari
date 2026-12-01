#pragma once
#include <string>

// {キー} を文言に置き換える（ヘルプに出る名前を、画面の名前と必ず一致させる）。get が空を返すキーはそのまま残す
template <class Get>
std::wstring ExpandTextKeys(const std::wstring& text, Get get)
{
    std::wstring out;
    size_t pos = 0;
    while (pos < text.size())
    {
        const size_t a = text.find(L'{', pos);
        const size_t b = a == std::wstring::npos ? a : text.find(L'}', a);
        if (b == std::wstring::npos) break;
        out.append(text, pos, a - pos);
        const std::wstring value = get(text.substr(a + 1, b - a - 1));
        if (value.empty()) out.append(text, a, b - a + 1);
        else out += value;
        pos = b + 1;
    }
    return out.append(text, pos, std::wstring::npos);
}

// 最初の %s を名前に置き換える。書式としては扱わないので、名前に % が入っていてもよい
inline std::wstring InsertName(std::wstring text, const std::wstring& name)
{
    const size_t pos = text.find(L"%s");
    if (pos != std::wstring::npos) text.replace(pos, 2, name);
    return text;
}

// メニューの文言に、今の割り当てを付ける (例: "開く\tCtrl+O")
template <class Bindings, class ToText>
std::wstring LabelWithKeyIn(const Bindings& bindings, const std::wstring& label, const std::wstring& action, ToText toText)
{
    for (auto& kb : bindings)
        if (kb.action == action && !kb.keys.empty()) return label + L"\t" + toText(kb);
    return label;
}
