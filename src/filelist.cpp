#include "filelist.h"
#include "archive_utils.h"
#include "shelfview.h"
#include "file_utils.h"
#include "orientation.h"
#include "image_extra.h"
#include "nav.h"
#include "natural_sort.h"
#include "task_pool.h"
#include "window.h"
#include "archive.h"
#include "tree.h"
#include "stream_cache.h"
#include "media.h"
#include "utils.h"
#include "i18n.h"
#include "viewer.h"
#include "settings.h"
#include <commoncontrols.h>
#include <commctrl.h>
#include <shlwapi.h>
#include <shlobj.h>
#include <uxtheme.h>
#include "theme.h"
#include "path_info.h"
#include "network.h"
#include "thumb_cache.h"
#include "thumb_disk.h"
#include <unordered_map>
#include <thread>
#include <atomic>
#include <memory>

constexpr UINT WM_THUMB_DONE = WM_APP + 8;


#pragma comment(lib, "shlwapi.lib")

// フィルター用グローバル
static std::wstring g_filterText;
static std::vector<FileItem> g_allFileItems;

bool IsImageFile(const std::wstring& path)
{
    return HasExtension(path, kImageExts);
}

bool IsViewableFile(const std::wstring& name)
{
    return IsImageFile(name) || IsArchiveFile(name) || IsMediaFile(name);
}

// フォルダ・画像・書庫のみ表示対象
static bool IsSupportedFile(const std::wstring& name, bool isDir)
{
    if (isDir) return true;
    return IsViewableFile(name);
}

// フォルダの中身を名前順で列挙する。戻り値はエラーコード（0 = 成功）
static DWORD EnumFolder(const std::wstring& folderPath, std::vector<FileItem>& out)
{
    if (IsServerPath(folderPath)) // \\名前: 共有フォルダを並べる
    {
        std::vector<std::wstring> names;
        const DWORD e = NetworkListShares(folderPath, names);
        for (auto& name : names)
        {
            FileItem item;
            item.name = name;
            item.fullPath = EnsureTrailingSlash(folderPath) + name;
            item.isDirectory = true;
            out.push_back(std::move(item));
        }
        std::sort(out.begin(), out.end(), [](const FileItem& a, const FileItem& b) { return NaturalPathCompare(a.name, b.name) < 0; });
        return e;
    }

    std::wstring searchPath = EnsureTrailingSlash(folderPath) + L'*';

    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileExW(searchPath.c_str(), FindExInfoBasic, &fd,
                                     FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (hFind == INVALID_HANDLE_VALUE) return GetLastError();

    do
    {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0)
            continue;
        // 隠しファイル・システムファイルをスキップ
        if (fd.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM))
            continue;

        bool isDir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;

        // フォルダ・画像・書庫のみ
        if (!IsSupportedFile(fd.cFileName, isDir))
            continue;

        FileItem item;
        item.name = fd.cFileName;
        item.fullPath = EnsureTrailingSlash(folderPath) + fd.cFileName;
        item.isDirectory = isDir;
        item.fileSize = ((ULONGLONG)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        item.lastWriteTime = fd.ftLastWriteTime;

        out.push_back(std::move(item));
    } while (FindNextFileW(hFind, &fd));

    FindClose(hFind);

    // ソート: フォルダ優先、名前順
    std::sort(out.begin(), out.end(),
        [](const FileItem& a, const FileItem& b) {
            if (a.isDirectory != b.isDirectory) return a.isDirectory > b.isDirectory;
            return NaturalPathCompare(a.name, b.name) < 0;
        });
    return ERROR_SUCCESS;
}

static int CompareFileItems(const FileItem& a, const FileItem& b);
static bool g_listSorted = false; // この場所で、利用者が並べ替えたか

static void SortItems(std::vector<FileItem>& items)
{
    std::sort(items.begin(), items.end(),
        [](const FileItem& a, const FileItem& b) { return CompareFileItems(a, b) < 0; });
}

// 全項目を絞り込んで、一覧と索引を作り直す
static void ApplyListFilter()
{
    if (g_filterText.empty())
    {
        g_app.nav.fileItems = g_allFileItems;
    }
    else
    {
        // 大文字小文字無視でフィルタリング
        const std::wstring lowerFilter = ToLowerW(g_filterText);
        g_app.nav.fileItems.clear();
        for (auto& item : g_allFileItems)
            if (ToLowerW(item.name).find(lowerFilter) != std::wstring::npos)
                g_app.nav.fileItems.push_back(item);
    }
    RebuildViewableFiles();
}

// 列見出しの三角を描き直す
static void RedrawSortMark()
{
    HWND header = g_app.wnd.hwndList ? ListView_GetHeader(g_app.wnd.hwndList) : nullptr;
    if (header) InvalidateRect(header, nullptr, TRUE);
}

// 一覧の全項目を設定する唯一の入口。newPlace: 別の場所に移った（絞り込みと並べ替えを解除する）
void SetListItems(std::vector<FileItem> items, bool newPlace)
{
    g_allFileItems = std::move(items);
    if (newPlace)
    {
        g_listSorted = false;
        g_filterText.clear();
        // 入力欄も空にする（変更通知は、絞り込みの文字と同じなので何もしない）
        if (g_app.wnd.hwndFilterBox && GetWindowTextLengthW(g_app.wnd.hwndFilterBox) > 0)
            SetWindowTextW(g_app.wnd.hwndFilterBox, L"");
    }
    else if (g_listSorted) SortItems(g_allFileItems);
    ApplyListFilter();
    RedrawSortMark();
}

DWORD ListFolderItems(const std::wstring& folderPath, std::vector<FileItem>& out)
{
    return EnumFolder(folderPath, out);
}

void SetFolderItems(const std::wstring& folderPath, std::vector<FileItem> items)
{
    g_app.nav.currentFolder = folderPath;
    g_app.nav.listIsFolder = true;
    SetListItems(std::move(items), true);
}

void LoadFolder(const std::wstring& folderPath)
{
    std::vector<FileItem> items;
    EnumFolder(folderPath, items);
    SetFolderItems(folderPath, std::move(items));
}

static int SelectedRow()
{
    HWND h = g_app.wnd.hwndList;
    return h ? (int)SendMessageW(h, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED) : -1;
}

static bool IsRowVisible(int i)
{
    HWND h = g_app.wnd.hwndList;
    RECT rc, r = { LVIR_BOUNDS };
    if (i < 0 || !SendMessageW(h, LVM_GETITEMRECT, i, (LPARAM)&r)) return false;
    GetClientRect(h, &rc);
    return r.bottom > rc.top && r.top < rc.bottom;
}

void UpdateList(const std::function<void()>& change, bool keepScroll, bool redisplay)
{
    auto& nav = g_app.nav;
    const int row = SelectedRow();
    const std::wstring selected = (row >= 0 && row < (int)nav.fileItems.size()) ? nav.fileItems[row].fullPath : L"";
    // 表示中のファイルとは別の行（フォルダなど）を選んでいたら、その選択を保つ
    const bool otherRow = !selected.empty() && selected != nav.shownFile && selected != nav.shownFile2;
    const bool ensure = !keepScroll || IsRowVisible(row); // 利用者がスクロールして離れていたら戻さない
    const int prevIndex = nav.currentFileIndex;

    // 選択の変化を「利用者が行を選んだ」と取り違えて、別の画像を開かないようにする
    const bool oldSuppress = g_app.suppressListNotify;
    g_app.suppressListNotify = true;

    if (change) change();
    PopulateListView();

    int keepRow = -1;
    if (otherRow)
    {
        auto it = nav.fileItemIndex.find(ToLowerW(selected));
        if (it != nav.fileItemIndex.end()) keepRow = it->second;
    }
    g_app.suppressListScroll = !ensure;
    ResyncCurrentFile(g_allFileItems, prevIndex, keepRow < 0, redisplay);
    g_app.suppressListScroll = false;
    if (keepRow >= 0) ListViewSelectItem(keepRow, -1, ensure);

    g_app.suppressListNotify = oldSuppress;
}

static bool SameItems(const std::vector<FileItem>& a, const std::vector<FileItem>& b)
{
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](const FileItem& x, const FileItem& y) {
        return x.fullPath == y.fullPath && x.isDirectory == y.isDirectory && x.fileSize == y.fileSize
            && CompareFileTime(&x.lastWriteTime, &y.lastWriteTime) == 0;
    });
}

static void ApplyReloadedItems(std::vector<FileItem> items, DWORD e, bool renamed, bool shownRenamed);

void ReloadFolder(const std::wstring& renamedFrom, const std::wstring& renamedTo)
{
    auto& nav = g_app.nav;
    const bool renamed = !renamedFrom.empty();
    bool shownRenamed = false;
    if (renamed)
    {
        auto follow = [&](std::wstring& s) {
            if (s.empty() || _wcsicmp(s.c_str(), renamedFrom.c_str()) != 0) return false;
            s = renamedTo;
            return true;
        };
        shownRenamed = follow(nav.shownFile);
        follow(nav.shownFile2);
        follow(nav.currentPath);
    }

    if (!nav.listIsFolder)
    {
        // 書庫・本棚カテゴリの一覧。フォルダの中身で置き換えず、改名だけを反映する
        if (!renamed || nav.inArchiveMode) return;
        UpdateList([&] {
            std::vector<FileItem> items = g_allFileItems;
            for (auto& i : items)
                if (_wcsicmp(i.fullPath.c_str(), renamedFrom.c_str()) == 0) { i.fullPath = renamedTo; i.name = PathBaseName(renamedTo); }
            SetListItems(std::move(items), false);
        });
        return;
    }
    if (nav.currentFolder.empty()) return;

    std::vector<FileItem> items;
    const DWORD e = EnumFolder(nav.currentFolder, items);
    ApplyReloadedItems(std::move(items), e, renamed, shownRenamed);
}

