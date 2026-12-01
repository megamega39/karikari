#pragma once
#include "app.h"
#include <functional>

bool IsImageFile(const std::wstring& path);
bool IsViewableFile(const std::wstring& name);
void InitListView();
void LoadFolder(const std::wstring& folderPath);
void PopulateListView();
void SortFileList(int column);
void RebuildViewableFiles();
void SetListItems(std::vector<FileItem> items, bool newPlace); // 一覧の全項目を設定する唯一の入口（絞り込みと索引も更新）
// 一覧を変えて描き直し、現在位置と選択を合わせ直す。項目を変えないなら change は空でよい
void UpdateList(const std::function<void()>& change, bool keepScroll = false, bool redisplay = false);
// 今の場所を読み直す。改名したときは新旧のパスを渡す
void ReloadFolder(const std::wstring& renamedFrom = L"", const std::wstring& renamedTo = L"");
void ListViewSelectItem(int index, int count = 1, bool ensureVisible = true); // count=2で見開き時2アイテム選択
void SetFileListFilter(const std::wstring& filter);
void RemoveFileItemByPath(const std::wstring& path);
void StartInlineRename(int index); // ファイルリストのインラインリネーム開始
void CancelInlineRename();         // インラインリネームキャンセル

// 仮想リスト用: アイテムデータ取得ヘルパー
std::wstring FormatFileSize(ULONGLONG size);
std::wstring GetFileType(const std::wstring& name, bool isDir);
std::wstring FormatFileTime(const FILETIME& ft);
int GetFileIconIndex(const std::wstring& path, bool isDir);

// サムネイルグリッド表示
void SwitchToGridView();
void SwitchToListView();
void ApplyThumbnailSize(int size);
int GetThumbnailIndex(int fileItemIndex);  // グリッド用サムネイルインデックス
void OnThumbnailDone(WPARAM wParam, LPARAM lParam); // WM_THUMB_DONE ハンドラ
bool ThumbShutdown(DWORD timeoutMs); // 終了時: サムネイル生成の完了を待つ
void ApplyFileListTheme(); // 明暗を一覧に反映する
void RebuildGridForTheme(); // グリッド表示なら作り直す
