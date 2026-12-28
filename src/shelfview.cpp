#include "shelfview.h"
#include "detach.h"
#include "bookshelf.h"
#include "context_menu.h"
#include "filelist.h"
#include "archive.h"
#include "archive_utils.h"
#include "settings.h"
#include "i18n.h"
#include "nav.h"
#include "theme.h"
#include "window.h"
#include "navbar.h"
#include "tree.h"
#include "natural_sort.h"
#include "media.h"
#include "utils.h"
#include "path_info.h"
#include "stars.h"
#include "rating_logic.h"
#include "history.h"
#include "rating.h"
#include <uxtheme.h>
#include <algorithm>
#include <commctrl.h>
#include <shlwapi.h>
#include <winioctl.h>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>

#pragma comment(lib, "msimg32.lib") // AlphaBlend

// === 状態（UI スレッドだけが触る） ===
static HWND g_list = nullptr;
static HIMAGELIST g_images = nullptr;
static bool g_open = false;
static bool g_folderMode = false; // true: 通常モードのフォルダの中身（か書庫の中身）。false: 本棚
static bool g_archiveMode = false; // true: 書庫の中の画像を並べている（g_folderMode も true）
static std::wstring g_folder;     // フォルダの中身を並べている時の、そのフォルダ（書庫なら書庫のパス）
static std::wstring g_categoryId; // 本棚: 空なら棚の一覧
static bool g_starsMode = false;  // true: ★の付いた物を並べている（g_folderMode は false、g_categoryId は空）
static int g_starsRating = -1;     // ★の並びで出す段（1〜5、0 = 未評価、-1 = 段の一覧）
static bool g_historyMode = false; // true: 履歴を新しい順に並べている（★と同じ扱い）
static std::wstring g_lastCategory; // 最後に中を見た棚（↑で本から戻る先を選ぶ）
static HFONT g_font = nullptr; // 名前の文字（一覧の文字を太く大きく）
// 並べるもの1つ分。key は開く時に使う（本・ファイルのパス、または棚の一覧では "CAT:" + 棚の id）
struct ShelfRow { std::wstring name, key, coverPath; };
static std::vector<ShelfRow> g_rows; // 一覧は LVS_OWNERDATA。行番号 = g_rows の番号
static std::vector<std::wstring> g_signature; // 中身が変わったかを見るための並び

// 絵は見えている行の分だけ作り、手元には kMaxSlots 枚まで置く（多いフォルダでメモリを使い切らないように）。
// 画像リストの 0 番は暗い灰色の四角、1 番から先が絵の置き場
constexpr int kMaxSlots = 160;
constexpr size_t kMaxQueued = 96; // これより古い頼みは捨てる（速くスクロールした時）
static std::vector<int> g_slotRow;        // 置き場（1 番から）→ 行。空きは -1
static std::vector<unsigned> g_slotTick;  // 最後に描いた時（古いものから入れ替える）
static std::unordered_map<int, int> g_rowSlot; // 行 → 置き場
static std::unordered_set<int> g_requested;    // 作るよう頼んである行
static std::unordered_map<int, int> g_failures; // 行 → 作れなかった回数（書庫を他が使っていて諦めた時など。少し後に頼み直す）
constexpr int kMaxRetries = 2;
constexpr UINT_PTR kRetryTimer = 0x5352;
constexpr UINT_PTR kSaveSizeTimer = 0x5353; // 大きさを変え終えてから設定に書く
static int g_coverBase = 0; // サムネイルの幅（96 DPI で）。0 ならまだ設定から読んでいない
static unsigned g_tick = 0;
static int g_coverW = 0, g_coverH = 0;
static int g_minSpacingX = 0, g_spacingY = 0, g_spacingX = 0; // 表紙の間隔（横は幅に合わせて広げる）

// === 表紙を作る作業スレッド ===
struct ShelfCoverJob { unsigned gen; int row; std::wstring path; int cx, cy; COLORREF bk; bool seekDisk; };
struct ShelfCoverResult { int row; HBITMAP bmp; bool skipped; };

static std::mutex g_mutex;
static std::condition_variable g_wake;
static std::deque<ShelfCoverJob> g_jobs;
static std::vector<std::thread> g_workers;
static std::atomic<bool> g_stop{false};
static std::atomic<unsigned> g_generation{0}; // 作り直すたびに増やし、古い結果を捨てる
static HWND g_notify = nullptr;
constexpr int kWorkers = 4;

// HDD（読む場所を移るのに時間のかかる装置）では、表紙作りを1つずつにする。
// 同時に読むと読み取り位置が行ったり来たりして、かえって遅くなるため。SSD では4つ並べて動かす
static std::mutex g_seekDiskGate;

// 今見えている行の範囲（UI スレッドが描くたびに書く）。作る前に見て、通り過ぎた行は作らない
static std::atomic<int> g_visFirst{0}, g_visLast{INT_MAX};