// 読み直した中身を一覧に入れる（その場で読んだ時も、裏で読んだ時も）
static void ApplyReloadedItems(std::vector<FileItem> items, DWORD e, bool renamed, bool shownRenamed)
{
    auto& nav = g_app.nav;
    // フォルダがなくなったのなら空にする。一時的に読めないだけなら今の一覧を残す
    if (e != ERROR_SUCCESS && e != ERROR_FILE_NOT_FOUND && e != ERROR_PATH_NOT_FOUND) return;
    if (g_listSorted) SortItems(items);
    if (!renamed && SameItems(items, g_allFileItems)) return; // 対象外のファイルの変化など

    // 改名の前に表示を解放している場合は、表示し直す
    const bool redisplay = shownRenamed && !nav.isMediaMode && !g_app.viewer.bitmap;
    UpdateList([&] { SetListItems(std::move(items), false); }, !renamed, redisplay);
}

// フォルダの中身が変わった時の読み直し。HDD・ネットワーク上なら裏で読む（止まらないように）
struct FolderListed { std::wstring folder; std::vector<FileItem> items; DWORD error = 0; };
static bool g_folderListing = false;      // 裏で読んでいる途中
static bool g_folderListAgain = false;    // 読んでいる途中に次の変化が来た（終わったらもう1回だけ読む）

static void StartFolderListing()
{
    auto* r = new FolderListed{ g_app.nav.currentFolder };
    g_folderListing = true;
    const bool submitted = TaskSubmit([](void* ctx) {
        std::unique_ptr<FolderListed> r(static_cast<FolderListed*>(ctx));
        r->error = ListFolderItems(r->folder, r->items);
        auto* raw = r.release();
        if (!PostMessageW(g_app.wnd.hwndMain, WM_FOLDER_LISTED, 0, (LPARAM)raw)) delete raw; // 終了間際（窓が無い）
    }, r);
    if (!submitted)
    {
        delete r;
        g_folderListing = false;
        ReloadFolder(); // 裏に回せなければ、その場で
    }
}

void ReloadFolderOnChange()
{
    if (!g_app.nav.listIsFolder || g_app.nav.currentFolder.empty()) return;
    if (!IsSlowPath(g_app.nav.currentFolder)) { ReloadFolder(); return; }
    if (g_folderListing) { g_folderListAgain = true; return; }
    StartFolderListing();
}

void OnFolderListed(LPARAM lParam)
{
    std::unique_ptr<FolderListed> r(reinterpret_cast<FolderListed*>(lParam));
    g_folderListing = false;
    if (!r) return;
    // まだ同じフォルダを一覧に出している時だけ使う
    const bool same = g_app.nav.listIsFolder && _wcsicmp(g_app.nav.currentFolder.c_str(), r->folder.c_str()) == 0;
    if (same) ApplyReloadedItems(std::move(r->items), r->error, false, false);
    if (g_folderListAgain)
    {
        g_folderListAgain = false;
        ReloadFolderOnChange();
    }
}

void RemoveFileItemByPath(const std::wstring& path)
{
    UpdateList([&] {
        std::vector<FileItem> items = g_allFileItems;
        for (auto it = items.begin(); it != items.end(); ++it)
        {
            if (_wcsicmp(it->fullPath.c_str(), path.c_str()) == 0)
            {
                items.erase(it);
                break;
            }
        }
        SetListItems(std::move(items), false);
    });
}

std::wstring FormatFileSize(ULONGLONG size)
{
    wchar_t buf[64];
    if (size < 1024)
        swprintf_s(buf, 64, L"%llu B", size);
    else if (size < 1024 * 1024)
        swprintf_s(buf, 64, L"%.1f KB", size / 1024.0);
    else if (size < 1024ULL * 1024 * 1024)
        swprintf_s(buf, 64, L"%.1f MB", size / (1024.0 * 1024.0));
    else
        swprintf_s(buf, 64, L"%.1f GB", size / (1024.0 * 1024.0 * 1024.0));
    return buf;
}

void InitListView()
{
    HWND hwnd = g_app.wnd.hwndList;
    if (!hwnd) return;

    // システムイメージリストをListViewに設定
    SHFILEINFOW sfi = {};
    HIMAGELIST hSysImgList = (HIMAGELIST)SHGetFileInfoW(
        L"C:\\", 0, &sfi, sizeof(sfi),
        SHGFI_SYSICONINDEX | SHGFI_SMALLICON);
    if (hSysImgList)
        SendMessageW(hwnd, LVM_SETIMAGELIST, LVSIL_SMALL, (LPARAM)hSysImgList);
}

