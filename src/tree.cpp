#include "tree.h"
#include "stars.h"
#include "rating_logic.h"
#include "settings.h"
#include "nav.h"
#include "archive_utils.h"
#include "path_info.h"
#include "network.h"
#include "context_menu.h"
#include "statusbar.h"
#include "natural_sort.h"
#include "icon_font.h"
#include "archive.h"
#include "filelist.h"
#include "media.h"
#include "bookshelf.h"
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include "favorites.h"
#include "utils.h"
#include "i18n.h"
#include "shelfview.h"
#include "task_pool.h"
#include "deep_search.h"
#include "window.h"
#include <memory>
#include <shlobj.h>
#include <shlwapi.h>

// お気に入り親ノードのハンドル
static HTREEITEM g_hFavoritesRoot = nullptr;

// TreeView の lParam にフルパスを格納するためヒープ文字列を使う
static wchar_t* AllocPathStr(const std::wstring& path)
{
    size_t len = path.size() + 1;
    wchar_t* buf = new wchar_t[len];
    wcscpy_s(buf, len, path.c_str());
    return buf;
}

// SHGetFileInfo でシステムアイコンインデックスを取得（メモリキャッシュのみ）
// ※システムイメージリストのインデックスはセッションごとに変わりうるためディスク保存しない
static std::unordered_map<std::wstring, int> g_iconIndexCache;

// 汎用フォルダアイコン（起動時に1回だけ取得、全フォルダで共有）
static int g_genericFolderIcon = -1;
static int g_genericFolderIconOpen = -1;

// useFileAttrs=true: ファイルシステムにアクセスせず属性だけでアイコン取得（高速）
// ルートレベルのドライブ・特殊フォルダは false、子フォルダ/書庫は true で呼ぶ
// 名前だけで、開けるファイル（書庫・画像・動画・音声）と分かるか。それ以外はフォルダとみなす
static bool LooksLikeFile(const std::wstring& path)
{
    return IsArchiveFile(path) || IsMediaFile(path) || IsImageFile(path);
}

static int GetIconIndex(const std::wstring& path, bool open = false, bool useFileAttrs = false)
{
    // 属性だけで決める時は、アイコンは拡張子（フォルダかどうか）だけで決まる。パスごとに問い合わせない
    const bool isFile = useFileAttrs && LooksLikeFile(path);
    std::wstring key;
    if (useFileAttrs)
        key = L"*attr:" + (isFile ? ToLowerW(PathFindExtensionW(path.c_str())) : std::wstring(L"<dir>"));
    else
        key = path;
    key += open ? L"|O" : L"|C";
    auto it = g_iconIndexCache.find(key);
    if (it != g_iconIndexCache.end()) return it->second;

    SHFILEINFOW sfi = {};
    UINT flags = SHGFI_SYSICONINDEX | SHGFI_SMALLICON;
    if (open) flags |= SHGFI_OPENICON;

    if (useFileAttrs)
    {
        // ファイルシステムにアクセスせず、拡張子/属性だけでアイコンを推定（高速）
        DWORD fileAttr = FILE_ATTRIBUTE_DIRECTORY;
        if (isFile) fileAttr = FILE_ATTRIBUTE_NORMAL;
        flags |= SHGFI_USEFILEATTRIBUTES;
        SHGetFileInfoW(path.c_str(), fileAttr, &sfi, sizeof(sfi), flags);
    }
    else
    {
        SHGetFileInfoW(path.c_str(), 0, &sfi, sizeof(sfi), flags);
    }

    g_iconIndexCache[key] = sfi.iIcon;
    return sfi.iIcon;
}

// アイコンインデックスを直接指定して挿入
static HTREEITEM InsertTreeItemWithIcon(HWND hwndTree, HTREEITEM hParent, const std::wstring& text,
                                         const std::wstring& fullPath, bool hasChildren, int icon, int iconOpen = -1,
                                         HTREEITEM insertAfter = TVI_LAST)
{
    if (iconOpen < 0) iconOpen = icon;
    TVINSERTSTRUCTW tvis = {};
    tvis.hParent = hParent;
    tvis.hInsertAfter = insertAfter;
    tvis.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
    tvis.item.pszText = (LPWSTR)text.c_str();
    tvis.item.lParam = (LPARAM)AllocPathStr(fullPath);
    tvis.item.cChildren = hasChildren ? 1 : 0;
    tvis.item.iImage = icon;
    tvis.item.iSelectedImage = iconOpen;
    return (HTREEITEM)SendMessageW(hwndTree, TVM_INSERTITEMW, 0, (LPARAM)&tvis);
}

// アイコンのフォントの 1 文字を色付きで描いて、ツリーのアイコンに足す（文字ごとに 1 回だけ）
static int GlyphIcon(wchar_t glyph, COLORREF color)
{
    static std::unordered_map<wchar_t, int> known;
    if (auto it = known.find(glyph); it != known.end()) return it->second;
    HIMAGELIST list = (HIMAGELIST)SendMessageW(g_app.wnd.hwndTree, TVM_GETIMAGELIST, TVSIL_NORMAL, 0);
    if (!list) return -1;

    HDC hdcScreen = GetDC(nullptr);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = 16;
    bmi.bmiHeader.biHeight = -16;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* pBits = nullptr;
    HBITMAP hbmp = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
    HBITMAP hOld = (HBITMAP)SelectObject(hdcMem, hbmp);
    HFONT font = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH, IconFontName());
    HFONT hOldFont = (HFONT)SelectObject(hdcMem, font);
    memset(pBits, 0, 16 * 16 * 4);
    SetBkMode(hdcMem, TRANSPARENT);
    SetTextColor(hdcMem, RGB(255, 255, 255)); // 白い文字を黒地に描き、明るさを透け具合に使う
    RECT rc = { 0, 0, 16, 16 };
    DrawTextW(hdcMem, &glyph, 1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    GdiFlush();
    BYTE* px = (BYTE*)pBits;
    for (int i = 0; i < 16 * 16; i++, px += 4)
    {
        const BYTE a = (std::max)({ px[0], px[1], px[2] });
        px[0] = (BYTE)(GetBValue(color) * a / 255);
        px[1] = (BYTE)(GetGValue(color) * a / 255);
        px[2] = (BYTE)(GetRValue(color) * a / 255);
        px[3] = a;
    }
    SelectObject(hdcMem, hOldFont);
    SelectObject(hdcMem, hOld);
    DeleteObject(font);
    // Windows と共用の一覧なので、絵のまま ImageList_Add で足すと、起動の後で足した分は透け具合が失われて黒くなった。
    // アイコンにしてから足す
    HBITMAP mask = CreateBitmap(16, 16, 1, 1, nullptr);
    ICONINFO ii = { TRUE, 0, 0, mask, hbmp };
    HICON icon = CreateIconIndirect(&ii);
    const int index = icon ? ImageList_AddIcon(list, icon) : -1;
    if (icon) DestroyIcon(icon);
    DeleteObject(mask);
    DeleteObject(hbmp);
    DeleteDC(hdcMem);
    ReleaseDC(nullptr, hdcScreen);
    if (index >= 0) known[glyph] = index;
    return index;
}

static int StockIcon(SHSTOCKICONID id)
{
    SHSTOCKICONINFO sii = { sizeof(sii) };
    return SUCCEEDED(SHGetStockIconInfo(id, SHGSI_SYSICONINDEX | SHGSI_SMALLICON, &sii)) ? sii.iSysImageIndex : g_genericFolderIcon;
}

// フォルダの絵の右下に緑の＋を重ねる。ぼやけないよう、＋はドットの境目に合わせて塗る
static int AddRowIcon()
{
    static int known = -1;
    if (known >= 0) return known;
    const int folder = StockIcon(SIID_FOLDER);
    HIMAGELIST list = (HIMAGELIST)SendMessageW(g_app.wnd.hwndTree, TVM_GETIMAGELIST, TVSIL_NORMAL, 0);
    HICON base = list ? ImageList_GetIcon(list, folder, ILD_TRANSPARENT) : nullptr;
    if (!base) return folder;
    ICONINFO ii = {};
    const bool got = GetIconInfo(base, &ii) != FALSE;
    DestroyIcon(base);
    BITMAP bm = {};
    if (got && ii.hbmColor && GetObjectW(ii.hbmColor, sizeof(bm), &bm) && bm.bmWidth >= 16 && bm.bmHeight >= 16)
    {
        const int w = bm.bmWidth, h = bm.bmHeight;
        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = w;
        bmi.bmiHeader.biHeight = -h;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        std::vector<DWORD> px((size_t)w * h);
        HDC hdc = GetDC(nullptr);
        if (GetDIBits(hdc, ii.hbmColor, 0, h, px.data(), &bmi, DIB_RGB_COLORS) == h)
        {
            const int u = w / 16;                       // 16 ドットの絵での 1 ドット
            const int cx = w - 4 * u, cy = h - 4 * u;   // ＋の真ん中のドット
            auto cross = [&](int arm, int half, DWORD color) {
                for (int y = 0; y < h; y++)
                    for (int x = 0; x < w; x++)
                    {
                        const int dx = x >= cx ? (x - cx) / u : (cx - 1 - x) / u + 1;
                        const int dy = y >= cy ? (y - cy) / u : (cy - 1 - y) / u + 1;
                        if ((dx <= arm && dy <= half) || (dx <= half && dy <= arm)) px[(size_t)y * w + x] = color;
                    }
            };
            cross(4, 2, 0xFFFFFFFF); // 白いふち
            cross(3, 1, 0xFF16A34A);
            SetDIBits(hdc, ii.hbmColor, 0, h, px.data(), &bmi, DIB_RGB_COLORS);
            // 透け具合を使わない場所のために、白黒の型も全部「描く」にしておく（透け具合は色の絵の方が持つ）
            HBITMAP mask = CreateBitmap(w, h, 1, 1, std::vector<BYTE>((size_t)((w + 15) / 16 * 2) * h).data());
            ICONINFO out = { TRUE, 0, 0, mask, ii.hbmColor };
            if (HICON icon = CreateIconIndirect(&out))
            {
                known = ImageList_AddIcon(list, icon);
                DestroyIcon(icon);
            }
            DeleteObject(mask);
        }
        ReleaseDC(nullptr, hdc);
    }
    if (ii.hbmColor) DeleteObject(ii.hbmColor);
    if (ii.hbmMask) DeleteObject(ii.hbmMask);
    return known >= 0 ? known : folder;
}

static HTREEITEM InsertTreeItem(HWND hwndTree, HTREEITEM hParent, const std::wstring& text,
                                const std::wstring& fullPath, bool hasChildren, bool useFileAttrs = false)
{
    int icon, iconOpen;
    if (useFileAttrs && hasChildren && g_genericFolderIcon >= 0)
    {
        icon = g_genericFolderIcon;
        iconOpen = g_genericFolderIconOpen;
    }
    else
    {
        icon = GetIconIndex(fullPath, false, useFileAttrs);
        iconOpen = GetIconIndex(fullPath, true, useFileAttrs);
    }

    TVINSERTSTRUCTW tvis = {};
    tvis.hParent = hParent;
    tvis.hInsertAfter = TVI_LAST;
    tvis.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
    tvis.item.pszText = (LPWSTR)text.c_str();
    tvis.item.lParam = (LPARAM)AllocPathStr(fullPath);
    tvis.item.cChildren = hasChildren ? 1 : 0;
    tvis.item.iImage = icon;
    tvis.item.iSelectedImage = iconOpen;

    return (HTREEITEM)SendMessageW(hwndTree, TVM_INSERTITEMW, 0, (LPARAM)&tvis);
}

// 見つからないものは、アイコンを薄くする
static void SetTreeItemMissing(HWND hwnd, HTREEITEM hItem, bool missing)
{
    TVITEMW tvi = {};
    tvi.mask = TVIF_STATE;
    tvi.hItem = hItem;
    tvi.stateMask = TVIS_CUT;
    tvi.state = missing ? TVIS_CUT : 0;
    SendMessageW(hwnd, TVM_SETITEMW, 0, (LPARAM)&tvi);
}

// 書庫の中の行（小文字の場所 → 直下のフォルダと書庫）。開いたことのある書庫の分だけを、終わるまで覚える
static std::unordered_map<std::wstring, std::vector<TreeSortItem>> g_archiveRows;

static const std::vector<TreeSortItem>* ArchiveRowsOf(const std::wstring& path)
{
    const auto it = g_archiveRows.find(ToLowerW(path));
    return it == g_archiveRows.end() ? nullptr : &it->second;
}

// ツリーの行のパス（本棚の印を外した物）
static std::wstring RealTreePath(HTREEITEM h)
{
    std::wstring p = GetTreeItemPath(h);
    return p.compare(0, 5, L"ITEM:") == 0 ? p.substr(5) : p;
}

// 書庫か、書庫の中のフォルダの行。▶ は中身を知っている時だけ
static HTREEITEM InsertArchiveRow(HWND hwnd, HTREEITEM hParent, const std::wstring& name, const std::wstring& path, bool isDir)
{
    const int icon = isDir && g_genericFolderIcon >= 0 ? g_genericFolderIcon : GetIconIndex(path, false, true);
    const int iconOpen = isDir && g_genericFolderIconOpen >= 0 ? g_genericFolderIconOpen : icon;
    return InsertTreeItemWithIcon(hwnd, hParent, name, path, ArchiveRowsOf(path) != nullptr, icon, iconOpen);
}

static void InsertFavorite(HWND hwnd, const std::wstring& fav)
{
    const PathInfo info = GetPathInfo(fav);
    const std::wstring name = fav.substr(fav.find_last_of(L'\\') + 1);
    HTREEITEM h = !info.isDir && ArchiveRowsOf(fav) ? InsertArchiveRow(hwnd, g_hFavoritesRoot, name, fav, false)
        : InsertTreeItem(hwnd, g_hFavoritesRoot, name, fav, info.isDir, true);
    if (!info.exists) SetTreeItemMissing(hwnd, h, true);
}

static std::unordered_map<std::wstring, bool> g_subfoldersCache;
static bool g_subfoldersCacheDirty = false;

static std::wstring GetSubfoldersCachePath()
{
    return GetDataDir() + L"\\subfolders.cache";
}

static void LoadSubfoldersCache()
{
    // 読むのは起動後の1回だけ（以後は手元の表が新しい。ツリーを作り直すたびにファイルを読まない）
    static bool s_loaded = false;
    if (s_loaded) return;
    s_loaded = true;
    std::wstring data = ReadFileToWString(GetSubfoldersCachePath());
    if (data.empty()) return;
    size_t pos = 0;
    while (pos < data.size())
    {
        size_t nl = data.find(L'\n', pos);
        if (nl == std::wstring::npos) nl = data.size();
        std::wstring line = data.substr(pos, nl - pos);
        pos = nl + 1;
        if (line.empty()) continue;
        size_t tab = line.find(L'\t');
        if (tab == std::wstring::npos) continue;
        g_subfoldersCache[line.substr(0, tab)] = (line[tab + 1] == L'1');
    }
}

static void SaveSubfoldersCache()
{
    if (!g_subfoldersCacheDirty) return;
    std::wstring data;
    data.reserve(g_subfoldersCache.size() * 60);
    for (auto& [key, val] : g_subfoldersCache)
        data += key + L"\t" + (val ? L"1" : L"0") + L"\n";
    WriteWStringToFile(GetSubfoldersCachePath(), data);
    g_subfoldersCacheDirty = false;
}