// シェルの縮小画像は大きさが揃わないので、cx×cy の地に中央寄せで置き直す
static HBITMAP FitToCover(HBITMAP src, int cx, int cy, COLORREF bk)
{
    BITMAP bm = {};
    if (!GetObjectW(src, sizeof(bm), &bm)) { DeleteObject(src); return nullptr; }
    if (bm.bmWidth == cx && bm.bmHeight == cy) return src;

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = cx; bmi.bmiHeader.biHeight = -cy;
    bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HDC screen = GetDC(nullptr);
    HBITMAP dst = CreateDIBSection(screen, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HDC dc = CreateCompatibleDC(screen), sdc = CreateCompatibleDC(screen);
    ReleaseDC(nullptr, screen);
    if (dst && dc && sdc)
    {
        HGDIOBJ o1 = SelectObject(dc, dst), o2 = SelectObject(sdc, src);
        RECT rc = { 0, 0, cx, cy };
        HBRUSH br = CreateSolidBrush(bk);
        FillRect(dc, &rc, br);
        DeleteObject(br);
        const double s = std::min(1.0, std::min((double)cx / bm.bmWidth, (double)cy / std::abs(bm.bmHeight)));
        const int w = std::max(1, (int)(bm.bmWidth * s)), h = std::max(1, (int)(std::abs(bm.bmHeight) * s));
        BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, (BYTE)(bm.bmBitsPixel == 32 ? AC_SRC_ALPHA : 0) };
        SetStretchBltMode(dc, HALFTONE);
        AlphaBlend(dc, (cx - w) / 2, (cy - h) / 2, w, h, sdc, 0, 0, bm.bmWidth, std::abs(bm.bmHeight), bf);
        SelectObject(dc, o1); SelectObject(sdc, o2);
    }
    if (dc) DeleteDC(dc);
    if (sdc) DeleteDC(sdc);
    DeleteObject(src);
    return dst;
}

static void WorkerLoop()
{
    for (;;)
    {
        ShelfCoverJob job;
        {
            std::unique_lock<std::mutex> lock(g_mutex);
            g_wake.wait(lock, [] { return g_stop.load() || !g_jobs.empty(); });
            if (g_stop.load()) return;
            job = std::move(g_jobs.back()); // 新しい頼み（今見えている行）から
            g_jobs.pop_back();
        }
        if (job.gen != g_generation.load()) continue; // 作り直した後の古い仕事
        // スクロールで通り過ぎた行は作らない（頼み済みの印だけ外してもらい、また見えたら頼み直す）
        const bool passed = job.row < g_visFirst.load() || job.row > g_visLast.load();
        HBITMAP bmp = nullptr;
        if (!passed)
        {
            std::unique_lock<std::mutex> gate(g_seekDiskGate, std::defer_lock);
            if (job.seekDisk) gate.lock();
            if (!g_stop.load() && job.gen == g_generation.load())
                bmp = MakePathThumbnail(job.path, job.cx, job.cy, g_stop, job.bk);
        }
        if (bmp) bmp = FitToCover(bmp, job.cx, job.cy, job.bk);
        auto* r = new ShelfCoverResult{ job.row, bmp, passed }; // 作れなかった時も知らせる（頼み直せるように）
        if (g_stop.load() || job.gen != g_generation.load() ||
            !PostMessageW(g_notify, WM_SHELF_COVER_DONE, job.gen, (LPARAM)r))
        {
            if (bmp) DeleteObject(bmp);
            delete r;
        }
    }
}

static void StartWorkers()
{
    if (!g_workers.empty()) return;
    for (int i = 0; i < kWorkers; i++) g_workers.emplace_back(WorkerLoop);
}

bool ShelfViewShutdown(DWORD timeoutMs)
{
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_stop = true;
        g_jobs.clear();
    }
    g_wake.notify_all();
    const DWORD start = GetTickCount();
    for (auto& t : g_workers)
    {
        if (!t.joinable()) continue;
        const DWORD used = GetTickCount() - start;
        if (used >= timeoutMs || WaitForSingleObject(t.native_handle(), timeoutMs - used) != WAIT_OBJECT_0) return false;
        t.join();
    }
    g_workers.clear();
    return true;
}

// === 画面 ===
static const BookshelfCategory* FindCategory(const std::wstring& id)
{
    for (auto& c : BookshelfGetCategories())
        if (c.id == id) return &c;
    return nullptr;
}

static std::wstring DisplayName(const BookshelfItem& item)
{
    // 書庫は拡張子を外して本の名前らしく
    if (IsArchiveFile(item.path))
    {
        std::wstring n = item.name;
        const wchar_t* ext = PathFindExtensionW(n.c_str());
        if (ext && *ext) n.resize(ext - n.c_str());
        return n;
    }
    return item.name;
}

// 明暗にかかわらず、ビューアーと同じ黒い地に白い文字
constexpr COLORREF kShelfBack = RGB(0, 0, 0);
constexpr COLORREF kShelfText = RGB(255, 255, 255);
constexpr COLORREF kShelfDimText = RGB(150, 150, 150);
constexpr BYTE kPlaceholderGray = 0x38;

// 1行に入る数は変えずに、余った幅を表紙の間に配る（左に寄せず、横いっぱいに均等に並べる）
static void FitSpacing()
{
    if (!g_list || g_minSpacingX <= 0) return;
    RECT rc;
    GetClientRect(g_list, &rc);
    const int w = rc.right - rc.left;
    if (w <= 0) return;
    // 1行に満たない時は、その数で幅を分ける（棚の一覧が3つだけの時なども左に寄らない）
    const int cols = std::max(1, std::min(w / g_minSpacingX, (int)g_rows.size()));
    const int sx = std::max(g_minSpacingX, w / cols);
    if (sx == g_spacingX) return;
    g_spacingX = sx;
    ListView_SetIconSpacing(g_list, sx, g_spacingY);
    ListView_Arrange(g_list, LVA_DEFAULT);
}

// === 表紙の星 ===
// 星を付けられる行なら、そのパス（棚の表紙・書庫の中の物は空）
static std::wstring RatablePath(int row)
{
    if (row < 0 || row >= (int)g_rows.size()) return L"";
    const std::wstring& key = g_rows[row].key;
    return key.compare(0, 4, L"CAT:") == 0 || (key.find(kArchiveSep) != std::wstring::npos && !IsInnerArchivePlace(key)) ? std::wstring() : key;
}

static void FillDark(HDC dc, const RECT& rc, BYTE alpha)
{
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, 1, 1);
    HGDIOBJ old = SelectObject(mem, bmp);
    SetPixel(mem, 0, 0, RGB(0, 0, 0));
    AlphaBlend(dc, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, mem, 0, 0, 1, 1, { AC_SRC_OVER, 0, alpha, 0 });
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
}

