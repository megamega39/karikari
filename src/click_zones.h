#pragma once
// 画像のクリックで操作する時の、場所（3×3 の 9 マス）の決め方と、各マスの操作。Windows に頼らない
#include <string>

// 並びは設定（AppSettings::clickZoneActions）の番号と同じ。上の段の左から右へ、真ん中の段、下の段
enum class ClickZone {
    TopFarLeft, TopLeft, Top, TopRight, TopFarRight,
    Left, Center, Right,
    BottomFarLeft, BottomLeft, Bottom, BottomRight, BottomFarRight,
    None
};
constexpr int kClickZoneCount = 13;

// 操作する場所の広さ（設定 clickZoneEdge）。真ん中の段の左右の列の幅（画面の幅の %）。上下の段の高さはその 6 割
constexpr int kClickZoneEdgeDefault = 20, kClickZoneEdgeMin = 5, kClickZoneEdgeMax = 25;
inline int ClickZoneClampEdge(int edge)
{
    return edge < kClickZoneEdgeMin ? kClickZoneEdgeMin : edge > kClickZoneEdgeMax ? kClickZoneEdgeMax : edge;
}
// 上下の段の高さ（画面の高さに対する割合 ×1000。一番広い 25 で 150 = 15%、初期の 20 で 120 = 12%）
inline int ClickZoneRowPermille(int edge) { return ClickZoneClampEdge(edge) * 6; }

// 窓の中の位置 (x, y) がどのマスか。一番広い時（edge=25）は、行は 上 15%・真ん中 70%・下 15%。
// 上下の段は 1/8・1/8・1/2・1/8・1/8 の 5 つ、真ん中の段は 1/4・1/2・1/4 の 3 つ。edge を小さくすると端がまとめて狭くなる
inline ClickZone ClickZoneAt(int x, int y, int w, int h, int edge = kClickZoneEdgeMax)
{
    if (w <= 0 || h <= 0 || x < 0 || y < 0 || x >= w || y >= h) return ClickZone::None;
    edge = ClickZoneClampEdge(edge);
    const long long rp = ClickZoneRowPermille(edge);
    const int row = y * 1000LL < h * rp ? 0 : y * 1000LL >= h * (1000 - rp) ? 2 : 1;
    if (row == 1)
    {
        const int col = x * 100LL < (long long)w * edge ? 0 : x * 100LL >= (long long)w * (100 - edge) ? 2 : 1;
        return static_cast<ClickZone>(static_cast<int>(ClickZone::Left) + col);
    }
    const int e = x * 8 / w; // 0〜7
    const int col = e == 0 ? 0 : e == 1 ? 1 : e == 6 ? 3 : e == 7 ? 4 : 2;
    return static_cast<ClickZone>((row == 0 ? 0 : static_cast<int>(ClickZone::BottomFarLeft)) + col);
}

// 前の本・次の本（書庫の時は書庫、フォルダの時はフォルダを移る。ふつうの「前の書庫」と違う動きなので専用の名前）
constexpr const wchar_t* kZonePrevBook = L"zone_prev_book";
constexpr const wchar_t* kZoneNextBook = L"zone_next_book";
constexpr const wchar_t* kZoneNone = L"none"; // 設定の「なし」

// 「既定」の操作。reversed（設定「ページ送りボタンを左右逆にする」）では左が次のページ、右が前のページ、
// 上の端の最初・最後のページも入れ替わる。上の真ん中は前の本、下の真ん中は次の本。真ん中は何もしない（空）
inline std::wstring ClickZoneDefaultAction(ClickZone zone, bool reversed)
{
    switch (zone)
    {
    case ClickZone::Left:        return reversed ? L"next_page" : L"prev_page";
    case ClickZone::Right:       return reversed ? L"prev_page" : L"next_page";
    case ClickZone::TopFarLeft:  return reversed ? L"last_page" : L"first_page";
    case ClickZone::TopFarRight: return reversed ? L"first_page" : L"last_page";
    // 作者が使っている割り当てを既定にした（左右の向きでは入れ替えない）
    case ClickZone::TopLeft:        return L"image_only";
    case ClickZone::TopRight:       return L"nav_up";
    case ClickZone::BottomFarLeft:  return L"bookshelf";
    case ClickZone::BottomLeft:     return L"history";
    case ClickZone::BottomRight:    return L"page_list";
    case ClickZone::BottomFarRight: return L"stars";
    case ClickZone::Top:    return kZonePrevBook;
    case ClickZone::Bottom: return kZoneNextBook;
    default:                return L"";
    }
}

// マスの操作。setting は設定の値（空＝既定、"none"＝なし、それ以外は操作の名前）。空を返したら何もしない
inline std::wstring ClickZoneActionFor(ClickZone zone, const std::wstring& setting, bool reversed)
{
    // 真ん中は何も割り当てられない（設定画面に選択欄も無い。前の版で入れた値も効かせない）
    if (zone == ClickZone::None || zone == ClickZone::Center || setting == kZoneNone) return L"";
    if (setting.empty()) return ClickZoneDefaultAction(zone, reversed);
    return setting;
}