static bool HasSubfolders(const std::wstring& path)
{
    auto it = g_subfoldersCache.find(path);
    if (it != g_subfoldersCache.end()) return it->second;
    std::wstring search = path;
    if (!search.empty() && search.back() != L'\\') search += L'\\';
    search += L'*';

    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileExW(search.c_str(), FindExInfoBasic, &fd,
                                     FindExSearchLimitToDirectories, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (hFind == INVALID_HANDLE_VALUE) return false;

    bool found = false;
    do
    {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            if (wcscmp(fd.cFileName, L".") != 0 && wcscmp(fd.cFileName, L"..") != 0)
            {
                found = true;
                break;
            }
        }
    } while (FindNextFileW(hFind, &fd));

    FindClose(hFind);
    g_subfoldersCache[path] = found;
    g_subfoldersCacheDirty = true;
    return found;
}

// ドライブの種類とボリュームラベル（ドライブ文字 "C:" ごと）。表示名は言語が変わるのでその都度組み立てる
struct DriveInfo { UINT type = DRIVE_UNKNOWN; std::wstring label; };
static std::unordered_map<std::wstring, DriveInfo> g_driveInfo;

void ForgetDriveNames() { g_driveInfo.clear(); }

// 特殊フォルダのパスを取得
static std::wstring GetKnownFolderPath(REFKNOWNFOLDERID folderId)
{
    PWSTR path = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(folderId, 0, nullptr, &path)))
    {
        std::wstring result(path);
        CoTaskMemFree(path);
        return result;
    }
    return L"";
}

void InitFolderTree()
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd) return;

    // メモリキャッシュはセッション開始時にクリア（インデックスは毎回再取得）
    g_iconIndexCache.clear();
    LoadSubfoldersCache();

    // 汎用フォルダアイコンを1回だけ取得（全フォルダノードで共有）
    if (g_genericFolderIcon < 0)
    {
        SHFILEINFOW sfi = {};
        SHGetFileInfoW(L"folder", FILE_ATTRIBUTE_DIRECTORY, &sfi, sizeof(sfi),
            SHGFI_SYSICONINDEX | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES);
        g_genericFolderIcon = sfi.iIcon;
        SHGetFileInfoW(L"folder", FILE_ATTRIBUTE_DIRECTORY, &sfi, sizeof(sfi),
            SHGFI_SYSICONINDEX | SHGFI_SMALLICON | SHGFI_OPENICON | SHGFI_USEFILEATTRIBUTES);
        g_genericFolderIconOpen = sfi.iIcon;
    }

    SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0); // 描画停止

    SendMessageW(hwnd, TVM_DELETEITEM, 0, (LPARAM)TVI_ROOT);

    // システムイメージリストをTreeViewに設定（キャッシュ）
    static HIMAGELIST hSysImgList = nullptr;
    if (!hSysImgList)
    {
        SHFILEINFOW sfi = {};
        hSysImgList = (HIMAGELIST)SHGetFileInfoW(
            L"C:\\", 0, &sfi, sizeof(sfi),
            SHGFI_SYSICONINDEX | SHGFI_SMALLICON);
    }
    if (hSysImgList)
        SendMessageW(hwnd, TVM_SETIMAGELIST, TVSIL_NORMAL, (LPARAM)hSysImgList);

    // --- お気に入り（赤いハートアイコン、static キャッシュ）---
    {
        static int s_favIcon = -1;
        int favIcon = s_favIcon;

        if (favIcon < 0 && hSysImgList) favIcon = GlyphIcon(L'\uEB52', RGB(220, 30, 0));
        if (favIcon < 0) favIcon = GetIconIndex(GetKnownFolderPath(FOLDERID_Favorites));
        s_favIcon = favIcon; // 2回目以降はスキップ

        TVINSERTSTRUCTW tvis = {};
        tvis.hParent = TVI_ROOT;
        tvis.hInsertAfter = TVI_FIRST;
        tvis.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
        tvis.item.pszText = (LPWSTR)I18nGet(L"nav.favorites").c_str();
        tvis.item.lParam = (LPARAM)AllocPathStr(L"");
        tvis.item.cChildren = 1;
        tvis.item.iImage = favIcon;
        tvis.item.iSelectedImage = favIcon;
        g_hFavoritesRoot = (HTREEITEM)SendMessageW(hwnd, TVM_INSERTITEMW, 0, (LPARAM)&tvis);

        // お気に入り子ノード追加
        auto& favs = FavoritesGetAll();
        for (auto& fav : favs) InsertFavorite(hwnd, fav);

        // 展開状態にする
        SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)g_hFavoritesRoot);
    }

    // --- 特殊フォルダ ---
    struct { REFKNOWNFOLDERID id; const wchar_t* key; } specials[] = {
        { FOLDERID_Desktop,    L"tree.desktop" },
        { FOLDERID_Downloads,  L"tree.downloads" },
        { FOLDERID_Documents,  L"tree.documents" },
        { FOLDERID_Pictures,   L"tree.pictures" },
        { FOLDERID_Videos,     L"tree.videos" },
        { FOLDERID_Music,      L"tree.music" },
    };

    for (auto& sf : specials)
    {
        std::wstring path = GetKnownFolderPath(sf.id);
        if (!path.empty())
        {
            // 特殊フォルダは固有アイコンなのでキャッシュを無効化して毎回取得
            g_iconIndexCache.erase(path + L"|C");
            g_iconIndexCache.erase(path + L"|O");
            InsertTreeItem(hwnd, TVI_ROOT, I18nGet(sf.key), path, true);
        }
    }

    // --- セパレータ的に空行は入れられないので、ドライブを続けて追加 ---
    wchar_t drives[256];
    GetLogicalDriveStringsW(255, drives);
    const wchar_t* p = drives;
    while (*p)
    {
        std::wstring drive(p);
        std::wstring driveLetter = drive;
        if (!driveLetter.empty() && driveLetter.back() == L'\\')
            driveLetter.pop_back();

        // ボリュームラベル取得（leeyez_kai準拠: "ラベル (C:)" 形式）。
        // 問い合わせは止まった HDD や取り外し式のドライブで遅いので、ドライブごとに覚える（F5 で問い合わせ直す）
        auto known = g_driveInfo.find(driveLetter);
        if (known == g_driveInfo.end())
        {
            DriveInfo info;
            info.type = GetDriveTypeW(drive.c_str());
            wchar_t volName[MAX_PATH] = {};
            if (GetVolumeInformationW(drive.c_str(), volName, MAX_PATH, nullptr, nullptr, nullptr, nullptr, 0))
                info.label = volName;
            known = g_driveInfo.emplace(driveLetter, std::move(info)).first;
        }
        const std::wstring& label = known->second.label;
        const UINT driveType = known->second.type;
        std::wstring displayName;
        if (!label.empty())
            displayName = label + L" (" + driveLetter + L")";
        else if (driveType == DRIVE_REMOTE)
            displayName = I18nGet(L"drive.network") + L" (" + driveLetter + L")";
        else if (driveType == DRIVE_REMOVABLE)
            displayName = I18nGet(L"drive.removable") + L" (" + driveLetter + L")";
        else if (driveType == DRIVE_CDROM)
            displayName = I18nGet(L"drive.cdrom") + L" (" + driveLetter + L")";
        else
            displayName = I18nGet(L"drive.local") + L" (" + driveLetter + L")";

        InsertTreeItem(hwnd, TVI_ROOT, displayName, drive, true);
        p += wcslen(p) + 1;
    }

    // --- ネットワーク（NAS・ほかのパソコン。開いた時に探す）---
    InsertTreeItemWithIcon(hwnd, TVI_ROOT, I18nGet(L"tree.network"), L"NETWORK_ROOT", true, StockIcon(SIID_MYNETWORK));

    SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0); // 描画再開
    InvalidateRect(hwnd, nullptr, TRUE);

    SaveSubfoldersCache();
}

void RefreshFavoritesInTree()
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd || !g_hFavoritesRoot) return;

    // 子ノードを全削除
    HTREEITEM hChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)g_hFavoritesRoot);
    while (hChild)
    {
        HTREEITEM hNext = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hChild);
        SendMessageW(hwnd, TVM_DELETEITEM, 0, (LPARAM)hChild);
        hChild = hNext;
    }

    // 再追加
    auto& favs = FavoritesGetAll();
    for (auto& fav : favs) InsertFavorite(hwnd, fav);

    // cChildrenを更新（空なら展開マーク非表示）
    TVITEMW tvi = {};
    tvi.mask = TVIF_CHILDREN;
    tvi.hItem = g_hFavoritesRoot;
    tvi.cChildren = favs.empty() ? 0 : 1;
    SendMessageW(hwnd, TVM_SETITEMW, 0, (LPARAM)&tvi);

    if (!favs.empty())
        SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)g_hFavoritesRoot);
}

bool IsFavoritesChild(HTREEITEM hItem)
{
    if (!hItem || !g_hFavoritesRoot) return false;
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd) return false;
    // 親を再帰的にたどってお気に入りルートに到達するか判定
    HTREEITEM h = hItem;
    for (int depth = 0; depth < 50; depth++)
    {
        HTREEITEM hParent = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_PARENT, (LPARAM)h);
        if (!hParent) return false;
        if (hParent == g_hFavoritesRoot) return true;
        h = hParent;
    }
    return false;
}

// --- ツリーソート（前方定義：ExpandTreeNodeで使用） ---

static int g_treeMode = 0; // 0=通常, 1=本棚, 2=履歴
// 履歴モードの間、隠れたツリーが通常ツリーのまま残っていて、戻る時に作り直さなくてよいか
// （作り直しは全ドライブの確認と開いていたフォルダの読み直しで、ドライブによっては待たされる）
static bool g_normalTreeKept = false;
static TreeSortMode g_treeSortMode = SortByName;
static bool g_treeSortDescending = false;

static int CompareTreeItems(const TreeSortItem& a, const TreeSortItem& b)
{
    if (g_treeSortMode == SortByName || g_treeSortMode == SortByType)
    {
        if (a.isDir != b.isDir) return a.isDir ? -1 : 1;
    }

    int cmp = 0;
    switch (g_treeSortMode)
    {
    case SortByName:
        cmp = NaturalPathCompare(a.name, b.name);
        break;
    case SortByDate:
        cmp = CompareFileTime(&a.lastWrite, &b.lastWrite);
        break;
    case SortBySize:
        if (a.size < b.size) cmp = -1;
        else if (a.size > b.size) cmp = 1;
        break;
    case SortByType:
    {
        const wchar_t* extA = PathFindExtensionW(a.name.c_str());
        const wchar_t* extB = PathFindExtensionW(b.name.c_str());
        cmp = _wcsicmp(extA, extB);
        if (cmp == 0) cmp = NaturalPathCompare(a.name, b.name);
        break;
    }
    }
    if (cmp == 0) cmp = NaturalPathCompare(a.name, b.name); // 同順位は名前順
    return g_treeSortDescending ? -cmp : cmp;
}

// 通常ツリーの形（開き方・選択・スクロール位置）。作り直した後に戻すために覚えておく
struct NormalTreeShape {
    std::unordered_set<std::wstring> expanded;
    std::wstring selPath;
    bool selInFavorites = false;
    int scrollPos = 0;
};

// 通常ツリーを絞り込む前の形。絞り込んでいる間は、毎回これから作り直して刈る
static NormalTreeShape g_preFilterShape;
static bool g_preFilterShapeValid = false;

// 絞り込みの間だけ覚えておくフォルダの中身（並べる前）。打つたびのツリーの作り直しでディスクを読み直さないため。
// 絞り込みをやめた時・モードを変えた時・ツリーを作り直す指示（F5 など）で捨てる
static std::unordered_map<std::wstring, std::vector<TreeSortItem>> g_filterListing;

static void ForgetFilterListing() { g_filterListing.clear(); }

// NAS・パソコンの共有フォルダ（小文字の \\名前 → 中身）。一度読めたら、F5 まで覚える
static std::unordered_map<std::wstring, std::vector<TreeSortItem>> g_shares;
static void FillNetworkRoot();

// ディスクからフォルダの中身（フォルダと書庫）を読む。グローバルに触らないので作業スレッドからも呼べる。読めなければ false
static bool ListTreeChildren(const std::wstring& parentPath, std::vector<TreeSortItem>& out)
{
    if (IsServerPath(parentPath)) // \\名前: 共有フォルダを並べる
    {
        std::vector<std::wstring> names;
        if (NetworkListShares(parentPath, names) != ERROR_SUCCESS) return false;
        for (auto& name : names) out.push_back({ name, ServerOf(parentPath) + L"\\" + name, true, {}, 0 });
        return true;
    }

    std::wstring search = parentPath;
    if (!search.empty() && search.back() != L'\\') search += L'\\';
    search += L'*';

    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileExW(search.c_str(), FindExInfoBasic, &fd,
                                     FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (hFind == INVALID_HANDLE_VALUE) return false;

    do
    {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) continue;

        bool isDir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        bool isArc = !isDir && IsArchiveFile(fd.cFileName);
        if (!isDir && !isArc) continue;

        std::wstring childPath = parentPath;
        if (childPath.back() != L'\\') childPath += L'\\';
        childPath += fd.cFileName;

        TreeSortItem si;
        si.name = fd.cFileName;
        si.path = childPath;
        si.isDir = isDir;
        si.lastWrite = fd.ftLastWriteTime;
        si.size = ((ULONGLONG)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        out.push_back(std::move(si));
    } while (FindNextFileW(hFind, &fd));

    FindClose(hFind);
    return true;
}

// ツリーに出すフォルダの中身を読む。絞り込みの間は覚えた物を使う。読めなければ false
static bool ReadTreeChildren(const std::wstring& parentPath, std::vector<TreeSortItem>& out)
{
    const bool remember = g_preFilterShapeValid;
    if (const auto* rows = ArchiveRowsOf(parentPath)) { out = *rows; return true; } // 書庫の中
    const std::wstring key = ToLowerW(parentPath);
    if (auto it = g_shares.find(key); it != g_shares.end()) { out = it->second; return true; }
    if (remember)
    {
        auto it = g_filterListing.find(key);
        if (it != g_filterListing.end()) { out = it->second; return true; }
    }
    if (!ListTreeChildren(parentPath, out)) return false;
    if (remember) g_filterListing[key] = out;
    return true;
}

// 読んだ中身を並べて hItem の子として入れる
static void FillTreeChildren(HWND hwnd, HTREEITEM hItem, std::vector<TreeSortItem>& sortItems)
{
    std::sort(sortItems.begin(), sortItems.end(), [](const TreeSortItem& a, const TreeSortItem& b) {
        return CompareTreeItems(a, b) < 0;
    });
    for (auto& si : sortItems)
        if (!si.isDir || si.path.find(kArchiveSep) != std::wstring::npos) InsertArchiveRow(hwnd, hItem, si.name, si.path, si.isDir);
        else InsertTreeItem(hwnd, hItem, si.name, si.path, true, true);
}

void ExpandTreeNode(HTREEITEM hItem)
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd || !hItem) return;

    // お気に入り親ノードは展開済み（FindFirstFileExスキップ）
    if (hItem == g_hFavoritesRoot) return;

    // 本棚モードのノード: CAT:/BOOKSHELF_ROOTはスキップ、ITEM:は実パスに変換して展開
    std::wstring nodePath = GetTreeItemPath(hItem);
    if (nodePath.substr(0, 4) == L"CAT:" || nodePath == L"BOOKSHELF_ROOT") return;
    if (nodePath == L"NETWORK_ROOT") FillNetworkRoot();
    if (IsNetworkTag(nodePath)) return;
    const bool archiveRow = ArchiveRowsOf(RealTreePath(hItem)) != nullptr; // 本棚の書庫は印（ITEM:）を残す（右クリックなどが見る）
    if (!archiveRow && nodePath.size() > 5 && nodePath.substr(0, 5) == L"ITEM:")
    {
        // ITEM:タグの実パスがフォルダなら、lParamを実パスに書き換えて通常展開
        std::wstring realPath = nodePath.substr(5);
        DWORD a = GetFileAttributesW(realPath.c_str());
        if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) return;
        // lParamを実パスに書き換え（AllocPathStrで確保、TVN_DELETEITEMのdelete[]に対応）
        wchar_t* newStr = AllocPathStr(realPath);
        TVITEMW tvi = {};
        tvi.mask = TVIF_PARAM;
        tvi.hItem = hItem;
        SendMessageW(hwnd, TVM_GETITEMW, 0, (LPARAM)&tvi);
        delete[] (wchar_t*)tvi.lParam; // 旧ITEM:パスを解放
        tvi.lParam = (LPARAM)newStr;
        SendMessageW(hwnd, TVM_SETITEMW, 0, (LPARAM)&tvi);
        nodePath = realPath;
        // 以降は通常のフォルダ展開として処理
    }

    // 既にダミー以外の子があれば何もしない
    HTREEITEM hChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)hItem);
    if (hChild)
    {
        TVITEMW tvi = {};
        tvi.mask = TVIF_PARAM;
        tvi.hItem = hChild;
        SendMessageW(hwnd, TVM_GETITEMW, 0, (LPARAM)&tvi);
        if (tvi.lParam != 0) return; // 既に展開済み

        SendMessageW(hwnd, TVM_DELETEITEM, 0, (LPARAM)hChild);
    }

    std::wstring parentPath = RealTreePath(hItem);
    if (parentPath.empty()) return;

    // 列挙結果を一旦収集してからソート
    std::vector<TreeSortItem> sortItems;
    if (!ReadTreeChildren(parentPath, sortItems)) return;
    FillTreeChildren(hwnd, hItem, sortItems);
}

