#pragma once
#include "app.h"
#include "click_zones.h"

constexpr int kDefaultCacheMB = 1024;
constexpr int kCacheDefaultVersion = 1; // 既定値を変えた回数
constexpr int kThumbSizeMin = 64, kThumbSizeMax = 384; // 左の一覧のグリッドの絵の大きさの範囲
constexpr int kShelfCoverMin = 120, kShelfCoverMax = 520; // 右の一覧のサムネイルの幅の範囲（96 DPI で）
constexpr int kNavBarScaleMin = 50, kNavBarScaleMax = 100; // 一番上の列のボタンの大きさの範囲（%）

// 一番上の列の大きさ（ピクセル）に割合を掛ける。四捨五入し、1 より小さくはしない
inline int ScaleNavBar(int value, int percent)
{
    const int v = (value * percent + 50) / 100;
    return v < 1 ? 1 : v;
}

// 以前の既定値（512）のままの設定を、一度だけ新しい既定値にする。印が保存された後に選んだ 512 は変えない
inline int MigrateCacheMB(int saved, int savedVersion)
{
    return (savedVersion < 1 && saved == 512) ? kDefaultCacheMB : saved;
}

struct AppSettings {
    RECT windowRect = { CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT + 1200, CW_USEDEFAULT + 800 }; // 幅と高さは差で求める
    bool maximized = false;
    int mainSplitPos = 280;
    int sidebarSplitPos = 300;
    std::wstring lastPath;
    int lastFileIndex = -1;
    std::wstring lastImagePath;
    int lastTreeMode = 0;        // 終了時のツリー: 0=通常, 1=本棚, 2=履歴, 3=★
    std::wstring lastShelfPlace; // 終了時に本棚画面を出していたら、その場所（"SHELF:" か "SHELF:" + 棚の id）

    // ユーザー設定
    int cacheSizeMB = kDefaultCacheMB;
    int prefetchCount = 12;
    std::wstring language = L"ja";
    bool wrapNavigation = true;
    bool keepZoom = false; // ページを替えても拡大率を保つ（次のページは読み始めの端から）
    bool spreadFirstSingle = true;    // 見開き時最初のページを単独表示（leeyez_kai準拠）
    bool recursiveLoad = false;       // サブフォルダ再帰読み込み
    bool autoPlayMedia = true;        // 動画自動再生
    bool loopMedia = false;            // 動画・音声の 1 本を繰り返す
    bool continuousMedia = false;      // 終わったら次の動画・音声を続けて再生する（loopMedia とは同時にオンにしない）
    float spreadThreshold = 1.0f;     // 見開き判定閾値
    int thumbnailSize = 111;          // 左の一覧のグリッドの絵の大きさ（初期値はユーザーが選んだ大きさ）
    int shelfCoverWidth = 260;        // 右の一覧（書庫・フォルダ・本棚）のサムネイルの幅（96 DPI で。高さは ×1.4）
    int previewSize = 320;            // プレビューサイズ
    bool thumbDiskCache = true;       // 書庫とフォルダの表紙のサムネイルをディスクに残す
    int thumbDiskCacheMB = 500;       // その上限（超えたら長く使っていない物から消す）
    int theme = 0;                    // 0=ライト, 1=ダーク
    int fontSize = 9;                 // フォントサイズ
    int navBarScale = 100;            // 一番上の列（ナビバー）のボタンの大きさ（%、50〜100。100 が元の大きさ）
    std::wstring networkServers; // ツリーの「ネットワーク」に人が足した NAS・パソコン（\\名前 を | でつなぐ）
    std::wstring navBarButtons, viewerToolbarButtons; // ツールバーのボタンの並びと隠すボタン（toolbar_layout.h。空 = 初期の並び）
    std::wstring treeSortMode = L"Name";  // ツリーソート: Name/Date/Size/Type
    bool treeSortDescending = false;      // ツリーソート降順
    int viewMode = 0;                     // 0=自動, 1=単独, 2=見開き
    bool isRTL = true;                    // 綴じ方向（右綴じ＝日本漫画方式）
    bool enlargeSmallImages = false;      // ウィンドウに合わせるとき、小さい画像も拡大する
    bool archiveOpenList = true;          // 書庫を開いたら、まず中の画像のサムネイル一覧を出す
    int scaleMode = 0;                    // 0=FitWindow, 1=FitWidth, 2=FitHeight, 3=Original
    std::vector<int> columnOrder;         // ファイルリスト列順序（空=デフォルト）
    std::vector<int> columnWidths;        // ファイルリスト列幅（空=デフォルト）
    bool showBars = true;                 // 3 バー一括表示（アドレス/ツール/ステータス）
    bool showSidebar = true;              // 左サイドバー（ツリー + ファイルリスト）表示
    bool hideFileList = false;            // その中のファイル一覧だけを隠し、ツリーを下まで広げる
    bool hideViewerToolbar = false;       // 右の画面のツールバーだけを隠す
    bool showNavBar = true;               // ナビゲーションバー表示
    bool showAddressBar = false;          // アドレスバー表示（バーを隠す・シンプルモードとは別に、これだけ隠せる）。初期値はオフ（ユーザーの希望。使う人は少ない）
    bool showStatusBar = false;           // ステータスバー表示（アドレスバーと同じく、これだけ隠せる）。初期値はオフ（ユーザーの希望）
    bool autoHideViewerToolbar = false;   // ビューアーのツールバーは、カーソルが帯に入った時だけ画像の上に出す
    bool pageGauge = true;                // 画像だけを表示している時、下にカーソルを寄せるとページゲージを出す
    bool hideCursor = true;               // 画像の上でマウスを動かさないでいると、カーソルを隠す（動かすと戻る）
    bool pageGaugeAlways = false;         // ページゲージを、画像と重ならない専用の帯に常に出す
    bool aiUpscale = false;               // 画面で拡大される画像を、AI で高画質にする（upscale.cpp）
    bool mouseGesture = true;             // 右ボタンを押したまま動かすマウスジェスチャー（ビューアーと右の一覧）
    bool gestureTrail = true;             // ジェスチャーの軌跡を描く
    bool viewerContextMenu = false;       // 右の画面（ビューアーと右のサムネイル一覧）で右クリックした時にメニューを出す
    int gestureColor = 3;                 // 軌跡の色（GestureColorSetting。初期は赤 = kGestureColorRed）
    int gestureButton = 0;              // ジェスチャーのボタン（GestureButton*。左はビューアーだけ）
    bool reversePageButtons = true;       // ページ送りボタンと端のクリックを左右逆にする（左が 最後・次）。初期値は漫画向きにオン
    int slideshowSeconds = 5;             // 自動ページ送りの間隔（秒。slideshow.cpp）
    bool slideshowShuffle = false;        // 自動ページ送りで、今のフォルダ・書庫の中からランダムに出す
    bool clickZones = true;               // 画像のクリックで操作する（周り 12 か所、増やすと 20 か所。click_zones.h）
    bool clickZonesMore = false;          // 画面クリックの場所を増やす（周り 12 → 20 か所。click_zones.h）。初めはオフ
    int clickZoneEdge = kClickZoneEdgeDefault;               // 画面クリックの操作する場所の広さ（左右の列の幅の %、5〜25。上下の段はその 6 割。click_zones.h）
    std::wstring clickZoneActions[kClickZoneCount]; // 各マスの操作（click_zones.h の並び。空＝既定、"none"＝なし、他は操作の名前）
    bool simpleMode = false;              // シンプルモード（バーを隠す。サイドバーは残す）
    bool simpleViewerToolbar = false;     // シンプルモードでもビューアーのツールバーを出す
    bool detachedViewer = false;          // ビューアーを別の窓に切り離していた（次に開いた時も切り離す。detach.cpp）
    RECT detachedRect = {};               // 切り離した窓の位置と大きさ（普通の大きさの時。空なら未保存）
    bool keepRotation = true;             // 同じ本・フォルダの中では、回した向きをページを替えても保つ
    bool detachedToolbarAlways = false;   // 切り離した窓でも、ツールバーを画像に重ねずに常に出す
    bool detachedMaximized = false;       // 切り離した窓を最大化していた
    bool simpleHideSideNav = true;        // シンプルモードでサイドバーを隠した時は、上の小さなボタンの列も隠す（窓の一番上に寄せると重ねて出す）。初期値はオン（ユーザーの希望）
    bool starRating = true;               // 5 段階の星を使う。オフならツールバーの星・表紙の印・メニューを出さない（★画面と付けた星は残す）
    int starFolded = 0x3F;                // ★画面の左の一覧で畳んでいる段（ビット 1〜5 = 星の数、0 = 未評価）。初めは全部畳む
    bool checkUpdate = true;              // 起動時に更新を確認する
    int lastUpdateCheckDay = 0;           // 最後に確認した日（1601年からの日数）
    std::wstring notifiedVersion;         // 小窓で知らせた版（同じ版は二度知らせない）
};

