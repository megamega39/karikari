#pragma once
#include <string>
#include <windows.h>

// アイコンフォントの候補（優先順）。
// Fluent は Windows 11 標準、MDL2 は Windows 10/11 標準。使う文字は両方にある。
inline constexpr const wchar_t* kIconFontCandidates[] = {
    L"Segoe Fluent Icons",
    L"Segoe MDL2 Assets",
    L"Segoe UI Symbol",
};

// 存在する最初の候補を選ぶ。どれもなければ MDL2 の名前を返す
template <typename Exists>
const wchar_t* SelectIconFont(Exists exists)
{
    for (const wchar_t* name : kIconFontCandidates)
        if (exists(name)) return name;
    return kIconFontCandidates[1];
}

// アイコンキャッシュのファイル名。フォントが変わると別のファイルになる
inline std::wstring MakeIconCacheName(const wchar_t* base, const std::wstring& font)
{
    std::wstring name = base;
    name += L"_v2_";
    for (wchar_t c : font)
        if (c != L' ') name += c;
    return name + L".cache";
}

// 実際に使えるアイコンフォント名（初回のみ判定）。
// CreateFontW はフォントが無くても失敗しないため、戻り値では存在を判定できない
const wchar_t* IconFontName();
// アイコンの文字を、cx × cy の 32bit（透け具合つき・上から下）の絵に描く。height: 文字の高さ
void RenderIconGlyph(const wchar_t* glyph, int height, int cx, int cy, void* bits, COLORREF color);
// 英数字を、アイコンの隣に合う細さで描く。capHeight: 大文字・数字の高さ
void RenderIconText(const wchar_t* text, int capHeight, int cx, int cy, void* bits, COLORREF color);
std::wstring IconCacheName(const wchar_t* base);
void DeleteLegacyIconCaches(); // 旧版のキャッシュ（化けたアイコンを含み得る）を削除