static LPARAM TreeItemData(HWND hwnd, HTREEITEM hItem);

// 中の処理が開く間（作り直しで開き方を戻すなど）は、▶ の知らせが来てもその場で読む
static int g_syncTreeExpand = 0;
struct SyncTreeExpandScope {
    SyncTreeExpandScope() { ++g_syncTreeExpand; }
    ~SyncTreeExpandScope() { --g_syncTreeExpand; }
};

// 裏で読んでいるフォルダ（小文字のパス）。同じ所を重ねて読まない
static std::unordered_set<std::wstring> g_treeListing;

static HTREEITEM FindChildByPath(HWND hwnd, HTREEITEM hParent, const std::wstring& targetPath);

struct TreeListed { std::wstring path; bool ok = false; std::vector<TreeSortItem> items; bool ask = false; DWORD netError = 0; };

static void SetTreeItemText(HWND hwnd, HTREEITEM h, const std::wstring& text, int icon = I_IMAGENONE)
{
    TVITEMW tvi = {};
    tvi.mask = TVIF_TEXT | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
    tvi.hItem = h;
    tvi.pszText = (LPWSTR)text.c_str();
    tvi.iImage = tvi.iSelectedImage = icon;
    SendMessageW(hwnd, TVM_SETITEMW, 0, (LPARAM)&tvi);
}

static HTREEITEM FirstTreeChild(HWND hwnd, HTREEITEM h)
{
    return (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)h);
}

// 人が ▶ を押したのではない（作り直した後に開き方を戻すなど）。パスワードを聞かない
static int g_quietTreeExpand = 0;

void ExpandTreeNodeAsync(HTREEITEM hItem)
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd || !hItem || hItem == g_hFavoritesRoot) return;

    const std::wstring nodePath = GetTreeItemPath(hItem);
    const bool isItemTag = nodePath.size() > 5 && nodePath.compare(0, 5, L"ITEM:") == 0;
    const std::wstring realPath = isItemTag ? nodePath.substr(5) : nodePath;
    // 本棚の棚・絞り込みの間・速いドライブは今まで通りその場で（絞り込みは覚えた中身を使う）
    // NAS などは切れると長く待たされるので、絞り込みで作り直す時のほかは、いつも裏で読む
    const bool unc = IsUncPath(realPath);
    const bool here = g_preFilterShapeValid ? !unc || g_app.isRevealing : g_syncTreeExpand > 0 && !unc;
    if (realPath.size() < 2 || nodePath.compare(0, 4, L"CAT:") == 0 || nodePath == L"BOOKSHELF_ROOT" || IsNetworkTag(nodePath)
        || here || ArchiveRowsOf(realPath) || !IsSlowPath(realPath) || g_shares.count(ToLowerW(realPath)))
    {
        ExpandTreeNode(hItem);
        return;
    }

    // 既に中身があれば何もしない（仮の子はデータ 0）
    HTREEITEM hChild = FirstTreeChild(hwnd, hItem);
    if (hChild && TreeItemData(hwnd, hChild) != 0) return;

    if (isItemTag)
    {
        // 本棚の ITEM: は実パスに書き換える（ExpandTreeNode と同じ）。フォルダかどうかは確かめない
        // （止まった HDD を待たない。フォルダでなければ読み取りが失敗し、仮の子が消えるだけ）
        TVITEMW tvi = {};
        tvi.mask = TVIF_PARAM;
        tvi.hItem = hItem;
        SendMessageW(hwnd, TVM_GETITEMW, 0, (LPARAM)&tvi);
        delete[] (wchar_t*)tvi.lParam;
        tvi.lParam = (LPARAM)AllocPathStr(realPath);
        SendMessageW(hwnd, TVM_SETITEMW, 0, (LPARAM)&tvi);
    }

    if (!hChild)
    {
        // 仮の子（データ 0）。ExpandTreeNode はこれを消してから読むので、その場で読む所とも混ざらない
        const std::wstring loading = I18nGet(L"status.loading");
        TVINSERTSTRUCTW tvis = {};
        tvis.hParent = hItem;
        tvis.hInsertAfter = TVI_LAST;
        tvis.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
        tvis.item.pszText = (LPWSTR)loading.c_str();
        tvis.item.lParam = 0;
        tvis.item.cChildren = 0;
        tvis.item.iImage = tvis.item.iSelectedImage = I_IMAGENONE;
        SendMessageW(hwnd, TVM_INSERTITEMW, 0, (LPARAM)&tvis);
    }
    else SetTreeItemText(hwnd, hChild, I18nGet(L"status.loading")); // 前に「つながりません」と出した行

    const std::wstring key = ToLowerW(realPath);
    if (!g_treeListing.insert(key).second) return; // 読んでいる途中
    auto* r = new TreeListed{ realPath };
    r->ask = !g_app.isRevealing && g_quietTreeExpand == 0;
    const bool submitted = TaskSubmit([](void* ctx) {
        std::unique_ptr<TreeListed> r(static_cast<TreeListed*>(ctx));
        if (IsUncPath(r->path)) r->netError = NetworkReach(r->path, r->ask); // 要ればパスワードを聞く
        r->ok = r->netError == ERROR_SUCCESS && ListTreeChildren(r->path, r->items); // 止まった HDD はここで回り出すのを待つ
        auto* raw = r.release();
        if (!PostMessageW(g_app.wnd.hwndMain, WM_TREE_LISTED, 0, (LPARAM)raw)) delete raw;
    }, r);
    if (!submitted)
    {
        delete r;
        g_treeListing.erase(key);
        ExpandTreeNode(hItem); // 裏に回せなければ、その場で（仮の子を消して読む）
    }
}

// そのパスの項目で、最初の子が仮の子（データ 0）の物を集める。ツリーは開いた所の子しか持たないので小さい
static void FindPendingTreeItems(HWND hwnd, HTREEITEM hParent, const std::wstring& path, std::vector<HTREEITEM>& out)
{
    for (HTREEITEM h = FirstTreeChild(hwnd, hParent); h;
         h = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)h))
    {
        const LPARAM data = TreeItemData(hwnd, h);
        if (!data) continue; // 仮の子
        if (_wcsicmp((const wchar_t*)data, path.c_str()) == 0)
        {
            HTREEITEM c = FirstTreeChild(hwnd, h);
            if (c && TreeItemData(hwnd, c) == 0) out.push_back(h);
        }
        FindPendingTreeItems(hwnd, h, path, out);
    }
}

static std::unordered_set<std::wstring> g_netReopen; // 作り直す前に開いてあった、ネットワークの中のフォルダ。読めた所から開き直す
static std::wstring g_revealPath;                    // ツリーで選びに行く途中の、ネットワークの中の場所
static void ContinueReveal();

// 開き直す（開いたことがある印を消してから。印があると ▶ の知らせが来ず、中身を読みに行かない）
static void OpenTreeItemQuiet(HWND hwnd, HTREEITEM h)
{
    ++g_quietTreeExpand;
    ExpandTreeNodeAsync(h);
    SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)h);
    --g_quietTreeExpand;
}

void OnTreeListed(LPARAM lParam)
{
    std::unique_ptr<TreeListed> r(reinterpret_cast<TreeListed*>(lParam));
    if (!r) return;
    g_treeListing.erase(ToLowerW(r->path));
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd) return;
    const bool unc = IsUncPath(r->path);
    if (r->ok && IsServerPath(r->path)) g_shares[ToLowerW(r->path)] = r->items;
    if (unc && !r->ok) g_revealPath.clear();
    // 待つ間にツリーを作り直した・その場で読んだ時は、仮の子が無いので何もしない（消えた項目に触らない）
    std::vector<HTREEITEM> targets;
    FindPendingTreeItems(hwnd, TVI_ROOT, r->path, targets);
    if (targets.empty()) return;
    SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
    for (HTREEITEM h : targets)
    {
        if (unc && !r->ok)
        {
            // 仮の子の行で知らせる。閉じて ▶ をもう一度押すと、またつなぎに行く
            SetTreeItemText(hwnd, FirstTreeChild(hwnd, h), I18nGet(NetworkErrorKey(r->netError)), StockIcon(SIID_WARNING));
            continue;
        }
        SendMessageW(hwnd, TVM_DELETEITEM, 0, (LPARAM)FirstTreeChild(hwnd, h)); // 仮の子
        if (!r->ok) continue; // 読めなかった（その場で読んだ時と同じく、子なし）
        std::vector<TreeSortItem> items = r->items;
        FillTreeChildren(hwnd, h, items);
        if (!unc || g_netReopen.empty()) continue;
        for (HTREEITEM c = FirstTreeChild(hwnd, h); c; c = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)c))
            if (g_netReopen.erase(ToLowerW(GetTreeItemPath(c)))) OpenTreeItemQuiet(hwnd, c);
    }
    SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hwnd, nullptr, TRUE);
    if (unc) ContinueReveal();
}

// ===== ネットワーク =====
static std::vector<std::wstring> g_netFound;   // 探して見つかった物
static std::vector<std::wstring> g_netVisited; // 今回の起動で開いた物（アドレスバーから開いた NAS も並べる）
static bool g_netSearched = false, g_netSearching = false;

static HTREEITEM NetworkRoot(HWND hwnd)
{
    for (HTREEITEM h = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0); h;
         h = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)h))
        if (GetTreeItemPath(h) == L"NETWORK_ROOT") return h;
    return nullptr;
}

// 並べる物: 見つかった物・人が足した物・開いた物（名前順、重なりは 1 つ）
static std::vector<std::wstring> NetworkServers()
{
    std::vector<std::wstring> all = NetworkSavedServers(); // 重なったら、人が入れた書き方を残す
    all.insert(all.end(), g_netFound.begin(), g_netFound.end());
    all.insert(all.end(), g_netVisited.begin(), g_netVisited.end());
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return NaturalPathCompare(a, b) < 0; });
    all.erase(std::unique(all.begin(), all.end(), [](auto& a, auto& b) { return _wcsicmp(a.c_str(), b.c_str()) == 0; }), all.end());
    return all;
}

// 「ネットワーク」の下を今の一覧に合わせる。ある行は残す（開き方・選択を保つ）
static void SyncNetworkRoot()
{
    HWND hwnd = g_app.wnd.hwndTree;
    HTREEITEM root = hwnd && g_treeMode == 0 ? NetworkRoot(hwnd) : nullptr;
    if (!root) return;
    const bool wasRevealing = g_app.isRevealing;
    g_app.isRevealing = true; // 選んだ行を消しても、別の場所を開かない
    const std::vector<std::wstring> servers = NetworkServers();
    bool hasAdd = false;
    for (HTREEITEM h = FirstTreeChild(hwnd, root), next; h; h = next)
    {
        next = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)h);
        const std::wstring path = GetTreeItemPath(h);
        if (path == L"NETWORK_ADD") { hasAdd = true; continue; }
        if (std::none_of(servers.begin(), servers.end(), [&](auto& s) { return _wcsicmp(s.c_str(), path.c_str()) == 0; }))
            SendMessageW(hwnd, TVM_DELETEITEM, 0, (LPARAM)h); // 無くなった NAS と、知らせの行
    }
    HTREEITEM after = TVI_FIRST;
    for (auto& s : servers)
    {
        HTREEITEM h = FirstTreeChild(hwnd, root);
        while (h && _wcsicmp(GetTreeItemPath(h).c_str(), s.c_str()) != 0)
            h = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)h);
        after = h ? h : InsertTreeItemWithIcon(hwnd, root, s.substr(2), s, true, StockIcon(SIID_SERVER), -1, after);
    }
    if (g_netSearching || servers.empty())
        InsertTreeItemWithIcon(hwnd, root, I18nGet(g_netSearching ? L"net.searching" : L"net.none"), L"NETWORK_NOTE", false,
                               StockIcon(g_netSearching ? SIID_FIND : SIID_INFO), -1, after);
    if (!hasAdd)
        InsertTreeItemWithIcon(hwnd, root, I18nGet(L"net.add"), L"NETWORK_ADD", false, AddRowIcon());
    g_app.isRevealing = wasRevealing;
}

static void FillNetworkRoot()
{
    if (!g_netSearched && !g_netSearching)
    {
        g_netSearching = true;
        NetworkSearchStart();
    }
    SyncNetworkRoot();
}

// 開いてあれば、今の一覧に合わせる（閉じてあれば、次に開いた時に合う）
static void UpdateNetworkRoot()
{
    HWND hwnd = g_app.wnd.hwndTree;
    HTREEITEM root = hwnd ? NetworkRoot(hwnd) : nullptr;
    if (root && FirstTreeChild(hwnd, root) && !g_preFilterShapeValid) SyncNetworkRoot(); // 絞り込みの間は、刈った形を崩さない
}

