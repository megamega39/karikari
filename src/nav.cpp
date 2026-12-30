#include "nav.h"
#include "detach.h"
#include "natural_sort.h"
#include "task_pool.h"
#include "navbar.h"
#include "toolbar_custom.h"
#include "nav_utils.h"
#include "file_utils.h"
#include "filelist.h"
#include "utils.h"
#include "settings.h"
#include "fswatcher.h"
#include <unordered_set>
#include <atomic>
#include <sstream>
#include "viewer.h"
#include "upscale.h"
#include "addressbar.h"
#include "statusbar.h"
#include "archive.h"
#include "archive_utils.h"
#include "decoder.h"
#include "cache.h"
#include "stream_cache.h"
#include "history.h"
#include "prefetch.h"
#include "tree.h"
#include "media.h"
#include "window.h"
#include "viewer_toolbar.h"
#include "i18n.h"
#include "shelfview.h"
#include "rating.h"
#include "path_info.h"
#include "network.h"
#include "slideshow.h"
#include <shlwapi.h>
#include <memory>

static std::atomic<int> g_archiveLoadGeneration{0};
// NavigateTo に入るたびに進める。下見の途中で別の場所へ行ったら、古い下見の結果は捨てる
static std::atomic<int> g_navGeneration{0};

// media.cpp で定義: 一時メディアファイルパス（MediaStop時に削除）
extern std::wstring g_tempMediaFile;

// スクロール速度判定用
static ULONGLONG g_lastGoToTime = 0;
std::atomic<int> g_scrollSpeed{0}; // 0=通常, 1=高速 (prefetch.cppから参照)

// ナビゲーション設定キャッシュ（ファイルスコープ）
static bool g_navWrap = true;
static bool g_navWrapLoaded = false;
static bool g_navSettingsChanged = false;

// 書庫の中のある場所の一覧（その場で開く時も、裏で開く時も同じ）
struct ArchiveListing { std::wstring place; bool folders = false; std::vector<FileItem> items; };

static bool HasInnerArchive(const std::vector<ArchiveEntryRef>& entries)
{
    return std::any_of(entries.begin(), entries.end(), [](const ArchiveEntryRef& e) {
        return IsArchiveFile(e.path) && !IsMacResourceEntry(e.path); });
}

// ツリーで書庫の下に出す行。EPUB の中は本の部品なので出さない
static ArchiveTreeRows TreeRowsOf(const std::wstring& archivePath, const std::vector<ArchiveEntryRef>& entries)
{
    if (IsEpubFileCheck(archivePath)) return {};
    std::vector<std::wstring> paths;
    paths.reserve(entries.size());
    for (auto& e : entries) paths.push_back(e.path);
    return BuildArchiveTreeRows(paths, IsViewableFile);
}

// 書庫の中のパスを一覧の形にする。画像と動画だけの書庫は、全ページをつなげて並べる。
// 中に書庫がある書庫は、place（書庫か、中のフォルダ）の直下のフォルダ・書庫・画像・動画を並べる。
// resumePath がこの書庫のページなら、そのページのあるフォルダを見せる
static ArchiveListing ListArchivePlace(const std::wstring& place, const std::vector<ArchiveEntryRef>& entries,
                                       const std::wstring& resumePath)
{
    ArchiveListing out;
    out.place = place;
    const std::wstring archivePath = ArchiveOfPlace(place);

    FILETIME archiveTime = {}; // 書庫ファイル自体の更新日時
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (GetFileAttributesExW(OuterArchivePath(archivePath).c_str(), GetFileExInfoStandard, &fad))
        archiveTime = fad.ftLastWriteTime;

    auto add = [&](const std::wstring& name, const std::wstring& entry, bool isDir, ULONGLONG size) {
        FileItem item;
        item.name = name;
        item.fullPath = archivePath + kArchiveSep + entry;
        item.isDirectory = isDir;
        item.fileSize = isDir ? 0 : size;
        item.lastWriteTime = archiveTime;
        out.items.push_back(std::move(item));
    };

    out.folders = archivePath != place || HasInnerArchive(entries);
    if (out.folders)
    {
        std::wstring arc, entry;
        if (archivePath == place && !resumePath.empty() && !IsInnerArchivePlace(resumePath)
            && SplitArchivePath(resumePath, arc, entry) && _wcsicmp(arc.c_str(), archivePath.c_str()) == 0)
            out.place = ArchiveParentPlace(resumePath);
        const std::wstring dir = out.place == archivePath ? L"" : out.place.substr(archivePath.size() + 1);
        std::vector<std::wstring> paths;
        paths.reserve(entries.size());
        for (auto& e : entries) paths.push_back(e.path);
        for (auto& c : ListArchiveFolder(paths, dir, IsViewableFile))
            add(c.name, c.path, c.isDir, entries[c.index].size);
    }
    else
    {
        std::unordered_set<std::wstring> seenNames; // 大文字小文字だけが違う重複を除く
        out.items.reserve(entries.size());
        for (auto& e : entries)
        {
            if (!IsImageFile(e.path) && !IsMediaFile(e.path)) continue;
            if (seenNames.insert(ToLowerW(e.path)).second) add(e.path, e.path, false, e.size);
        }
    }
    if (IsEpubFileCheck(archivePath)) return out; // EPUB は渡された順（中に書かれたページの順）のまま
    std::sort(out.items.begin(), out.items.end(), [](const FileItem& a, const FileItem& b) {
        if (a.isDirectory != b.isDirectory) return a.isDirectory;
        return NaturalPathCompare(a.name, b.name) < 0;
    });
    return out;
}

// 書庫（ディスクにあるもの）をその場で開いて、中のページを一覧に出す。
// 中に書庫がある書庫なら何もせずに false（フォルダの形で見せるので、裏で開く方に任せる）
static bool LoadArchiveToList(const std::wstring& archivePath)
{
    std::vector<ArchiveEntryRef> entryRefs;
    const bool opened = OpenArchiveAndGetEntries(archivePath, entryRefs);
    if (opened && HasInnerArchive(entryRefs)) return false;

    const bool newPlace = !g_app.nav.inArchiveMode || _wcsicmp(g_app.nav.currentArchive.c_str(), archivePath.c_str()) != 0;
    g_app.nav.inArchiveMode = opened;
    g_app.nav.archiveFolders = false;
    g_app.nav.listIsFolder = false;
    g_app.nav.currentArchive = archivePath;
    if (newPlace || !opened) ClearShownFile();
    if (!opened)
    {
        UpdateStatusBar(archivePath, 0, 0, I18nGet(L"status.cantopen").c_str());
        SetListItems({}, true);
        PopulateListView();
        return true;
    }
    TreeSetArchiveRows(archivePath, TreeRowsOf(archivePath, entryRefs));
    ArchiveListing listing = ListArchivePlace(archivePath, entryRefs, L"");
    UpdateList([&] { SetListItems(std::move(listing.items), newPlace); });
    return true;
}

// 書庫内画像を1枚デコードしてビットマップに格納
static bool LoadArchiveBitmap(const std::wstring& archivePath, const std::wstring& entryPath,
                              ComPtr<ID2D1Bitmap>& outBmp)
{
    std::wstring cacheKey = archivePath + kArchiveSep + entryPath;
    auto cached = CacheGet(cacheKey);
    if (cached) { outBmp = cached; return true; }

    // ストリームキャッシュ確認（展開済みバイトデータ、ゼロコピー）
    auto cachedStream = StreamCacheGet(cacheKey);
    if (!cachedStream)
    {
        std::vector<BYTE> buffer;
        if (!ExtractToMemory(archivePath, entryPath, buffer)) return false;
        StreamCachePut(cacheKey, std::move(buffer));
        cachedStream = StreamCacheGet(cacheKey);
    }
    if (!cachedStream || !g_app.viewer.deviceContext) return false;

    if (FAILED(DecodeImageFromMemory(cachedStream->data(), cachedStream->size(),
                                     g_app.viewer.deviceContext.Get(),
                                     outBmp.GetAddressOf())))
        return false;

    CachePut(cacheKey, outBmp);
    return true;
}

