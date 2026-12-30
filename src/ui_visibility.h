#pragma once

// UI の状態から、各部品を表示するかどうかを決める（唯一の規則）
struct UiState {
    bool fullscreen = false;
    bool simple = false;   // シンプルモード（バーだけを隠し、サイドバーは残す）
    bool sidebar = true;   // サイドバー（ツリー + ファイルリスト）
    bool hideFileList = false; // サイドバーの中のファイル一覧だけを隠し、ツリーを下まで広げる
    bool hideViewerToolbar = false; // 右の画面のツールバーだけを隠す（シンプルモードは simpleViewerToolbar で別に決める）
    bool bars = true;      // アドレス/ツール/ステータスバー
    bool navBar = true;
    bool addressBar = true; // アドレスバーだけを隠す設定（bars・simple とは別）
    bool statusBar = true;  // ステータスバーだけを隠す設定（アドレスバーと同じ）
    int treeMode = 0;      // 0=通常, 1=本棚, 2=履歴
    bool simpleViewerToolbar = false; // シンプルモードでもビューアーのツールバーを出す
    bool simpleHideSideNav = false;   // シンプルモードでサイドバーが無い時は、小さなツールバーを窓の上に重ねて、寄せた時だけ出す
    bool detached = false;            // ビューアーを別の窓に切り離している（全画面になるのはその窓だけ。メインはサイドバーを必ず出す）
};

struct UiVisibility {
    bool navBar, addressBar, statusBar, viewerToolbar;
    bool sidebar;          // 左の列（どのツリーでも共通）
    bool fileList;         // その中の一覧・フィルター・ツリーとの仕切り
    bool mainSplitter;     // サイドバーとビューアーの間の仕切り（切り離している時は右にビューアーが無いので出さない）
    bool tree;             // 通常・本棚
    bool folderHeader;     // 通常（見出しと並べ替え）
    bool bookshelfHeader;
    bool history;
    bool sideNav;          // シンプルモードの時だけツリーの上に出す小さなツールバー
    bool sideNavOverlay;   // その小さなツールバーを段に置かず、画像の上に重ねる（窓の一番上に寄せた時だけ出す）
};

inline UiVisibility ComputeUiVisibility(const UiState& s)
{
    const bool mainFull = s.fullscreen && !s.detached; // 切り離している時、全画面になるのはビューアーの窓だけ
    const bool chrome = !mainFull && !s.simple; // メインの窓のバーを出せる状態か
    const bool side = !mainFull && (s.sidebar || s.detached); // 切り離している時は、メインが空にならないようにサイドバーを必ず出す
    UiVisibility v = {};
    v.navBar = chrome && s.navBar;
    v.addressBar = v.statusBar = chrome && s.bars;
    v.addressBar = v.addressBar && s.addressBar;
    v.statusBar = v.statusBar && s.statusBar;
    v.viewerToolbar = !s.fullscreen && !s.simple && s.bars && !s.hideViewerToolbar; // ビューアーの窓（切り離していればその窓）の全画面で隠す
    if (!s.fullscreen && s.simple && s.simpleViewerToolbar) v.viewerToolbar = true; // 小さなツールバーのボタンで出せる
    v.sidebar = side;
    v.fileList = side && !s.hideFileList;
    v.mainSplitter = side && !s.detached;
    v.tree = side && s.treeMode != 2; // 履歴はツリーの代わりに一覧
    v.folderHeader = side && s.treeMode == 0;
    v.bookshelfHeader = side && (s.treeMode == 1 || s.treeMode == 3); // ★は本棚と同じ形
    v.history = side && s.treeMode == 2;
    v.sideNav = !mainFull && s.simple; // ナビバーが隠れても切り替え・戻せるように。ツリーが無い時は窓の一番上に出す
    v.sideNavOverlay = v.sideNav && !side && s.simpleHideSideNav; // サイドバーがある時は左の列の上に置いたまま
    return v;
}

// 見出しの行の並び。左から 見出し・全削除、右端に並び順（と、その左に 一番上へ・一番下へ）。
// 狭いときは、開いている場所 → 一番上へ・一番下へ → 見出しの文字 の順に隠す。1つ分しかなければ、開いている場所だけ出す
constexpr int kTreeScrollBtnW = 24;
constexpr int kTreeSortDirW = 24;     // 昇順・降順
constexpr int kTreeSortNameMin = 56;  // 並べる項目の名前
constexpr int kTreeSortNameMax = 96;

// 並べる項目のボタンの幅。文字に合わせるが、昇順・降順の場所は必ず残す
inline int TreeSortNameW(int textW, int sidebarW)
{
    int w = textW + 14;
    if (w < kTreeSortNameMin) w = kTreeSortNameMin;
    if (w > kTreeSortNameMax) w = kTreeSortNameMax;
    if (w > sidebarW - kTreeSortDirW) w = sidebarW - kTreeSortDirW;
    return w < 0 ? 0 : w;
}
constexpr int kHeaderIconRight = 22; // 本棚・履歴のアイコンの右端
constexpr int kHeaderGap = 4;

// 空いている幅に置けるボタンの数
inline int TreeButtonsFit(int space)
{
    const int n = space / kTreeScrollBtnW;
    return n < 0 ? 0 : n > 3 ? 3 : n;
}

// i 番目（0: 一番上へ、1: 開いている場所、2: 一番下へ）を出すか。出すなら、左から何番目か（出さないなら -1）
inline int TreeButtonSlot(int buttons, int i)
{
    if (buttons == 3) return i;
    if (buttons == 2) return i == 0 ? 0 : i == 2 ? 1 : -1;
    return buttons == 1 && i == 1 ? 0 : -1;
}

struct HeaderLayout {
    bool label, clear, icon;
    int buttons; // 出すボタンの数（0〜3）
    int clearX, clearW, used; // used: 左側の部品の右端
};

// labelW / clearW: 文字の幅から決めた大きさ。right: 右側に必ず残す幅
inline HeaderLayout ComputeHeader(int sidebarW, int labelW, int clearW, int right, bool hasScroll)
{
    HeaderLayout h = {};
    const int limit = sidebarW - right;
    h.icon = limit >= kHeaderIconRight;
    h.label = kHeaderIconRight + labelW + kHeaderGap + clearW + 2 <= limit;
    h.clearX = kHeaderIconRight + (h.label ? labelW + kHeaderGap : 0);
    h.clearW = clearW;
    if (h.clearX + h.clearW + 2 > limit) h.clearW = limit - 2 - h.clearX;
    h.clear = h.clearW >= 24;
    if (!h.clear) h.clearW = 0;
    h.used = h.clearX + h.clearW + kHeaderGap;
    h.buttons = hasScroll && h.label ? TreeButtonsFit(limit - h.used) : 0;
    return h;
}

// 仕切りの位置を、両側に最小幅が残る範囲に収める。狭すぎるときは最小幅を優先する
inline int ClampSplit(int pos, int total, int minPanel, int splitter)
{
    const int hi = total - minPanel - splitter;
    if (pos > hi) pos = hi;
    return pos < minPanel ? minPanel : pos;
}