void OnNetworkFound(WPARAM partial, LPARAM lParam)
{
    std::unique_ptr<std::vector<std::wstring>> found(reinterpret_cast<std::vector<std::wstring>*>(lParam));
    if (!found) return;
    if (partial)
        g_netFound.insert(g_netFound.end(), found->begin(), found->end()); // 重なりは並べる時に除く
    else
    {
        g_netSearching = false;
        g_netSearched = true;
        g_netFound = std::move(*found); // 前に見つけて、今は無い物はここで消える
    }
    UpdateNetworkRoot();
}

void ForgetNetwork()
{
    g_netSearched = false;
    g_shares.clear();
}

// ネットワークの中の場所をツリーで選ぶ。まだ読んでいない段は裏で読み、届いたら続きをする
static void ContinueReveal()
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (g_revealPath.empty() || !hwnd) return;
    HTREEITEM h = g_treeMode == 0 && !g_preFilterShapeValid ? NetworkRoot(hwnd) : nullptr;
    if (!h) { g_revealPath.clear(); return; }
    const bool wasRevealing = g_app.isRevealing;
    g_app.isRevealing = true;
    const HTREEITEM root = h;
    bool waiting = false;
    for (int depth = 0; depth < 50; depth++)
    {
        HTREEITEM child = FindChildByPath(hwnd, h, g_revealPath);
        if (!child) break;
        h = child;
        const std::wstring path = GetTreeItemPath(h);
        if (_wcsicmp(path.c_str(), g_revealPath.c_str()) == 0) break;
        OpenTreeItemQuiet(hwnd, h);
        HTREEITEM first = FirstTreeChild(hwnd, h);
        if (first && TreeItemData(hwnd, first) == 0) { waiting = g_treeListing.count(ToLowerW(path)) != 0; break; }
    }
    if (!waiting)
    {
        g_revealPath.clear();
        if (h != root)
        {
            SendMessageW(hwnd, TVM_SELECTITEM, TVGN_CARET, (LPARAM)h);
            SendMessageW(hwnd, TVM_ENSUREVISIBLE, 0, (LPARAM)h);
        }
    }
    g_app.isRevealing = wasRevealing;
}

static void RevealNetworkPath(const std::wstring& path)
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (g_preFilterShapeValid) return;
    const std::wstring server = ServerOf(path);
    const std::vector<std::wstring> known = NetworkServers();
    if (std::none_of(known.begin(), known.end(), [&](auto& s) { return _wcsicmp(s.c_str(), server.c_str()) == 0; }))
        g_netVisited.push_back(server);
    HTREEITEM root = NetworkRoot(hwnd);
    if (!root) return;
    FillNetworkRoot();
    SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)root);
    g_revealPath = path;
    while (g_revealPath.back() == L'\\') g_revealPath.pop_back();
    ContinueReveal();
}

bool NetworkAddRowUnderCursor()
{
    HWND hwnd = g_app.wnd.hwndTree;
    TVHITTESTINFO ht = {};
    GetCursorPos(&ht.pt);
    ScreenToClient(hwnd, &ht.pt);
    HTREEITEM hit = (HTREEITEM)SendMessageW(hwnd, TVM_HITTEST, 0, (LPARAM)&ht);
    return hit && (ht.flags & TVHT_ONITEM) && GetTreeItemPath(hit) == L"NETWORK_ADD";
}

void AddNetworkServer(HWND hwnd)
{
    wchar_t buf[256] = {};
    if (!ShowInputDialog(hwnd, I18nGet(L"net.addtitle").c_str(), I18nGet(L"net.prompt").c_str(), buf, 256, L"") || !buf[0]) return;
    const std::wstring path = ParseNetworkInput(buf);
    if (path.empty())
    {
        MessageBoxW(hwnd, I18nGet(L"net.badname").c_str(), I18nGet(L"net.addtitle").c_str(), MB_OK | MB_ICONWARNING);
        return;
    }
    NetworkSaveServer(ServerOf(path), true);
    // つながらなくても、足した物が見えるように開いて出す
    HWND tree = g_app.wnd.hwndTree;
    if (HTREEITEM root = g_treeMode == 0 && !g_preFilterShapeValid ? NetworkRoot(tree) : nullptr)
    {
        FillNetworkRoot();
        SendMessageW(tree, TVM_EXPAND, TVE_EXPAND, (LPARAM)root);
        if (HTREEITEM h = FindChildByPath(tree, root, path)) SendMessageW(tree, TVM_ENSUREVISIBLE, 0, (LPARAM)h);
    }
    NavigateTo(path);
}

void ShowNetworkMenu(HWND hwnd, const std::wstring& path, POINT pt)
{
    enum { Add = 1, Rescan, Explorer, Copy, Remove };
    HMENU menu = CreatePopupMenu();
    auto item = [&](UINT id, const wchar_t* key) { AppendMenuW(menu, MF_STRING, id, I18nGet(key).c_str()); };
    if (IsNetworkTag(path))
    {
        item(Add, L"net.add");
        item(Rescan, L"net.rescan");
    }
    else
    {
        item(Explorer, L"ctx.explorer");
        item(Copy, L"ctx.copypath");
        const auto saved = NetworkSavedServers();
        if (std::any_of(saved.begin(), saved.end(), [&](auto& s) { return _wcsicmp(s.c_str(), path.c_str()) == 0; }))
        {
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
            item(Remove, L"net.remove");
        }
    }
    const UINT cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
    switch (cmd)
    {
    case Add: AddNetworkServer(hwnd); break;
    case Rescan:
        ForgetNetwork();
        FillNetworkRoot();
        SendMessageW(g_app.wnd.hwndTree, TVM_EXPAND, TVE_EXPAND, (LPARAM)NetworkRoot(g_app.wnd.hwndTree));
        break;
    case Explorer: ShellExecuteW(hwnd, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL); break;
    case Copy: CopyToClipboard(hwnd, path); break;
    case Remove:
    {
        NetworkSaveServer(path, false);
        auto same = [&](auto& s) { return _wcsicmp(s.c_str(), path.c_str()) == 0; };
        g_netVisited.erase(std::remove_if(g_netVisited.begin(), g_netVisited.end(), same), g_netVisited.end());
        UpdateNetworkRoot(); // 探して見つかる物なら残る
        break;
    }
    }
}

void SaveTreeCaches()
{
    SaveSubfoldersCache();
}

TreeSortMode GetTreeSortMode() { return g_treeSortMode; }
bool GetTreeSortDescending() { return g_treeSortDescending; }

// waitLocal: HDD 上でもその場で調べる（開いたフォルダの中身。裏の結果で並べ直す処理が無く、ディスクも回っている）
static TreeSortItem MakeSortItem(const std::wstring& name, const std::wstring& path, bool waitLocal = false)
{
    const PathInfo info = GetPathInfo(path, waitLocal); // 応答しないネットワーク・止まった HDD を待たない
    return { name, path, info.exists ? info.isDir : !LooksLikeFile(path), info.lastWrite, info.size };
}

// 兄弟を order の順（項目のデータ → 順位）に並べ替える。作り直さないので、選択・開閉は変わらない
using SortRanks = std::unordered_map<LPARAM, int>;
static void SortChildrenByRank(HWND hwnd, HTREEITEM hParent, const SortRanks& ranks)
{
    TVSORTCB sort = {};
    sort.hParent = hParent;
    sort.lParam = (LPARAM)&ranks;
    sort.lpfnCompare = [](LPARAM a, LPARAM b, LPARAM param) -> int {
        auto& r = *(const SortRanks*)param;
        auto ia = r.find(a), ib = r.find(b);
        return (ia == r.end() ? -1 : ia->second) - (ib == r.end() ? -1 : ib->second);
    };
    SendMessageW(hwnd, TVM_SORTCHILDRENCB, 0, (LPARAM)&sort);
}

static LPARAM TreeItemData(HWND hwnd, HTREEITEM hItem)
{
    TVITEMW tvi = {};
    tvi.mask = TVIF_PARAM;
    tvi.hItem = hItem;
    SendMessageW(hwnd, TVM_GETITEMW, 0, (LPARAM)&tvi);
    return tvi.lParam;
}

// 展開済みノードを再帰的に再ソート
static void ResortNodeRecursive(HWND hwnd, HTREEITEM hParent)
{
    const bool fixedOrder = GetTreeItemPath(hParent) == L"NETWORK_ROOT"; // NAS はいつも名前順、追加の行は最後
    auto next = [hwnd](UINT what, HTREEITEM h) { return (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, what, (LPARAM)h); };
    std::vector<std::pair<TreeSortItem, LPARAM>> items;
    for (HTREEITEM h = next(TVGN_CHILD, hParent); h; h = next(TVGN_NEXT, h))
    {
        const LPARAM data = TreeItemData(hwnd, h);
        if (!data) continue; // ダミーノード
        const std::wstring path = (const wchar_t*)data;
        if (path.find(kArchiveSep) != std::wstring::npos) // 書庫の中の物はディスクで調べられない。名前順にする
            items.emplace_back(TreeSortItem{ ArchivePlaceName(path), path, path.back() == L'\\', {}, 0 }, data);
        else
            items.emplace_back(MakeSortItem(PathFindFileNameW(path.c_str()), path, true), data);
    }
    if (items.size() >= 2 && !fixedOrder)
    {
        std::stable_sort(items.begin(), items.end(), [](auto& a, auto& b) { return CompareTreeItems(a.first, b.first) < 0; });
        SortRanks ranks;
        for (int i = 0; i < (int)items.size(); i++) ranks[items[i].second] = i;
        SortChildrenByRank(hwnd, hParent, ranks);
    }
    for (HTREEITEM h = next(TVGN_CHILD, hParent); h; h = next(TVGN_NEXT, h))
        if (SendMessageW(hwnd, TVM_GETITEMSTATE, (WPARAM)h, TVIS_EXPANDED) & TVIS_EXPANDED)
            ResortNodeRecursive(hwnd, h);
}

// 棚の中の並び（棚そのものは名前順）
static bool ShelfItemLess(const TreeSortItem& a, const TreeSortItem& b)
{
    // 名前順は、フォルダと書庫を分けずに並べる
    if (g_treeSortMode != SortByName) return CompareTreeItems(a, b) < 0;
    const int cmp = NaturalPathCompare(a.name, b.name);
    return g_treeSortDescending ? cmp > 0 : cmp < 0;
}

static void ResortBookshelf(HWND hwnd)
{
    auto next = [hwnd](UINT what, HTREEITEM h) { return (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, what, (LPARAM)h); };
    HTREEITEM root = next(TVGN_ROOT, nullptr);
    if (!root) return;
    const std::vector<BookshelfCategory> cats = g_treeMode == 3 ? StarsAsShelves() : BookshelfGetCategories();
    auto sortBy = [hwnd](HTREEITEM parent, std::vector<std::pair<TreeSortItem, LPARAM>>& items, auto less) {
        std::stable_sort(items.begin(), items.end(), [&](auto& a, auto& b) { return less(a.first, b.first); });
        SortRanks ranks;
        for (int i = 0; i < (int)items.size(); i++) ranks[items[i].second] = i;
        SortChildrenByRank(hwnd, parent, ranks);
    };
    std::vector<std::pair<TreeSortItem, LPARAM>> shelves;
    for (HTREEITEM hCat = next(TVGN_CHILD, root); hCat; hCat = next(TVGN_NEXT, hCat))
    {
        const LPARAM catData = TreeItemData(hwnd, hCat);
        const std::wstring tag = catData ? (const wchar_t*)catData : L"";
        auto cat = std::find_if(cats.begin(), cats.end(), [&](auto& c) { return tag == L"CAT:" + c.id; });
        if (cat == cats.end()) continue;
        shelves.emplace_back(TreeSortItem{ cat->name, L"", true, {}, 0 }, catData);

        std::unordered_map<std::wstring, std::wstring> names; // パス → 表示名
        for (auto& item : cat->items) names[ToLowerW(item.path)] = item.name;
        std::vector<std::pair<TreeSortItem, LPARAM>> items;
        for (HTREEITEM h = next(TVGN_CHILD, hCat); h; h = next(TVGN_NEXT, h))
        {
            const LPARAM data = TreeItemData(hwnd, h);
            if (!data) continue;
            std::wstring path = (const wchar_t*)data;
            if (path.compare(0, 5, L"ITEM:") == 0) path = path.substr(5);
            items.emplace_back(MakeSortItem(names[ToLowerW(path)], path), data);
            if (SendMessageW(hwnd, TVM_GETITEMSTATE, (WPARAM)h, TVIS_EXPANDED) & TVIS_EXPANDED) ResortNodeRecursive(hwnd, h);
        }
        sortBy(hCat, items, ShelfItemLess);
    }
    if (g_treeMode == 3) return; // 段の順は変えない
    sortBy(root, shelves, [](const TreeSortItem& a, const TreeSortItem& b) {
        const int cmp = NaturalPathCompare(a.name, b.name);
        return g_treeSortDescending ? cmp > 0 : cmp < 0;
    });
}

TreeSortItem MakeTreeSortItem(const std::wstring& name, const std::wstring& path) { return MakeSortItem(name, path); }
bool TreeSortLess(const TreeSortItem& a, const TreeSortItem& b) { return CompareTreeItems(a, b) < 0; }
bool TreeShelfItemLess(const TreeSortItem& a, const TreeSortItem& b) { return ShelfItemLess(a, b); }

// 開いてある項目を、上から順に集める（画面の行の順）
static void CollectOpenItems(HWND hwnd, HTREEITEM h, std::vector<HTREEITEM>& out)
{
    for (; h; h = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)h))
    {
        out.push_back(h);
        if (SendMessageW(hwnd, TVM_GETITEMSTATE, (WPARAM)h, TVIS_EXPANDED) & TVIS_EXPANDED)
            CollectOpenItems(hwnd, (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)h), out);
    }
}

