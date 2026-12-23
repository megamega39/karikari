#pragma once
// 画像のクリックで操作する時の、場所（真ん中と周りの 12 か所、増やすと 20 か所）の決め方と、各マスの操作。Windows に頼らない
#include <string>
#include <vector>

// 並びは設定（AppSettings::clickZoneActions）の番号と同じ。上の段の左から右へ、真ん中の段（左の列の上から下、真ん中、
// 右の列の上から下）、下の段。真ん中は何もしない。
// 形は 2 つ（設定 clickZonesMore）: ふつうは周り 12 か所（上下の段は 5 つ、左右の列は 1 つ）、増やすと 20 か所
// （上下の段は 7 つ、左右の列は 3 つ）。ふつうの形では Inner・LeftTop などの 8 か所は使わない
enum class ClickZone {
    TopFarLeft, TopLeft, TopInnerLeft, Top, TopInnerRight, TopRight, TopFarRight,
    LeftTop, Left, LeftBottom, Center, RightTop, Right, RightBottom,
    BottomFarLeft, BottomLeft, BottomInnerLeft, Bottom, BottomInnerRight, BottomRight, BottomFarRight,
    None
};
constexpr int kClickZoneCount = 21;

// 操作する場所の広さ（設定 clickZoneEdge）。真ん中の段の左右の列の幅（画面の幅の %）。上下の段の高さはその 6 割
constexpr int kClickZoneEdgeDefault = 20, kClickZoneEdgeMin = 5, kClickZoneEdgeMax = 25;
inline int ClickZoneClampEdge(int edge)
{
    return edge < kClickZoneEdgeMin ? kClickZoneEdgeMin : edge > kClickZoneEdgeMax ? kClickZoneEdgeMax : edge;
}
// 上下の段の高さ（画面の高さに対する割合 ×1000。一番広い 25 で 150 = 15%、初期の 20 で 120 = 12%）
inline int ClickZoneRowPermille(int edge) { return ClickZoneClampEdge(edge) * 6; }

// 上下の段の 7 つの区切り（幅の 1/8 単位）: 1/8・1/8・1/8・1/4・1/8・1/8・1/8。真ん中（前の本・次の本）だけ 2 つ分
constexpr int kClickZoneRowEighths[8] = { 0, 1, 2, 3, 5, 6, 7, 8 };
// ふつうの形の上下の段の 5 つ: 1/8・1/8・1/2・1/8・1/8
constexpr int kClickZoneRowEighthsBasic[6] = { 0, 1, 2, 6, 7, 8 };

// マスの段（0 上・1 真ん中・2 下）
inline int ClickZoneRow(ClickZone z)
{
    const int i = static_cast<int>(z);
    return i < static_cast<int>(ClickZone::LeftTop) ? 0 : i < static_cast<int>(ClickZone::BottomFarLeft) ? 1 : 2;
}

// その形で使うマスか（真ん中は使わない扱い。ふつうの形では増やした 8 か所も使わない）
inline bool ClickZoneUsed(ClickZone z, bool more)
{
    switch (z)
    {
    case ClickZone::Center: case ClickZone::None: return false;
    case ClickZone::TopInnerLeft: case ClickZone::TopInnerRight: case ClickZone::LeftTop: case ClickZone::LeftBottom:
    case ClickZone::RightTop: case ClickZone::RightBottom: case ClickZone::BottomInnerLeft: case ClickZone::BottomInnerRight:
        return more;
    default: return true;
    }
}
// 場所を増やした時に足した 8 か所の「親」（隣の真ん中のボタン）。足した場所が「なし」なら、親の一部として扱う
// （足した場所を割り当てないうちは、真ん中のボタンが狭くならない。ユーザーの希望）。足した場所でなければ自分
inline ClickZone ClickZoneParent(ClickZone z)
{
    switch (z)
    {
    case ClickZone::TopInnerLeft: case ClickZone::TopInnerRight: return ClickZone::Top;
    case ClickZone::BottomInnerLeft: case ClickZone::BottomInnerRight: return ClickZone::Bottom;
    case ClickZone::LeftTop: case ClickZone::LeftBottom: return ClickZone::Left;
    case ClickZone::RightTop: case ClickZone::RightBottom: return ClickZone::Right;
    default: return z;
    }
}

// ふつうの形の上下の段の 5 つの番号（段の始まりからの位置）
constexpr int kClickZoneBasicCols[5] = { 0, 1, 3, 5, 6 };