// 書庫内画像をメモリ展開して表示
static void ShowArchiveImage(const std::wstring& archivePath, const std::wstring& entryPath)
{
    if (!g_app.viewer.deviceContext) return;

    std::wstring cacheKey = archivePath + kArchiveSep + entryPath;

    ExitMediaMode();
    g_app.viewer.bitmap.Reset();
    g_app.viewer.bitmap2.Reset();
    g_app.viewer.isSpreadActive = false;

    // キャッシュチェック
    auto cached = CacheGet(cacheKey);
    if (cached)
    {
        g_app.viewer.bitmap = cached;
    }
    else
    {
        // ストリームキャッシュ確認（展開済みバイトデータ、ゼロコピー）
        auto cachedStream = StreamCacheGet(cacheKey);
        if (!cachedStream)
        {
            std::vector<BYTE> buffer;
            if (!ExtractToMemory(archivePath, entryPath, buffer)) return;
            StreamCachePut(cacheKey, std::move(buffer));
            cachedStream = StreamCacheGet(cacheKey);
        }
        if (!cachedStream) return;

        if (FAILED(DecodeImageFromMemory(cachedStream->data(), cachedStream->size(),
                                         g_app.viewer.deviceContext.Get(),
                                         g_app.viewer.bitmap.GetAddressOf())))
            return;

        CachePut(cacheKey, g_app.viewer.bitmap);
    }

    if (g_app.viewer.bitmap)
    {
        ViewerSetBitmap(g_app.viewer.bitmap, cacheKey);
    }
}

std::wstring NavCurrentPlace()
{
    if (ShelfViewIsOpen() && !ShelfViewIsArchive()) return ShelfViewPlace(); // 書庫の中身の並びは書庫として記録する
    if (g_app.nav.inArchiveMode && !g_app.nav.currentArchive.empty()) return g_app.nav.currentArchive;
    return L"";
}

void NavRecordPlace(const std::wstring& to)
{
    const std::wstring from = NavCurrentPlace();
    if (from.empty() || _wcsicmp(from.c_str(), to.c_str()) == 0) return;
    g_app.nav.historyBack.push_back(from);
    g_app.nav.historyForward.clear();
    NavUpdateButtons();
}

std::wstring NavHerePlace()
{
    if (ShelfViewIsFolder()) return L"VIEW:" + ShelfViewListPath();
    // 書庫を一覧から開く時は、見ているページを記録する（進むで一覧からそのページへ戻れるように）
    if (g_app.nav.inArchiveMode && !ShelfViewIsOpen() && !g_app.nav.shownFile.empty()
        && (GetCachedSettings().archiveOpenList || g_app.nav.archiveFolders))
        return g_app.nav.shownFile;
    if (std::wstring here = NavCurrentPlace(); !here.empty()) return here;
    if (GetTreeMode() == 0 && !g_app.nav.inArchiveMode && !g_app.nav.currentFolder.empty() && !g_app.nav.shownFile.empty())
        return g_app.nav.shownFile;
    return L"";
}

static bool IsFolderViewPlace(const std::wstring& place) { return place.compare(0, 5, L"VIEW:") == 0; }

bool NavPlaceGone(const std::wstring& place)
{
    if (IsShelfPlace(place)) return !ShelfPlaceExists(place);
    if (IsFolderViewPlace(place)) return GetFileAttributesW(OuterArchivePath(place.substr(5)).c_str()) == INVALID_FILE_ATTRIBUTES;
    return false;
}

std::wstring NavPlaceName(const std::wstring& place)
{
    if (IsShelfPlace(place)) return ShelfPlaceName(place);
    if (IsStarsPlace(place)) return StarsScreenName(StarsPlaceRating(place));
    if (IsHistoryPlace(place)) return I18nGet(L"ui.history");
    if (IsFolderViewPlace(place)) return NavPlaceName(place.substr(5));
    if (IsInnerArchivePlace(place)) return ArchivePlaceName(place);
    auto pos = place.find_last_of(L'\\');
    return pos != std::wstring::npos ? place.substr(pos + 1) : place;
}

// 消えた棚の記録を捨てる（戻る・進むで行けないので）
static void PruneShelfPlaces()
{
    auto prune = [](std::vector<std::wstring>& v) {
        v.erase(std::remove_if(v.begin(), v.end(), [](const std::wstring& p) {
            return NavPlaceGone(p);
        }), v.end());
    };
    prune(g_app.nav.historyBack);
    prune(g_app.nav.historyForward);
}

// 本棚画面の場所へ行く。本棚モードでなければ切り替える
void EnterBookshelfMode()
{
    if (GetTreeMode() != 1)
    {
        if (GetTreeMode() == 0) SaveNormalTreeState();
        UpdateSortButtonLabels();
        const bool was = g_app.isRevealing;
        g_app.isRevealing = true;
        ShowBookshelfTree();
        g_app.isRevealing = was;
        NavBarCheck(IDM_NAV_BOOKSHELF, true);
        NavBarCheck(IDM_NAV_HISTORY, false);
        NavBarCheck(IDM_NAV_STARS, false);
        LayoutChildren(g_app.wnd.hwndMain); // ツリーの見出し（本棚・全削除）を出す
    }
}

extern std::wstring g_historyFilterText; // window.cpp

// ★モードにする（★画面は出さない）。もう★モードなら何もしない
void EnterStarsMode()
{
    if (GetTreeMode() == 3) return;
    if (GetTreeMode() == 0) SaveNormalTreeState();
    UpdateSortButtonLabels();
    const bool was = g_app.isRevealing;
    g_app.isRevealing = true;
    ShowStarsTree();
    g_app.isRevealing = was;
    NavBarCheck(IDM_NAV_BOOKSHELF, false);
    NavBarCheck(IDM_NAV_HISTORY, false);
    NavBarCheck(IDM_NAV_STARS, true);
    LayoutChildren(g_app.wnd.hwndMain);
}

void EnterHistoryMode()
{
    if (GetTreeMode() == 2) return;
    if (GetTreeMode() == 0) SaveNormalTreeState();
    ShowHistoryTree();
    if (g_app.wnd.hwndHistoryFilter)
        SetWindowTextW(g_app.wnd.hwndHistoryFilter, g_historyFilterText.c_str());
    BuildHistoryList();
    LayoutChildren(g_app.wnd.hwndMain);
}

static void OpenShelfPlace(const std::wstring& place, bool updateHistory)
{
    if (!ShelfPlaceExists(place)) return;
    EnterBookshelfMode();
    const std::wstring id = place.substr(6);
    SelectBookshelfNode(id.empty() ? L"BOOKSHELF_ROOT" : L"CAT:" + id);
    ShowShelfLevel(id, updateHistory);
}

