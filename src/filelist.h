#pragma once
#include "app.h"
#include <functional>
#include <atomic>

bool IsImageFile(const std::wstring& path);
bool IsViewableFile(const std::wstring& name);
void InitListView();
void LoadFolder(const std::wstring& folderPath);
// フォルダの中身（表示する物だけ、名前順）を読む。UI に触らないので作業スレッドからも呼べる。戻り値はエラーコード（0 = 成功）
DWORD ListFolderItems(const std::wstring& folderPath, std::vector<FileItem>& out);
// 読んだ中身をそのフォルダの一覧として入れる（LoadFolder の読み取り以外の部分）
void SetFolderItems(const std::wstring& folderPath, std::vector<FileItem> items);
void PopulateListView();
void SortFileList(int column);
int FileListSortMark(int column); // 列見出しに出す三角。1 = 昇順（▲）、-1 = 降順（▼）、0 = 出さない
void RebuildViewableFiles();
void SetListItems(std::vector<FileItem> items, bool newPlace); // 一覧の全項目を設定する唯一の入口（絞り込みと索引も更新）
// 一覧を変えて描き直し、現在位置と選択を合わせ直す。項目を変えないなら change は空でよい
void UpdateList(const std::function<void()>& change, bool keepScroll = false, bool redisplay = false);
// 今の場所を読み直す。改名したときは新旧のパスを渡す
void ReloadFolder(const std::wstring& renamedFrom = L"", const std::wstring& renamedTo = L"");
// フォルダの中身が変わった知らせで読み直す。HDD・ネットワーク上なら裏で読み、WM_FOLDER_LISTED で戻す
constexpr UINT WM_FOLDER_LISTED = WM_APP + 67;
void ReloadFolderOnChange();
void OnFolderListed(LPARAM lParam); // WM_FOLDER_LISTED を受けた時
void ListViewSelectItem(int index, int second = -1, bool ensureVisible = true); // second: 2枚表示の時の、2枚目の行（無ければ -1）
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
bool FileListIsGrid();                         // ファイル一覧をグリッドで出しているか
int FileListThumbSize();                       // 今のグリッドの絵の大きさ
void GridViewZoom(int steps, POINT screenPt);  // グリッドの絵の大きさを steps 段（正で大きく）変える。screenPt の下の絵は同じ高さに残る
int GetThumbnailIndex(int fileItemIndex);  // グリッド用サムネイルインデックス
void OnThumbnailDone(WPARAM wParam, LPARAM lParam); // WM_THUMB_DONE ハンドラ
bool ThumbShutdown(DWORD timeoutMs); // 終了時: サムネイル生成の完了を待つ
void ApplyFileListTheme(); // 明暗を一覧に反映する
void RebuildGridForTheme(); // グリッド表示なら作り直す
// パス（画像・書庫・書庫内画像・フォルダ・動画）から cx×cy の縮小画像を作る。作業スレッドから呼ぶ
// （書庫は並び順の先頭の画像＝表紙）。余白は bk（CLR_INVALID なら一覧の地の色）。cancel が立てば途中でやめることがある
HBITMAP MakePathThumbnail(const std::wstring& path, int cx, int cy, const std::atomic<bool>& cancel, COLORREF bk = CLR_INVALID);