std::wstring FormatFileTime(const FILETIME& ft)
{
    if (ft.dwLowDateTime == 0 && ft.dwHighDateTime == 0) return L"";
    FILETIME local;
    SYSTEMTIME st;
    FileTimeToLocalFileTime(&ft, &local);
    FileTimeToSystemTime(&local, &st);
    wchar_t buf[64];
    swprintf_s(buf, 64, L"%04d/%02d/%02d %02d:%02d",
               st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    return buf;
}

std::wstring GetFileType(const std::wstring& name, bool isDir)
{
    if (isDir) return I18nGet(L"type.folder");
    const wchar_t* ext = PathFindExtensionW(name.c_str());
    if (!ext || !*ext) return I18nGet(L"type.file");

    struct { const wchar_t* ext; const wchar_t* key; } map[] = {
        { L".jpg",  L"type.jpeg" }, { L".jpeg", L"type.jpeg" },
        { L".png",  L"type.png" },  { L".gif",  L"type.gif" },
        { L".bmp",  L"type.bmp" },  { L".webp", L"type.webp" },
        { L".avif", L"type.avif" }, { L".tiff", L"type.tiff" },
        { L".tif",  L"type.tiff" }, { L".ico",  L"type.ico" },
        { L".jfif", L"type.jpeg" }, { L".jpe",  L"type.jpeg" },
        { L".jif",  L"type.jpeg" }, { L".dib",  L"type.bmp" },
        { L".svg",  L"type.svg" },  { L".psd",  L"type.psd" },
        { L".psb",  L"type.psd" },
        { L".zip",  L"type.zip" },  { L".cbz",  L"type.zip" },
        { L".7z",   L"type.7z" },   { L".cb7",  L"type.7z" },
        { L".rar",  L"type.rar" },  { L".cbr",  L"type.rar" },
        { L".lzh",  L"type.lzh" },  { L".lha",  L"type.lzh" },
        { L".pdf",  L"type.pdf" },  { L".epub", L"type.epub" },
    };
    for (auto& m : map)
        if (_wcsicmp(ext, m.ext) == 0) return I18nGet(m.key);

    return std::wstring(ext + 1) + L" " + I18nGet(L"type.file");
}

// アイコンキャッシュ（拡張子→アイコンインデックス）
static std::unordered_map<std::wstring, int> g_iconCache;
static int g_folderIcon = -1;

int GetFileIconIndex(const std::wstring& path, bool isDir)
{
    if (isDir)
    {
        if (g_folderIcon < 0)
        {
            SHFILEINFOW sfi = {};
            SHGetFileInfoW(L"folder", FILE_ATTRIBUTE_DIRECTORY, &sfi, sizeof(sfi),
                           SHGFI_SYSICONINDEX | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES);
            g_folderIcon = sfi.iIcon;
        }
        return g_folderIcon;
    }

    // 拡張子でキャッシュ
    const wchar_t* ext = PathFindExtensionW(path.c_str());
    std::wstring key = ToLowerW(ext ? std::wstring(ext) : std::wstring(L""));

    auto it = g_iconCache.find(key);
    if (it != g_iconCache.end()) return it->second;

    SHFILEINFOW sfi = {};
    SHGetFileInfoW(path.c_str(), FILE_ATTRIBUTE_NORMAL, &sfi, sizeof(sfi),
                   SHGFI_SYSICONINDEX | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES);
    g_iconCache[key] = sfi.iIcon;
    return sfi.iIcon;
}

static bool g_isGridMode = false; // 前方宣言（SwitchToGridViewより前で使用）
void SwitchToGridView(); // 前方宣言

void PopulateListView()
{
    HWND hwnd = g_app.wnd.hwndList;
    if (!hwnd) return;
    ShelfViewSyncFolder(); // 右にフォルダの中身を並べていれば、同じ並びに合わせる

    // グリッドモード中は再構築が必要
    if (g_isGridMode)
    {
        SwitchToGridView();
        return;
    }

    // 選択状態をクリア（書庫→フォルダ切替時にハイライトが残る問題を防止）
    LVITEMW clearState = {};
    clearState.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
    clearState.state = 0;
    SendMessageW(hwnd, LVM_SETITEMSTATE, (WPARAM)-1, (LPARAM)&clearState);

    // LVS_OWNERDATA: アイテム数を設定するだけ（データは LVN_GETDISPINFOW で返す）
    SendMessageW(hwnd, LVM_SETITEMCOUNT, (WPARAM)g_app.nav.fileItems.size(), LVSICF_NOINVALIDATEALL | LVSICF_NOSCROLL);
    InvalidateRect(hwnd, nullptr, TRUE);
}

// ソート用の静的変数
static int g_sortColumn = 0;
static bool g_sortAscending = true;

static int CompareFileItems(const FileItem& a, const FileItem& b)
{
    // フォルダ優先
    if (a.isDirectory != b.isDirectory)
        return a.isDirectory ? -1 : 1;

    int cmp = 0;
    switch (g_sortColumn)
    {
    case 0: // 名前
        cmp = NaturalPathCompare(a.name, b.name);
        break;
    case 1: // サイズ
        if (a.fileSize < b.fileSize) cmp = -1;
        else if (a.fileSize > b.fileSize) cmp = 1;
        break;
    case 2: // 種類
    {
        const wchar_t* extA = PathFindExtensionW(a.name.c_str());
        const wchar_t* extB = PathFindExtensionW(b.name.c_str());
        cmp = _wcsicmp(extA ? extA : L"", extB ? extB : L"");
        break;
    }
    case 3: // 更新日時
        cmp = CompareFileTime(&a.lastWriteTime, &b.lastWriteTime);
        break;
    }

    if (cmp == 0) cmp = NaturalPathCompare(a.name, b.name); // 同順位は名前順
    return g_sortAscending ? cmp : -cmp;
}

int FileListSortMark(int column)
{
    if (!g_listSorted || column != g_sortColumn) return 0;
    return g_sortAscending ? 1 : -1;
}

void SortFileList(int column)
{
    if (column == g_sortColumn)
        g_sortAscending = !g_sortAscending;
    else
    {
        g_sortColumn = column;
    }

    // 絞り込みで隠れている項目も含めて並べ替える
    UpdateList([] {
        g_listSorted = true;
        SortItems(g_allFileItems);
        ApplyListFilter();
    });
    RedrawSortMark();
}

void RebuildViewableFiles()
{
    ClearSpreadCache(); // 見開き判定キャッシュをクリア
    g_app.nav.viewableFiles.clear();
    g_app.nav.viewableFileIndex.clear();
    // fileItemsの逆引きマップも再構築
    g_app.nav.fileItemIndex.clear();
    for (int i = 0; i < (int)g_app.nav.fileItems.size(); i++)
    {
        std::wstring key = ToLowerW(g_app.nav.fileItems[i].fullPath);
        g_app.nav.fileItemIndex[key] = i;
    }
    if (!g_app.nav.inArchiveMode && !g_app.nav.listIsFolder) return; // 本棚カテゴリの項目は順送りの対象にしない
    for (auto& item : g_app.nav.fileItems)
    {
        const auto& name = g_app.nav.inArchiveMode ? item.name : item.fullPath;
        if (!item.isDirectory && (IsImageFile(name) || IsMediaFile(name)))
        {
            int idx = (int)g_app.nav.viewableFiles.size();
            g_app.nav.viewableFiles.push_back(item.fullPath);
            std::wstring key = ToLowerW(item.fullPath);
            g_app.nav.viewableFileIndex[key] = idx;
        }
    }
}

void ListViewSelectItem(int index, int second, bool ensureVisible)
{
    HWND hwnd = g_app.wnd.hwndList;
    if (!hwnd) return;

    // 表示に合わせて選択を変えるだけなので、「利用者が選んだ」として処理させない
    const bool oldSuppress = g_app.suppressListNotify;
    g_app.suppressListNotify = true;

    // 現在の選択を全解除
    int prev = -1;
    while ((prev = (int)SendMessageW(hwnd, LVM_GETNEXTITEM, (WPARAM)prev, LVNI_SELECTED)) >= 0)
    {
        LVITEMW lvi = {};
        lvi.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
        lvi.state = 0;
        SendMessageW(hwnd, LVM_SETITEMSTATE, prev, (LPARAM)&lvi);
    }

    int total = (int)SendMessageW(hwnd, LVM_GETITEMCOUNT, 0, 0);
    const int rows[] = { index, second };
    for (int i = 0; i < 2; i++)
    {
        const int sel = rows[i];
        if (sel >= 0 && sel < total)
        {
            LVITEMW lvi = {};
            lvi.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
            lvi.state = LVIS_SELECTED | (i == 0 ? LVIS_FOCUSED : 0);
            SendMessageW(hwnd, LVM_SETITEMSTATE, sel, (LPARAM)&lvi);
        }
    }
    g_app.suppressListNotify = oldSuppress;

    // 選択した行をすべて見せる。後ろの行から行うのは、全部は入らないときに先頭の行を優先するため
    if (g_app.suppressListScroll) ensureVisible = false;
    for (int i = 1; ensureVisible && i >= 0; i--)
    {
        const int sel = rows[i];
        if (sel >= 0 && sel < total)
            SendMessageW(hwnd, LVM_ENSUREVISIBLE, sel, FALSE);
    }
}

void SetFileListFilter(const std::wstring& filter)
{
    if (filter == g_filterText) return;
    UpdateList([&] {
        g_filterText = filter;
        ApplyListFilter();
    });
}

// === サムネイルグリッド表示 ===
static int g_thumbSize = AppSettings{}.thumbnailSize; // 起動時に設定の値になる
static HIMAGELIST g_thumbImageList = nullptr;
static std::unordered_map<int, int> g_thumbIndexMap;
// g_isGridMode は210行で定義済み

// メモリバッファからデコーダを作成するヘルパー
static HRESULT CreateDecoderFromMemory(IWICImagingFactory* wic, const BYTE* data, size_t size,
                                        IWICBitmapDecoder** ppDecoder)
{
    ComPtr<IWICStream> stream;
    HRESULT hr = wic->CreateStream(stream.GetAddressOf());
    if (FAILED(hr)) return hr;
    hr = stream->InitializeFromMemory(const_cast<BYTE*>(data), (DWORD)size);
    if (FAILED(hr)) return hr;
    return wic->CreateDecoderFromStream(stream.Get(), nullptr,
        WICDecodeMetadataCacheOnDemand, ppDecoder);
}

// WIC で読み、cx×cy に収まる大きさの BGRA（向き反映済み）にする
static bool ThumbSourceFromWic(const std::wstring& path, int cx, int cy, IWICImagingFactory* wic,
                               const BYTE* memData, size_t memSize,
                               ComPtr<IWICBitmapSource>& oriented, UINT& outW, UINT& outH)
{
    ComPtr<IWICBitmapDecoder> decoder;
    HRESULT hr;
    if (memData && memSize > 0)
        hr = CreateDecoderFromMemory(wic, memData, memSize, decoder.GetAddressOf());
    else
        hr = wic->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
            WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf());
    if (FAILED(hr)) return false;

    ComPtr<IWICBitmapFrameDecode> frame;
    decoder->GetFrame(0, frame.GetAddressOf());
    if (!frame) return false;

    UINT imgW, imgH;
    frame->GetSize(&imgW, &imgH);
    const UINT orientation = ReadOrientation(frame.Get());
    const bool swapped = OrientationSwapsAxes(orientation);
    float scale = std::min((float)(swapped ? cy : cx) / imgW, (float)(swapped ? cx : cy) / imgH);
    if (scale > 1.0f) scale = 1.0f;
    UINT dstW = std::max(1U, (UINT)(imgW * scale));
    UINT dstH = std::max(1U, (UINT)(imgH * scale));

    // IWICBitmapSourceTransformでネイティブダウンスケール（JPEG高速化）
    ComPtr<IWICBitmapSource> scaledSource;
    ComPtr<IWICBitmapSourceTransform> transform;
    if (SUCCEEDED(frame->QueryInterface(IID_PPV_ARGS(transform.GetAddressOf()))))
    {
        UINT closestW = dstW, closestH = dstH;
        WICPixelFormatGUID pfSrc;
        if (SUCCEEDED(transform->GetClosestSize(&closestW, &closestH)) &&
            SUCCEEDED(transform->GetClosestPixelFormat(&pfSrc)))
        {
            ComPtr<IWICBitmap> nativeBmp;
            if (SUCCEEDED(wic->CreateBitmap(closestW, closestH, pfSrc, WICBitmapCacheOnLoad, nativeBmp.GetAddressOf())))
            {
                ComPtr<IWICBitmapLock> lock;
                WICRect rcLock = { 0, 0, (INT)closestW, (INT)closestH };
                if (SUCCEEDED(nativeBmp->Lock(&rcLock, WICBitmapLockWrite, lock.GetAddressOf())))
                {
                    UINT bufSize = 0; BYTE* buf = nullptr; UINT stride = 0;
                    lock->GetDataPointer(&bufSize, &buf);
                    lock->GetStride(&stride);
                    if (SUCCEEDED(transform->CopyPixels(nullptr, closestW, closestH, &pfSrc, WICBitmapTransformRotate0, stride, bufSize, buf)))
                    {
                        lock.Reset();
                        // さらにリサイズが必要な場合（closestW > dstW）
                        if (closestW > dstW || closestH > dstH)
                        {
                            ComPtr<IWICBitmapScaler> scaler2;
                            wic->CreateBitmapScaler(scaler2.GetAddressOf());
                            if (scaler2) { scaler2->Initialize(nativeBmp.Get(), dstW, dstH, WICBitmapInterpolationModeLinear); scaledSource = scaler2; }
                        }
                        else
                        {
                            dstW = closestW; dstH = closestH;
                            scaledSource = nativeBmp;
                        }
                    }
                }
            }
        }
    }
    // フォールバック: WICBitmapScaler
    if (!scaledSource)
    {
        ComPtr<IWICBitmapScaler> scaler;
        wic->CreateBitmapScaler(scaler.GetAddressOf());
        if (!scaler) return false;
        scaler->Initialize(frame.Get(), dstW, dstH,
            (scale > 0.5f) ? WICBitmapInterpolationModeLinear : WICBitmapInterpolationModeFant);
        scaledSource = scaler;
    }

    ComPtr<IWICFormatConverter> converter;
    wic->CreateFormatConverter(converter.GetAddressOf());
    if (!converter) return false;
    converter->Initialize(scaledSource.Get(), GUID_WICPixelFormat32bppBGRA,
        WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);

    if (FAILED(ApplyOrientation(converter.Get(), orientation, wic, oriented))) return false;
    if (swapped) std::swap(dstW, dstH);
    outW = dstW; outH = dstH;
    return true;
}