// 書庫を裏で開いて中身の一覧を作り、WM_ARCHIVE_LOADED で知らせる（開く時と F5 で使う）。結果は受けた側が持つ
static void SubmitArchiveLoad(ArchiveLoadResult* resultPtr)
{
    resultPtr->navGeneration = g_navGeneration.load();
    const bool submitted = TaskSubmit([](void* ctx) {
        // ワーカースレッドでCOM初期化（7z.dll使用のため必須）
        struct ComGuard { bool ok; ComGuard() : ok(SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {} ~ComGuard() { if (ok) CoUninitialize(); } } comGuard;

        std::unique_ptr<ArchiveLoadResult> result(static_cast<ArchiveLoadResult*>(ctx));

        // 世代チェック
        if (result->generation != g_archiveLoadGeneration.load()) {
            return;
        }

        // 書庫を開く（重い処理。中の書庫なら取り出しも）。別の場所へ移ったらやめる
        const int generation = result->generation;
        const std::wstring place = result->archivePath;
        const int navGeneration = IsInnerArchivePlace(place) ? result->navGeneration : -1;
        const auto cancelled = [generation, navGeneration] {
            return generation != g_archiveLoadGeneration.load() || (navGeneration >= 0 && navGeneration != g_navGeneration.load()); };
        std::vector<ArchiveEntryRef> entryRefs;
        result->place = place;
        result->opened = OpenArchiveAndGetEntries(ArchiveOfPlace(place), entryRefs, cancelled, &result->error);
        if (cancelled()) return;
        if (!result->opened) {
            if (GetFileAttributesW(OuterArchivePath(place).c_str()) == INVALID_FILE_ATTRIBUTES)
                result->error = ArchiveOpenError::NotFound;
            // 失敗でもUIに通知
            auto* raw = result.release();
            if (!PostMessageW(g_app.wnd.hwndMain, WM_ARCHIVE_LOADED, (WPARAM)raw->generation, (LPARAM)raw))
                delete raw;
            return;
        }

        ArchiveListing listing = ListArchivePlace(place, entryRefs, result->opts.resumePath);
        result->place = listing.place;
        result->folders = listing.folders;
        result->fileItems = std::move(listing.items);
        result->treeRows = TreeRowsOf(ArchiveOfPlace(place), entryRefs);

        // 中の書庫なら、↑↓で移る先（同じフォルダにある中の書庫）も調べておく
        if (IsInnerArchivePlace(place) && ArchiveOfPlace(place) == place)
        {
            const std::wstring parent = ArchiveParentPlace(place);
            std::vector<ArchiveEntryRef> around;
            if (OpenArchiveAndGetEntries(ArchiveOfPlace(parent), around, cancelled))
                for (auto& item : ListArchivePlace(parent, around, L"").items)
                    if (!item.isDirectory && IsArchiveFile(item.name)) result->siblings.push_back(std::move(item));
            if (cancelled()) return;
        }

        for (int i = 0; i < (int)result->fileItems.size(); i++) {
            auto& item = result->fileItems[i];
            std::wstring key = ToLowerW(item.fullPath);
            result->fileItemIndex[key] = i;
            if (item.isDirectory || (!IsImageFile(item.name) && !IsMediaFile(item.name))) continue;
            result->viewableFileIndex[key] = (int)result->viewableFiles.size();
            result->viewableFiles.push_back(item.fullPath);
        }

        // 最初に表示するページ（再開位置、なければ表紙）
        const int total = (int)result->viewableFiles.size();
        result->startIndex = (std::max)(0, ResolveResumeIndex(result->viewableFileIndex, total,
            ToLowerW(result->opts.resumePath), result->opts.resumeIndex));

        // 見開き判定用に、表示するページから2枚の画像サイズをワーカースレッドで先行取得
        // （UIスレッドをブロックしない）
        // 1枚表示なら見開きの判定は要らないので、ページを取り出してまで調べない
        // F5 の読み直し（reload）は表示中のページを保つので要らない
        if (!result->reload && total >= 1 && g_app.viewer.viewMode != 1 && result->generation == g_archiveLoadGeneration.load())
        {
            std::vector<std::wstring> first2;
            for (int i = result->startIndex; i < total && i < result->startIndex + 2; i++)
                first2.push_back(result->viewableFiles[i]);
            PreloadImageSizes(first2);
        }

        auto* raw = result.release();
        if (!PostMessageW(g_app.wnd.hwndMain, WM_ARCHIVE_LOADED, (WPARAM)raw->generation, (LPARAM)raw))
            delete raw;
    }, resultPtr);

    if (!submitted) delete resultPtr;
}

void ReloadArchiveAsync()
{
    if (!g_app.nav.inArchiveMode || g_app.nav.currentArchive.empty()) return;
    UpdateStatusBar(g_app.nav.currentArchive, 0, 0, I18nGet(L"status.loading").c_str());
    auto* r = new ArchiveLoadResult{ ++g_archiveLoadGeneration, g_app.nav.currentArchive };
    r->opts.updateHistory = false;
    r->reload = true;
    SubmitArchiveLoad(r);
}

// 下見（種類の確認と中身の読み取り）を裏で行う時の結果
struct NavProbeResult {
    int generation = 0;
    std::wstring path;
    NavigateOptions opts;
    std::wstring from;
    DWORD attr = INVALID_FILE_ATTRIBUTES;
    DWORD netError = 0;             // NAS などに届かなかった・入れなかった理由
    bool listed = false;            // items を読んだか（フォルダならその中身、画像・動画なら親フォルダの中身）
    std::vector<FileItem> items;
};

static void NavigateResolved(const std::wstring& path, const NavigateOptions& opts, const std::wstring& from,
                             DWORD attr, std::vector<FileItem>* listed);

// 見つからない書庫・動画・画像を開こうとした時。前の画像を消し、右の画面で知らせる。
// それ以外（無いフォルダなど）では何もせずに false
static bool ShowMissingFile(const std::wstring& path, const NavigateOptions& opts, const std::wstring& from)
{
    if (!IsArchiveFile(path) && !IsImageFile(path) && !IsMediaFile(path)) return false;
    if (ShelfViewIsOpen())
    {
        // 待つ間に並び（本棚・履歴・★）が出された。画面はそのまま
        UpdateStatusBar(path, 0, 0, I18nGet(L"status.notfound").c_str());
        return true;
    }

    ExitMediaMode();
    PrefetchCancel();
    ++g_archiveLoadGeneration; // 読み込み中の書庫があれば捨てる
    if (opts.updateHistory && !from.empty())
    {
        g_app.nav.historyBack.push_back(from);
        g_app.nav.historyForward.clear();
        NavUpdateButtons();
    }

    // 開いていた書庫は閉じる。フォルダや棚の一覧なら残す
    const bool wasArchive = g_app.nav.inArchiveMode;
    g_app.nav.inArchiveMode = false;
    g_app.nav.archiveFolders = false;
    g_app.nav.currentArchive.clear();
    ClearShownFile();
    if (wasArchive)
    {
        SetListItems({}, true);
        PopulateListView();
    }
    UpdateAddressBar(path);
    SetMainTitle(path);
    ViewerShowMissing(path);
    return true;
}

// 裏で開いた物（書庫・HDD 上の画像）が届いた時、その間に★画面か本棚の棚の一覧が出ていれば
// （起動時の復元や、読み込み中にボタンを押した時）、表示（GoToFile が並びを閉じる）の後に出し直す。開いた物は裏に残す。
// その場で開く時や、並びから本を開いた時は、NavigateTo が先に並びを閉じているので何もしない。
// 棚の中（SHELF:棚）は、出す時に開いている本を外すので、届いた結果は別の書庫として捨てられる（ここでは扱わない）
struct KeepShelfScreen
{
    const std::wstring place = []() -> std::wstring {
        if (!ShelfViewIsOpen()) return L"";
        std::wstring p = ShelfViewPlace();
        return (IsStarsPlace(p) || IsHistoryPlace(p) || p == L"SHELF:") ? p : L"";
    }();
    ~KeepShelfScreen()
    {
        if (place.empty() || ShelfViewPlace() == place) return; // 書庫のサムネイル一覧に替わった時も戻す
        if (GetTreeMode() != (IsStarsPlace(place) ? 3 : IsHistoryPlace(place) ? 2 : 1)) return;
        NavigateOptions opts;
        opts.updateHistory = false;
        NavigateTo(place, opts);
    }
};

static void StartNavProbe(int gen, const std::wstring& path, const NavigateOptions& opts, const std::wstring& from)
{
    // 待つ間は今の表示のまま。無かった時に今まで通り何も変わらないように
    UpdateStatusBar(path, 0, 0, I18nGet(L"status.loading").c_str());
    auto* probe = new NavProbeResult{ gen, path, opts, from };
    const bool submitted = TaskSubmit([](void* ctx) {
        std::unique_ptr<NavProbeResult> r(static_cast<NavProbeResult*>(ctx));
        if (r->generation != g_navGeneration.load()) return;
        if (IsServerPath(r->path))
        {
            // \\名前 は、共有フォルダの一覧をフォルダの中身として見せる
            r->netError = NetworkReach(r->path, r->opts.askPassword);
            if (r->netError == ERROR_SUCCESS) r->attr = FILE_ATTRIBUTE_DIRECTORY;
        }
        else
        {
            r->attr = GetFileAttributesW(r->path.c_str()); // 止まった HDD はここで回り出すのを待つ
            if (r->attr == INVALID_FILE_ATTRIBUTES && IsUncPath(r->path))
            {
                r->netError = NetworkReach(r->path, r->opts.askPassword); // 要ればパスワードを聞く
                if (r->netError == ERROR_SUCCESS) r->attr = GetFileAttributesW(r->path.c_str());
            }
        }
        if (r->attr != INVALID_FILE_ATTRIBUTES)
        {
            // 読めなくても空の一覧として使う（LoadFolder と同じ扱い）
            if (r->attr & FILE_ATTRIBUTE_DIRECTORY)
            {
                ListFolderItems(r->path, r->items);
                r->listed = true;
            }
            else if ((IsImageFile(r->path) || IsMediaFile(r->path)) && r->generation == g_navGeneration.load())
            {
                ListFolderItems(ParentPath(r->path), r->items);
                r->listed = true;
            }
        }
        if (r->generation != g_navGeneration.load()) return;
        auto* raw = r.release();
        if (!PostMessageW(g_app.wnd.hwndMain, WM_NAV_PROBED, 0, (LPARAM)raw)) delete raw;
    }, probe);
    if (!submitted)
    {
        delete probe;
        NavigateResolved(path, opts, from, GetFileAttributesW(path.c_str()), nullptr); // 裏に回せなければ、その場で
    }
}

void OnNavProbed(LPARAM lParam)
{
    std::unique_ptr<NavProbeResult> r(reinterpret_cast<NavProbeResult*>(lParam));
    if (!r || r->generation != g_navGeneration.load()) return; // 待つ間に別の場所へ行った
    if (r->attr == INVALID_FILE_ATTRIBUTES)
    {
        const bool missing = ShowMissingFile(r->path, r->opts, r->from);
        // フォルダの並びを見ていたなら出し直す（移る前に閉じたので、そのままだと右が真っ黒で残る）
        if (!missing && r->netError != ERROR_SUCCESS && GetTreeMode() == 0 && !ShelfViewIsOpen() && !g_app.nav.inArchiveMode
            && g_app.nav.listIsFolder && !g_app.nav.currentFolder.empty() && g_app.nav.shownFile.empty())
            ShelfViewOpenFolder(g_app.wnd.hwndMain, g_app.nav.currentFolder);
        if (r->netError != ERROR_SUCCESS)
            UpdateStatusBar(r->path, 0, 0, I18nGet(NetworkErrorKey(r->netError)).c_str());
        else if (!missing)
            UpdateStatusBar(r->path, 0, 0, I18nGet(L"status.notfound").c_str());
        return;
    }
    UpdateStatusBar(r->path, 0, 0, L""); // 「読み込み中」を消す（書庫・画像はこの後それぞれが出し直す）
    NavigateResolved(r->path, r->opts, r->from, r->attr, r->listed ? &r->items : nullptr);
    SelectOpenHistoryRowIfShown(); // その場で開いた時は呼び出し側（起動時など）が選ぶ
}

static void OpenArchivePlace(const std::wstring& path, const NavigateOptions& opts, const std::wstring& from);

void NavigateTo(std::wstring path, NavigateOptions opts)
{
    if (path.empty()) return;
    const std::wstring from = NavCurrentPlace(); // 本棚画面を閉じる前に
    ViewerClearMissing();
    if (IsShelfPlace(path)) { OpenShelfPlace(path, opts.updateHistory); return; }
    if (IsStarsPlace(path)) { EnterStarsMode(); ShowStarsScreen(opts.updateHistory, StarsPlaceRating(path)); return; }
    if (IsHistoryPlace(path)) { EnterHistoryMode(); ShowHistoryScreen(opts.updateHistory); return; }
    if (IsFolderViewPlace(path))
    {
        // フォルダの並び。そのフォルダの画像を見ているなら並びに戻すだけ、そうでなければフォルダを開く（通常モードなら並びが出る）
        const std::wstring folder = path.substr(5);
        if (IsArchiveFile(folder) || IsInnerArchivePlace(folder))
        {
            // 書庫の中身の並び。その書庫を開いているなら並びに戻すだけ
            if (g_app.nav.inArchiveMode && _wcsicmp(folder.c_str(), g_app.nav.currentArchive.c_str()) == 0
                && ShelfViewReturnToArchive(true)) return;
            NavigateTo(folder, { false, opts.syncTreeSelection, opts.rebuildTree });
            return;
        }
        if (!g_app.nav.inArchiveMode && _wcsicmp(folder.c_str(), g_app.nav.currentFolder.c_str()) == 0 && ShelfViewReturnToFolder()) return;
        NavigateTo(folder, { false, opts.syncTreeSelection, opts.rebuildTree });
        return;
    }
    ShelfViewClose(); // 本棚画面から本を開く時など。ビューアーに戻す
    path = UpgradeArchivePath(path); // 以前の形（!）の保存データやアドレスバーの入力
    if (IsServerPath(path)) path = ServerOf(path); // 末尾の \ を外す

    // 書庫内パス判定（| を含む）
    std::wstring arcPath, entryPath;
    if (SplitArchivePath(path, arcPath, entryPath))
    {
        ++g_navGeneration; // 待っている下見があれば捨てる（こちらを開く）
        if (IsInnerArchivePlace(path)) { OpenArchivePlace(path, opts, from); return; } // 中の書庫・中のフォルダ

        // 書庫（フォルダの形で見せているなら、そのページのあるフォルダ）がまだ開かれていなければ開く
        const std::wstring pagePlace = g_app.nav.archiveFolders ? ArchiveParentPlace(path) : arcPath;
        if (g_app.nav.currentArchive.empty() || _wcsicmp(g_app.nav.currentArchive.c_str(), pagePlace.c_str()) != 0)
        {
            // この後その場で開くので、ここで有無を見ても待つ時間は増えない（中の書庫は裏で開く時に見る）
            if (!IsInnerArchivePlace(arcPath) && GetFileAttributesW(arcPath.c_str()) == INVALID_FILE_ATTRIBUTES
                && ShowMissingFile(arcPath, opts, from)) return;
            if (IsInnerArchivePlace(arcPath) || !LoadArchiveToList(arcPath))
            {
                NavigateOptions pageOpts = opts;
                pageOpts.updateHistory = false;
                pageOpts.resumePath = path;
                OpenArchivePlace(arcPath, pageOpts, L"");
                return;
            }
            UpdateAddressBar(arcPath);
            SetMainTitle(arcPath);
        }

        if (IsImageFile(entryPath) || IsMediaFile(entryPath))
        {
            // viewableFiles 内のインデックスを O(1) 検索
            std::wstring key = ToLowerW(path);
            auto it = g_app.nav.viewableFileIndex.find(key);
            if (it != g_app.nav.viewableFileIndex.end())
            {
                GoToFile(it->second);
                return;
            }
            if (IsImageFile(entryPath)) ShowArchiveImage(arcPath, entryPath);
        }
        return;
    }

    // 下見の途中で別の場所へ行ったら、古い下見を捨てる。本棚画面の場所（上で return）では進めない
    // （起動時に本の読み込みと本棚画面を続けて開くため。書庫の読み込みも本棚画面では取り消さない）
    const int navGen = ++g_navGeneration;

    // HDD・ネットワーク上なら、種類の確認と中身の読み取りを裏で行う（止まった HDD の回り出しで画面を止めない）。
    // SSD は今まで通りその場で
    if (IsSlowPath(path))
    {
        StartNavProbe(navGen, path, opts, from);
        return;
    }
    NavigateResolved(path, opts, from, GetFileAttributesW(path.c_str()), nullptr);
}

// 書庫（中の書庫・中のフォルダも）を開く。中身は裏で読み、ApplyArchiveLoadResult で出す
static void OpenArchivePlace(const std::wstring& path, const NavigateOptions& opts, const std::wstring& from)
{
    // 書庫ファイル → 書庫内エントリを非同期で読み込み
    // メディアモードの解除（全画面時の表示崩れ防止）
    ExitMediaMode();

    if (opts.updateHistory)
    {
        if (!from.empty())
        {
            g_app.nav.historyBack.push_back(from);
            g_app.nav.historyForward.clear();
            NavUpdateButtons();
        }
    }

    // プリフェッチキャンセル
    PrefetchCancel();

    // UI即時更新（ローディング表示）
    g_app.nav.inArchiveMode = true;
    g_app.nav.currentArchive = path;
    g_app.nav.archiveFolders = false; // 開いてから決まる
    g_app.nav.listIsFolder = false;
    ClearShownFile();
    SetListItems({}, true);
    PopulateListView();
    UpdateAddressBar(path);
    SetMainTitle(path);
    UpdateStatusBar(path, 0, 0, I18nGet(L"status.loading").c_str());

    // 世代番号インクリメント
    int gen = ++g_archiveLoadGeneration;
    NavigateOptions capturedOpts = opts;

    auto* resultPtr = new ArchiveLoadResult{ gen, path, {}, {}, {}, {}, capturedOpts };

    SubmitArchiveLoad(resultPtr);
}

// 種類（attr）が分かった後の処理。listed は下見で読んだ中身（フォルダならその中身、画像・動画なら親フォルダの中身）
static void NavigateResolved(const std::wstring& path, const NavigateOptions& opts, const std::wstring& from,
                             DWORD attr, std::vector<FileItem>* listed)
{
    if (attr == INVALID_FILE_ATTRIBUTES) { ShowMissingFile(path, opts, from); return; }
    KeepShelfScreen keepShelf;

    if (attr & FILE_ATTRIBUTE_DIRECTORY)
    {
        if (opts.updateHistory)
        {
            // 書庫か本棚画面から来た場合のみ、その場所を履歴に入れる（フォルダは入れない）
            if (!from.empty())
            {
                g_app.nav.historyBack.push_back(from);
                g_app.nav.historyForward.clear();
                NavUpdateButtons();
            }
        }

        g_app.nav.inArchiveMode = false;
        g_app.nav.currentArchive.clear();

        // ビューアー/メディアをクリア（前の書庫の残像を消す）
        ExitMediaMode();
        ViewerStopAnimation();
        g_app.viewer.bitmap.Reset();
        g_app.viewer.bitmap2.Reset();
        g_app.viewer.isSpreadActive = false;
        g_app.nav.currentPath.clear();
        ClearShownFile();
        InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);

        if (opts.rebuildTree && GetTreeMode() == 0)
            ShowNormalTree(); // 通常モード時のみ（本棚/履歴モードはそのまま）
        if (listed) SetFolderItems(path, std::move(*listed));
        else LoadFolder(path);
        PopulateListView();
        UpdateAddressBar(path);
        if (IsServerPath(path)) FsWatcherStop(); // 共有フォルダの一覧は監視できない
        else FsWatcherStart(path); // フォルダ変更監視開始
        if ((GetTreeMode() == 0 || GetTreeMode() == 1) && opts.syncTreeSelection)
            SelectTreePath(path);

        SetMainTitle(path);
        if (GetTreeMode() == 0) ShelfViewOpenFolder(g_app.wnd.hwndMain, path); // 右に中身を並べる

        // 起動時の再開位置（書庫は読み込み完了時に同じことをする）。裏で読んだ時もここで行う
        if (!opts.resumePath.empty() || opts.resumeIndex >= 0)
        {
            const int idx = ResolveResumeIndex(g_app.nav.viewableFileIndex, (int)g_app.nav.viewableFiles.size(),
                                               ToLowerW(opts.resumePath), opts.resumeIndex);
            if (idx >= 0) GoToFile(idx);
        }
    }
    else if (IsArchiveFile(path))
    {
        OpenArchivePlace(path, opts, from);
    }
    else if (IsImageFile(path) || IsMediaFile(path))
    {
        bool wasArchive = g_app.nav.inArchiveMode;
        g_app.nav.inArchiveMode = false;
        g_app.nav.currentArchive.clear();

        const std::wstring folderStr = ParentPath(path);

        // 書庫モードから来た場合は強制的にフォルダを再読み込み（viewableFilesが書庫内エントリのため）
        if (wasArchive || !g_app.nav.listIsFolder || g_app.nav.currentFolder.empty() || _wcsicmp(g_app.nav.currentFolder.c_str(), folderStr.c_str()) != 0)
        {
            if (listed) SetFolderItems(folderStr, std::move(*listed));
            else LoadFolder(folderStr);
            PopulateListView();
        }
        UpdateAddressBar(folderStr); // 同じフォルダでも合わせる（見つからないファイルのパスが残っていることがある）

        {
            std::wstring key = ToLowerW(path);
            auto it = g_app.nav.viewableFileIndex.find(key);
            if (it != g_app.nav.viewableFileIndex.end())
            {
                GoToFile(it->second);
                return;
            }
        }

        ExitMediaMode();
        ViewerLoadImage(path);
    }
}

