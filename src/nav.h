#pragma once
#include "app.h"
#include "archive_utils.h"
#include "archive.h"

// path は値で受け取る。一覧や履歴の要素を渡されても、処理中にそれらを作り直すため（参照だと解放済みになる）
void NavigateTo(std::wstring path, NavigateOptions opts = {});
void NavigateBack();
std::wstring NavCurrentPlace(); // 戻る・進むの記録に入れる今の場所（本棚画面か、開いている書庫。なければ空）
void NavRecordPlace(const std::wstring& to);
void EnterStarsMode(); // ツリーを★モードにする（★画面は出さない）
void EnterHistoryMode(); // ツリーを履歴モードにする（履歴の並びは出さない）
void EnterBookshelfMode(); // ツリーを本棚モードにする（本棚画面は出さない） // これから to へ行く前に、今の場所を戻る記録に入れる
std::wstring NavPlaceName(const std::wstring& place); // ▼の一覧に出す名前
// 戻る・進むで今の場所を記録する時の名前。NavCurrentPlace に加え、フォルダの並び（"VIEW:" + フォルダ）と、
// 通常モードでフォルダの画像・動画を見ている時はそのファイル。フォルダ間の移動は記録しないので、戻る・進むの時だけ使う
std::wstring NavHerePlace();
bool NavPlaceGone(const std::wstring& place); // 消えた棚・フォルダの記録か（戻る・進むで行けない）
void OpenDroppedFiles(HDROP drop);
void NavigateForward();
void NavigateUp();
void GoToFile(int index);
bool IsShowingFile(const std::wstring& path); // 画像または動画として表示中のファイルか
void ResyncCurrentFile(const std::vector<FileItem>& allItems, int prevIndex, bool select, bool redisplay); // 一覧が変わった後に、現在位置を合わせ直す
void ClearShownFile(); // 現在位置をなしにする
void ExitMediaMode(); // 動画モードを終え、ビューアーを表示する
void GoToNextView(); // 次の画面へ（見開きなら2枚分）
void GoToPrevView(); // 前の画面へ（戻り先の枚数で決める）
void ClearViewHistory(); // 進んできた記録を消す
void NavigateToSiblingArchive(int direction); // direction: -1=前, +1=次
void NavigateToSiblingFolder(int direction);  // 非書庫モードで前後のフォルダに移動
void NavResetSettings(); // 設定変更時に呼ぶ
void NavHistorySave();   // 戻る/進む履歴を永続化
void NavHistoryLoad();   // 戻る/進む履歴を復元

struct ArchiveLoadResult {
    int generation;
    std::wstring archivePath;
    std::vector<FileItem> fileItems;
    std::vector<std::wstring> viewableFiles;
    std::unordered_map<std::wstring, int> viewableFileIndex;
    std::unordered_map<std::wstring, int> fileItemIndex;
    NavigateOptions opts;
    int startIndex = 0; // 最初に表示するページ
    bool reload = false; // F5 の読み直し（一覧だけ差し替え、表示中のページは保つ）
    std::wstring place;  // 実際に見せる場所（archivePath のまま。再開するページが中のフォルダにあれば、そのフォルダ）
    bool folders = false; // フォルダの形で見せるか
    bool opened = false;  // 書庫は開けたか（開けたのに一覧が空なら、見られる物が無い）
    ArchiveOpenError error = ArchiveOpenError::None;
    int navGeneration = 0; // 頼んだ時の移動の番号（中の書庫の取り出しを、ほかの場所へ移ったらやめるため）
    ArchiveTreeRows treeRows;       // ツリーで書庫の下に出すフォルダと書庫
    std::vector<FileItem> siblings; // 中の書庫なら、同じフォルダにある中の書庫（↑↓で移る先）
};

void ReloadArchiveAsync(); // 開いている書庫を裏で読み直す（F5）

int GetArchiveLoadGeneration();
void ApplyArchiveLoadResult(ArchiveLoadResult* result);

// HDD・ネットワーク上の場所は、種類の確認と中身の読み取りを裏で行い、終わったら知らせる（lParam = 結果。受けた側が OnNavProbed に渡す）
constexpr UINT WM_NAV_PROBED = WM_APP + 66;
// 見開きの判定に使う画像の大きさを裏で調べ終わった（wParam = 番号、lParam = ページ）。受けた側が OnSpreadSizes に渡す
constexpr UINT WM_SPREAD_SIZES = WM_APP + 68;
void OnSpreadSizes(WPARAM wParam, LPARAM lParam);
void OnNavProbed(LPARAM lParam);
