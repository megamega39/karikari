#pragma once
// 書庫とフォルダの表紙のサムネイルをディスクに残す（次に起動した時、作り直さずに出すため）
#include <windows.h>
#include <string>

struct IWICImagingFactory;

// オン・オフと容量の上限。起動時と設定の OK の時に呼ぶ（どのスレッドから読んでもよい）
void ThumbDiskConfigure(bool enabled, int capMB);
bool ThumbDiskEnabled();

// 残っていれば、そのファイルのパスを返して「今使った」にする。無ければ false
bool ThumbDiskLookup(const std::wstring& key, std::wstring& file);
// 作ったサムネイルを JPEG で残す（同時に何本のスレッドから呼んでもよい）
void ThumbDiskSave(const std::wstring& key, HBITMAP hbmp, IWICImagingFactory* factory);

// 上限を超えていたら、裏で古い物から消す
void ThumbDiskTrimAsync();
// 使っている量（バイト）と、全部消す（設定画面用。呼んだスレッドで行う）
unsigned long long ThumbDiskUsage();
void ThumbDiskClear();
// 終了時: 裏の片付けを、時間内なら待つ
void ThumbDiskShutdown(DWORD timeoutMs);