// 星の付いている表紙の左下に、小さく「★3」と重ねる（ここでは見せるだけ。乗せて付ける形は、ユーザーの判断で外した）
static void DrawRating(HDC dc, int row)
{
    const int rating = RatingShownOf(RatablePath(row));
    RECT icon = {};
    if (rating <= 0 || !ListView_GetItemRect(g_list, row, &icon, LVIR_ICON)) return;
    const int left = (icon.left + icon.right - g_coverW) / 2;
    const int bottom = icon.top + MulDiv(2, GetDpiForWindow(g_list), 96) + g_coverH;
    const std::wstring text = L"★" + std::to_wstring(rating);
    HGDIOBJ old = SelectObject(dc, g_font ? (HGDIOBJ)g_font : GetStockObject(DEFAULT_GUI_FONT));
    SIZE sz = {};
    GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &sz);
    RECT rc = { left, bottom - sz.cy - 4, left + sz.cx + 10, bottom };
    FillDark(dc, rc, 175);
    const int mode = SetBkMode(dc, TRANSPARENT);
    const COLORREF color = SetTextColor(dc, RGB(255, 200, 40));
    DrawTextW(dc, text.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SetTextColor(dc, color);
    SetBkMode(dc, mode);
    SelectObject(dc, old);
}

void ShelfViewRatingsChanged()
{
    if (g_list && g_open) InvalidateRect(g_list, nullptr, FALSE);
}

bool ShelfViewRatingTarget(std::wstring& path)
{
    path.clear();
    if (!g_list || !g_open || g_archiveMode || !ShelfViewShouldShow() || !IsWindowVisible(g_list)) return false;
    path = RatablePath(ListView_GetNextItem(g_list, -1, LVNI_FOCUSED));
    return true;
}

// 中身が無い時の案内を自分で描く（黒い地では標準の案内の文字が見えないことがある）
static LRESULT CALLBACK ShelfListProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    if (msg == WM_PAINT && ListView_GetItemCount(hwnd) == 0)
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        HBRUSH br = CreateSolidBrush(kShelfBack);
        FillRect(dc, &rc, br);
        DeleteObject(br);
        HGDIOBJ oldFont = SelectObject(dc, (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, kShelfDimText);
        const wchar_t* key = g_historyMode ? L"history.empty" : g_starsMode ? L"stars.empty" : g_folderMode ? L"folder.empty" : g_categoryId.empty() ? L"shelf.none" : L"shelf.empty";
        const std::wstring& text = I18nGet(key);
        DrawTextW(dc, text.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, oldFont);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_ERASEBKGND && ListView_GetItemCount(hwnd) == 0) return 1;
    if (msg == WM_TIMER && wParam == kRetryTimer)
    {
        // 作れなかった行を描き直す。まだ見えていれば LVN_GETDISPINFO で頼み直す
        KillTimer(hwnd, kRetryTimer);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    if (msg == WM_TIMER && wParam == kSaveSizeTimer)
    {
        KillTimer(hwnd, kSaveSizeTimer);
        AppSettings s;
        LoadSettings(s);
        if (s.shelfCoverWidth != g_coverBase)
        {
            s.shelfCoverWidth = g_coverBase;
            SaveSettings(s);
            InvalidateSettingsCache();
        }
        return 0;
    }
    if (msg == WM_SIZE)
    {
        const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        FitSpacing(); // 縦のスクロールバーが出入りした時も、ここで合わせ直す
        return r;
    }
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, ShelfListProc, id);
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static void EnsureWindow(HWND parent)
{
    if (g_list) return;
    g_notify = parent; // 知らせはメインの窓へ。置く場所は、ビューアーを切り離していればその窓
    g_list = CreateWindowExW(0, WC_LISTVIEWW, nullptr,
        WS_CHILD | WS_CLIPSIBLINGS | LVS_ICON | LVS_SINGLESEL | LVS_AUTOARRANGE | LVS_OWNERDATA,
        0, 0, 100, 100, RightPaneParent(), nullptr, (HINSTANCE)GetWindowLongPtrW(parent, GWLP_HINSTANCE), nullptr);
    SendMessageW(g_list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_DOUBLEBUFFER);
    SetWindowTheme(g_list, L"DarkMode_Explorer", nullptr); // 黒い地に合う選択の色とスクロールバー
    ListView_SetBkColor(g_list, kShelfBack);
    ListView_SetTextBkColor(g_list, kShelfBack);
    ListView_SetTextColor(g_list, kShelfText);
    SetWindowSubclass(g_list, ShelfListProc, 0x5348, 0);
}

