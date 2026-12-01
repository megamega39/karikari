#pragma once

// UI の状態から、各部品を表示するかどうかを決める（唯一の規則）
struct UiState {
    bool fullscreen = false;
    bool simple = false;   // シンプルモード（バーだけを隠し、サイドバーは残す）
    bool sidebar = true;   // サイドバー（ツリー + ファイルリスト）
    bool bars = true;      // アドレス/ツール/ステータスバー
    bool navBar = true;
    int treeMode = 0;      // 0=通常, 1=本棚, 2=履歴
};

struct UiVisibility {
    bool navBar, addressBar, statusBar, viewerToolbar;
    bool sidebar;          // 一覧・フィルター・仕切り（どのツリーでも共通）
    bool tree;             // 通常・本棚
    bool folderHeader;     // 通常（見出しと並べ替え）
    bool bookshelfHeader;
    bool history;
};

inline UiVisibility ComputeUiVisibility(const UiState& s)
{
    const bool chrome = !s.fullscreen && !s.simple; // バーを出せる状態か
    const bool side = !s.fullscreen && s.sidebar;
    UiVisibility v = {};
    v.navBar = chrome && s.navBar;
    v.addressBar = v.statusBar = v.viewerToolbar = chrome && s.bars;
    v.sidebar = side;
    v.tree = side && s.treeMode != 2;
    v.folderHeader = side && s.treeMode == 0;
    v.bookshelfHeader = side && s.treeMode == 1;
    v.history = side && s.treeMode == 2;
    return v;
}

// 見出しの行の並び。左から 見出し・全削除、右端に並び順（と、その左に 一番上へ・一番下へ）。
// 狭いときは、一番上へ・一番下へ → 見出しの文字 の順に隠す
constexpr int kTreeScrollBtnW = 24;
constexpr int kTreeSortBtnW = 80;
constexpr int kHeaderIconRight = 26; // 本棚・履歴のアイコンの右端
constexpr int kHeaderGap = 4;

struct HeaderLayout {
    bool scroll, label, clear, icon;
    int clearX, clearW, used; // used: 左側の部品の右端
};

// labelW / clearW: 文字の幅から決めた大きさ。right: 右側に必ず残す幅
inline HeaderLayout ComputeHeader(int sidebarW, int labelW, int clearW, int right, bool hasScroll)
{
    HeaderLayout h = {};
    const int limit = sidebarW - right;
    h.icon = limit >= kHeaderIconRight - 2;
    h.label = kHeaderIconRight + labelW + kHeaderGap + clearW + 2 <= limit;
    h.clearX = kHeaderIconRight + (h.label ? labelW + kHeaderGap : 0);
    h.clearW = clearW;
    if (h.clearX + h.clearW + 2 > limit) h.clearW = limit - 2 - h.clearX;
    h.clear = h.clearW >= 24;
    if (!h.clear) h.clearW = 0;
    h.used = h.clearX + h.clearW + kHeaderGap;
    h.scroll = hasScroll && h.label && h.used + kTreeScrollBtnW * 2 <= limit;
    return h;
}

// 通常の見出しに「一番上へ・一番下へ」を置けるか
inline bool TreeScrollButtonsFit(int sidebarW, int labelW)
{
    return sidebarW >= labelW + kTreeScrollBtnW * 2 + kTreeSortBtnW;
}

// 仕切りの位置を、両側に最小幅が残る範囲に収める。狭すぎるときは最小幅を優先する
inline int ClampSplit(int pos, int total, int minPanel, int splitter)
{
    const int hi = total - minPanel - splitter;
    if (pos > hi) pos = hi;
    return pos < minPanel ? minPanel : pos;
}