enum class InputType { Key, Mouse };

enum class MouseCode {
    None, Left, Right, Middle, X1, X2,
    WheelUp, WheelDown, TiltLeft, TiltRight, DoubleClick,
    MidWheelUp, MidWheelDown, // 中ボタンを押しながらホイール
    Gesture // 右ボタンを押したまま動かす。向きの並びは KeyCombo::vk に入れる（input_utils.h の GestureFromString）
};

// 単一の入力（キーまたはマウス操作 + 修飾キー）
struct KeyCombo {
    UINT vk = 0;
    bool ctrl = false;
    bool shift = false;
    bool alt = false;
    InputType type = InputType::Key;
    MouseCode mouse = MouseCode::None;  // type == Mouse のときのみ有効
};

// キーバインディング（1アクションに複数キー登録可能）
struct KeyBinding {
    std::wstring action;  // アクション名
    std::wstring label;   // 表示名
    std::vector<KeyCombo> keys;  // 登録されたキーコンビネーション（複数可）
};

std::vector<KeyBinding>& GetKeyBindings();
void InitDefaultKeyBindings();
void LoadKeyBindings();
void SaveKeyBindings();
std::wstring KeyComboToString(const KeyCombo& kc);
std::wstring KeyBindingToString(const KeyBinding& kb);
std::wstring FindAction(UINT vk, bool ctrl, bool shift, bool alt);
std::wstring FindAction(const KeyCombo& kc);
std::wstring ActionDisplayName(const std::wstring& action); // 操作の名前（設定のキー割り当てと同じ文）

bool LoadSettings(AppSettings& s);
bool SaveSettings(const AppSettings& s);
std::wstring GetSettingsPath();
void ShowSettingsDialog(HWND hwndParent);

const AppSettings& GetCachedSettings();
void InvalidateSettingsCache();
