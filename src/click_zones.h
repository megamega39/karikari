#pragma once
// 画像の端をクリックして操作する時の、場所の決め方と操作の割り当て。Windows に頼らない

enum class ClickZone { None, Left, Right, Top, Bottom, TopLeft, TopRight };
enum class ClickZoneAction { None, PrevPage, NextPage, PrevBook, NextBook, FirstPage, LastPage };

// 窓の中の位置 (x, y) がどの端か。左右は幅の 1/4 ずつ、上下は（左右の端を除いた真ん中の列で）高さの 15% ずつ。
// 左右の端の上 15% は角（最初・最後のページ）。下の角は左右の端
inline ClickZone ClickZoneAt(int x, int y, int w, int h)
{
    if (w <= 0 || h <= 0 || x < 0 || y < 0 || x >= w || y >= h) return ClickZone::None;
    const bool top = y * 100 < h * 15;
    if (x * 4 < w) return top ? ClickZone::TopLeft : ClickZone::Left;
    if (x * 4 >= w * 3) return top ? ClickZone::TopRight : ClickZone::Right;
    if (top) return ClickZone::Top;
    if (y * 100 >= h * 85) return ClickZone::Bottom;
    return ClickZone::None;
}

// 端の操作。reversed（設定「ページ送りボタンを左右逆にする」。ボタンと同じ向きにする）では左が次のページ、
// 右が前のページ。上は前の本（書庫・フォルダ）、下は次の本。左上・右上の角は最初・最後のページ（reversed では逆）
inline ClickZoneAction ClickZoneActionOf(ClickZone zone, bool reversed)
{
    switch (zone)
    {
    case ClickZone::Left:   return reversed ? ClickZoneAction::NextPage : ClickZoneAction::PrevPage;
    case ClickZone::Right:  return reversed ? ClickZoneAction::PrevPage : ClickZoneAction::NextPage;
    case ClickZone::Top:    return ClickZoneAction::PrevBook;
    case ClickZone::Bottom: return ClickZoneAction::NextBook;
    case ClickZone::TopLeft:  return reversed ? ClickZoneAction::LastPage : ClickZoneAction::FirstPage;
    case ClickZone::TopRight: return reversed ? ClickZoneAction::FirstPage : ClickZoneAction::LastPage;
    default:                return ClickZoneAction::None;
    }
}