static HBITMAP CreateThumbnailBitmap(const std::wstring& path, int cx, int cy,
                                     IWICImagingFactory* factory = nullptr,
                                     const BYTE* memData = nullptr, size_t memSize = 0,
                                     COLORREF bk = CLR_INVALID) // 余白の色。CLR_INVALID なら一覧の地の色
{
    IWICImagingFactory* wic = factory ? factory : g_app.viewer.wicFactory.Get();
    if (!wic) return nullptr;

    ComPtr<IWICBitmapSource> oriented;
    UINT dstW = 0, dstH = 0;
    const bool extra = (memData && memSize > 0) ? IsExtraImageData(memData, memSize) : IsExtraImagePath(path);
    if (extra)
    {
        // SVG・PSD。透明の所が黒くならないよう、余白と同じ色で塗る
        const COLORREF c = bk != CLR_INVALID ? bk : (ThemeIsDark() ? ThemeColor(ThemeRole::Panel) : RGB(255, 255, 255));
        const UINT32 bg = ((UINT32)GetRValue(c) << 24) | ((UINT32)GetGValue(c) << 16) | ((UINT32)GetBValue(c) << 8) | 0xFF;
        std::vector<BYTE> bytes;
        const BYTE* d = memData;
        size_t n = memSize;
        if (!(memData && memSize > 0)) { if (!ReadExtraImageBytes(path, bytes)) return nullptr; d = bytes.data(); n = bytes.size(); }
        ComPtr<IWICBitmap> bmp;
        if (FAILED(DecodeExtraToWic(d, n, wic, ExtraPurpose::Thumb, (UINT)cx, (UINT)cy, bg, bmp.GetAddressOf()))) return nullptr;
        bmp->GetSize(&dstW, &dstH);
        oriented = bmp;
    }
    else if (!ThumbSourceFromWic(path, cx, cy, wic, memData, memSize, oriented, dstW, dstH))
        return nullptr;

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = cx;
    bmi.bmiHeader.biHeight = -cy;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;

    void* pBits = nullptr;
    HBITMAP hbmp = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
    if (!hbmp) return nullptr;

    if (bk != CLR_INVALID || ThemeIsDark()) // 余白を一覧の背景（か、指定の色）に合わせる
    {
        const COLORREF c = bk != CLR_INVALID ? bk : ThemeColor(ThemeRole::Panel);
        std::fill_n((DWORD*)pBits, cx * cy, 0xFF000000u | (GetRValue(c) << 16) | (GetGValue(c) << 8) | GetBValue(c));
    }
    else
        memset(pBits, 0xFF, cx * cy * 4); // 白背景
    int offX = (cx - (int)dstW) / 2;
    int offY = (cy - (int)dstH) / 2;

    std::vector<BYTE> pixels(dstW * dstH * 4);
    oriented->CopyPixels(nullptr, dstW * 4, (UINT)pixels.size(), pixels.data());

    BYTE* dst = (BYTE*)pBits;
    for (UINT row = 0; row < dstH; row++)
    {
        if (offY + (int)row >= cy) break;
        memcpy(dst + (offY + row) * cx * 4 + offX * 4,
               pixels.data() + row * dstW * 4, dstW * 4);
    }
    return hbmp;
}

// サムネイル生成スレッド管理。
// 一覧を作り直すたびに新しい「回」を始める。前の回は取り消しを立てるだけで待たない（画面を止めない）。
// 前の回のスレッドは引退の列に置き、終わった物から片付ける。終了時は全部を時間内で待つ
struct ThumbRun {
    std::atomic<bool> cancel{false};
    UINT gen = 0;
    int size = 0;
    COLORREF bk = CLR_INVALID;
};
static std::shared_ptr<ThumbRun> g_thumbRun;
static UINT g_thumbGen = 0;
static std::thread g_thumbThread;
static std::vector<std::thread> g_retiredThumbThreads;
static std::vector<std::wstring> g_thumbRowKeys; // 今の回の行 → 覚える時の鍵
static std::vector<std::wstring> g_thumbShownKeys; // 行 → 最後に出した絵の鍵（大きさを変えた時、作り直すまで伸び縮みさせて出す）

// 作ったサムネイルを覚えておく（同じフォルダに戻った時・一覧の作り直しで作り直さない）
static LruByteCache<HBITMAP> g_thumbCache(128ull * 1024 * 1024, [](HBITMAP& b) { if (b) DeleteObject(b); });

static void ReapRetiredThumbThreads()
{
    for (auto it = g_retiredThumbThreads.begin(); it != g_retiredThumbThreads.end();)
    {
        if (WaitForSingleObject(it->native_handle(), 0) == WAIT_OBJECT_0) { it->join(); it = g_retiredThumbThreads.erase(it); }
        else ++it;
    }
}

// 今の回をやめる（待たない）
static void StopThumbRun()
{
    if (g_thumbRun) g_thumbRun->cancel.store(true, std::memory_order_release);
    g_thumbRun.reset();
    if (g_thumbThread.joinable()) g_retiredThumbThreads.push_back(std::move(g_thumbThread));
    ReapRetiredThumbThreads();
}

// サムネイル用 thread_local COM/WICFactory（スレッド再利用で高速化）
struct ThumbComGuard {
    bool initialized = false;
    ThumbComGuard() { initialized = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)); }
    ~ThumbComGuard() { if (initialized) CoUninitialize(); }
};
// 変数は関数の中に置く（使った時に初めて作る）。外に置くと、karikari で作る全部のスレッド（Windows の部品が作る物も）を
// 始まった時に MTA にしてしまい、STA が要る Windows の画面（パスワードなど）がスレッドを作り続けて固まる
static IWICImagingFactory* GetThumbWicFactory() {
    static thread_local ThumbComGuard tl_thumbCom;
    static thread_local ComPtr<IWICImagingFactory> tl_thumbWicFactory;
    (void)tl_thumbCom;
    if (!tl_thumbWicFactory) {
        CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                         IID_PPV_ARGS(tl_thumbWicFactory.GetAddressOf()));
    }
    return tl_thumbWicFactory.Get();
}

// 個別サムネイル生成ワーカー（スレッドプールで並行実行）
struct ThumbWorkItem { int idx; std::wstring path; HWND hwndMain; std::shared_ptr<ThumbRun> run; };

// 名前だけで決まる種類のアイコン（フォルダ・書庫）を、cx×cy の地の真ん中に描く
static HBITMAP MakeTypeIconBitmap(const std::wstring& path, int cx, int cy, COLORREF bk)
{
    const bool isDir = !path.empty() && path.back() == L'\\';
    SHFILEINFOW sfi = {};
    ComPtr<IImageList> icons;
    HICON icon = nullptr;
    const std::wstring name = isDir ? L"folder" : ArchivePlaceName(path);
    if (!SHGetFileInfoW(name.c_str(), isDir ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL, &sfi, sizeof(sfi),
                        SHGFI_SYSICONINDEX | SHGFI_USEFILEATTRIBUTES)
        || FAILED(SHGetImageList(SHIL_JUMBO, IID_PPV_ARGS(icons.GetAddressOf())))
        || FAILED(icons->GetIcon(sfi.iIcon, ILD_TRANSPARENT, &icon)) || !icon) return nullptr;

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = cx; bmi.bmiHeader.biHeight = -cy;
    bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (bmp)
    {
        HDC dc = CreateCompatibleDC(nullptr);
        HGDIOBJ old = SelectObject(dc, bmp);
        RECT rc = { 0, 0, cx, cy };
        HBRUSH br = CreateSolidBrush(bk != CLR_INVALID ? bk : (ThemeIsDark() ? ThemeColor(ThemeRole::Panel) : RGB(255, 255, 255)));
        FillRect(dc, &rc, br);
        DeleteObject(br);
        const int s = std::min(cx, cy) / 2;
        DrawIconEx(dc, (cx - s) / 2, (cy - s) / 2, icon, s, s, 0, nullptr, DI_NORMAL);
        SelectObject(dc, old);
        DeleteDC(dc);
        GdiFlush();
        for (int i = 0; i < cx * cy; i++) ((DWORD*)bits)[i] |= 0xFF000000u; // 地に描き終えているので不透明に
    }
    DestroyIcon(icon);
    return bmp;
}