void SetTreeSortMode(TreeSortMode mode, bool descending)
{
    if (g_treeSortMode == mode && g_treeSortDescending == descending) return;
    g_treeSortMode = mode;
    g_treeSortDescending = descending;

    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd) return;
    if (IsListTreeMode(g_treeMode)) { g_normalTreeKept = false; return; } // 履歴・★はツリーを使わない。戻る時に新しい並びで作り直す

    const bool wasRevealing = g_app.isRevealing;
    g_app.isRevealing = true; // 並べ替えで画像が切り替わらないようにする

    // 選択が見えていれば同じ高さに、見えていなければ同じスクロール位置に保つ
    SCROLLINFO si = {};
    si.cbSize = sizeof(si);
    si.fMask = SIF_POS;
    GetScrollInfo(hwnd, SB_VERT, &si);
    HTREEITEM hSel = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CARET, 0);
    RECT row = {}, rc = {};
    GetClientRect(hwnd, &rc);
    const int height = std::max(1, (int)SendMessageW(hwnd, TVM_GETITEMHEIGHT, 0, 0));
    const bool selVisible = hSel && TreeView_GetItemRect(hwnd, hSel, &row, FALSE) && row.top >= 0 && row.bottom <= rc.bottom;
    // 並べ替えると、ツリーは選択中の項目を見せようとして横へもずれる。横は並べ替える前の位置に保つ
    const int scrollX = GetScrollPos(hwnd, SB_HORZ);

    // 並べ替えとスクロールの途中を見せず、終わってから1度だけ描く。
    // WM_SETREDRAW で止めると、再開したときにツリーが位置を決め直して動くのが見えてしまう
    LockWindowUpdate(hwnd);
    if (IsShelfTreeMode(g_treeMode))
        ResortBookshelf(hwnd);
    else
    {
        // お気に入り、特殊フォルダ、ドライブの下を、開いてある所だけ並べ替える
        for (HTREEITEM h = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0); h;
             h = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)h))
            if (SendMessageW(hwnd, TVM_GETITEMSTATE, (WPARAM)h, TVIS_EXPANDED) & TVIS_EXPANDED)
                ResortNodeRecursive(hwnd, h);
    }
    std::vector<HTREEITEM> rows;
    CollectOpenItems(hwnd, (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0), rows);
    int first = si.nPos;
    if (selVisible)
        first = (int)(std::find(rows.begin(), rows.end(), hSel) - rows.begin()) - row.top / height;
    first = std::max(0, std::min(first, (int)rows.size() - 1));
    if (!rows.empty()) SendMessageW(hwnd, TVM_SELECTITEM, TVGN_FIRSTVISIBLE, (LPARAM)rows[first]);
    if (GetScrollPos(hwnd, SB_HORZ) != scrollX)
        SendMessageW(hwnd, WM_HSCROLL, MAKEWPARAM(SB_THUMBPOSITION, scrollX), 0);
    // 消してから上から順に描く様子も見せないよう、このときだけ裏で描いてから出す
    const DWORD ex = (DWORD)SendMessageW(hwnd, TVM_GETEXTENDEDSTYLE, 0, 0);
    TreeView_SetExtendedStyle(hwnd, TVS_EX_DOUBLEBUFFER, TVS_EX_DOUBLEBUFFER);
    LockWindowUpdate(nullptr);
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME | RDW_UPDATENOW);
    TreeView_SetExtendedStyle(hwnd, ex & TVS_EX_DOUBLEBUFFER, TVS_EX_DOUBLEBUFFER);
    g_app.isRevealing = wasRevealing;
}

// --- ツリー表示モード切替 ---


// カテゴリ展開状態の記憶（セッション中のみ、再起動でリセット）
static std::unordered_map<std::wstring, bool> g_catExpandState;

// 通常ツリー展開状態の記憶（セッション中のみ）
static std::unordered_set<std::wstring> g_normalExpandedPaths;

// --- ツリーのフィルター ---
// 小文字にした絞り込みの文字。空なら絞り込まない
static std::wstring g_treeFilterLower;
// 本棚を絞り込んだ形で作ったか。絞り込みで開いた棚は、開き方として記録しない
static bool g_shelfBuiltFiltered = false;

static bool TreeFilterMatches(const std::wstring& name)
{
    return ToLowerW(name).find(g_treeFilterLower) != std::wstring::npos;
}

static std::wstring TreeItemText(HWND hwnd, HTREEITEM hItem)
{
    wchar_t buf[MAX_PATH * 2] = {};
    TVITEMW tvi = {};
    tvi.mask = TVIF_TEXT;
    tvi.hItem = hItem;
    tvi.pszText = buf;
    tvi.cchTextMax = _countof(buf);
    SendMessageW(hwnd, TVM_GETITEMW, 0, (LPARAM)&tvi);
    return buf;
}

// 絞り込みに合った項目は太字にする
static void SetTreeItemBold(HWND hwnd, HTREEITEM hItem)
{
    TVITEMW tvi = {};
    tvi.mask = TVIF_STATE;
    tvi.hItem = hItem;
    tvi.stateMask = TVIS_BOLD;
    tvi.state = TVIS_BOLD;
    SendMessageW(hwnd, TVM_SETITEMW, 0, (LPARAM)&tvi);
}

static void ResetDeepSearch(bool turnOff); // 深い絞り込み（下の方）

// モードを切り替えるとき、絞り込みをやめて欄を空にする（ツリーは呼び出し側が作り直す）
static void ResetTreeFilterForModeChange()
{
    ResetDeepSearch(true); // 深い絞り込みは通常モードだけ。ボタンも戻す
    g_treeFilterLower.clear();
    g_preFilterShapeValid = false;
    g_preFilterShape = {};
    ForgetFilterListing();
    if (g_app.wnd.hwndTreeFilter && GetWindowTextLengthW(g_app.wnd.hwndTreeFilter) > 0)
        SetWindowTextW(g_app.wnd.hwndTreeFilter, L""); // 打ち終わり待ちのタイマーが来ても、空なので何もしない
}

// 本棚カテゴリの展開状態を保存
static void SaveBookshelfExpandState()
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd || g_shelfBuiltFiltered) return;
    HTREEITEM hRoot = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0);
    if (!hRoot) return;
    HTREEITEM hChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)hRoot);
    while (hChild)
    {
        std::wstring tag = GetTreeItemPath(hChild);
        if (tag.size() > 4 && tag.substr(0, 4) == L"CAT:")
        {
            UINT state = (UINT)SendMessageW(hwnd, TVM_GETITEMSTATE, (WPARAM)hChild, TVIS_EXPANDED);
            g_catExpandState[tag.substr(4)] = (state & TVIS_EXPANDED) != 0;
        }
        hChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hChild);
    }
}

// 再帰的に展開ノードのパスを収集
static void CollectExpandedPaths(HWND hwnd, HTREEITEM hItem, std::unordered_set<std::wstring>& out)
{
    while (hItem)
    {
        UINT state = (UINT)SendMessageW(hwnd, TVM_GETITEMSTATE, (WPARAM)hItem, TVIS_EXPANDED);
        if (state & TVIS_EXPANDED)
        {
            std::wstring path = GetTreeItemPath(hItem);
            if (!path.empty()) out.insert(path);
            HTREEITEM hChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)hItem);
            if (hChild) CollectExpandedPaths(hwnd, hChild, out);
        }
        hItem = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hItem);
    }
}

// 保存した展開パスに基づいてノードを展開
static void RestoreExpandedPaths(HWND hwnd, HTREEITEM hItem, const std::unordered_set<std::wstring>& paths, int depth = 0)
{
    if (depth > 10) return; // 深さ制限
    while (hItem)
    {
        std::wstring path = GetTreeItemPath(hItem);
        if (hItem == g_hFavoritesRoot)
        {
            // お気に入りの見出しはパスが無い（いつも開いている）。中の開き方は戻す
            HTREEITEM hChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)hItem);
            if (hChild) RestoreExpandedPaths(hwnd, hChild, paths, depth + 1);
        }
        else if (!path.empty() && paths.count(path))
        {
            const std::wstring real = path.compare(0, 5, L"ITEM:") == 0 ? path.substr(5) : path;
            if (IsUncPath(real) && !g_preFilterShapeValid)
            {
                // NAS などは裏で読み、届いた所から中を開き直す（OnTreeListed）
                for (auto& one : paths) if (IsUncPath(one)) g_netReopen.insert(ToLowerW(one));
                g_netReopen.erase(ToLowerW(real));
                OpenTreeItemQuiet(hwnd, hItem);
                if (HTREEITEM c = FirstTreeChild(hwnd, hItem); c && TreeItemData(hwnd, c) != 0) RestoreExpandedPaths(hwnd, c, paths, depth + 1);
                hItem = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hItem);
                continue;
            }
            // 子を見てさらに深く戻すので、その場で読む（裏に回すと、まだ子が無い）
            SyncTreeExpandScope sync;
            SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)hItem);
            HTREEITEM hChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)hItem);
            if (hChild) RestoreExpandedPaths(hwnd, hChild, paths, depth + 1);
        }
        hItem = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hItem);
    }
}

// 棚の開き方: この起動で見た物が無ければ、★の段は前回の終わりの形、棚は畳む
static bool IsShelfNodeOpen(const std::wstring& id)
{
    const auto it = g_catExpandState.find(id);
    if (it != g_catExpandState.end()) return it->second;
    const int rating = StarShelfRating(id);
    return rating >= 0 && !IsStarFolded(GetCachedSettings().starFolded, rating);
}

int TreeStarFolded()
{
    if (g_treeMode == 3) SaveBookshelfExpandState();
    int folded = kStarFoldAll;
    for (int r = 0; r <= kMaxRating; r++) folded = SetStarFolded(folded, r, !IsShelfNodeOpen(StarShelfId(r)));
    return folded;
}

// 本棚（1）か★（3）のツリーを作る
static void ShowShelfTree(int mode)
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd) return;
    const bool stars = mode == 3;
    if (!stars) BookshelfSyncStart(g_app.wnd.hwndMain); // 元のフォルダのある棚を裏で読んで合わせる（WM_SHELF_SYNCED）

    // 現在の展開状態を保存（再構築前に。絞り込んだ形のときは記録しない）
    if (IsShelfTreeMode(g_treeMode))
        SaveBookshelfExpandState();

    const bool entering = g_treeMode != mode;
    if (entering)
    {
        if (stars && !ShelfViewIsArchive()) ShelfViewClose(false); // 本棚の並びは本棚モードの間だけ
        ResetTreeFilterForModeChange();
    }
    g_treeMode = mode;
    g_normalTreeKept = false; // ツリーを本棚で作り直すので、通常ツリーは残らない
    const bool filtering = !g_treeFilterLower.empty();
    g_shelfBuiltFiltered = filtering;
    SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
    SendMessageW(hwnd, TVM_DELETEITEM, 0, (LPARAM)TVI_ROOT);
    g_hFavoritesRoot = nullptr;

    // 書庫アイコン
    int arcIcon = GetIconIndex(L"dummy.zip", false, true);

    // 本棚ルートノード
    HTREEITEM hRoot = InsertTreeItemWithIcon(hwnd, TVI_ROOT, I18nGet(stars ? L"ui.stars" : L"ui.bookshelf").c_str(), L"BOOKSHELF_ROOT", true, arcIcon);

    // フォルダアイコン
    int folderIcon = g_genericFolderIcon >= 0 ? g_genericFolderIcon : GetIconIndex(L"C:\\", false);
    int folderIconOpen = g_genericFolderIconOpen >= 0 ? g_genericFolderIconOpen : GetIconIndex(L"C:\\", true);

    // カテゴリとアイテムを追加（現在のソート順に従う）
    const std::vector<BookshelfCategory> cats = stars ? StarsAsShelves() : BookshelfGetCategories();
    bool sortDesc = GetTreeSortDescending();

    // カテゴリをソート順にコピー
    std::vector<size_t> catOrder(cats.size());
    for (size_t i = 0; i < cats.size(); i++) catOrder[i] = i;
    if (!stars) std::sort(catOrder.begin(), catOrder.end(), [&](size_t a, size_t b) { // ★の段は、いつも★5 から
        int cmp = NaturalPathCompare(cats[a].name, cats[b].name);
        return sortDesc ? cmp > 0 : cmp < 0;
    });

    for (size_t ci : catOrder)
    {
        auto& cat = cats[ci];
        // 絞り込み: 棚の名前が合えば本は全部、合わなければ名前の合う本だけ。何も出ない棚は出さない
        const bool catHit = filtering && TreeFilterMatches(cat.name);
        auto itemShown = [&](const BookshelfItem& item) {
            return !filtering || catHit || TreeFilterMatches(item.name);
        };
        const bool anyShown = std::any_of(cat.items.begin(), cat.items.end(), itemShown);
        if (filtering && !catHit && !anyShown) continue;

        std::wstring catTag = L"CAT:" + cat.id;
        HTREEITEM hCat = InsertTreeItemWithIcon(hwnd, hRoot, cat.name, catTag, anyShown, folderIcon, folderIconOpen);
        if (catHit) SetTreeItemBold(hwnd, hCat);

        // アイテムをソート順にコピー
        std::vector<size_t> itemOrder(cat.items.size());
        std::vector<PathInfo> infos(cat.items.size());
        std::vector<TreeSortItem> keys(cat.items.size());
        for (size_t i = 0; i < cat.items.size(); i++)
        {
            itemOrder[i] = i;
            infos[i] = GetPathInfo(OuterArchivePath(cat.items[i].path)); // 書庫の中の物は、外の書庫で見る
            keys[i] = { cat.items[i].name, cat.items[i].path, infos[i].isDir, infos[i].lastWrite, infos[i].size };
        }
        std::stable_sort(itemOrder.begin(), itemOrder.end(), [&](size_t a, size_t b) {
            return ShelfItemLess(keys[a], keys[b]);
        });

        for (size_t ii : itemOrder)
        {
            auto& item = cat.items[ii];
            if (!itemShown(item)) continue;
            std::wstring itemTag = L"ITEM:" + item.path;
            const bool isDir = infos[ii].isDir;
            int itemIcon = isDir ? folderIcon : GetIconIndex(item.path, false, true);
            int itemIconOpen = isDir ? folderIconOpen : itemIcon;
            HTREEITEM hItem = InsertTreeItemWithIcon(hwnd, hCat, item.name, itemTag, isDir || ArchiveRowsOf(item.path), itemIcon, itemIconOpen);
            if (!infos[ii].exists) SetTreeItemMissing(hwnd, hItem, true);
            if (filtering && TreeFilterMatches(item.name)) SetTreeItemBold(hwnd, hItem);
        }

        if (filtering)
        {
            // 絞り込み中は、出した棚を開いて見せる
            if (anyShown) SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)hCat);
            continue;
        }
        // ユーザーが展開した状態を復元（記録がなければ未展開）
        if (IsShelfNodeOpen(cat.id))
            SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)hCat);
    }

    // 本棚ルートは常に展開（子ノード追加後に実行）。閉じる操作は WM_NOTIFY で止める
    SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)hRoot);

    SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hwnd, nullptr, TRUE);
    if (!stars) { ShelfViewRefresh(); return; } // 本棚画面を出していれば、棚や本の増減を反映する
    // ★: 右の並びはその場では変えない（OnStarsChanged が決める）。作り直して外れた選択だけ戻す
    if (IsStarsPlace(ShelfViewPlace()))
    {
        const int rating = StarsPlaceRating(ShelfViewPlace());
        SelectBookshelfNode(rating < 0 ? L"BOOKSHELF_ROOT" : L"CAT:" + StarShelfId(rating));
    }
    else if (!entering) SelectOpenStarNode(); // 入った時に選ぶと、その段が勝手に開く
}

void ShowBookshelfTree() { ShowShelfTree(1); }
void ShowStarsTree() { ShowShelfTree(3); }

void SelectOpenStarNode()
{
    HWND hwnd = g_app.wnd.hwndTree;
    const std::wstring open = g_app.nav.inArchiveMode ? ArchiveOfPlace(g_app.nav.currentArchive) : g_app.nav.shownFile;
    if (g_treeMode != 3 || !hwnd || open.empty()) return;
    auto next = [hwnd](UINT what, HTREEITEM h) { return (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, what, (LPARAM)h); };
    const std::wstring tag = L"ITEM:" + open;
    HTREEITEM root = next(TVGN_ROOT, nullptr);
    for (HTREEITEM cat = root ? next(TVGN_CHILD, root) : nullptr; cat; cat = next(TVGN_NEXT, cat))
        for (HTREEITEM h = next(TVGN_CHILD, cat); h; h = next(TVGN_NEXT, h))
        {
            if (_wcsicmp(GetTreeItemPath(h).c_str(), tag.c_str()) != 0) continue;
            const bool was = g_app.isRevealing;
            g_app.isRevealing = true; // 選択の変化で開き直さない
            TreeView_SelectItem(hwnd, h);
            TreeView_EnsureVisible(hwnd, h);
            g_app.isRevealing = was;
            return;
        }
}