void OpenDroppedFiles(HDROP drop)
{
    std::wstring path(DragQueryFileW(drop, 0, nullptr, 0), L'\0');
    const bool ok = !path.empty() && DragQueryFileW(drop, 0, path.data(), (UINT)path.size() + 1);
    DragFinish(drop);
    if (ok) NavigateTo(path);
}

void NavigateBack()
{
    PruneShelfPlaces();
    if (g_app.nav.historyBack.empty()) { NavUpdateButtons(); return; }

    std::wstring path = g_app.nav.historyBack.back();
    g_app.nav.historyBack.pop_back();

    // 書庫・本棚画面・フォルダの並び・その並びから開いたファイルの場合のみ、現在地を進む履歴に入れる
    if (const std::wstring here = NavHerePlace(); !here.empty())
        g_app.nav.historyForward.push_back(here);

    NavUpdateButtons();
    NavigateTo(path, { false, true });
}

void NavigateForward()
{
    PruneShelfPlaces();
    if (g_app.nav.historyForward.empty()) { NavUpdateButtons(); return; }

    std::wstring path = g_app.nav.historyForward.back();
    g_app.nav.historyForward.pop_back();

    // 書庫・本棚画面・フォルダの並び・その並びから開いたファイルの場合のみ、現在地を戻る履歴に入れる
    if (const std::wstring here = NavHerePlace(); !here.empty())
        g_app.nav.historyBack.push_back(here);
    NavUpdateButtons();

    NavigateTo(path, { false, true });
}