static HBITMAP MakePathThumbnailUncached(const std::wstring& path, int cx, int cy, const std::atomic<bool>& cancel, COLORREF bk)
{
    IWICImagingFactory* factory = GetThumbWicFactory();
    if (!factory) return nullptr;

    HBITMAP hbmp = nullptr;
    std::wstring arcPath, entryPath;
    if (IsInnerArchivePlace(path) && (path.back() == L'\\' || !IsArchiveReady(path)))
    {
        // 書庫の中のフォルダと、まだ取り出していない中の書庫はアイコン。
        // 表紙のためだけに、何百MBもある書庫を次々と取り出さない
        hbmp = MakeTypeIconBitmap(path, cx, cy, bk);
    }
    else if (!IsInnerArchivePlace(path) && SplitArchivePath(path, arcPath, entryPath))
    {
        // 書庫内画像: StreamCacheを先にチェック（プリフェッチ済みなら再展開不要）
        auto cached = StreamCacheGet(path);
        if (cached)
            hbmp = CreateThumbnailBitmap(path, cx, cy, factory, cached->data(), cached->size(), bk);
        else
        {
            std::vector<BYTE> buffer;
            if (ExtractToMemory(arcPath, entryPath, buffer) && !buffer.empty())
                hbmp = CreateThumbnailBitmap(path, cx, cy, factory, buffer.data(), buffer.size(), bk);
        }
    }
    else if (IsArchiveFile(path))
    {
        // 書庫ファイル → 中の最初の画像をサムネイルに
        std::vector<ArchiveEntryRef> entries;
        if (OpenArchiveAndGetEntries(path, entries))
        {
            // 格納順ではなく並び順の先頭（＝表紙）を使う
            // EPUB は並びの最初（中に書かれたページの順。表紙）
            const ArchiveEntryRef* first = nullptr;
            const bool epub = IsEpubFileCheck(path);
            for (auto& e : entries)
                if (IsImageFile(e.path) && (!first || (!epub && NaturalPathLess(e.path, first->path)))) first = &e;
            if (first)
            {
                std::vector<BYTE> buffer;
                if (ExtractToMemory(path, first->path, buffer) && !buffer.empty())
                    hbmp = CreateThumbnailBitmap(path, cx, cy, factory, buffer.data(), buffer.size(), bk);
            }
        }
    }
    else
    {
        DWORD attr = GetFileAttributesW(path.c_str());
        if (IsImageFile(path))
        {
            // 通常の画像ファイル
            hbmp = CreateThumbnailBitmap(path, cx, cy, factory, nullptr, 0, bk);
        }
        else if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY))
        {
            // フォルダ: 中の1枚目の画像、なければ1冊目の書庫の表紙（どちらも並び順の先頭）。
            // シェルの絵はフォルダのアイコンになりがちで中身が見分けにくいので、無い時だけ使う
            std::wstring firstImage, firstArchive;
            WIN32_FIND_DATAW fd;
            HANDLE hFind = FindFirstFileExW((path + L"\\*").c_str(), FindExInfoBasic, &fd,
                                             FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
            if (hFind != INVALID_HANDLE_VALUE)
            {
                do {
                    if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                    if (IsImageFile(fd.cFileName))
                    {
                        if (firstImage.empty() || NaturalPathLess(fd.cFileName, firstImage)) firstImage = fd.cFileName;
                    }
                    else if (IsArchiveFile(fd.cFileName))
                    {
                        if (firstArchive.empty() || NaturalPathLess(fd.cFileName, firstArchive)) firstArchive = fd.cFileName;
                    }
                } while (!cancel.load(std::memory_order_relaxed) && FindNextFileW(hFind, &fd));
                FindClose(hFind);
            }
            if (!firstImage.empty())
                hbmp = CreateThumbnailBitmap(path + L"\\" + firstImage, cx, cy, factory, nullptr, 0, bk);
            if (!hbmp && !firstArchive.empty() && !cancel.load(std::memory_order_relaxed))
                hbmp = MakePathThumbnail(path + L"\\" + firstArchive, cx, cy, cancel, bk);
        }
        if (!hbmp && !IsImageFile(path))
        {
            // 動画・その他・中身から絵を作れなかったフォルダ → シェルの絵
            ComPtr<IShellItem> shellItem;
            if (SUCCEEDED(SHCreateItemFromParsingName(path.c_str(), nullptr, IID_PPV_ARGS(shellItem.GetAddressOf()))))
            {
                IShellItemImageFactory* imgFactory = nullptr;
                if (SUCCEEDED(shellItem->QueryInterface(IID_PPV_ARGS(&imgFactory))))
                {
                    SIZE sz = { cx, cy };
                    imgFactory->GetImage(sz, SIIGBF_THUMBNAILONLY, &hbmp);
                    if (!hbmp) // THUMBNAILONLY失敗 → アイコンも許可
                        imgFactory->GetImage(sz, SIIGBF_ICONONLY, &hbmp);
                    imgFactory->Release();
                }
            }
        }
    }
    return hbmp;
}

// 書庫とフォルダの表紙は作るのが重いので、ディスクにも残す（次に起動した時は作らずに読む）。
// ふつうの画像と書庫の中の画像は、作り直しても速いので残さない
HBITMAP MakePathThumbnail(const std::wstring& path, int cx, int cy, const std::atomic<bool>& cancel, COLORREF bk)
{
    std::wstring diskKey;
    if (ThumbDiskEnabled())
    {
        std::wstring arcPath, entryPath;
        WIN32_FILE_ATTRIBUTE_DATA fa;
        if (!SplitArchivePath(path, arcPath, entryPath) &&
            GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fa) &&
            ((fa.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || IsArchiveFile(path)))
        {
            // 地の色は CreateThumbnailBitmap と同じ決め方で鍵に入れる（テーマを替えたら別の絵）
            const COLORREF color = bk != CLR_INVALID ? bk : (ThemeIsDark() ? ThemeColor(ThemeRole::Panel) : RGB(255, 255, 255));
            const ULONGLONG size = ((ULONGLONG)fa.nFileSizeHigh << 32) | fa.nFileSizeLow;
            const ULONGLONG mtime = ((ULONGLONG)fa.ftLastWriteTime.dwHighDateTime << 32) | fa.ftLastWriteTime.dwLowDateTime;
            diskKey = ThumbCacheKey(path, size, mtime, cx, color) + L"|" + std::to_wstring(cy);
            std::wstring file;
            if (ThumbDiskLookup(diskKey, file))
            {
                if (IWICImagingFactory* factory = GetThumbWicFactory())
                    if (HBITMAP hbmp = CreateThumbnailBitmap(file, cx, cy, factory, nullptr, 0, color))
                        return hbmp;
            }
        }
    }
    HBITMAP hbmp = MakePathThumbnailUncached(path, cx, cy, cancel, bk);
    if (hbmp && !diskKey.empty() && !cancel.load(std::memory_order_relaxed))
        ThumbDiskSave(diskKey, hbmp, GetThumbWicFactory());
    return hbmp;
}

static void ThumbWorkerFunc(PTP_CALLBACK_INSTANCE, PVOID ctx, PTP_WORK)
{
    auto* wi = (ThumbWorkItem*)ctx;
    const ThumbRun& run = *wi->run;
    if (run.cancel.load(std::memory_order_relaxed) || TaskIsShuttingDown())
    { delete wi; return; }

    HBITMAP hbmp = MakePathThumbnail(wi->path, run.size, run.size, run.cancel, run.bk);

    if (hbmp && !run.cancel.load(std::memory_order_relaxed))
    {
        // 上位32ビットに回の番号。作り直した後に届いた前の回の絵を、別の行に入れないため
        const WPARAM wp = ((WPARAM)run.gen << 32) | (WPARAM)(UINT)wi->idx;
        if (!PostMessageW(wi->hwndMain, WM_THUMB_DONE, wp, (LPARAM)hbmp))
            DeleteObject(hbmp);
    }
    else if (hbmp)
        DeleteObject(hbmp);

    delete wi;
}

// 終了時: 生成スレッドの完了を待つ。時間内に終われば true
// （join されない std::thread は破棄時にプロセスを強制終了させる）
bool ThumbShutdown(DWORD timeoutMs)
{
    StopThumbRun();
    const ULONGLONG start = GetTickCount64();
    for (auto& t : g_retiredThumbThreads)
    {
        const ULONGLONG used = GetTickCount64() - start;
        if (used >= timeoutMs || WaitForSingleObject(t.native_handle(), (DWORD)(timeoutMs - used)) != WAIT_OBJECT_0)
            return false;
        t.join();
    }
    g_retiredThumbThreads.clear();
    return true;
}