// 今並べるもの。並び順は左のツリーの並び替えに合わせる（棚の一覧は名前順で向きだけ、本とフォルダの中身は
// ツリーと同じ比べ方）。フォルダの中身はファイル一覧と同じ絞り込み
static std::vector<ShelfRow> CollectRows()
{
    std::vector<ShelfRow> rows;
    if (g_historyMode)
    {
        // 履歴は左の一覧と同じく新しい順。開く時はそのパスを NavigateTo に渡す（左の絞り込みは★と同じく掛けない）
        for (const HistoryEntry& e : HistoryGetAll()) rows.push_back({ e.name, e.path, e.path });
    }
    else if (g_starsMode)
    {
        // 本棚と同じ形: 一番上は段の一覧（中身のある段だけ。絵は1つ目の表紙）、段の中はツリーと同じ並び
        for (const BookshelfCategory& c : StarsAsShelves())
        {
            if (g_starsRating >= 0 && c.id != StarShelfId(g_starsRating)) continue;
            std::vector<TreeSortItem> keys;
            for (auto& item : c.items) keys.push_back(MakeTreeSortItem(item.name, item.path));
            std::stable_sort(keys.begin(), keys.end(), TreeShelfItemLess);
            if (g_starsRating >= 0)
                for (auto& k : keys) rows.push_back({ k.name, k.path, k.path });
            else if (!keys.empty())
                rows.push_back({ c.name + L" (" + std::to_wstring(keys.size()) + L")", L"CAT:" + c.id, keys[0].path });
        }
    }
    else if (g_archiveMode && !g_app.nav.archiveFolders)
    {
        // 書庫の中身はページの順（ビューアーで送る順）に並べる。名前は書庫の中のパス
        rows.reserve(g_app.nav.viewableFiles.size());
        for (auto& path : g_app.nav.viewableFiles)
        {
            std::wstring arc, entry;
            rows.push_back({ SplitArchivePath(path, arc, entry) ? entry : path, path, path });
        }
    }
    else if (g_folderMode) // ディスクのフォルダか、中に書庫がある書庫（フォルダの形で見せる）
    {
        std::vector<TreeSortItem> keys;
        keys.reserve(g_app.nav.fileItems.size());
        for (auto& item : g_app.nav.fileItems)
            keys.push_back({ item.name, item.fullPath, item.isDirectory, item.lastWriteTime, item.fileSize });
        std::stable_sort(keys.begin(), keys.end(), TreeSortLess);
        rows.reserve(keys.size());
        for (auto& k : keys) rows.push_back({ k.name, k.path, k.path });
    }
    else if (g_categoryId.empty())
    {
        std::vector<const BookshelfCategory*> cats;
        for (auto& c : BookshelfGetCategories()) cats.push_back(&c);
        const bool desc = GetTreeSortDescending();
        std::stable_sort(cats.begin(), cats.end(), [desc](const BookshelfCategory* a, const BookshelfCategory* b) {
            const int cmp = NaturalPathCompare(a->name, b->name);
            return desc ? cmp > 0 : cmp < 0;
        });
        for (auto* c : cats)
        {
            wchar_t count[64];
            swprintf_s(count, I18nGet(L"shelf.books").c_str(), (int)c->items.size());
            // 棚の絵は1冊目の表紙
            rows.push_back({ c->name + L" (" + count + L")", L"CAT:" + c->id, c->items.empty() ? L"" : c->items[0].path });
        }
    }
    else if (const BookshelfCategory* cat = FindCategory(g_categoryId))
    {
        std::vector<std::pair<TreeSortItem, std::wstring>> keys; // 並べる鍵と、出す名前
        keys.reserve(cat->items.size());
        for (auto& item : cat->items) keys.emplace_back(MakeTreeSortItem(item.name, item.path), DisplayName(item));
        std::stable_sort(keys.begin(), keys.end(), [](auto& a, auto& b) { return TreeShelfItemLess(a.first, b.first); });
        rows.reserve(keys.size());
        for (auto& k : keys) rows.push_back({ k.second, k.first.path, k.first.path });
    }
    return rows;
}

static std::vector<std::wstring> SignatureOf(const std::vector<ShelfRow>& rows)
{
    std::vector<std::wstring> sig;
    sig.reserve(rows.size());
    for (auto& r : rows) sig.push_back(r.name + L"\n" + r.key + L"\n" + r.coverPath);
    return sig;
}

// 作るよう頼んだ仕事と、手元の絵をすべて捨てる（行の並びが変わった時）
static void DropCovers()
{
    ++g_generation;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_jobs.clear();
    }
    g_requested.clear();
    g_failures.clear();
    g_rowSlot.clear();
    g_slotRow.clear();
    g_slotTick.clear();
    if (g_images) ImageList_SetImageCount(g_images, 1); // 0 番の四角だけ残す
}

static void Rebuild(bool resetScroll)
{
    if (!g_list) return;
    g_rows = CollectRows();
    g_signature = SignatureOf(g_rows);
    DropCovers();

    const UINT dpi = GetDpiForWindow(g_list);
    if (g_coverBase <= 0) g_coverBase = GetCachedSettings().shelfCoverWidth;
    const int coverW = MulDiv(g_coverBase, dpi, 96), coverH = MulDiv(g_coverBase * 7 / 5, dpi, 96);

    // 名前の文字: ファイル一覧の文字を太字で 1.25 倍に（文字の大きさの設定に付いていく）
    int lineH = MulDiv(20, dpi, 96);
    {
        LOGFONTW lf = {};
        HFONT base = g_app.wnd.hwndList ? (HFONT)SendMessageW(g_app.wnd.hwndList, WM_GETFONT, 0, 0) : nullptr;
        if (!base || !GetObjectW(base, sizeof(lf), &lf))
            SystemParametersInfoForDpi(SPI_GETICONTITLELOGFONT, sizeof(lf), &lf, 0, dpi);
        lf.lfHeight = lf.lfHeight * 5 / 4;
        lf.lfWeight = FW_BOLD;
        if (HFONT f = CreateFontIndirectW(&lf))
        {
            SendMessageW(g_list, WM_SETFONT, (WPARAM)f, FALSE);
            if (g_font) DeleteObject(g_font);
            g_font = f;
            HDC dc = GetDC(g_list);
            HGDIOBJ o = SelectObject(dc, f);
            TEXTMETRICW tm = {};
            if (GetTextMetricsW(dc, &tm)) lineH = tm.tmHeight;
            SelectObject(dc, o);
            ReleaseDC(g_list, dc);
        }
    }

    if (!g_images || coverW != g_coverW || coverH != g_coverH)
    {
        g_coverW = coverW;
        g_coverH = coverH;
        HIMAGELIST old = g_images;
        g_images = ImageList_Create(g_coverW, g_coverH, ILC_COLOR32, 1, 16);
        // 0 番: 絵ができるまで（絵の無いものでは、ずっと）の暗い灰色の四角
        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = g_coverW; bmi.bmiHeader.biHeight = -g_coverH;
        bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32;
        void* bits = nullptr;
        if (HBITMAP ph = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0))
        {
            // 不透明に塗る（透明度まで同じ値で埋めると、黒い地に混ざってほぼ黒になる）
            constexpr DWORD gray = 0xFF000000u | (kPlaceholderGray << 16) | (kPlaceholderGray << 8) | kPlaceholderGray;
            std::fill_n((DWORD*)bits, (size_t)g_coverW * g_coverH, gray);
            ImageList_Add(g_images, ph, nullptr);
            DeleteObject(ph);
        }
        ListView_SetImageList(g_list, g_images, LVSIL_NORMAL);
        if (old) ImageList_Destroy(old);
    }
    const int padX = MulDiv(32, dpi, 96), textH = lineH * 2 + MulDiv(16, dpi, 96); // 名前は2行まで
    g_minSpacingX = g_coverW + padX;
    g_spacingY = g_coverH + textH;
    g_spacingX = 0;
    ListView_SetIconSpacing(g_list, g_minSpacingX, g_spacingY);

    if (resetScroll)
    {
        ListView_SetItemCountEx(g_list, 0, 0);
        ListView_SetItemCountEx(g_list, (int)g_rows.size(), 0);
        if (!g_rows.empty()) ListView_EnsureVisible(g_list, 0, FALSE);
    }
    else
        ListView_SetItemCountEx(g_list, (int)g_rows.size(), LVSICF_NOSCROLL);
    FitSpacing();
    InvalidateRect(g_list, nullptr, TRUE);
}