void SelectBookshelfNode(const std::wstring& tag)
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!IsShelfTreeMode(g_treeMode) || !hwnd) return;
    auto next = [hwnd](UINT what, HTREEITEM h) { return (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, what, (LPARAM)h); };
    HTREEITEM root = next(TVGN_ROOT, nullptr);
    HTREEITEM found = nullptr;
    if (root && tag == L"BOOKSHELF_ROOT") found = root;
    for (HTREEITEM cat = root ? next(TVGN_CHILD, root) : nullptr; cat && !found; cat = next(TVGN_NEXT, cat))
        if (GetTreeItemPath(cat) == tag) found = cat;
    if (!found || found == TreeView_GetSelection(hwnd)) return;
    const bool was = g_app.isRevealing;
    g_app.isRevealing = true; // 選択の変化で画面を切り替えない
    TreeView_SelectItem(hwnd, found);
    TreeView_EnsureVisible(hwnd, found);
    g_app.isRevealing = was;
}

// 裏で調べ終わったものを、ツリーに反映する
void UpdateTreePathInfo(const std::vector<std::wstring>& paths)
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd || paths.empty()) return;
    std::unordered_set<std::wstring> changed;
    for (auto& p : paths) changed.insert(ToLowerW(p));

    auto next = [hwnd](UINT what, HTREEITEM h) { return (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, what, (LPARAM)h); };
    auto update = [&](HTREEITEM h) {
        std::wstring path = GetTreeItemPath(h);
        if (path.compare(0, 5, L"ITEM:") == 0) path = OuterArchivePath(path.substr(5));
        if (!changed.count(ToLowerW(path))) return false;
        const PathInfo info = GetPathInfo(path);
        SetTreeItemMissing(hwnd, h, !info.exists);
        if (!info.exists || next(TVGN_CHILD, h)) return true; // 開いてあるものは、そのまま
        TVITEMW tvi = {};
        tvi.mask = TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
        tvi.hItem = h;
        tvi.cChildren = info.isDir || ArchiveRowsOf(RealTreePath(h)) ? 1 : 0;
        tvi.iImage = info.isDir && g_genericFolderIcon >= 0 ? g_genericFolderIcon : GetIconIndex(path, false, true);
        tvi.iSelectedImage = info.isDir && g_genericFolderIconOpen >= 0 ? g_genericFolderIconOpen : tvi.iImage;
        SendMessageW(hwnd, TVM_SETITEMW, 0, (LPARAM)&tvi);
        return true;
    };

    if (g_treeMode == 0 && g_hFavoritesRoot)
    {
        for (HTREEITEM h = next(TVGN_CHILD, g_hFavoritesRoot); h; h = next(TVGN_NEXT, h)) update(h);
    }
    else if (IsShelfTreeMode(g_treeMode))
    {
        bool any = false;
        HTREEITEM root = next(TVGN_ROOT, nullptr);
        for (HTREEITEM cat = root ? next(TVGN_CHILD, root) : nullptr; cat; cat = next(TVGN_NEXT, cat))
            for (HTREEITEM h = next(TVGN_CHILD, cat); h; h = next(TVGN_NEXT, h)) any |= update(h);
        // 日時とサイズは、調べ終わって初めて並びが決まる
        if (any && (GetTreeSortMode() == SortByDate || GetTreeSortMode() == SortBySize)) ReloadBookshelfTree();
    }
}

// 本棚を作り直す。選択の変化で画像が切り替わらないようにする
void ReloadBookshelfTree()
{
    const bool was = g_app.isRevealing;
    g_app.isRevealing = true;
    ShowShelfTree(g_treeMode == 3 ? 3 : 1);
    g_app.isRevealing = was;
}

// 右クリックした項目が、棚に直接入っているものなら、その棚の id
std::wstring ShelfIdOfTreeItem(HTREEITEM hItem)
{
    if (g_treeMode != 1 || !hItem) return L"";
    HTREEITEM parent = (HTREEITEM)SendMessageW(g_app.wnd.hwndTree, TVM_GETNEXTITEM, TVGN_PARENT, (LPARAM)hItem);
    if (!parent) return L"";
    const std::wstring tag = GetTreeItemPath(parent);
    return tag.compare(0, 4, L"CAT:") == 0 ? tag.substr(4) : L"";
}

// 履歴: ツリーを隠し、左に一覧（ListView）を出すモードにする
void ShowHistoryTree()
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd) return;

    // 本棚モードから離れる前に展開状態を保存
    if (IsShelfTreeMode(g_treeMode))
        SaveBookshelfExpandState();
    if (!ShelfViewIsArchive()) ShelfViewClose(false); // 本棚画面は本棚モードの間だけ（書庫の中身の並びはどのモードでも出す）

    // 履歴・★は別の一覧（ListView）に出し、ツリーは隠れる。通常ツリーはそのまま残し、戻る時に作り直さない。
    // 絞り込んで刈った形や本棚の中身なら、残しても使えないので空にする。履歴と★の間の行き来では残したまま
    const bool keep = (g_treeMode == 0 && g_treeFilterLower.empty()) || (IsListTreeMode(g_treeMode) && g_normalTreeKept);
    ResetTreeFilterForModeChange();
    g_treeMode = 2;
    g_normalTreeKept = keep;
    if (keep) return;

    SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
    SendMessageW(hwnd, TVM_DELETEITEM, 0, (LPARAM)TVI_ROOT);
    g_hFavoritesRoot = nullptr;
    SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hwnd, nullptr, TRUE);
}

// 通常ツリーの展開状態を保存（モード切替前に呼ぶ）
void SaveNormalTreeState()
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd || g_treeMode != 0) return;
    // 絞り込み中は、刈った形ではなく絞り込む前の開き方を覚える
    if (g_preFilterShapeValid && !g_treeFilterLower.empty())
    {
        g_normalExpandedPaths = g_preFilterShape.expanded;
        return;
    }
    g_normalExpandedPaths.clear();
    HTREEITEM hRoot = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0);
    if (hRoot) CollectExpandedPaths(hwnd, hRoot, g_normalExpandedPaths);
}

// path の項目を、開いてある範囲から探す
static HTREEITEM FindOpenItem(HWND hwnd, HTREEITEM hItem, const std::wstring& path, bool inFavorites)
{
    for (; hItem; hItem = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hItem))
    {
        if (_wcsicmp(GetTreeItemPath(hItem).c_str(), path.c_str()) == 0 && IsFavoritesChild(hItem) == inFavorites) return hItem;
        HTREEITEM child = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)hItem);
        if (HTREEITEM found = child ? FindOpenItem(hwnd, child, path, inFavorites) : nullptr) return found;
    }
    return nullptr;
}

static NormalTreeShape CaptureNormalTree(HWND hwnd)
{
    NormalTreeShape s;
    SCROLLINFO si = {}; si.cbSize = sizeof(si); si.fMask = SIF_POS;
    GetScrollInfo(hwnd, SB_VERT, &si);
    s.scrollPos = si.nPos;

    HTREEITEM hSel = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CARET, 0);
    s.selPath = hSel ? GetTreeItemPath(hSel) : std::wstring();
    s.selInFavorites = IsFavoritesChild(hSel);

    HTREEITEM hRoot = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0);
    if (hRoot) CollectExpandedPaths(hwnd, hRoot, s.expanded);
    return s;
}

static void DeleteTreeItem(HWND hwnd, HTREEITEM hItem)
{
    if (hItem == g_hFavoritesRoot) g_hFavoritesRoot = nullptr;
    SendMessageW(hwnd, TVM_DELETEITEM, 0, (LPARAM)hItem);
}

// 絞り込み: 名前が合う項目は太字にして、その下はそのまま残す。合わない項目は、
// 合う子孫が残れば開いて残し、残らなければ消す。返り値は残したかどうか
static bool PruneTreeItem(HWND hwnd, HTREEITEM hItem)
{
    if (TreeFilterMatches(TreeItemText(hwnd, hItem)))
    {
        SetTreeItemBold(hwnd, hItem);
        return true;
    }
    bool keep = false;
    HTREEITEM hChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)hItem);
    while (hChild)
    {
        HTREEITEM hNext = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hChild);
        if (PruneTreeItem(hwnd, hChild)) keep = true;
        else DeleteTreeItem(hwnd, hChild);
        hChild = hNext;
    }
    // 子は読み込み済みなので、開いても読み直さない（ExpandTreeNode は何もしない）
    if (keep) SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)hItem);
    return keep;
}

// 通常ツリーを作り直して shape の形に戻す。prune なら、そのあと絞り込みで刈る
static void RebuildNormalTree(HWND hwnd, const NormalTreeShape& shape, bool prune)
{
    const bool wasRevealing = g_app.isRevealing;
    g_app.isRevealing = true; // 展開/選択によるTVN_SELCHANGEDを無視

    SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
    InitFolderTree();
    SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0); // InitFolderTree が描画を戻すので、もう一度止める

    HTREEITEM hRoot = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0);
    if (hRoot && !shape.expanded.empty())
        RestoreExpandedPaths(hwnd, hRoot, shape.expanded);

    if (prune)
    {
        HTREEITEM h = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0);
        while (h)
        {
            HTREEITEM hNext = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)h);
            if (!PruneTreeItem(hwnd, h)) DeleteTreeItem(hwnd, h);
            h = hNext;
        }
    }

    // 選択を復元（isRevealing の間なので、画像は切り替わらない）
    hRoot = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0);
    if (HTREEITEM h = shape.selPath.empty() ? nullptr : FindOpenItem(hwnd, hRoot, shape.selPath, shape.selInFavorites))
        SendMessageW(hwnd, TVM_SELECTITEM, TVGN_CARET, (LPARAM)h);

    // スクロール位置を復元（絞り込んだときは一番上から）
    const int scrollPos = prune ? 0 : shape.scrollPos;
    SCROLLINFO si = {}; si.cbSize = sizeof(si); si.fMask = SIF_POS;
    si.nPos = scrollPos;
    SetScrollInfo(hwnd, SB_VERT, &si, FALSE);
    SendMessageW(hwnd, WM_VSCROLL, MAKEWPARAM(SB_THUMBPOSITION, scrollPos), 0);

    SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hwnd, nullptr, TRUE);
    g_app.isRevealing = wasRevealing;
}

// ===== 深い絞り込み（絞り込み欄の横のトグル） =====
// オンの間、見出しの絞り込み欄は打つたびには絞らず、Enter で「選んでいるフォルダから下」を裏でたどる。
// 見せ方は今の絞り込みと同じ: 絞る前の形を覚えて作り直し、範囲のフォルダまでの道だけ残して、その下に結果を差し込む。
// 一致した物は太字。ツリーに画像・動画の行が出るのはこの時だけ
static bool g_deepOn = false;            // ボタンがオン
static bool g_deepActive = false;        // 深く探した結果をツリーに出している（g_treeFilterLower も空でない）
static bool g_deepLimit = false;         // 数が多すぎて止めた
static std::wstring g_deepScope;         // 探している範囲のフォルダ
static std::wstring g_deepPendingScope;  // 右クリックの「このフォルダ以下を検索…」で決めた、次に探す範囲
static std::vector<DeepHit> g_deepHits;  // 出している結果（作り直す時に使う）
static HTREEITEM g_deepScopeItem = nullptr;
static std::unordered_set<HTREEITEM> g_deepAutoExpanded; // 一度開いた行（利用者が閉じた行を勝手に開き直さない）
static std::unordered_map<std::wstring, int> g_deepFileIcon; // 拡張子 → アイコン
constexpr size_t kDeepMaxHits = 10000;

static void SyncDeepButton()
{
    if (g_app.wnd.hwndTreeDeepBtn)
        SendMessageW(g_app.wnd.hwndTreeDeepBtn, BM_SETCHECK, g_deepOn ? BST_CHECKED : BST_UNCHECKED, 0);
}

// 見出しの「フォルダ」の所に、探している間と結果の数を出す
static void UpdateDeepLabel()
{
    HWND label = g_app.wnd.hwndFolderLabel;
    if (!label) return;
    std::wstring text;
    if (!g_deepActive) text = I18nGet(L"ui.folder");
    else if (DeepSearchRunning()) text = I18nGet(L"search.running");
    else
    {
        wchar_t buf[96] = {};
        swprintf_s(buf, I18nGet(g_deepLimit ? L"search.limit" : L"search.count").c_str(), (int)g_deepHits.size());
        text = buf;
    }
    wchar_t cur[128] = {};
    GetWindowTextW(label, cur, _countof(cur));
    if (text == cur) return;
    SetWindowTextW(label, text.c_str());
    if (g_app.wnd.hwndMain) LayoutChildren(g_app.wnd.hwndMain); // 文字の長さで欄の幅が変わる
}

// 次に Enter を押した時に探す範囲。右クリックで決めた所 → ツリーで選んでいるフォルダ（結果の中のフォルダも）
// → 探している所（結果の画像などを選んでいる時） → 開いているフォルダ
static std::wstring DeepScopeCandidate()
{
    if (!g_deepPendingScope.empty()) return g_deepPendingScope;
    HWND hwnd = g_app.wnd.hwndTree;
    HTREEITEM sel = hwnd ? (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CARET, 0) : nullptr;
    const std::wstring p = sel ? GetTreeItemPath(sel) : std::wstring();
    const bool disk = p.size() >= 2 && (p[1] == L':' || (p[0] == L'\\' && p[1] == L'\\'));
    if (disk && !IsServerPath(p) && p.find(kArchiveSep) == std::wstring::npos && !IsArchiveFile(p)
        && SearchKindOf(p.substr(p.find_last_of(L'\\') + 1), false) == SearchKind::None) return p; // 画像・動画の行は範囲にしない
    if (g_deepActive) return g_deepScope;
    if (g_app.nav.inArchiveMode && !g_app.nav.currentArchive.empty())
        return ParentPath(OuterArchivePath(g_app.nav.currentArchive));
    return g_app.nav.currentFolder;
}

std::wstring TreeFilterCue()
{
    if (!g_deepOn) return I18nGet(L"ui.filter");
    std::wstring scope = DeepScopeCandidate();
    while (scope.size() > 3 && scope.back() == L'\\') scope.pop_back();
    // 名前はツリーの行と同じ表示名にする（「Downloads」ではなく「ダウンロード」など）。行が無ければパスの最後
    std::wstring name;
    if (HWND hwnd = g_app.wnd.hwndTree)
    {
        HTREEITEM item = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CARET, 0);
        if (item && _wcsicmp(GetTreeItemPath(item).c_str(), scope.c_str()) != 0) item = nullptr;
        HTREEITEM root = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0);
        if (!item && root) item = FindOpenItem(hwnd, root, scope, false);
        if (!item && root) item = FindOpenItem(hwnd, root, scope, true);
        if (item) name = TreeItemText(hwnd, item);
    }
    if (name.empty())
    {
        const size_t pos = scope.find_last_of(L'\\');
        name = (pos == std::wstring::npos || pos + 1 >= scope.size()) ? scope : scope.substr(pos + 1);
    }
    wchar_t buf[512] = {};
    swprintf_s(buf, I18nGet(L"search.cue").c_str(), name.c_str());
    return buf;
}