static void ThumbGeneratorThread(std::vector<std::pair<int, std::wstring>> items, HWND hwndMain, std::shared_ptr<ThumbRun> run)
{
    // バッチ単位（12個ずつ）でスレッドプール投入→完了待ち→次バッチ
    constexpr int kBatchSize = 12;
    size_t i = 0;
    while (i < items.size())
    {
        if (run->cancel.load(std::memory_order_relaxed) || TaskIsShuttingDown()) break;
        std::vector<PTP_WORK> batch;
        for (int b = 0; b < kBatchSize && i < items.size(); b++, i++)
        {
            if (run->cancel.load(std::memory_order_relaxed)) break;
            auto* wi = new ThumbWorkItem{ items[i].first, items[i].second, hwndMain, run };
            PTP_WORK work = CreateThreadpoolWork(ThumbWorkerFunc, wi, nullptr);
            if (work) { SubmitThreadpoolWork(work); batch.push_back(work); }
            else delete wi;
        }
        // バッチ完了待ち
        for (auto* w : batch)
        {
            WaitForThreadpoolWorkCallbacks(w, run->cancel.load(std::memory_order_relaxed) ? TRUE : FALSE);
            CloseThreadpoolWork(w);
        }
    }
}

// UIスレッドから呼ばれる: WM_THUMB_DONE ハンドラ
void OnThumbnailDone(WPARAM wParam, LPARAM lParam)
{
    const UINT gen = (UINT)((ULONGLONG)wParam >> 32);
    const int itemIndex = (int)(UINT)(wParam & 0xFFFFFFFFu);
    HBITMAP hbmp = (HBITMAP)lParam;
    if (!hbmp) return;
    // 前の回の絵（一覧を作り直した後に届いた）は捨てる
    if (!g_thumbImageList || !g_isGridMode || !g_thumbRun || gen != g_thumbRun->gen) { DeleteObject(hbmp); return; }

    HWND hwnd = g_app.wnd.hwndList;
    if (!hwnd) { DeleteObject(hbmp); return; }

    int imgIdx = ImageList_Add(g_thumbImageList, hbmp, nullptr); // 写しを取る。元の絵は覚えておく
    if (itemIndex >= 0 && itemIndex < (int)g_thumbShownKeys.size() && itemIndex < (int)g_thumbRowKeys.size())
        g_thumbShownKeys[itemIndex] = g_thumbRowKeys[itemIndex];
    if (itemIndex >= 0 && itemIndex < (int)g_thumbRowKeys.size())
        g_thumbCache.Put(g_thumbRowKeys[itemIndex], hbmp, (size_t)g_thumbRun->size * g_thumbRun->size * 4);
    else
        DeleteObject(hbmp);

    if (imgIdx >= 0)
    {
        LVITEMW lvi = {};
        lvi.mask = LVIF_IMAGE;
        lvi.iItem = itemIndex;
        lvi.iSubItem = 0;
        lvi.iImage = imgIdx;
        ListView_SetItem(hwnd, &lvi);
        ListView_RedrawItems(hwnd, itemIndex, itemIndex);
    }
}

void ApplyFileListTheme()
{
    ThemeApplyList(g_app.wnd.hwndList, L"Explorer", ThemeListBackground());
}

// ListView を新しいスタイルで再作成するヘルパー
static HWND RecreateListView(HWND parent, DWORD style)
{
    HWND oldHwnd = g_app.wnd.hwndList;
    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrW(parent, GWLP_HINSTANCE);

    // 旧 ListView の位置を取得
    RECT rc = {};
    if (oldHwnd) GetWindowRect(oldHwnd, &rc);
    MapWindowPoints(nullptr, parent, (LPPOINT)&rc, 2);

    const DWORD wasVisible = oldHwnd ? (DWORD)(GetWindowLongW(oldHwnd, GWL_STYLE) & WS_VISIBLE) : 0;

    // 旧 ListView 破棄
    if (oldHwnd) DestroyWindow(oldHwnd);

    // 新 ListView 作成
    HWND hwnd = CreateWindowExW(
        0, WC_LISTVIEWW, nullptr,
        // 表示状態は作り直す前のものを引き継ぐ（隠れている間に作り直しても出てこないように）
        WS_CHILD | wasVisible | LVS_SHOWSELALWAYS | style,
        rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top,
        parent, (HMENU)(UINT_PTR)IDC_LISTVIEW, hInst, nullptr);

    g_app.wnd.hwndList = hwnd;
    ThemeAttachList(hwnd);
    AttachRedrawGuard(hwnd);

    // テーマ + フォント
    SetWindowTheme(hwnd, L"Explorer", nullptr);
    if (ThemeIsDark()) ApplyFileListTheme();
    static HFONT hUIFont = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Yu Gothic UI");
    SendMessageW(hwnd, WM_SETFONT, (WPARAM)hUIFont, TRUE);

    return hwnd;
}

// グリッドの間隔: 1行に入る数は変えずに、余った幅を絵の間に配る（左に寄せず、横いっぱいに均等に並べる）
static int g_gridMinSpacingX = 0, g_gridSpacingY = 0, g_gridSpacingX = 0;

static void FitGridSpacing(HWND hwnd)
{
    if (!hwnd || g_gridMinSpacingX <= 0) return;
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int w = rc.right - rc.left;
    if (w <= 0) return;
    // 1行に満たない時は、その数で幅を分ける
    const int count = (int)SendMessageW(hwnd, LVM_GETITEMCOUNT, 0, 0);
    const int cols = std::max(1, std::min(w / g_gridMinSpacingX, count));
    const int sx = std::max(g_gridMinSpacingX, w / cols);
    if (sx == g_gridSpacingX) return;
    g_gridSpacingX = sx;
    SendMessageW(hwnd, LVM_SETICONSPACING, 0, MAKELPARAM(sx, g_gridSpacingY));
    SendMessageW(hwnd, LVM_ARRANGE, LVA_DEFAULT, 0);
}

static LRESULT CALLBACK GridSpacingProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    if (msg == WM_SIZE)
    {
        const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        FitGridSpacing(hwnd); // 窓の幅や縦のスクロールバーの出入りに付いていく
        return r;
    }
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, GridSpacingProc, id);
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

// 前回のサムネイル作りをやめ（終わるのを待たない）、今の大きさで新しい回を始める
static std::shared_ptr<ThumbRun> BeginThumbRun()
{
    StopThumbRun();
    auto run = std::make_shared<ThumbRun>();
    run->gen = ++g_thumbGen;
    run->size = g_thumbSize;
    // 余白の色（一覧の地の色にそろえる）。覚える時の鍵にも使う
    run->bk = ThemeListBackground();
    g_thumbRun = run;
    return run;
}

// 今の大きさの ImageList（0 番は灰色の仮の絵）
static HIMAGELIST CreateThumbImageList()
{
    HIMAGELIST list = ImageList_Create(g_thumbSize, g_thumbSize, ILC_COLOR32, 64, 32);
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = g_thumbSize; bmi.bmiHeader.biHeight = -g_thumbSize;
    bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32;
    void* pBits = nullptr;
    HBITMAP hbmp = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
    if (hbmp) { memset(pBits, ThemeIsDark() ? 0x38 : 0xE0, g_thumbSize * g_thumbSize * 4); ImageList_Add(list, hbmp, nullptr); DeleteObject(hbmp); }
    return list;
}

// アイコン間隔を設定（サムネイルサイズ + テキスト余白）。横は後で FitGridSpacing が広げる
static void ResetGridSpacing(HWND hwnd)
{
    const int spacing = g_thumbSize + 20;
    g_gridMinSpacingX = spacing;
    g_gridSpacingY = spacing + 24;
    g_gridSpacingX = 0;
    SendMessageW(hwnd, LVM_SETICONSPACING, 0, MAKELPARAM(spacing, spacing + 24));
}

static std::wstring ThumbKeyOf(const FileItem& item, const ThumbRun& run)
{
    const ULONGLONG mtime = ((ULONGLONG)item.lastWriteTime.dwHighDateTime << 32) | item.lastWriteTime.dwLowDateTime;
    return ThumbCacheKey(item.fullPath, item.fileSize, mtime, run.size, run.bk);
}