// 今見えている行の範囲を書き留める（前後1段は見えているものとみなす）
static void UpdateVisibleRange()
{
    const int count = (int)g_rows.size();
    RECT client = {}, first = {};
    if (!g_list || count == 0 || g_spacingX <= 0 || g_spacingY <= 0 || !GetClientRect(g_list, &client)
        || !ListView_GetItemRect(g_list, 0, &first, LVIR_BOUNDS))
    {
        g_visFirst = 0; g_visLast = INT_MAX;
        return;
    }
    const int cols = std::max(1, (int)(client.right / g_spacingX));
    const int top = std::max(0, (int)(-first.top / g_spacingY) - 1);
    const int bottom = (int)((client.bottom - first.top) / g_spacingY) + 1;
    g_visFirst = top * cols;
    g_visLast = (bottom + 1) * cols - 1;
}

// 見えた行の絵を頼む
static void RequestCover(int row)
{
    if (row < 0 || row >= (int)g_rows.size() || g_rows[row].coverPath.empty()) return;
    if (!g_requested.insert(row).second) return;
    {
        // 書庫の中のファイル（書庫|中）は、書庫の置き場所で HDD かを見る
        const std::wstring& cover = g_rows[row].coverPath;
        const std::wstring onDisk = cover.substr(0, cover.find(kArchiveSep));
        std::lock_guard<std::mutex> lock(g_mutex);
        g_jobs.push_back({ g_generation.load(), row, cover, g_coverW, g_coverH, kShelfBack,
                           IsSeekPenaltyDrive(onDisk) });
        while (g_jobs.size() > kMaxQueued)
        {
            g_requested.erase(g_jobs.front().row); // また見えたら頼み直す
            g_jobs.pop_front();
        }
    }
    StartWorkers();
    g_wake.notify_one();
}

// できた絵を置き場に入れる。置き場が一杯なら、一番長く描いていない絵と入れ替える
static void StoreCover(int row, HBITMAP bmp)
{
    int slot = -1;
    if (auto it = g_rowSlot.find(row); it != g_rowSlot.end()) slot = it->second;
    else if ((int)g_slotRow.size() < kMaxSlots)
    {
        if (ImageList_Add(g_images, bmp, nullptr) < 0) return;
        g_slotRow.push_back(row);
        g_slotTick.push_back(++g_tick);
        slot = (int)g_slotRow.size();
        g_rowSlot[row] = slot;
        return;
    }
    else
    {
        size_t lru = 0;
        for (size_t i = 1; i < g_slotTick.size(); i++)
            if (g_slotTick[i] < g_slotTick[lru]) lru = i;
        slot = (int)lru + 1;
        const int oldRow = g_slotRow[lru];
        g_rowSlot.erase(oldRow);
        g_requested.erase(oldRow); // また見えたら作り直す
        g_slotRow[lru] = row;
        g_rowSlot[row] = slot;
        if (oldRow >= 0 && oldRow < (int)g_rows.size()) ListView_RedrawItems(g_list, oldRow, oldRow);
    }
    ImageList_Replace(g_images, slot, bmp, nullptr);
    g_slotTick[slot - 1] = ++g_tick;
}

void ShelfViewOpen(HWND parent, const std::wstring& categoryId)
{
    EnsureWindow(parent);
    // 閉じていても同じ場所なら、手元の絵とスクロール位置をそのまま使う
    const bool same = !g_rows.empty() && !g_folderMode && !g_starsMode && !g_historyMode && g_categoryId == categoryId;
    g_folderMode = false;
    g_archiveMode = false;
    g_starsMode = false;
    g_historyMode = false;
    g_folder.clear();
    g_categoryId = categoryId;
    if (!categoryId.empty()) g_lastCategory = categoryId;
    g_open = true;
    if (!same || SignatureOf(CollectRows()) != g_signature) Rebuild(!same);
}

void ShelfViewOpenFolder(HWND parent, const std::wstring& folder)
{
    EnsureWindow(parent);
    const bool same = !g_rows.empty() && g_folderMode && !g_archiveMode && _wcsicmp(g_folder.c_str(), folder.c_str()) == 0;
    const bool wasOpen = g_open;
    g_folderMode = true;
    g_archiveMode = false;
    g_starsMode = false;
    g_historyMode = false;
    g_folder = folder;
    g_categoryId.clear();
    g_open = true;
    if (!same || SignatureOf(CollectRows()) != g_signature) Rebuild(!same);
    if (!wasOpen || !same) LayoutChildren(parent);
}