void NavigateUp()
{
    if (ShelfViewIsOpen() && !ShelfViewIsFolder()) { ShelfViewGoUp(); return; } // 本棚画面では棚の一覧へ
    // 書庫のページを見ているなら、その書庫の並びへ（フォルダの形で見せている書庫は、設定によらず並びがある）
    if (!ShelfViewIsOpen() && ShelfViewReturnToArchive(g_app.nav.archiveFolders)) return;
    if (g_app.nav.inArchiveMode && IsInnerArchivePlace(g_app.nav.currentArchive))
    {
        NavigateTo(ArchiveParentPlace(g_app.nav.currentArchive)); // 中の書庫・中のフォルダから、1つ上へ
        return;
    }
    if (ShelfViewReturnToShelf()) return; // 本棚の本を開いているなら、その棚の表紙の並びへ
    if (ShelfViewReturnToFolder()) return; // フォルダの画像を見ているなら、そのフォルダの並びへ
    if (g_app.nav.inArchiveMode)
    {
        // 書庫モードから親フォルダへ
        NavigateTo(ParentPath(g_app.nav.currentArchive));
        return;
    }

    if (g_app.nav.currentFolder.empty()) return;

    const std::wstring parent = ParentPath(g_app.nav.currentFolder);
    if (!parent.empty() && parent != g_app.nav.currentFolder) NavigateTo(parent);
}

bool IsShowingFile(const std::wstring& path)
{
    // 動画のとき currentPath は更新されない
    if (g_app.nav.isMediaMode)
        return _wcsicmp(path.c_str(), g_app.nav.shownFile.c_str()) == 0;
    return _wcsicmp(path.c_str(), g_app.nav.currentPath.c_str()) == 0;
}

// 動画モードを終え、ビューアーを表示する。
// フラグだけを下ろすと動画の画面が残るので、必ずここを通す。
// フラグと実際の表示がずれていても回復できるよう、表示状態も確認する
void ExitMediaMode()
{
    auto shown = [](HWND h) { return h && (GetWindowLongW(h, GWL_STYLE) & WS_VISIBLE) != 0; };
    const bool playerShown = shown(g_app.wnd.hwndMediaPlayer);
    const bool viewerShown = shown(g_app.wnd.hwndViewer);
    if (!g_app.nav.isMediaMode && !playerShown && viewerShown) return;

    MediaStop();
    g_app.nav.isMediaMode = false;
    LayoutChildren(g_app.wnd.hwndMain);
}

// インデックス解決の純粋ロジックは nav_utils.h に抽出済み

static int ResolveIndex(int index, int total)
{
    // ループナビゲーション（wrapNavigation 設定に従う）
    if (!g_navWrapLoaded || g_navSettingsChanged)
    {
        g_navSettingsChanged = false;
        const auto& s = GetCachedSettings();
        g_navWrap = s.wrapNavigation;
        g_navWrapLoaded = true;
    }

    return ResolveNavIndex(index, total, g_navWrap);
}