void SwitchToGridView()
{
    if (!g_app.wnd.hwndList) return;

    auto run = BeginThumbRun();
    g_isGridMode = true;

    // ListView を LVS_ICON モードで再作成（LVS_OWNERDATA の内部状態問題を回避）
    HWND hwnd = RecreateListView(g_app.wnd.hwndMain, LVS_ICON);
    SendMessageW(hwnd, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_DOUBLEBUFFER);
    SendMessageW(hwnd, LVM_SETBKCOLOR, 0, (LPARAM)ThemeListBackground()); // リスト表示と同じ地の色
    SendMessageW(hwnd, LVM_SETTEXTBKCOLOR, 0, (LPARAM)ThemeListBackground());

    // サムネイルImageList作成
    if (g_thumbImageList) { ImageList_Destroy(g_thumbImageList); g_thumbImageList = nullptr; }
    g_thumbIndexMap.clear();
    g_thumbImageList = CreateThumbImageList();
    SendMessageW(hwnd, LVM_SETIMAGELIST, LVSIL_NORMAL, (LPARAM)g_thumbImageList);

    ResetGridSpacing(hwnd);
    SetWindowSubclass(hwnd, GridSpacingProc, 0x4753, 0);

    // 全アイテムを即座に挿入。覚えているサムネイルはその場で入れ、無い物だけ裏で作る
    SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
    int count = (int)g_app.nav.fileItems.size();
    std::vector<std::pair<int, std::wstring>> thumbItems;
    g_thumbRowKeys.assign(count, std::wstring());
    g_thumbShownKeys.assign(count, std::wstring());
    for (int i = 0; i < count; i++)
    {
        auto& item = g_app.nav.fileItems[i];
        const std::wstring key = ThumbKeyOf(item, *run);

        int image = 0;
        if (const HBITMAP* cached = g_thumbCache.Get(key))
        {
            const int added = ImageList_Add(g_thumbImageList, *cached, nullptr);
            if (added >= 0) image = added;
        }

        LVITEMW lvi = {};
        lvi.mask = LVIF_TEXT | LVIF_IMAGE;
        lvi.iItem = i;
        lvi.iSubItem = 0;
        lvi.pszText = (LPWSTR)item.name.c_str();
        lvi.iImage = image;
        int actualIdx = (int)SendMessageW(hwnd, LVM_INSERTITEMW, 0, (LPARAM)&lvi);
        if (actualIdx >= 0 && actualIdx < count)
        {
            g_thumbRowKeys[actualIdx] = key;
            if (image > 0) g_thumbShownKeys[actualIdx] = key;
        }

        // 全ファイル種別でサムネイル生成を試行（覚えていない物だけ）
        if (image == 0) thumbItems.push_back({ actualIdx, item.fullPath });
    }
    FitGridSpacing(hwnd);
    SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hwnd, nullptr, TRUE);

    // バックグラウンドでサムネイル生成開始
    if (!thumbItems.empty())
        g_thumbThread = std::thread(ThumbGeneratorThread, std::move(thumbItems), g_app.wnd.hwndMain, run);
}

// --- グリッドの大きさをホイールで変える ---
// 一覧の窓は作り直さない（選択・フォーカス・スクロールを保ち、ちらつかせない）。
// 回している間は今ある絵を伸び縮みさせて出し、止まってから、その大きさの絵を裏で作る
static UINT_PTR g_gridZoomTimer = 0;
static constexpr UINT kGridZoomSettleMs = 250;

static int GridZoomSize(int size, int steps)
{
    double w = size;
    for (int i = 0; i < std::abs(steps); i++) w = steps > 0 ? w * 1.1 : w / 1.1;
    return std::clamp((int)(w + 0.5), kThumbSizeMin, kThumbSizeMax);
}

// 前の ImageList の絵を、今の大きさに伸び縮みさせる（覚えてある絵は上限で捨てられていることがあるので、出ている絵から作る）
static HBITMAP StretchThumb(HIMAGELIST from, int index, int size, COLORREF back)
{
    int w = 0, h = 0;
    if (!from || !ImageList_GetIconSize(from, &w, &h) || w <= 0 || h <= 0) return nullptr;
    HDC screen = GetDC(nullptr);
    HBITMAP tmp = CreateCompatibleBitmap(screen, w, h);
    ReleaseDC(nullptr, screen);
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = size; bmi.bmiHeader.biHeight = -size;
    bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP out = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!tmp || !out) { if (tmp) DeleteObject(tmp); if (out) DeleteObject(out); return nullptr; }
    HDC src = CreateCompatibleDC(nullptr), to = CreateCompatibleDC(nullptr);
    HGDIOBJ oldSrc = SelectObject(src, tmp), oldTo = SelectObject(to, out);
    const RECT rc = { 0, 0, w, h };
    HBRUSH br = CreateSolidBrush(back);
    FillRect(src, &rc, br);
    DeleteObject(br);
    ImageList_Draw(from, index, src, 0, 0, ILD_NORMAL);
    SetStretchBltMode(to, HALFTONE);
    SetBrushOrgEx(to, 0, 0, nullptr);
    StretchBlt(to, 0, 0, size, size, src, 0, 0, w, h, SRCCOPY);
    SelectObject(src, oldSrc);
    SelectObject(to, oldTo);
    DeleteDC(src);
    DeleteDC(to);
    DeleteObject(tmp);
    GdiFlush();
    for (int i = 0; i < size * size; i++) ((DWORD*)bits)[i] |= 0xFF000000u; // GDI は透明度を 0 にする
    return out;
}

// 見えている行か（少し外も含める）
static bool GridRowVisible(HWND hwnd, int row, const RECT& client)
{
    RECT r = { LVIR_ICON };
    return SendMessageW(hwnd, LVM_GETITEMRECT, row, (LPARAM)&r) && r.bottom > client.top - g_thumbSize && r.top < client.bottom + g_thumbSize;
}

// ホイールが止まった: 無い絵を裏で作る（見えている行から）。大きさを設定に残す
static void CALLBACK OnGridZoomSettled(HWND, UINT, UINT_PTR id, DWORD)
{
    KillTimer(nullptr, id);
    if (id == g_gridZoomTimer) g_gridZoomTimer = 0;
    AppSettings s;
    LoadSettings(s);
    if (s.thumbnailSize != g_thumbSize)
    {
        s.thumbnailSize = g_thumbSize;
        SaveSettings(s);
        InvalidateSettingsCache();
    }
    HWND hwnd = g_app.wnd.hwndList;
    const auto run = g_thumbRun;
    const auto& items = g_app.nav.fileItems;
    if (!hwnd || !g_isGridMode || !run || g_thumbThread.joinable() || g_thumbRowKeys.size() != items.size()) return;
    RECT rc;
    GetClientRect(hwnd, &rc);
    std::vector<std::pair<int, std::wstring>> first, rest;
    for (int i = 0; i < (int)items.size(); i++)
        if (g_thumbShownKeys[i] != g_thumbRowKeys[i])
            (GridRowVisible(hwnd, i, rc) ? first : rest).push_back({ i, items[i].fullPath });
    first.insert(first.end(), std::make_move_iterator(rest.begin()), std::make_move_iterator(rest.end()));
    if (!first.empty())
        g_thumbThread = std::thread(ThumbGeneratorThread, std::move(first), g_app.wnd.hwndMain, run);
}

bool FileListIsGrid() { return g_isGridMode; }
int FileListThumbSize() { return g_thumbSize; }

static void ApplyGridZoom(int steps, POINT screenPt)
{
    HWND hwnd = g_app.wnd.hwndList;
    if (!hwnd || !g_isGridMode || steps == 0) return;
    const int next = GridZoomSize(g_thumbSize, steps);
    if (next == g_thumbSize) return;
    const auto& items = g_app.nav.fileItems;
    const int count = (int)items.size();
    if ((int)SendMessageW(hwnd, LVM_GETITEMCOUNT, 0, 0) != count || (int)g_thumbRowKeys.size() != count)
        return; // 一覧を作り直している途中

    // マウスの下の絵（なければ選んでいる物、それも見えなければ一番上に見えている物）を、変えた後も同じ高さに置く
    RECT client;
    GetClientRect(hwnd, &client);
    LVHITTESTINFO ht = {};
    ht.pt = screenPt;
    ScreenToClient(hwnd, &ht.pt);
    int keep = (int)SendMessageW(hwnd, LVM_HITTEST, 0, (LPARAM)&ht);
    auto topOf = [hwnd](int row) { RECT r = { LVIR_ICON }; SendMessageW(hwnd, LVM_GETITEMRECT, row, (LPARAM)&r); return (int)r.top; };
    if (keep < 0)
    {
        keep = (int)SendMessageW(hwnd, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_FOCUSED);
        if (keep >= 0 && (topOf(keep) < client.top || topOf(keep) >= client.bottom)) keep = -1;
    }
    for (int i = 0; keep < 0 && i < count; i++) if (topOf(i) >= client.top) keep = i;
    const int keepY = keep >= 0 ? topOf(keep) : 0;

    g_thumbSize = next;
    auto run = BeginThumbRun();
    SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
    HIMAGELIST old = g_thumbImageList;
    g_thumbImageList = CreateThumbImageList();
    SendMessageW(hwnd, LVM_SETIMAGELIST, LVSIL_NORMAL, (LPARAM)g_thumbImageList);
    g_gridMinSpacingX = next + 20; // ResetGridSpacing と同じ。並べ直しは件数が多いと重いので、間隔は 1 回だけ送る
    g_gridSpacingY = next + 44;
    g_gridSpacingX = 0;
    FitGridSpacing(hwnd);
    if (keep >= 0)
    {
        // 描画を止めている間はスクロールの範囲が前の大きさのままで、そこで頭打ちになる。一度戻して範囲を合わせる
        SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0);
        SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
        SendMessageW(hwnd, LVM_SCROLL, 0, topOf(keep) - keepY);
    }

    for (int i = 0; i < count; i++)
    {
        g_thumbRowKeys[i] = ThumbKeyOf(items[i], *run);
        int image = 0;
        if (const HBITMAP* cached = g_thumbCache.Get(g_thumbRowKeys[i]))
        {
            image = ImageList_Add(g_thumbImageList, *cached, nullptr);
            if (image > 0) g_thumbShownKeys[i] = g_thumbRowKeys[i];
        }
        else if (GridRowVisible(hwnd, i, client))
        {
            LVITEMW was = {};
            was.mask = LVIF_IMAGE;
            was.iItem = i;
            SendMessageW(hwnd, LVM_GETITEMW, 0, (LPARAM)&was);
            if (HBITMAP tmp = was.iImage > 0 ? StretchThumb(old, was.iImage, next, run->bk) : nullptr)
            {
                image = ImageList_Add(g_thumbImageList, tmp, nullptr);
                DeleteObject(tmp);
            }
        }
        LVITEMW lvi = {};
        lvi.mask = LVIF_IMAGE;
        lvi.iItem = i;
        lvi.iImage = std::max(0, image);
        SendMessageW(hwnd, LVM_SETITEMW, 0, (LPARAM)&lvi);
    }
    if (old) ImageList_Destroy(old);
    SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0);
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME);

    if (g_gridZoomTimer) KillTimer(nullptr, g_gridZoomTimer);
    g_gridZoomTimer = SetTimer(nullptr, 0, kGridZoomSettleMs, OnGridZoomSettled);
}