void ShelfViewOpenArchive(HWND parent, const std::wstring& archive)
{
    EnsureWindow(parent);
    const bool same = !g_rows.empty() && g_archiveMode && _wcsicmp(g_folder.c_str(), archive.c_str()) == 0;
    const bool wasOpen = g_open;
    g_folderMode = true;
    g_archiveMode = true;
    g_starsMode = false;
    g_historyMode = false;
    g_folder = archive;
    g_categoryId.clear();
    g_open = true;
    if (!same || SignatureOf(CollectRows()) != g_signature) Rebuild(!same);
    if (!wasOpen || !same) LayoutChildren(parent);
}

void ShelfViewOpenStars(HWND parent, int rating)
{
    EnsureWindow(parent);
    const bool same = !g_rows.empty() && g_starsMode && g_starsRating == rating;
    g_starsRating = rating;
    g_folderMode = false;
    g_archiveMode = false;
    g_starsMode = true;
    g_historyMode = false;
    g_folder.clear();
    g_categoryId.clear();
    g_open = true;
    if (!same || SignatureOf(CollectRows()) != g_signature) Rebuild(!same);
}

void ShelfViewOpenHistory(HWND parent)
{
    EnsureWindow(parent);
    const bool same = !g_rows.empty() && g_historyMode;
    g_folderMode = false;
    g_archiveMode = false;
    g_starsMode = false;
    g_historyMode = true;
    g_folder.clear();
    g_categoryId.clear();
    g_open = true;
    if (!same || SignatureOf(CollectRows()) != g_signature) Rebuild(!same);
}

void ShelfViewResort()
{
    // 左のツリーの並び替えが変わった。中身が同じ並びなら作り直さない
    if (g_open && SignatureOf(CollectRows()) != g_signature) Rebuild(false);
}

void ShelfViewSyncFolder()
{
    if (!g_open || !g_folderMode) return;
    if (g_archiveMode)
    {
        if (!g_app.nav.inArchiveMode || _wcsicmp(g_app.nav.currentArchive.c_str(), g_folder.c_str()) != 0) return;
    }
    else if (g_app.nav.inArchiveMode || _wcsicmp(g_app.nav.currentFolder.c_str(), g_folder.c_str()) != 0) return;
    // 並び替え・絞り込み・フォルダの変化。中身が同じなら作り直さない
    if (SignatureOf(CollectRows()) != g_signature) Rebuild(false);
}

void ShelfViewClose(bool relayout)
{
    if (!g_open) return;
    g_open = false;
    ++g_generation;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_jobs.clear();
    }
    g_requested.clear(); // 手元の絵は残す（同じ所に戻った時に作り直さない）
    if (g_list) ShowWindow(g_list, SW_HIDE);
    if (relayout && g_notify) LayoutChildren(g_notify);
}

bool ShelfViewShouldShow()
{
    if (g_open && g_archiveMode) return true; // 書庫の中身はツリーのどのモードでも出す
    if (g_open && g_starsMode) return GetTreeMode() == 3; // ★の並びは★モードの間だけ
    if (g_open && g_historyMode) return GetTreeMode() == 2; // 履歴の並びは履歴モードの間だけ
    return g_open && (g_folderMode ? GetTreeMode() == 0 : GetTreeMode() == 1);
}

bool ShelfViewIsFolder() { return g_open && g_folderMode; }
bool ShelfViewIsArchive() { return g_open && g_archiveMode; }
int ShelfViewCoverWidth() { return g_coverBase; }

void ShelfViewZoom(int steps, POINT screenPt)
{
    if (!g_open || !g_list || steps == 0) return;
    if (g_coverBase <= 0) g_coverBase = GetCachedSettings().shelfCoverWidth;
    double w = g_coverBase;
    for (int i = 0; i < std::abs(steps); i++) w = steps > 0 ? w * 1.1 : w / 1.1;
    const int next = std::clamp((int)(w + 0.5), kShelfCoverMin, kShelfCoverMax);
    if (next == g_coverBase) return;

    // マウスの下のサムネイル（なければ選んでいるもの）を、変えた後も見える所に置く
    LVHITTESTINFO ht = {};
    ht.pt = screenPt;
    ScreenToClient(g_list, &ht.pt);
    int keep = ListView_HitTest(g_list, &ht);
    if (keep < 0) keep = ListView_GetNextItem(g_list, -1, LVNI_FOCUSED);

    g_coverBase = next;
    Rebuild(false);
    if (keep >= 0) ListView_EnsureVisible(g_list, keep, FALSE);
    SetTimer(g_list, kSaveSizeTimer, 500, nullptr);
}
std::wstring ShelfViewListPath() { return g_open && g_folderMode ? g_folder : L""; }

void ShelfViewRefresh()
{
    if (!g_open || g_folderMode) return;
    if (g_starsMode && g_starsRating == 0 && StarsInDisplayOrder(0).empty()) { ShelfViewGoUp(); return; } // 未評価の段が消えた
    if (g_starsMode || g_historyMode)
    {
        if (SignatureOf(CollectRows()) != g_signature) Rebuild(false); // ★を付けた・外した、履歴を消した
        return;
    }
    if (!g_categoryId.empty() && !FindCategory(g_categoryId))
    {
        ShelfViewGoUp(); // 見ていた棚が消えた
        return;
    }
    // ツリーを作り直すと選択が外れるので、今の階層に合わせ直す
    SelectBookshelfNode(g_categoryId.empty() ? L"BOOKSHELF_ROOT" : L"CAT:" + g_categoryId);
    // 中身が同じなら作り直さない（絵を作り直すとちらつく）
    if (SignatureOf(CollectRows()) != g_signature) Rebuild(false);
}

