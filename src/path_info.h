#pragma once
#include "app.h"

// お気に入り・本棚に登録したものの有無と種類。
// ネットワーク上と HDD 上のものは応答を待つと画面が固まる（止まった HDD は回り出すまで数秒）ので、
// 裏で調べて WM_PATH_INFO で知らせる
constexpr UINT WM_PATH_INFO = WM_APP + 63;      // 調べ終わったものがある
constexpr UINT WM_LIBRARY_CHANGED = WM_APP + 64; // 改名でお気に入り・本棚のパスが変わった

struct PathInfo {
    bool known = false; // まだ調べていなければ false（exists と isDir は推測）
    bool exists = true;
    bool isDir = false;
    FILETIME lastWrite = {};
    ULONGLONG size = 0;
};

// UI スレッドから呼ぶ。waitLocal なら、HDD 上でもその場で調べる（ネットワークは常に裏）
PathInfo GetPathInfo(const std::wstring& path, bool waitLocal = false);
// 置き場所のドライブが HDD か。分からない時（ネットワークなど）は false。ドライブごとに覚えておく（UI スレッドだけ）
bool IsSeekPenaltyDrive(const std::wstring& path);
// 応答を待つと画面が固まりうる場所か（ネットワーク上か HDD 上）。UI スレッドだけ
bool IsSlowPath(const std::wstring& path);
std::vector<std::wstring> TakePathInfoResults(); // WM_PATH_INFO を受けたら呼ぶ。調べ終わったパス

// 改名に成功したら呼ぶ。お気に入りと本棚のパスを更新する（フォルダなら、その中のものも）
void OnPathRenamed(const std::wstring& oldPath, const std::wstring& newPath);