// 速く回した分は 1 回にまとめる（WM_TIMER は、溜まっているホイールの後に届く）
static int g_gridZoomSteps = 0;
static POINT g_gridZoomPt = {};
static UINT_PTR g_gridZoomApplyTimer = 0;

void GridViewZoom(int steps, POINT screenPt)
{
    g_gridZoomSteps += steps;
    g_gridZoomPt = screenPt;
    if (g_gridZoomApplyTimer) return;
    g_gridZoomApplyTimer = SetTimer(nullptr, 0, USER_TIMER_MINIMUM, [](HWND, UINT, UINT_PTR id, DWORD) {
        KillTimer(nullptr, id);
        g_gridZoomApplyTimer = 0;
        const int n = g_gridZoomSteps;
        g_gridZoomSteps = 0;
        ApplyGridZoom(n, g_gridZoomPt);
    });
}

void RebuildGridForTheme()
{
    if (g_isGridMode) SwitchToGridView();
}

void SwitchToListView()
{
    if (!g_app.wnd.hwndList) return;

    // サムネイル作りをやめる（終わるのを待たない）
    StopThumbRun();
    g_thumbRowKeys.clear();
    g_thumbShownKeys.clear();

    g_isGridMode = false;

    // サムネイルImageListをクリア
    if (g_thumbImageList) { ImageList_Destroy(g_thumbImageList); g_thumbImageList = nullptr; }
    g_thumbIndexMap.clear();

    // ListView を LVS_REPORT | LVS_OWNERDATA モードで再作成
    HWND hwnd = RecreateListView(g_app.wnd.hwndMain, LVS_REPORT | LVS_OWNERDATA);
    SendMessageW(hwnd, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_HEADERDRAGDROP);
    SendMessageW(hwnd, LVM_SETBKCOLOR, 0, (LPARAM)ThemeListBackground());
    SendMessageW(hwnd, LVM_SETTEXTBKCOLOR, 0, (LPARAM)ThemeListBackground());

    // システムイメージリスト
    SHFILEINFOW sfi = {};
    HIMAGELIST hSysImgList = (HIMAGELIST)SHGetFileInfoW(
        L"C:\\", 0, &sfi, sizeof(sfi), SHGFI_SYSICONINDEX | SHGFI_SMALLICON);
    if (hSysImgList) SendMessageW(hwnd, LVM_SETIMAGELIST, LVSIL_SMALL, (LPARAM)hSysImgList);

    // カラム再設定
    LVCOLUMNW lvc = {};
    lvc.mask = LVCF_TEXT | LVCF_WIDTH;
    lvc.cx = 200; lvc.pszText = (LPWSTR)I18nGet(L"list.name").c_str();
    SendMessageW(hwnd, LVM_INSERTCOLUMNW, 0, (LPARAM)&lvc);
    lvc.cx = 80; lvc.pszText = (LPWSTR)I18nGet(L"list.size").c_str();
    SendMessageW(hwnd, LVM_INSERTCOLUMNW, 1, (LPARAM)&lvc);
    lvc.cx = 90; lvc.pszText = (LPWSTR)I18nGet(L"list.type").c_str();
    SendMessageW(hwnd, LVM_INSERTCOLUMNW, 2, (LPARAM)&lvc);
    lvc.cx = 130; lvc.pszText = (LPWSTR)I18nGet(L"list.date").c_str();
    SendMessageW(hwnd, LVM_INSERTCOLUMNW, 3, (LPARAM)&lvc);

    // 保存された列順序・幅を復元
    {
        AppSettings colSettings;
        if (LoadSettings(colSettings))
        {
            if (colSettings.columnOrder.size() == 4)
                ListView_SetColumnOrderArray(hwnd, 4, colSettings.columnOrder.data());
            if (colSettings.columnWidths.size() == 4)
                for (int i = 0; i < 4; i++)
                    ListView_SetColumnWidth(hwnd, i, colSettings.columnWidths[i]);
        }
    }

    PopulateListView();
}

void ApplyThumbnailSize(int size)
{
    if (size != g_thumbSize) g_thumbCache.Clear(); // 別の大きさの絵はもう使わない
    g_thumbSize = size;
    if (g_isGridMode) SwitchToGridView(); // グリッド再構築
}

// === インラインリネーム ===
static HWND g_renameEdit = nullptr;
static std::wstring g_renamePath; // 番号は入力中の一覧の変化でずれ、別のファイルを改名してしまう
static WNDPROC g_origRenameProc = nullptr;

static LRESULT CALLBACK RenameEditProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_KEYDOWN)
    {
        if (wParam == VK_RETURN)
        {
            // 確定
            const std::wstring newName = WindowText(hwnd);

            const std::wstring oldPath = g_renamePath; // 以降の処理で一覧が作り直される
            const std::wstring oldName = PathBaseName(oldPath);
            if (!oldPath.empty() && !newName.empty() && newName != oldName)
            {
                const std::wstring newPath = oldPath.substr(0, oldPath.size() - oldName.size()) + newName;
                // 書庫/表示中ファイルのロック解放
                ArchiveSuspend suspend(IsArchiveFile(oldPath));

                const bool moved = MoveFileW(oldPath.c_str(), newPath.c_str()) != FALSE;
                suspend.Release();
                if (moved)
                {
                    OnPathRenamed(oldPath, newPath);
                    ReloadFolder(oldPath, newPath);
                    if (GetTreeMode() == 0) RefreshTree();
                }
            }
            CancelInlineRename();
            return 0;
        }
        if (wParam == VK_ESCAPE)
        {
            CancelInlineRename();
            return 0;
        }
    }
    if (msg == WM_KILLFOCUS)
    {
        // フォーカス喪失でキャンセル
        PostMessageW(g_app.wnd.hwndMain, WM_APP + 50, 0, 0); // 遅延でDestroy
        return 0;
    }
    if (msg == WM_CHAR && (wParam == L'\r' || wParam == L'\n'))
        return 0; // ビープ音抑制
    return CallWindowProcW(g_origRenameProc, hwnd, msg, wParam, lParam);
}

void StartInlineRename(int index)
{
    CancelInlineRename();
    HWND hwndList = g_app.wnd.hwndList;
    if (!hwndList || index < 0 || index >= (int)g_app.nav.fileItems.size()) return;
    if (g_app.nav.inArchiveMode) return;

    // アイテムの矩形を取得（テキスト部分）
    RECT rc = {};
    rc.left = LVIR_LABEL;
    if (!SendMessageW(hwndList, LVM_GETITEMRECT, (WPARAM)index, (LPARAM)&rc)) return;

    auto& item = g_app.nav.fileItems[index];

    // Editコントロール作成（ListView上にオーバーレイ）
    g_renameEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", item.name.c_str(),
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top,
        hwndList, nullptr, g_app.hInstance, nullptr);
    if (!g_renameEdit) return;

    g_renamePath = item.fullPath;

    // フォント設定
    extern HFONT g_uiFont;
    if (g_uiFont) SendMessageW(g_renameEdit, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

    // 拡張子前まで選択
    auto dotPos = item.name.find_last_of(L'.');
    if (dotPos != std::wstring::npos && !item.isDirectory)
        SendMessageW(g_renameEdit, EM_SETSEL, 0, (LPARAM)dotPos);
    else
        SendMessageW(g_renameEdit, EM_SETSEL, 0, -1);

    // サブクラス化
    g_origRenameProc = (WNDPROC)SetWindowLongPtrW(g_renameEdit, GWLP_WNDPROC, (LONG_PTR)RenameEditProc);

    SetFocus(g_renameEdit);
}

void CancelInlineRename()
{
    if (g_renameEdit)
    {
        DestroyWindow(g_renameEdit);
        g_renameEdit = nullptr;
    }
    g_renamePath.clear();
    g_origRenameProc = nullptr;
    if (g_app.wnd.hwndList) SetFocus(g_app.wnd.hwndList);
}

int GetThumbnailIndex(int fileItemIndex)
{
    if (!g_isGridMode) return -1;
    auto it = g_thumbIndexMap.find(fileItemIndex);
    return (it != g_thumbIndexMap.end()) ? it->second : 0;
}