void ShelfViewGoUp()
{
    if (!g_open || g_folderMode || g_historyMode || (g_starsMode ? g_starsRating < 0 : g_categoryId.empty())) return;
    SelectBookshelfNode(L"BOOKSHELF_ROOT");
    ShowShelfLevel(L"");
}

bool ShelfViewReturnToShelf()
{
    if ((g_open && !g_archiveMode) || !IsShelfTreeMode(GetTreeMode())) return false; // 書庫の中身の並びからも棚へ戻る
    if (GetTreeMode() == 3)
    {
        const std::wstring open = g_app.nav.inArchiveMode ? ArchiveOfPlace(g_app.nav.currentArchive) : g_app.nav.shownFile;
        if (!StarsHas(open)) return false;
        ShowStarsScreen(true, StarsRatingOf(open));
        return true;
    }
    const std::wstring& book = g_app.nav.inArchiveMode ? g_app.nav.currentArchive : g_app.nav.currentFolder;
    if (book.empty()) return false;
    auto holds = [&book](const BookshelfCategory& c) {
        for (auto& item : c.items)
            if (_wcsicmp(item.path.c_str(), book.c_str()) == 0) return true;
        return false;
    };
    // 最後に見ていた棚に入っていればそこへ、なければ入っている最初の棚へ
    std::wstring target;
    if (const BookshelfCategory* last = FindCategory(g_lastCategory); last && holds(*last)) target = last->id;
    for (auto& c : BookshelfGetCategories())
        if (target.empty() && holds(c)) target = c.id;
    if (target.empty()) return false;
    SelectBookshelfNode(L"CAT:" + target);
    ShowShelfLevel(target);
    return true;
}