static void PlayMediaFile(int index, const std::wstring& path)
{
    InvalidateAsyncDecode(); // 前の画像の遅れた結果や失敗表示が混ざらないように
    MediaStop();
    g_app.nav.isMediaMode = true;
    UpscaleMediaOpened();
    g_app.viewer.isSpreadActive = false;
    g_app.viewer.pagesInView = 1;
    LayoutChildren(g_app.wnd.hwndMain);
    if (!g_app.nav.inArchiveMode) HistoryAdd(path);

    // 書庫内メディアはテンポラリに展開して再生
    std::wstring arcPath, entryPath;
    if (SplitArchivePath(path, arcPath, entryPath))
    {
        // fileItems からサイズを取得
        ULONGLONG fileSize = 0;
        for (auto& item : g_app.nav.fileItems)
            if (_wcsicmp(item.fullPath.c_str(), path.c_str()) == 0) { fileSize = item.fileSize; break; }

        std::vector<BYTE> buf;
        std::wstring tempPath;
        if (ExtractSmart(arcPath, entryPath, fileSize, buf, tempPath))
        {
            if (!tempPath.empty())
            {
                MediaPlay(tempPath);
                g_tempMediaFile = tempPath; // 一時ファイルパスを記録（MediaStop時に削除）
            }
            else if (!buf.empty())
            {
                // メモリ展開された場合: テンポラリファイルに書き出して再生
                wchar_t tmp[MAX_PATH];
                GetTempPathW(MAX_PATH, tmp);
                std::wstring dir = std::wstring(tmp) + L"karikari_media\\";
                CreateDirectoryW(dir.c_str(), nullptr);
                std::wstring ext = PathFindExtensionW(entryPath.c_str());
                wchar_t tmpName[MAX_PATH];
                GetTempFileNameW(dir.c_str(), L"km", 0, tmpName);
                std::wstring tmpFile = std::wstring(tmpName) + ext;
                DeleteFileW(tmpName); // GetTempFileNameW が作った空ファイルを削除
                HANDLE hFile = CreateFileW(tmpFile.c_str(), GENERIC_WRITE, 0, nullptr,
                    CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
                if (hFile != INVALID_HANDLE_VALUE)
                {
                    DWORD written;
                    WriteFile(hFile, buf.data(), (DWORD)buf.size(), &written, nullptr);
                    CloseHandle(hFile);
                    MediaPlay(tmpFile);
                    g_tempMediaFile = tmpFile; // 一時ファイルパスを記録（MediaStop時に削除）
                }
            }
        }
    }
    else
    {
        MediaPlay(path);
    }
}

// 見開きを決めるのに HDD・ネットワーク上の画像の大きさを裏で調べている時の番号と場所。
// DisplayImageFile に入るたびに番号を進め、古い結果は捨てる
static int g_spreadProbeGen = 0;
static std::wstring g_spreadProbePath;

static void SyncListViewAndStatus(int index, const std::wstring& path, bool select = true);
static void DisplayImageFile(int index, const std::wstring& path);

void OnSpreadSizes(WPARAM wParam, LPARAM lParam)
{
    const int index = (int)lParam;
    if ((int)wParam != g_spreadProbeGen) return; // 待つ間に別のページへ
    if (index != g_app.nav.currentFileIndex || index >= (int)g_app.nav.viewableFiles.size()
        || _wcsicmp(g_app.nav.viewableFiles[index].c_str(), g_spreadProbePath.c_str()) != 0) return;
    if (ShelfViewIsOpen() || g_app.nav.isMediaMode) return;
    const std::wstring path = g_app.nav.viewableFiles[index];
    DisplayImageFile(index, path); // 大きさが分かったので、今度はその場で決まる（分からなかった物は二度調べない）
    g_app.nav.shownFile2 = (g_app.viewer.pagesInView == 2 && index + 1 < (int)g_app.nav.viewableFiles.size())
        ? g_app.nav.viewableFiles[index + 1] : std::wstring();
    SyncListViewAndStatus(index, path);
}

static void DisplayImageFile(int index, const std::wstring& path)
{
    ExitMediaMode();
    const int probeGen = ++g_spreadProbeGen;

    // isSpreadActive は単独画像のデコード完了まで更新されないため、枚数は別に確定させる
    g_app.viewer.pagesInView = 1;

    // 自動モードで、HDD・ネットワーク上の画像の大きさが分からない時は、裏で調べてから出す
    // （画面の処理で画像の頭を読むと、止まった HDD を待つ。表示はどのみち裏で読んでからなので、待ち時間はほぼ増えない）
    if (std::vector<std::wstring> need; SpreadSizesUnknown(index, need))
    {
        g_spreadProbePath = path;
        struct Probe { int gen; int index; std::vector<std::wstring> paths; };
        auto* probe = new Probe{ probeGen, index, std::move(need) };
        const bool submitted = TaskSubmit([](void* ctx) {
            std::unique_ptr<Probe> p(static_cast<Probe*>(ctx));
            PreloadImageSizes(p->paths); // 書庫の外の画像は、頭を読んで大きさを覚えるだけ
            PostMessageW(g_app.wnd.hwndMain, WM_SPREAD_SIZES, (WPARAM)p->gen, (LPARAM)p->index);
        }, probe);
        if (submitted) return;
        delete probe; // 裏に回せなければ、分からないまま（単独）で出す
    }

    if (ShouldShowSpread(index))
    {
        g_app.viewer.pagesInView = 2;
        // 見開き判定がtrueなら即座にisSpreadActiveをセット
        // （非同期デコード完了前でもGetPagesPerViewが2を返すようにする）
        g_app.viewer.isSpreadActive = true;

        if (index + 1 >= (int)g_app.nav.viewableFiles.size()) {
            g_app.viewer.isSpreadActive = false;
            g_app.viewer.pagesInView = 1;
            ViewerLoadImageAsync(path);
            return;
        }
        std::wstring path2 = g_app.nav.viewableFiles[index + 1];

        // 書庫内の見開き
        std::wstring arcPath1, entry1, arcPath2, entry2;
        bool isArc1 = SplitArchivePath(path, arcPath1, entry1);
        bool isArc2 = SplitArchivePath(path2, arcPath2, entry2);

        if (isArc1 && isArc2)
        {
            // 書庫内見開き: 確実にアニメーション（サイズキャッシュでフレーム数>1確認済み）の場合のみViewerShowSpread
            if (IsConfirmedAnimation(path) || IsConfirmedAnimation(path2))
            {
                ViewerShowSpread(path, path2);
            }
            else
            {
                auto cached1 = CacheGet(path);
                std::wstring key2 = MakeArchiveEntryPath(arcPath2, entry2);
                auto cached2 = CacheGet(key2);
                if (cached1 && cached2)
                {
                    InvalidateAsyncDecode();
                    ViewerStopAnimation();
                    g_app.viewer.bitmap = cached1;
                    g_app.viewer.bitmap2 = cached2;
                    g_app.viewer.isSpreadActive = true;
                    g_app.viewer.rotation = 0;
                    g_app.nav.currentPath = path;
                    ViewerResetView();
                    InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
                    // キャッシュヒットでもアニメ開始
                    ViewerStartAnimationIfNeeded(path, path2);
                }
                else
                {
                    ViewerLoadSpreadAsync(path, path2);
                }
            }
        }
        else
        {
            // 通常ファイル見開き
            ViewerLoadSpreadAsync(path, path2);
        }
    }
    else
    {
        // 単独表示: 非同期デコードでUIブロック回避
        ViewerLoadImageAsync(path);
    }
}

static void SyncListViewAndStatus(int index, const std::wstring& path, bool select)
{
    int total = (int)g_app.nav.viewableFiles.size();

    // ListView の選択を同期 + ファイルサイズ取得
    int lvIndex = -1;
    ULONGLONG fileSize = 0;
    {
        // 一覧にはフォルダや書庫も並ぶので、fileItemIndex で O(1) 逆引き
        auto fit = g_app.nav.fileItemIndex.find(ToLowerW(path));
        if (fit != g_app.nav.fileItemIndex.end())
        {
            lvIndex = fit->second;
            fileSize = g_app.nav.fileItems[fit->second].fileSize;
        }
        // 2枚表示の時は、2枚目の行も選ぶ。並べ替えで間に書庫などが挟まるので、すぐ下の行とは限らない
        int second = -1;
        if (g_app.viewer.pagesInView == 2 && index + 1 < total)
        {
            auto it = g_app.nav.fileItemIndex.find(ToLowerW(g_app.nav.viewableFiles[index + 1]));
            if (it != g_app.nav.fileItemIndex.end()) second = it->second;
        }
        if (select) ListViewSelectItem(lvIndex, second);
    }

    // ステータスバー更新
    wchar_t pageInfo[64];
    swprintf_s(pageInfo, _countof(pageInfo), L"%d / %d", index + 1, total);

    if (g_app.viewer.bitmap)
    {
        auto size = g_app.viewer.bitmap->GetSize();
        UpdateStatusBar(path, (int)std::lround(size.width), (int)std::lround(size.height), pageInfo, fileSize);
    }
    else
    {
        UpdateStatusBar(path, 0, 0, pageInfo, fileSize);
    }

    // ビューアーツールバー更新
    UpdatePageCounter(index + 1, total);
    UpdateZoomLabel();

    // タイトルバーにファイル名 + ページ情報（区切りは「!」で見せる）
    // 中の書庫では名前がいくつもつながって長くなるので、長さを決めた入れ物は使わない
    const std::wstring title = L"karikari - " + ArchivePathForDisplay(PathBaseName(path))
        + L" - " + std::to_wstring(index + 1) + L"/" + std::to_wstring(total);
    SetWindowTextW(g_app.wnd.hwndMain, title.c_str());
    ViewerDetachSyncTitle(); // 切り離したビューアーの窓にも
}

void GoToFile(int index)
{
    int total = (int)g_app.nav.viewableFiles.size();
    if (total == 0) return;
    const int requested = index;
    index = ResolveIndex(index, total);
    if (index < 0) return;
    ShelfViewClose(); // フォルダの中身・本棚の並びを出していたら、ビューアーに戻す
    if (!g_app.viewer.missingPath.empty())
    {
        // 見つからないファイルの後に、残しておいたフォルダの一覧から選んだ。アドレスバーも戻す
        ViewerClearMissing();
        if (!g_app.nav.inArchiveMode) UpdateAddressBar(g_app.nav.currentFolder);
    }

    // スクロール速度判定
    ULONGLONG now = GetTickCount64();
    if (g_lastGoToTime > 0 && (now - g_lastGoToTime) < 200)
        g_scrollSpeed = 1;
    else
        g_scrollSpeed = 0;
    g_lastGoToTime = now;

    g_app.nav.lastNavDirection = ResolveDirection(requested, g_app.nav.currentFileIndex, g_app.nav.lastNavDirection);
    g_app.nav.currentFileIndex = index;
    std::wstring path = g_app.nav.viewableFiles[index]; // コピー（安全）

    if (IsMediaFile(path))
        PlayMediaFile(index, path);
    else
        DisplayImageFile(index, path);

    g_app.nav.shownFile = path;
    g_app.nav.shownFile2 = (g_app.viewer.pagesInView == 2 && index + 1 < (int)g_app.nav.viewableFiles.size())
        ? g_app.nav.viewableFiles[index + 1] : std::wstring();
    UpdateRatingBar();

    SyncListViewAndStatus(index, path);
    PrefetchStart(index, g_app.nav.lastNavDirection);

    // アイドルプリフェッチタイマー: 500ms操作がなければ追加先読み
    constexpr UINT_PTR kIdlePrefetchTimer = 100;
    if (g_app.wnd.hwndMain)
    {
        KillTimer(g_app.wnd.hwndMain, kIdlePrefetchTimer);
        SetTimer(g_app.wnd.hwndMain, kIdlePrefetchTimer, 500, nullptr);
    }
    SlideshowOnPageShown(); // 自動ページ送りの待ち時間を最初から（手でめくった時も）
}

void ClearShownFile()
{
    g_app.nav.currentFileIndex = -1;
    g_app.nav.shownFile.clear();
    g_app.nav.shownFile2.clear();
    UpdateRatingBar();
}

// 一覧の中身が変わった後に呼ぶ。表示中のファイルをパスで探し、番号と選択を合わせる（画像は読み直さない）
void ResyncCurrentFile(const std::vector<FileItem>& allItems, int prevIndex, bool select, bool redisplay)
{
    auto& nav = g_app.nav;
    const auto& files = nav.viewableFiles;
    int found = -1;
    bool inAll = false;
    if (!nav.shownFile.empty())
    {
        auto it = nav.viewableFileIndex.find(ToLowerW(nav.shownFile));
        if (it != nav.viewableFileIndex.end()) found = it->second;
        else
            for (const auto& i : allItems)
                if (_wcsicmp(i.fullPath.c_str(), nav.shownFile.c_str()) == 0) { inAll = true; break; }
    }

    const ResyncResult r = ResolveResync(!nav.shownFile.empty(), found, inAll, prevIndex, (int)files.size());
    switch (r.action)
    {
    case ResyncAction::None:
        nav.currentFileIndex = -1;
        break;
    case ResyncAction::Hidden:
        nav.currentFileIndex = -1;
        break;
    case ResyncAction::Keep:
    {
        nav.currentFileIndex = r.index;
        // 2枚表示の相手が変わったら組み直す（そのままだと、次へ進むときにページが飛ぶ）
        const bool pairBroken = g_app.viewer.pagesInView == 2
            && (r.index + 1 >= (int)files.size() || _wcsicmp(files[r.index + 1].c_str(), nav.shownFile2.c_str()) != 0);
        if (redisplay || pairBroken) GoToFile(r.index);
        else
        {
            SyncListViewAndStatus(r.index, nav.shownFile, select);
            PrefetchStart(r.index, nav.lastNavDirection);
        }
        break;
    }
    case ResyncAction::ShowOther:
        GoToFile(r.index);
        break;
    case ResyncAction::Clear:
        ExitMediaMode();
        InvalidateAsyncDecode();
        ViewerStopAnimation();
        g_app.viewer.bitmap.Reset();
        g_app.viewer.bitmap2.Reset();
        g_app.viewer.isSpreadActive = false;
        g_app.viewer.pagesInView = 1;
        nav.currentPath.clear();
        ClearShownFile();
        UpdatePageCounter(0, 0);
        UpdateStatusBar(L"", 0, 0, L"");
        SetMainTitle(nav.inArchiveMode ? nav.currentArchive : nav.currentFolder);
        InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
        break;
    }
}

// 進んできた記録: 画面の先頭番号 → その前の画面の先頭番号
static std::unordered_map<int, int> g_viewHistory;

void ClearViewHistory() { g_viewHistory.clear(); }

void GoToNextView()
{
    const int from = g_app.nav.currentFileIndex;
    const int to = from < 0 ? 0 : from + GetPagesPerView(); // 位置がない（絞り込みで隠れた等）なら先頭へ
    GoToFile(to);
    if (from >= 0 && g_app.nav.currentFileIndex == to)
        g_viewHistory[to] = from;
}

void GoToPrevView()
{
    const int cur = g_app.nav.currentFileIndex;
    auto it = g_viewHistory.find(cur);
    const int recorded = (it != g_viewHistory.end()) ? it->second : -1;
    GoToFile(ResolvePrevIndex(cur, recorded, [](int i) { return ShouldShowSpread(i) ? 2 : 1; }));
}

void NavResetSettings()
{
    g_navSettingsChanged = true;
    InvalidateSettingsCache();
    ClearSpreadCache(); // 閾値・表紙設定が変わると見開き判定も変わる
}

// ツリーソート設定に従ってファイルアイテムをソートするヘルパー
struct NavSortItem {
    std::wstring fullPath;
    std::wstring name;
    bool isDir;
    FILETIME lastWrite;
    ULONGLONG size;
};

static void SortNavItems(std::vector<NavSortItem>& items)
{
    TreeSortMode mode = GetTreeSortMode();
    bool desc = GetTreeSortDescending();

    std::sort(items.begin(), items.end(), [mode, desc](const NavSortItem& a, const NavSortItem& b) {
        // フォルダ優先（名前・種類ソート時）
        if (mode == SortByName || mode == SortByType)
        {
            if (a.isDir != b.isDir) return a.isDir > b.isDir;
        }
        int cmp = 0;
        switch (mode)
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
        return desc ? cmp > 0 : cmp < 0;
    });
}

// 親フォルダ内のアイテムを列挙してNavSortItemベクターに格納
static bool EnumParentItems(const std::wstring& parentDir, std::vector<NavSortItem>& items, bool archivesOnly)
{
    std::wstring search = parentDir + L"\\*";
    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileExW(search.c_str(), FindExInfoBasic, &fd,
                                     FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (hFind == INVALID_HANDLE_VALUE) return false;

    do
    {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if (fd.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) continue;
        bool isDir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        bool isArc = !isDir && IsArchiveFile(fd.cFileName);

        if (archivesOnly) { if (!isArc) continue; }
        else { if (!isDir && !isArc) continue; }

        NavSortItem item;
        item.fullPath = parentDir + L"\\" + fd.cFileName;
        item.name = fd.cFileName;
        item.isDir = isDir;
        item.lastWrite = fd.ftLastWriteTime;
        item.size = ((ULONGLONG)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        items.push_back(std::move(item));
    } while (FindNextFileW(hFind, &fd));
    FindClose(hFind);
    return !items.empty();
}

// EnumParentItems の結果を1つだけ覚える。↑↓ を押すたびに親フォルダを読み直さないため。
// 中の物が増える・消える・名前が変わるとフォルダの更新日時が変わるので、それが同じ間だけ使う
// （書庫の中身の書き換えだけではフォルダの日時は変わらないので、日付・サイズ順はその時だけ古いことがある）
static bool CachedParentItems(const std::wstring& parentDir, std::vector<NavSortItem>& items, bool archivesOnly)
{
    static std::wstring s_dir;
    static bool s_archivesOnly = false;
    static FILETIME s_dirTime = {};
    static std::vector<NavSortItem> s_items;

    std::wstring query = parentDir;
    if (query.size() == 2 && query[1] == L':') query += L'\\'; // "E:" だけだとそのドライブの今のフォルダになる
    WIN32_FILE_ATTRIBUTE_DATA fad = {};
    if (!GetFileAttributesExW(query.c_str(), GetFileExInfoStandard, &fad)) return false;
    if (s_archivesOnly == archivesOnly && _wcsicmp(s_dir.c_str(), parentDir.c_str()) == 0
        && CompareFileTime(&s_dirTime, &fad.ftLastWriteTime) == 0)
    {
        items = s_items;
        return !items.empty();
    }
    items.clear();
    const bool any = EnumParentItems(parentDir, items, archivesOnly);
    s_dir = parentDir;
    s_archivesOnly = archivesOnly;
    s_dirTime = fad.ftLastWriteTime;
    s_items = items;
    return any;
}

static int FindCurrentIndex(const std::vector<NavSortItem>& items, const std::wstring& currentPath)
{
    for (int i = 0; i < (int)items.size(); i++)
        if (_wcsicmp(items[i].fullPath.c_str(), currentPath.c_str()) == 0) return i;
    return -1;
}

// 開いている中の書庫と同じフォルダにある、中の書庫
static std::vector<NavSortItem> g_innerSiblings;

void NavigateToSiblingArchive(int direction)
{
    if (g_app.nav.currentArchive.empty()) return;

    if (IsInnerArchivePlace(g_app.nav.currentArchive))
    {
        SortNavItems(g_innerSiblings);
        const int cur = FindCurrentIndex(g_innerSiblings, g_app.nav.currentArchive);
        const int next = cur + direction;
        if (cur >= 0 && next >= 0 && next < (int)g_innerSiblings.size())
            NavigateTo(std::wstring(g_innerSiblings[next].fullPath));
        return;
    }

    const std::wstring parentDir = ParentPath(g_app.nav.currentArchive);

    std::vector<NavSortItem> items;
    if (!CachedParentItems(parentDir, items, true)) return;
    SortNavItems(items);

    int curIdx = FindCurrentIndex(items, g_app.nav.currentArchive);
    if (curIdx < 0) return;

    int nextIdx = curIdx + direction;
    if (nextIdx < 0 || nextIdx >= (int)items.size()) return;

    NavigateTo(items[nextIdx].fullPath);
}

void NavigateToSiblingFolder(int direction)
{
    if (g_app.nav.currentFolder.empty()) return;

    const std::wstring parentDir = ParentPath(g_app.nav.currentFolder);
    if (parentDir.empty()) return;

    std::vector<NavSortItem> items;
    if (!CachedParentItems(parentDir, items, false)) return;
    SortNavItems(items);

    int curIdx = FindCurrentIndex(items, g_app.nav.currentFolder);
    if (curIdx < 0) return;

    int nextIdx = curIdx + direction;
    if (nextIdx < 0 || nextIdx >= (int)items.size()) return;

    NavigateTo(items[nextIdx].fullPath);
}

int GetArchiveLoadGeneration() { return g_archiveLoadGeneration.load(); }

// 一覧が空の時に出す文
static std::wstring ArchiveFailText(const ArchiveLoadResult& r)
{
    return I18nGet(r.opened ? L"status.nofiles"
        : r.error == ArchiveOpenError::NotFound ? L"status.notfound"
        : r.error == ArchiveOpenError::NoSpace ? L"status.nospace"
        : r.error == ArchiveOpenError::Encrypted ? L"status.encrypted" : L"status.cantopen");
}

void ApplyArchiveLoadResult(ArchiveLoadResult* result)
{
    // 書庫パスが変わっていたら適用しない（別の書庫に移動済み）
    if (_wcsicmp(g_app.nav.currentArchive.c_str(), result->archivePath.c_str()) != 0)
        return;

    if (result->opened) TreeSetArchiveRows(ArchiveOfPlace(result->archivePath), result->treeRows);

    if (result->reload)
    {
        // F5: その場で開き直していた時（LoadArchiveToList）と同じく、一覧だけ差し替える。表示中のページは保つ
        if (!g_app.nav.inArchiveMode) return; // 待つ間に書庫から出た
        if (result->fileItems.empty())
        {
            // 開けなくなった。空の一覧にする
            UpdateStatusBar(result->archivePath, 0, 0, ArchiveFailText(*result).c_str());
            g_app.nav.inArchiveMode = IsInnerArchivePlace(result->archivePath); // 中の書庫なら「上へ」で戻れるように
            ClearShownFile();
            SetListItems({}, true);
            PopulateListView();
            return;
        }
        g_app.nav.archiveFolders = result->folders;
        UpdateStatusBar(result->archivePath, 0, 0, L"");
        UpdateList([&] { SetListItems(std::move(result->fileItems), false); });
        return;
    }

    ClearSpreadCache(); // 書庫切替時に見開き判定キャッシュをクリア
    KeepShelfScreen keepShelf;
    g_app.nav.archiveFolders = result->folders;
    if (result->place != result->archivePath)
    {
        // 再開するページが中のフォルダにあった
        g_app.nav.currentArchive = result->place;
        UpdateAddressBar(result->place);
        SetMainTitle(result->place);
    }
    if (!result->siblings.empty())
    {
        g_innerSiblings.clear();
        for (auto& s : result->siblings) g_innerSiblings.push_back({ s.fullPath, s.name, false, s.lastWriteTime, s.fileSize });
    }
    const bool failed = result->fileItems.empty();
    const std::wstring startFile = result->startIndex < (int)result->viewableFiles.size()
        ? result->viewableFiles[result->startIndex] : std::wstring();
    SetListItems(std::move(result->fileItems), false); // 読み込み中に入力された絞り込みは保つ
    PopulateListView();

    if (failed)
    {
        UpdateStatusBar(result->archivePath, 0, 0, ArchiveFailText(*result).c_str());
        g_app.nav.inArchiveMode = IsInnerArchivePlace(result->archivePath); // 中の書庫なら「上へ」で戻れるように
        // 前の画像を残さない
        ViewerStopAnimation();
        g_app.viewer.bitmap.Reset();
        g_app.viewer.bitmap2.Reset();
        g_app.viewer.isSpreadActive = false;
        g_app.nav.currentPath.clear();
        InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE);
        if (!result->opened && result->error == ArchiveOpenError::NotFound)
            ViewerShowMissing(OuterArchivePath(result->archivePath));
        return;
    }

    // 表示するページの読み込みを先に始める（ツリーの選択と履歴の保存は、その後）。
    // 「書庫を開いたらサムネイル一覧」なら、ページの指定（起動時の再開）が無い時は一覧を出す
    // フォルダの形で見せる書庫は、設定によらず一覧を出す（そのフォルダに画像が無いことがあるため）。再開するページがあればそのページ
    const bool resume = result->folders ? result->viewableFileIndex.count(ToLowerW(result->opts.resumePath)) != 0
        : !result->opts.resumePath.empty() || result->opts.resumeIndex >= 0;
    if ((result->folders || GetCachedSettings().archiveOpenList) && !resume)
    {
        // 前の書庫の画像を残さない（一覧を閉じた時に見えないように）
        ViewerStopAnimation();
        g_app.viewer.bitmap.Reset();
        g_app.viewer.bitmap2.Reset();
        g_app.viewer.isSpreadActive = false;
        g_app.nav.currentPath.clear();
        ShelfViewOpenArchive(g_app.wnd.hwndMain, result->place);
        UpdateStatusBar(result->place, 0, 0, L"");
    }
    else if (!g_app.nav.viewableFiles.empty())
    {
        PrefetchSetFirstLoad(); // 初回プリフェッチは少量（表紙表示優先）
        auto it = g_app.nav.viewableFileIndex.find(ToLowerW(startFile));
        GoToFile(it != g_app.nav.viewableFileIndex.end() ? it->second : 0);
    }

    if (GetTreeMode() != 2 && ArchiveOfPlace(result->archivePath) == result->archivePath) HistoryAdd(result->archivePath); // 中のフォルダは残さない
    if ((GetTreeMode() == 0 || GetTreeMode() == 1) && result->opts.syncTreeSelection)
        SelectTreePath(result->place); // 中のフォルダ・書庫なら、その行
    TreeOpenArchiveRow(result->place); // 開いた書庫の下に、中のフォルダと書庫を出す
}

// === 戻る/進む履歴の永続化 ===

static std::wstring GetNavHistoryPath()
{
    return GetDataDir() + L"\\nav_history.txt";
}

void NavHistorySave()
{
    constexpr int kMaxEntries = 20;
    std::wstring data;
    data += L"[back]\n";
    auto& back = g_app.nav.historyBack;
    int startB = (int)back.size() > kMaxEntries ? (int)back.size() - kMaxEntries : 0;
    for (int i = startB; i < (int)back.size(); i++)
        data += back[i] + L"\n";
    data += L"[forward]\n";
    auto& fwd = g_app.nav.historyForward;
    int startF = (int)fwd.size() > kMaxEntries ? (int)fwd.size() - kMaxEntries : 0;
    for (int i = startF; i < (int)fwd.size(); i++)
        data += fwd[i] + L"\n";
    WriteWStringToFile(GetNavHistoryPath(), data);
}

void NavHistoryLoad()
{
    std::wstring data = ReadFileToWString(GetNavHistoryPath());
    if (data.empty()) return;

    std::wistringstream iss(data);
    std::wstring line;
    int section = -1; // 0=back, 1=forward
    while (std::getline(iss, line))
    {
        if (!line.empty() && line.back() == L'\r')
            line.pop_back();
        if (line == L"[back]") { section = 0; continue; }
        if (line == L"[forward]") { section = 1; continue; }
        if (line.empty()) continue;
        if (section == 0) g_app.nav.historyBack.push_back(line);
        else if (section == 1) g_app.nav.historyForward.push_back(line);
    }
    NavUpdateButtons();
}