static void ApplyTreeFilterCue()
{
    if (g_app.wnd.hwndTreeFilter)
        SendMessageW(g_app.wnd.hwndTreeFilter, EM_SETCUEBANNER, TRUE, (LPARAM)TreeFilterCue().c_str());
}

static HTREEITEM FindChildExact(HWND hwnd, HTREEITEM parent, const std::wstring& path)
{
    for (HTREEITEM c = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)parent); c;
         c = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)c))
        if (_wcsicmp(GetTreeItemPath(c).c_str(), path.c_str()) == 0) return c;
    return nullptr;
}

static bool TreeItemHasChildFlag(HWND hwnd, HTREEITEM h)
{
    TVITEMW tvi = {};
    tvi.mask = TVIF_CHILDREN;
    tvi.hItem = h;
    SendMessageW(hwnd, TVM_GETITEMW, 0, (LPARAM)&tvi);
    return tvi.cChildren != 0;
}

static int DeepFileIcon(const std::wstring& name)
{
    const std::wstring ext = ToLowerW(PathFindExtensionW(name.c_str()));
    auto it = g_deepFileIcon.find(ext);
    if (it != g_deepFileIcon.end()) return it->second;
    SHFILEINFOW sfi = {};
    SHGetFileInfoW((L"x" + ext).c_str(), FILE_ATTRIBUTE_NORMAL, &sfi, sizeof(sfi),
        SHGFI_SYSICONINDEX | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES); // 拡張子だけで決める（ディスクに触らない）
    g_deepFileIcon[ext] = sfi.iIcon;
    return sfi.iIcon;
}

// 結果の行を入れる。並びはフォルダが先、名前の順
static HTREEITEM InsertDeepRow(HWND hwnd, HTREEITEM parent, const std::wstring& name, const std::wstring& path, SearchKind kind)
{
    const bool isDir = kind == SearchKind::Folder;
    HTREEITEM after = TVI_FIRST;
    for (HTREEITEM c = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)parent); c;
         c = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)c))
    {
        const bool cDir = TreeItemHasChildFlag(hwnd, c);
        if (isDir != cDir ? isDir : NaturalPathCompare(name, TreeItemText(hwnd, c)) < 0) break;
        after = c;
    }
    int icon, iconOpen;
    if (isDir && g_genericFolderIcon >= 0) { icon = g_genericFolderIcon; iconOpen = g_genericFolderIconOpen; }
    else if (kind == SearchKind::Folder || kind == SearchKind::Archive)
    {
        icon = GetIconIndex(path, false, true);
        iconOpen = GetIconIndex(path, true, true);
    }
    else icon = iconOpen = DeepFileIcon(name);
    // 一致したフォルダは子を読まずに ▶ を付ける（開けば中身を読む）。途中のフォルダは結果が入る
    HTREEITEM h = InsertTreeItemWithIcon(hwnd, parent, name, path, isDir, icon, iconOpen, after);
    if (!TreeItemHasChildFlag(hwnd, parent))
    {
        TVITEMW tvi = {};
        tvi.mask = TVIF_CHILDREN;
        tvi.hItem = parent;
        tvi.cChildren = 1;
        SendMessageW(hwnd, TVM_SETITEMW, 0, (LPARAM)&tvi);
    }
    if (g_deepAutoExpanded.insert(parent).second)
        SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)parent); // 子は入れたので、開いても読み直さない
    return h;
}

static void AddDeepHit(HWND hwnd, const DeepHit& hit)
{
    if (!g_deepScopeItem) return;
    const auto parts = SearchRelativeParts(g_deepScope, hit.path);
    HTREEITEM parent = g_deepScopeItem;
    std::wstring cur = g_deepScope;
    for (size_t i = 0; i < parts.size(); i++)
    {
        cur = SearchJoinPath(cur, parts[i]);
        const bool last = i + 1 == parts.size();
        HTREEITEM h = FindChildExact(hwnd, parent, cur);
        if (!h) h = InsertDeepRow(hwnd, parent, parts[i], cur, last ? hit.kind : SearchKind::Folder);
        if (!h) return;
        if (last) SetTreeItemBold(hwnd, h);
        parent = h;
    }
}

// 範囲のフォルダまでの道だけ残す。範囲のフォルダの子は消す（結果を入れ直す）
static void PruneToDeepScope(HWND hwnd, HTREEITEM first, const std::unordered_set<HTREEITEM>& chain)
{
    for (HTREEITEM h = first; h; )
    {
        HTREEITEM next = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)h);
        if (!chain.count(h)) DeleteTreeItem(hwnd, h);
        else if (h == g_deepScopeItem)
        {
            while (HTREEITEM c = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)h))
                DeleteTreeItem(hwnd, c);
            TVITEMW tvi = {};
            tvi.mask = TVIF_CHILDREN;
            tvi.hItem = h;
            tvi.cChildren = 0; // 結果が入るまでは ▶ を出さない（押すと中身を全部読んでしまう）
            SendMessageW(hwnd, TVM_SETITEMW, 0, (LPARAM)&tvi);
            SendMessageW(hwnd, TVM_EXPAND, TVE_COLLAPSE | TVE_COLLAPSERESET, (LPARAM)h);
        }
        else PruneToDeepScope(hwnd, (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)h), chain);
        h = next;
    }
}

// 絞る前の形から作り直して、深い絞り込みの形にする（探し始め・F5 などの作り直し）
static void BuildDeepTree()
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd) return;
    const bool wasRevealing = g_app.isRevealing;
    g_app.isRevealing = true; // 作り直し・選び直しで画像が切り替わらないようにする
    HTREEITEM oldSel = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CARET, 0);
    const std::wstring oldSelPath = oldSel ? GetTreeItemPath(oldSel) : std::wstring(); // 結果の行を選んでいたら、作り直した後も選ぶ

    SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
    InitFolderTree();
    SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
    HTREEITEM root = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0);
    if (root && !g_preFilterShape.expanded.empty())
        RestoreExpandedPaths(hwnd, root, g_preFilterShape.expanded);

    root = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0);
    HTREEITEM scope = root ? FindOpenItem(hwnd, root, g_deepScope, false) : nullptr;
    if (!scope && root) scope = FindOpenItem(hwnd, root, g_deepScope, true);
    if (!scope)
    {
        // 開いていない所なら、たどって開く
        SelectTreePath(g_deepScope);
        g_app.isRevealing = true;
        SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
        HTREEITEM sel = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CARET, 0);
        if (sel && _wcsicmp(GetTreeItemPath(sel).c_str(), g_deepScope.c_str()) == 0) scope = sel;
    }
    g_deepScopeItem = scope;
    g_deepAutoExpanded.clear();
    if (scope)
    {
        std::unordered_set<HTREEITEM> chain;
        for (HTREEITEM h = scope; h; h = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_PARENT, (LPARAM)h))
            chain.insert(h);
        PruneToDeepScope(hwnd, (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0), chain);
        for (const auto& hit : g_deepHits) AddDeepHit(hwnd, hit);
        HTREEITEM sel = scope;
        if (!oldSelPath.empty() && _wcsicmp(oldSelPath.c_str(), g_deepScope.c_str()) != 0)
        {
            HTREEITEM h = scope;
            std::wstring cur = g_deepScope;
            for (const auto& part : SearchRelativeParts(g_deepScope, oldSelPath))
            {
                cur = SearchJoinPath(cur, part);
                if (!(h = FindChildExact(hwnd, h, cur))) break;
            }
            if (h) sel = h;
        }
        SendMessageW(hwnd, TVM_SELECTITEM, TVGN_CARET, (LPARAM)sel);
    }
    SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0);
    if (scope) SendMessageW(hwnd, TVM_ENSUREVISIBLE, 0, (LPARAM)scope);
    InvalidateRect(hwnd, nullptr, TRUE);
    g_app.isRevealing = wasRevealing;
}

// 深い結果をやめる（ツリーは呼び出し側が戻す）。turnOff ならボタンもオフにする
static void ResetDeepSearch(bool turnOff)
{
    DeepSearchStop();
    const bool wasActive = g_deepActive;
    g_deepActive = false;
    g_deepLimit = false;
    g_deepHits.clear();
    g_deepScopeItem = nullptr;
    g_deepAutoExpanded.clear();
    g_deepPendingScope.clear();
    if (turnOff && g_deepOn)
    {
        g_deepOn = false;
        SyncDeepButton();
        ApplyTreeFilterCue();
    }
    if (wasActive) UpdateDeepLabel();
}

bool IsTreeDeepSearch() { return g_deepOn; }

void SetTreeDeepSearch(bool on)
{
    if (g_deepOn == on) return;
    // 欄を空にして、絞り込む前のツリーに戻す（今の絞り込み・深い結果のどちらも）
    SetTreeFilter(L"");
    g_deepOn = on;
    g_deepPendingScope.clear();
    if (g_app.wnd.hwndTreeFilter && GetWindowTextLengthW(g_app.wnd.hwndTreeFilter) > 0)
        SetWindowTextW(g_app.wnd.hwndTreeFilter, L""); // 打ち終わり待ちのタイマーが来ても、空なので何もしない
    SyncDeepButton();
    ApplyTreeFilterCue();
}

void SetTreeDeepScope(const std::wstring& folder)
{
    g_deepPendingScope = folder;
    ApplyTreeFilterCue();
}

void RefreshTreeFilterCue()
{
    if (g_deepOn) ApplyTreeFilterCue();
}

void OnTreeSelectionForDeep()
{
    if (!g_app.isRevealing) g_revealPath.clear(); // 人が別の行を選んだら、選びに行くのをやめる
    if (!g_deepOn) return;
    g_deepPendingScope.clear(); // 右クリックで決めた範囲より、後で選んだ行を優先する
    ApplyTreeFilterCue();
}

void StartTreeDeepSearch(const std::wstring& text)
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd || !g_deepOn || g_treeMode != 0) return;
    const auto terms = SearchTerms(text);
    if (terms.empty()) { SetTreeFilter(L""); return; }
    std::wstring scope = DeepScopeCandidate();
    while (scope.size() > 3 && scope.back() == L'\\') scope.pop_back();
    if (scope.empty()) return;

    DeepSearchStop();
    if (!g_preFilterShapeValid)
    {
        g_preFilterShape = CaptureNormalTree(hwnd);
        g_preFilterShapeValid = true;
    }
    g_treeFilterLower = ToLowerW(text); // 絞り込み中の印（作り直し・モード切り替え・戻し方を今の絞り込みと共有する）
    g_deepPendingScope.clear();
    g_deepActive = true;
    g_deepLimit = false;
    g_deepScope = scope;
    g_deepHits.clear();
    BuildDeepTree();
    DeepSearchStart(g_app.wnd.hwndMain, scope, terms);
    UpdateDeepLabel();
}

void StopTreeDeepSearch()
{
    if (!DeepSearchRunning()) return;
    DeepSearchStop();
    UpdateDeepLabel();
}

void OnTreeDeepResults()
{
    std::vector<DeepHit> hits = DeepSearchTake();
    HWND hwnd = g_app.wnd.hwndTree;
    if (hits.empty() || !hwnd || !g_deepActive || g_treeMode != 0) return;
    const bool wasRevealing = g_app.isRevealing;
    g_app.isRevealing = true;
    SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
    for (auto& h : hits)
    {
        if (g_deepHits.size() >= kDeepMaxHits)
        {
            g_deepLimit = true;
            DeepSearchStop();
            break;
        }
        AddDeepHit(hwnd, h);
        g_deepHits.push_back(std::move(h));
    }
    SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hwnd, nullptr, TRUE);
    g_app.isRevealing = wasRevealing;
    UpdateDeepLabel();
}

void OnTreeDeepDone(LPARAM serial)
{
    if (!DeepSearchFinished(serial)) return;
    OnTreeDeepResults();
    UpdateDeepLabel();
}

void RefreshTree()
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd) return;
    ForgetFilterListing(); // 作り直す指示（F5・改名など）は、ディスクの今の中身で作る

    if (IsShelfTreeMode(g_treeMode))
    {
        // 本棚・★モード: ShowShelfTreeが展開状態を自動保存/復元
        ReloadBookshelfTree();
        return;
    }
    if (IsListTreeMode(g_treeMode)) { g_normalTreeKept = false; return; } // 履歴・★モードはツリー不使用。戻る時に作り直す

    // 通常モード: 展開状態+スクロール位置を保持して再構築
    if (g_deepActive && g_preFilterShapeValid)
        BuildDeepTree(); // 深い絞り込みは、覚えた結果で同じ形に作り直す
    else if (g_preFilterShapeValid && !g_treeFilterLower.empty())
        RebuildNormalTree(hwnd, g_preFilterShape, true);
    else
        RebuildNormalTree(hwnd, CaptureNormalTree(hwnd), false);
    g_app.isRevealing = false;
}

void SetTreeFilter(const std::wstring& text)
{
    const std::wstring lower = ToLowerW(text);
    if (g_deepOn && g_treeMode == 0 && !lower.empty()) return; // 深い絞り込みは Enter で（StartTreeDeepSearch）
    if (lower.empty() && g_deepActive) ResetDeepSearch(false);
    if (lower == g_treeFilterLower) return;
    HWND hwnd = g_app.wnd.hwndTree;

    if (IsShelfTreeMode(g_treeMode))
    {
        g_treeFilterLower = lower;
        ReloadBookshelfTree();
        return;
    }
    if (g_treeMode != 0 || !hwnd)
    {
        g_treeFilterLower = lower;
        return;
    }

    if (lower.empty())
    {
        // 絞り込む前の形に戻し、今開いている場所を選ぶ
        g_treeFilterLower.clear();
        if (g_preFilterShapeValid)
        {
            RebuildNormalTree(hwnd, g_preFilterShape, false); // 絞り込み中に読んだ中身で戻す（ディスクを読まない）
            g_preFilterShapeValid = false;
            g_preFilterShape = {};
            ForgetFilterListing();
            const std::wstring& open = g_app.nav.inArchiveMode && !g_app.nav.currentArchive.empty()
                ? g_app.nav.currentArchive : g_app.nav.currentFolder;
            const bool wasRevealing = g_app.isRevealing;
            SelectTreePath(open);
            g_app.isRevealing = wasRevealing;
        }
        return;
    }

    if (!g_preFilterShapeValid)
    {
        g_preFilterShape = CaptureNormalTree(hwnd);
        g_preFilterShapeValid = true;
    }
    g_treeFilterLower = lower;
    RebuildNormalTree(hwnd, g_preFilterShape, true);
}

bool IsTreeFilterActive() { return !g_treeFilterLower.empty(); }


void ShowNormalTree()
{
    if (g_treeMode == 0) return; // 既に通常モード

    // 本棚モードから離れる前に展開状態を保存
    if (IsShelfTreeMode(g_treeMode))
        SaveBookshelfExpandState();
    if (!ShelfViewIsArchive()) ShelfViewClose(false); // 本棚画面は本棚モードの間だけ（書庫の中身の並びはどのモードでも出す）

    ResetTreeFilterForModeChange();
    const bool kept = IsListTreeMode(g_treeMode) && g_normalTreeKept;
    g_treeMode = 0;
    g_normalTreeKept = false;
    if (kept) return; // 履歴に入る前の通常ツリーが隠れて残っている（開き方もそのまま）
    InitFolderTree();

    // 展開状態を復元
    if (!g_normalExpandedPaths.empty())
    {
        HWND hwnd = g_app.wnd.hwndTree;
        if (hwnd)
        {
            SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
            HTREEITEM hRoot = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0);
            if (hRoot) RestoreExpandedPaths(hwnd, hRoot, g_normalExpandedPaths);
            SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0);
        }
    }
}