bool ShelfViewReturnToFolder()
{
    if (g_open || GetTreeMode() != 0 || g_app.nav.inArchiveMode || g_app.nav.currentFolder.empty()) return false;
    const std::wstring shown = g_app.nav.shownFile;
    if (shown.empty() && !g_app.nav.isMediaMode) return false;
    ExitMediaMode();
    ShelfViewOpenFolder(g_notify ? g_notify : g_app.wnd.hwndMain, g_app.nav.currentFolder);
    SetMainTitle(g_app.nav.currentFolder); // 見ていたファイルの名前を残さない
    // 見ていたものの所へ送る
    for (int i = 0; i < (int)g_rows.size(); i++)
    {
        if (_wcsicmp(g_rows[i].key.c_str(), shown.c_str()) != 0) continue;
        ListView_SetItemState(g_list, i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(g_list, i, FALSE);
        break;
    }
    return true;
}

bool ShelfViewReturnToArchive(bool force)
{
    if (!g_app.nav.inArchiveMode || g_app.nav.currentArchive.empty()) return false;
    if (g_open) return g_archiveMode && _wcsicmp(g_folder.c_str(), g_app.nav.currentArchive.c_str()) == 0; // もう並んでいる
    if (!force && !GetCachedSettings().archiveOpenList) return false;
    const std::wstring shown = g_app.nav.shownFile;
    if (shown.empty() && !g_app.nav.isMediaMode && !force) return false;
    ExitMediaMode();
    ShelfViewOpenArchive(g_notify ? g_notify : g_app.wnd.hwndMain, g_app.nav.currentArchive);
    SetMainTitle(g_app.nav.currentArchive); // 見ていたページの名前を残さない
    // 見ていたページの所へ送る
    for (int i = 0; i < (int)g_rows.size(); i++)
    {
        if (_wcsicmp(g_rows[i].key.c_str(), shown.c_str()) != 0) continue;
        ListView_SetItemState(g_list, i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(g_list, i, FALSE);
        break;
    }
    return true;
}

bool ShelfViewIsOpen() { return g_open; }

bool IsShelfPlace(const std::wstring& place) { return place.compare(0, 6, L"SHELF:") == 0; }
std::wstring ShelfViewPlace()
{
    if (!g_open || g_folderMode) return L"";
    return g_historyMode ? L"HISTORY:" : g_starsMode ? L"STARS:" + (g_starsRating < 0 ? std::wstring() : std::to_wstring(g_starsRating)) : L"SHELF:" + g_categoryId;
}
bool IsStarsPlace(const std::wstring& place) { return place.compare(0, 6, L"STARS:") == 0; }
int StarsPlaceRating(const std::wstring& place)
{
    return IsStarsPlace(place) && place.size() == 7 && place[6] >= L'0' && place[6] <= L'5' ? place[6] - L'0' : -1;
}
bool IsHistoryPlace(const std::wstring& place) { return place == L"HISTORY:"; }

bool ShelfPlaceExists(const std::wstring& place)
{
    if (!IsShelfPlace(place)) return false;
    return place.size() == 6 || FindCategory(place.substr(6)) != nullptr;
}

std::wstring ShelfPlaceName(const std::wstring& place)
{
    std::wstring name = I18nGet(L"ui.bookshelf");
    if (place.size() > 6)
        if (const BookshelfCategory* c = FindCategory(place.substr(6))) name += L" > " + c->name;
    return name;
}
std::wstring ShelfViewCategory() { return g_open && !g_folderMode && !g_starsMode && !g_historyMode ? g_categoryId : L""; }
HWND ShelfViewWindow() { return g_list; }

void ShelfViewOnCoverDone(WPARAM wParam, LPARAM lParam)
{
    auto* r = (ShelfCoverResult*)lParam;
    if (!r) return;
    if ((unsigned)wParam == g_generation.load() && g_open && g_images && g_list
        && r->row >= 0 && r->row < (int)g_rows.size())
    {
        if (r->skipped)
        {
            // 通り過ぎたので作らなかった。また見えた時に頼み直す（今見えていれば描き直しで頼み直す）
            g_requested.erase(r->row);
            ListView_RedrawItems(g_list, r->row, r->row);
        }
        else if (r->bmp)
        {
            g_failures.erase(r->row);
            StoreCover(r->row, r->bmp);
            ListView_RedrawItems(g_list, r->row, r->row);
        }
        else if (++g_failures[r->row] <= kMaxRetries)
        {
            // 頼み済みの印を外し、少し後に描き直して頼み直す（すぐだと同じ理由でまた失敗する）。
            // 絵の作れない種類のファイルは、数回で諦めて灰色の四角のままにする
            g_requested.erase(r->row);
            SetTimer(g_list, kRetryTimer, 1500, nullptr);
        }
    }
    if (r->bmp) DeleteObject(r->bmp);
    delete r;
}

static std::wstring RowKey(int item)
{
    return (item >= 0 && item < (int)g_rows.size()) ? g_rows[item].key : L"";
}

static bool IsShelfKey(const std::wstring& key) { return key.size() > 4 && key.compare(0, 4, L"CAT:") == 0; }

// 行の右クリックメニュー（棚の表紙と空いた所には出さない）
static void ShowRowMenu(int item, POINT screenPt)
{
    if (!GetCachedSettings().viewerContextMenu) return; // 設定で出さない（初期。ビューアーと共通の設定）
    const std::wstring key = RowKey(item);
    if (key.empty() || IsShelfKey(key)) return;
    const std::wstring catId = g_folderMode ? L"" : g_categoryId; // メニューの間に変わってもよいように
    ShowFileContextMenu(g_notify, key, screenPt, catId);
    if (!g_folderMode) ShelfViewRefresh(); // 本棚から外した時など（フォルダは一覧の更新で合わせる）
}

// 棚なら中に入る。フォルダなら中を並べ直し、書庫は本として開き、画像・動画はビューアーで開く
static void Activate(const std::wstring& key)
{
    if (key.empty()) return;
    if (IsShelfKey(key))
    {
        SelectBookshelfNode(key);
        ShowShelfLevel(key.substr(4));
        return;
    }
    if (g_folderMode)
    {
        auto it = g_app.nav.viewableFileIndex.find(ToLowerW(key));
        if (it != g_app.nav.viewableFileIndex.end())
        {
            // 戻るボタンでこの並びに戻れるように記録する（↓↑で次々に見る時は記録しない）
            g_app.nav.historyBack.push_back(L"VIEW:" + g_folder);
            g_app.nav.historyForward.clear();
            NavUpdateButtons();
            GoToFile(it->second);
            return;
        }
        // 並びに無い画像・動画はここからは開かない。書庫はそのまま、それ以外はフォルダとして NavigateTo に任せる
        // （ディスクに触って種類を確かめると、止まった HDD を待つ。無ければ NavigateTo で何も起こらない）
        if (!IsArchiveFile(key) && (IsImageFile(key) || IsMediaFile(key))) return;
    }
    NavigateTo(key);
}

bool ShelfViewNotify(LPNMHDR pnm, LRESULT& result)
{
    if (!g_list || pnm->hwndFrom != g_list) return false;
    result = 0;
    switch (pnm->code)
    {
    case LVN_GETDISPINFOW:
    {
        auto* di = (NMLVDISPINFOW*)pnm;
        const int row = di->item.iItem;
        if (row < 0 || row >= (int)g_rows.size()) return true;
        if (di->item.mask & LVIF_TEXT)
            wcsncpy_s(di->item.pszText, di->item.cchTextMax, g_rows[row].name.c_str(), _TRUNCATE);
        if (di->item.mask & LVIF_IMAGE)
        {
            auto it = g_rowSlot.find(row);
            if (it != g_rowSlot.end())
            {
                di->item.iImage = it->second;
                g_slotTick[it->second - 1] = ++g_tick;
            }
            else
            {
                di->item.iImage = 0;
                UpdateVisibleRange();
                RequestCover(row);
            }
        }
        return true;
    }
    case NM_CUSTOMDRAW:
    {
        auto* cd = (NMLVCUSTOMDRAW*)pnm;
        if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) result = CDRF_NOTIFYITEMDRAW;
        else if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) result = CDRF_NOTIFYPOSTPAINT;
        else if (cd->nmcd.dwDrawStage == CDDS_ITEMPOSTPAINT) DrawRating(cd->nmcd.hdc, (int)cd->nmcd.dwItemSpec);
        return true;
    }
    case NM_CLICK: // 1回のクリックで開く
        Activate(RowKey(((LPNMITEMACTIVATE)pnm)->iItem));
        return true;
    case LVN_KEYDOWN:
    {
        const WORD key = ((LPNMLVKEYDOWN)pnm)->wVKey;
        if (key == VK_RETURN) Activate(RowKey(ListView_GetNextItem(g_list, -1, LVNI_FOCUSED)));
        else if (key == VK_BACK) { if (g_folderMode) NavigateUp(); else ShelfViewGoUp(); }
        return true;
    }
    case NM_RCLICK:
    {
        POINT pt;
        GetCursorPos(&pt);
        ShowRowMenu(((LPNMITEMACTIVATE)pnm)->iItem, pt);
        return true;
    }
    }
    return false;
}

void ShelfViewContextMenuAt(POINT screenPt)
{
    if (!g_open || !g_list) return;
    LVHITTESTINFO ht = {};
    ht.pt = screenPt;
    ScreenToClient(g_list, &ht.pt);
    const int row = ListView_HitTest(g_list, &ht);
    // 一覧が自分で右クリックを受けた時と同じく、その行を選ぶ
    if (row >= 0)
    {
        ListView_SetItemState(g_list, -1, 0, LVIS_SELECTED);
        ListView_SetItemState(g_list, row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
    ShowRowMenu(row, screenPt);
}
