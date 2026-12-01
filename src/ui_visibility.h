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

// 見出しの行に「一番上へ・一番下へ」を置けるか（ほかの部品と重なる幅では置かない）
constexpr int kTreeScrollBtnW = 24;
constexpr int kTreeSortBtnW = 80;
inline bool TreeScrollButtonsFit(int sidebarW, bool bookshelf)
{
    const int left = bookshelf ? 122 : 60; // 本棚: 「全削除」の右端 / 通常: 「フォルダ」に残す幅
    return sidebarW >= left + kTreeScrollBtnW * 2 + kTreeSortBtnW;
}

// 仕切りの位置を、両側に最小幅が残る範囲に収める。狭すぎるときは最小幅を優先する
inline int ClampSplit(int pos, int total, int minPanel, int splitter)
{
    const int hi = total - minPanel - splitter;
    if (pos > hi) pos = hi;
    return pos < minPanel ? minPanel : pos;
}