int GetTreeMode() { return g_treeMode; }

std::wstring GetTreeItemPath(HTREEITEM hItem)
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd || !hItem) return L"";

    TVITEMW tvi = {};
    tvi.mask = TVIF_PARAM;
    tvi.hItem = hItem;
    SendMessageW(hwnd, TVM_GETITEMW, 0, (LPARAM)&tvi);

    if (tvi.lParam)
        return (const wchar_t*)tvi.lParam;
    return L"";
}

// ノードの子を列挙して、指定パスに一致するものを探す
static HTREEITEM FindChildByPath(HWND hwnd, HTREEITEM hParent, const std::wstring& targetPath)
{
    HTREEITEM hChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)hParent);
    while (hChild)
    {
        std::wstring childPath = GetTreeItemPath(hChild);
        // 末尾の \ を統一して比較
        std::wstring a = targetPath, b = childPath;
        if (!a.empty() && a.back() == L'\\') a.pop_back();
        if (!b.empty() && b.back() == L'\\') b.pop_back();

        if (_wcsicmp(a.c_str(), b.c_str()) == 0)
            return hChild;

        // targetPath が childPath の子パスかチェック
        std::wstring prefix = b + L"\\";
        if (_wcsnicmp(targetPath.c_str(), prefix.c_str(), prefix.size()) == 0)
            return hChild;

        hChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hChild);
    }
    return nullptr;
}

// ツリー全体からパス一致するノードを探して削除
static BOOL RemoveTreeNodeRecursive(HWND hwnd, HTREEITEM hParent, const std::wstring& targetPath)
{
    HTREEITEM hChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)hParent);
    while (hChild)
    {
        std::wstring childPath = GetTreeItemPath(hChild);
        // 本棚モードの ITEM: プレフィックスを除去して比較
        std::wstring comparePath = childPath;
        if (comparePath.size() > 5 && comparePath.substr(0, 5) == L"ITEM:")
            comparePath = comparePath.substr(5);

        // 末尾の \ を統一
        std::wstring a = targetPath, b = comparePath;
        if (!a.empty() && a.back() == L'\\') a.pop_back();
        if (!b.empty() && b.back() == L'\\') b.pop_back();

        if (_wcsicmp(a.c_str(), b.c_str()) == 0)
        {
            SendMessageW(hwnd, TVM_DELETEITEM, 0, (LPARAM)hChild);
            return TRUE;
        }

        // 子ノードも再帰検索
        if (RemoveTreeNodeRecursive(hwnd, hChild, targetPath))
            return TRUE;

        hChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hChild);
    }
    return FALSE;
}

void RemoveTreeItemByPath(const std::wstring& path)
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd || path.empty()) return;

    HTREEITEM hRoot = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0);
    while (hRoot)
    {
        std::wstring rootPath = GetTreeItemPath(hRoot);
        // ルート自身もチェック
        std::wstring a = path, b = rootPath;
        if (!a.empty() && a.back() == L'\\') a.pop_back();
        if (!b.empty() && b.back() == L'\\') b.pop_back();
        if (_wcsicmp(a.c_str(), b.c_str()) == 0)
        {
            SendMessageW(hwnd, TVM_DELETEITEM, 0, (LPARAM)hRoot);
            return;
        }

        if (RemoveTreeNodeRecursive(hwnd, hRoot, path))
            return;

        hRoot = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hRoot);
    }
}

// 行を開いて子を出す（▶ の知らせは、一度開いた行では来ないので、先に子を入れる）
static void OpenRowHere(HWND hwnd, HTREEITEM h)
{
    ExpandTreeNode(h);
    SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)h);
}

// 外の書庫の行から、書庫の中の場所 target の行まで開いてたどる。行の無い所（飛ばしたフォルダなど）なら、その手前まで
static HTREEITEM DescendArchiveRows(HWND hwnd, HTREEITEM h, const std::wstring& target)
{
    for (int depth = 0; depth < 50 && IsInsideArchiveRow(target, RealTreePath(h)) && ArchiveRowsOf(RealTreePath(h)); depth++)
    {
        OpenRowHere(hwnd, h);
        HTREEITEM c = FirstTreeChild(hwnd, h);
        for (; c; c = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)c))
        {
            const std::wstring p = RealTreePath(c);
            if (_wcsicmp(p.c_str(), target.c_str()) == 0) return c;
            if (IsInsideArchiveRow(target, p)) break;
        }
        if (!c) break;
        h = c;
    }
    return h;
}

void TreeSetArchiveRows(const std::wstring& archivePath, const ArchiveTreeRows& rows)
{
    const std::wstring arc = ToLowerW(archivePath);
    std::unordered_map<std::wstring, std::vector<TreeSortItem>> now;
    for (auto& [dir, children] : rows)
    {
        auto& list = now[dir.empty() ? arc : arc + kArchiveSep + dir];
        for (auto& c : children) list.push_back({ c.name, archivePath + kArchiveSep + c.path, c.isDir, {}, 0 });
    }

    // 前に覚えた、この書庫の行（中の書庫の分は、その書庫を開いた時の物なので触らない）
    std::unordered_map<std::wstring, std::vector<TreeSortItem>> old;
    for (auto it = g_archiveRows.begin(); it != g_archiveRows.end();)
    {
        const bool mine = it->first == arc || (it->first.back() == L'\\' && ArchiveOfPlace(it->first) == arc);
        if (mine) { old.insert(*it); it = g_archiveRows.erase(it); }
        else ++it;
    }
    const bool same = old.size() == now.size() && std::all_of(now.begin(), now.end(), [&](auto& n) {
        const auto o = old.find(n.first);
        return o != old.end() && std::equal(n.second.begin(), n.second.end(), o->second.begin(), o->second.end(),
            [](const TreeSortItem& a, const TreeSortItem& b) { return a.path == b.path; });
    });
    for (auto& n : now) g_archiveRows.insert(std::move(n));

    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd || same) return; // 出ている行は、入れた時に ▶ が付いている

    // 出ている行（お気に入り・ドライブの下・棚など、同じ書庫が何か所かにあることがある）
    std::vector<HTREEITEM> found, stack = { (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0) };
    while (!stack.empty())
    {
        HTREEITEM h = stack.back();
        stack.pop_back();
        for (; h; h = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)h))
        {
            if (ToLowerW(RealTreePath(h)) == arc) found.push_back(h);
            else if (HTREEITEM c = FirstTreeChild(hwnd, h)) stack.push_back(c);
        }
    }
    const bool wasRevealing = g_app.isRevealing;
    g_app.isRevealing = true; // 中の行を消して選択が動いても、開き直さない
    for (HTREEITEM h : found)
    {
        if (FirstTreeChild(hwnd, h)) SendMessageW(hwnd, TVM_EXPAND, TVE_COLLAPSE | TVE_COLLAPSERESET, (LPARAM)h);
        TVITEMW tvi = {};
        tvi.mask = TVIF_CHILDREN;
        tvi.hItem = h;
        tvi.cChildren = ArchiveRowsOf(archivePath) ? 1 : 0;
        SendMessageW(hwnd, TVM_SETITEMW, 0, (LPARAM)&tvi);
    }
    g_app.isRevealing = wasRevealing;
}

void TreeOpenArchiveRow(const std::wstring& place)
{
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd || IsListTreeMode(g_treeMode) || !ArchiveRowsOf(place)) return;
    HTREEITEM sel = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CARET, 0);
    if (sel && _wcsicmp(RealTreePath(sel).c_str(), place.c_str()) == 0) OpenRowHere(hwnd, sel);
}

std::wstring TreeOuterOfOpenPlace(HTREEITEM hItem)
{
    const std::wstring path = RealTreePath(hItem);
    return g_app.nav.inArchiveMode && ArchiveRowsOf(path) && IsInsideArchiveRow(g_app.nav.currentArchive, path) ? path : std::wstring();
}

void SelectTreePath(const std::wstring& target)
{
    const std::wstring path = OuterArchivePath(target); // まず外の書庫の行を探し、その下は DescendArchiveRows でたどる
    HWND hwnd = g_app.wnd.hwndTree;
    if (!hwnd || path.empty()) return;
    // 書庫の中の行を押して開いた時。同じ書庫が別の棚やお気に入りにもあると、そちらへ選択が移ってしまうので、そのままにする
    if (path.size() != target.size())
        if (HTREEITEM sel = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CARET, 0);
            sel && _wcsicmp(RealTreePath(sel).c_str(), target.c_str()) == 0) return;
    g_revealPath.clear();

    g_app.isRevealing = true;

    if (g_treeMode == 3)
    {
        SelectOpenStarNode();
        g_app.isRevealing = false;
        return;
    }

    // 本棚モード: "ITEM:パス" タグでノードを直接検索
    if (g_treeMode == 1)
    {
        std::wstring targetTag = L"ITEM:" + path;
        std::wstring tp = path;
        if (!tp.empty() && tp.back() == L'\\') tp.pop_back();

        HTREEITEM hBestMatch = nullptr;

        // ルート→カテゴリ→アイテムの3階層を走査（全ノード探索）
        HTREEITEM hRoot = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0);
        if (hRoot)
        {
            HTREEITEM hCat = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)hRoot);
            while (hCat)
            {
                HTREEITEM hItem = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)hCat);
                while (hItem)
                {
                    std::wstring tag = GetTreeItemPath(hItem);

                    // 完全一致
                    if (_wcsicmp(tag.c_str(), targetTag.c_str()) == 0)
                    {
                        hBestMatch = hItem;
                        goto bookshelf_found;
                    }

                    // ITEM:タグまたは実パス（展開後に書き換え済み）が開いたパスの親か
                    {
                        std::wstring itemPath = tag;
                        if (itemPath.size() > 5 && itemPath.substr(0, 5) == L"ITEM:")
                            itemPath = itemPath.substr(5);
                        if (!itemPath.empty() && itemPath.back() == L'\\') itemPath.pop_back();
                        std::wstring prefix = itemPath + L"\\";
                        if (_wcsnicmp(tp.c_str(), prefix.c_str(), prefix.size()) == 0)
                            hBestMatch = hItem;
                    }

                    hItem = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hItem);
                }
                hCat = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hCat);
            }
        }

bookshelf_found:
        if (hBestMatch)
        {
            // 親カテゴリを展開
            HTREEITEM hParent = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_PARENT, (LPARAM)hBestMatch);
            if (hParent)
            {
                SyncTreeExpandScope sync; // この後すぐ子を辿るので、その場で読む
                SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)hParent);
            }

            // ITEM:フォルダから展開して深く辿る
            SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
            for (int depth = 0; depth < 50; depth++)
            {
                std::wstring np = GetTreeItemPath(hBestMatch);
                if (np.size() > 5 && np.substr(0, 5) == L"ITEM:") np = np.substr(5);
                if (!np.empty() && np.back() == L'\\') np.pop_back();
                if (_wcsicmp(np.c_str(), tp.c_str()) == 0) break;

                // 直接ExpandTreeNodeを呼んで子ノードを確実に追加
                // （WM_SETREDRAW=FALSE中はTVN_ITEMEXPANDINGが抑制される場合がある）
                ExpandTreeNode(hBestMatch);
                SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)hBestMatch);
                HTREEITEM hChild = FindChildByPath(hwnd, hBestMatch, path);
                if (!hChild) break;
                hBestMatch = hChild;
            }
            hBestMatch = DescendArchiveRows(hwnd, hBestMatch, target);
            SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0);

            SendMessageW(hwnd, TVM_SELECTITEM, TVGN_CARET, (LPARAM)hBestMatch);
            SendMessageW(hwnd, TVM_ENSUREVISIBLE, 0, (LPARAM)hBestMatch);
        }
        g_app.isRevealing = false;
        return;
    }

    // 通常モード: お気に入り配下を優先検索、次にルートノード
    std::wstring tp = path;
    if (!tp.empty() && tp.back() == L'\\') tp.pop_back();

    HTREEITEM hBest = nullptr;

    // お気に入り配下を先に検索（より深いマッチを優先）
    if (g_hFavoritesRoot)
    {
        HTREEITEM hFavChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)g_hFavoritesRoot);
        while (hFavChild)
        {
            std::wstring np = GetTreeItemPath(hFavChild);
            if (!np.empty() && np.back() == L'\\') np.pop_back();

            if (_wcsicmp(np.c_str(), tp.c_str()) == 0)
            { hBest = hFavChild; break; }

            if (!np.empty())
            {
                std::wstring prefix = np + L"\\";
                if (_wcsnicmp(path.c_str(), prefix.c_str(), prefix.size()) == 0)
                { hBest = hFavChild; break; }
            }
            hFavChild = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hFavChild);
        }
    }

    // お気に入りでマッチしなければルートノードを検索
    if (!hBest)
    {
        HTREEITEM hCurrent = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_ROOT, 0);
        while (hCurrent)
        {
            std::wstring nodePath = GetTreeItemPath(hCurrent);
            std::wstring np = nodePath;
            if (!np.empty() && np.back() == L'\\') np.pop_back();

            if (_wcsicmp(np.c_str(), tp.c_str()) == 0)
            { hBest = hCurrent; break; }

            if (!np.empty())
            {
                std::wstring prefix = np + L"\\";
                if (_wcsnicmp(path.c_str(), prefix.c_str(), prefix.size()) == 0)
                { hBest = hCurrent; break; }
            }
            hCurrent = (HTREEITEM)SendMessageW(hwnd, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)hCurrent);
        }
    }

    if (!hBest)
    {
        if (IsUncPath(path)) RevealNetworkPath(path);
        g_app.isRevealing = false;
        return;
    }

    // 展開中は描画停止（白ちらつき防止）
    SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);

    // 子をたどって展開していく
    for (int depth = 0; depth < 50; depth++) // 深さ制限
    {
        std::wstring nodePath = GetTreeItemPath(hBest);
        std::wstring np = nodePath;
        if (!np.empty() && np.back() == L'\\') np.pop_back();

        if (_wcsicmp(np.c_str(), tp.c_str()) == 0)
            break; // 完全一致、終了

        // 展開してから子を探す
        ExpandTreeNode(hBest);
        SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND, (LPARAM)hBest);

        HTREEITEM hChild = FindChildByPath(hwnd, hBest, path);
        if (!hChild) break;

        hBest = hChild;
    }
    hBest = DescendArchiveRows(hwnd, hBest, target);

    // 描画再開してから選択（選択状態を正しく描画するため）
    SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0);

    // 選択
    SendMessageW(hwnd, TVM_SELECTITEM, TVGN_CARET, (LPARAM)hBest);
    SendMessageW(hwnd, TVM_ENSUREVISIBLE, 0, (LPARAM)hBest);
    InvalidateRect(hwnd, nullptr, TRUE);

    g_app.isRevealing = false;
}
