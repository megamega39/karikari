#pragma once
#include <windows.h>

struct AppSettings;

// ビューアー（とそのツールバー・動画・サムネイルの並び）を別の窓に切り離す。
// 閉じると元に戻る。切り離していたかと窓の位置は settings.json に残し、次に開いた時も切り離す
HWND RightPaneParent();            // 右側の部品を置く窓（切り離していればその窓、でなければメインの窓）
bool IsViewerDetached();
bool IsAppRootWindow(HWND root);   // karikari の窓（メインか、切り離した窓）か
HWND PopupOwner(HWND hwnd);        // 小窓・メニューの持ち主。切り離した窓から開く時（メインが最小化の時も）は、メインの代わりにその窓
void ToggleViewerDetach();         // 切り離す・戻す
void ViewerDetachToggleToolbar();  // 設定 detachedToolbarAlways の切り替え（キー）
void ViewerDetachRestore(const AppSettings& s); // 起動の時（メインの窓を出した後）。前回切り離していたら切り離す
void ViewerDetachOnAppClose();     // メインを閉じる前に、部品をメインに戻す（切り離していたことは覚えておく）
void ViewerDetachFillSettings(AppSettings& s); // 終了の時に保存する値
void ViewerDetachEnable(bool enable); // メインが押せない間（設定の小窓など）は、切り離した窓も押せなくする
void ViewerDetachSyncTitle();      // メインの窓のタイトル（開いているファイル）を、切り離した窓にも出す
void ViewerDetachApplyTheme();     // 明暗を切り離した窓のタイトルバーに
