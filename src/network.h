#pragma once
#include "app.h"
#include "network_path.h"

// ネットワーク（NAS・ほかのパソコン）。待たされるので、NetworkSearch 以下の 3 つは裏のスレッドから呼ぶ
constexpr UINT WM_NETWORK_FOUND = WM_APP + 75; // 見つかった（wParam = 1: 途中の 1 つ、0: 探し終わった全部。lParam = std::vector<std::wstring>*、\\名前 の並び）
constexpr UINT WM_NETWORK_ADD = WM_APP + 76;   // 「NAS・共有フォルダを追加…」が押された
void NetworkSearchStart();                     // 裏で探し始める（UI スレッドから）
DWORD NetworkListShares(const std::wstring& server, std::vector<std::wstring>& names); // 共有フォルダの名前（隠し共有は除く）
// path の共有（\\名前 なら共有の一覧）に届くか。ask なら、必要な時に Windows のパスワードの画面を出す。0 = 届く
DWORD NetworkReach(const std::wstring& path, bool ask);
const wchar_t* NetworkErrorKey(DWORD error);   // 知らせる文のキー（つながらない・アクセスできない）

// 人が足した NAS・パソコン（設定 networkServers）
std::vector<std::wstring> NetworkSavedServers();
void NetworkSaveServer(const std::wstring& server, bool add);