// 窓の中の位置 (x, y) がどのマスか。一番広い時（edge=25）は、段は 上 15%・真ん中 70%・下 15%、
// 真ん中の段の左右の列は幅の 1/4。more（場所を増やす）では左右の列の高さを 3 つに、上下の段を 7 つに分ける。
// edge を小さくすると端がまとめて狭くなる
inline ClickZone ClickZoneAt(int x, int y, int w, int h, int edge = kClickZoneEdgeMax, bool more = true)
{
    if (w <= 0 || h <= 0 || x < 0 || y < 0 || x >= w || y >= h) return ClickZone::None;
    edge = ClickZoneClampEdge(edge);
    const long long rp = ClickZoneRowPermille(edge);
    const int row = y * 1000LL < h * rp ? 0 : y * 1000LL >= h * (1000 - rp) ? 2 : 1;
    if (row == 1)
    {
        const int col = x * 100LL < (long long)w * edge ? 0 : x * 100LL >= (long long)w * (100 - edge) ? 2 : 1;
        if (col == 1) return ClickZone::Center;
        if (!more) return col == 0 ? ClickZone::Left : ClickZone::Right;
        // 真ん中の段の高さを 3 つに: 境は rp + (1000 - 2rp) * k / 3（×1000）
        const long long y3 = y * 3000LL, span = 1000 - 2 * rp;
        const int sub = y3 < h * (3 * rp + span) ? 0 : y3 < h * (3 * rp + 2 * span) ? 1 : 2;
        return static_cast<ClickZone>((col == 0 ? static_cast<int>(ClickZone::LeftTop) : static_cast<int>(ClickZone::RightTop)) + sub);
    }
    const int e = (int)(x * 8LL / w); // 0〜7
    const int col = more ? (e <= 2 ? e : e <= 4 ? 3 : e - 1)
                         : kClickZoneBasicCols[e <= 1 ? e : e <= 5 ? 2 : e - 3];
    return static_cast<ClickZone>((row == 0 ? 0 : static_cast<int>(ClickZone::BottomFarLeft)) + col);
}

// マスの四角（画面に対する割合 0〜1）。ClickZoneAt と同じ区切り。乗った時の案内の帯に使う
struct ClickZoneBox { float left, top, right, bottom; };
inline ClickZoneBox ClickZoneBounds(ClickZone zone, int edge, bool more = true)
{
    edge = ClickZoneClampEdge(edge);
    const float rf = ClickZoneRowPermille(edge) / 1000.0f, sf = edge / 100.0f;
    const int i = static_cast<int>(zone);
    switch (ClickZoneRow(zone))
    {
    case 0:
    case 2:
    {
        const int col = i - (ClickZoneRow(zone) == 0 ? 0 : static_cast<int>(ClickZone::BottomFarLeft));
        float l = kClickZoneRowEighths[col] / 8.0f, r = kClickZoneRowEighths[col + 1] / 8.0f;
        if (!more) // ふつうの形: 5 つの区切り（増やした場所は使わないが、隣の幅を返しておく）
            for (int k = 0; k < 5; k++)
                if (kClickZoneBasicCols[k] == col) { l = kClickZoneRowEighthsBasic[k] / 8.0f; r = kClickZoneRowEighthsBasic[k + 1] / 8.0f; }
        return ClickZoneRow(zone) == 0 ? ClickZoneBox{ l, 0.0f, r, rf } : ClickZoneBox{ l, 1.0f - rf, r, 1.0f };
    }
    default:
    {
        if (zone == ClickZone::Center) return { sf, rf, 1.0f - sf, 1.0f - rf };
        const bool left = i < static_cast<int>(ClickZone::Center);
        const int sub = i - (left ? static_cast<int>(ClickZone::LeftTop) : static_cast<int>(ClickZone::RightTop));
        const float span = (1.0f - 2 * rf) / 3.0f;
        float t = rf + span * sub, b = sub == 2 ? 1.0f - rf : rf + span * (sub + 1);
        if (!more) { t = rf; b = 1.0f - rf; } // ふつうの形: 左右の列は 1 つ
        return left ? ClickZoneBox{ 0.0f, t, sf, b } : ClickZoneBox{ 1.0f - sf, t, 1.0f, b };
    }
    }
}

// 2 つの四角を合わせた四角（親と、親に含めた「なし」の場所）
inline ClickZoneBox ClickZoneUnion(const ClickZoneBox& a, const ClickZoneBox& b)
{
    return { a.left < b.left ? a.left : b.left, a.top < b.top ? a.top : b.top,
             a.right > b.right ? a.right : b.right, a.bottom > b.bottom ? a.bottom : b.bottom };
}

// 保存してある操作の並びを今の形に移す。前の版の形: 13 か所（上下 5 つ・左右 1 つ）、その前の 3×3 の 9 か所。
// 今ある場所の操作は同じ場所へ（左右の列の操作は 3 つに分けた真ん中へ）。新しい場所は空（既定＝なし）
inline void ClickZoneMigrate(const std::vector<std::wstring>& items, std::wstring (&out)[kClickZoneCount])
{
    for (auto& o : out) o.clear();
    // 13 か所の番号 → 今の番号
    static const int k13[13] = { 0, 1, 3, 5, 6, 8, 10, 12, 14, 15, 17, 19, 20 };
    if (items.size() == 9)
    {
        // 3×3 → 13 か所（上下の角は、上下の段の左右 2 つずつへ）→ 今の形
        static const int kFrom9[13] = { 0, 0, 1, 2, 2, 3, 4, 5, 6, 6, 7, 8, 8 };
        for (int i = 0; i < 13; i++) out[k13[i]] = items[kFrom9[i]];
    }
    else if (items.size() == 13)
    {
        for (int i = 0; i < 13; i++) out[k13[i]] = items[i];
    }
    else
    {
        for (int i = 0; i < kClickZoneCount && i < (int)items.size(); i++) out[i] = items[i];
    }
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
