#include "shelfview.h"
#include "bookshelf.h"
#include "context_menu.h"
#include "filelist.h"
#include "archive.h"
#include "i18n.h"
#include "nav.h"
#include "theme.h"
#include "window.h"
#include "tree.h"
#include "natural_sort.h"
#include <uxtheme.h>
#include <algorithm>
#include <commctrl.h>
#include <shlwapi.h>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

#pragma comment(lib, "msimg32.lib") // AlphaBlend

// === 状態（UI スレッドだけが触る） ===
static HWND g_list = nullptr;
static HIMAGELIST g_images = nullptr;
static bool g_open = false;
static std::wstring g_categoryId; // 空なら棚の一覧
static std::wstring g_lastCategory; // 最後に中を見た棚（↑で本から戻る先を選ぶ）
static HFONT g_font = nullptr; // 名前の文字（一覧の文字を太く大きく）
static std::vector<std::wstring> g_paths; // 行（lParam）→ 本のパス、または棚の一覧では "CAT:" + 棚の id
static std::vector<std::wstring> g_signature; // 中身が変わったかを見るための並び
static int g_coverW = 0, g_coverH = 0;

// === 表紙を作る作業スレッド ===
struct ShelfCoverJob { unsigned gen; int row; std::wstring path; int cx, cy; COLORREF bk; };
struct ShelfCoverResult { int row; HBITMAP bmp; };

static std::mutex g_mutex;
static std::condition_variable g_wake;
static std::deque<ShelfCoverJob> g_jobs;
static std::vector<std::thread> g_workers;
static std::atomic<bool> g_stop{false};
static std::atomic<unsigned> g_generation{0}; // 作り直すたびに増やし、古い結果を捨てる
static HWND g_notify = nullptr;
constexpr int kWorkers = 4;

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
            job = std::move(g_jobs.front());
            g_jobs.pop_front();
        }
        if (job.gen != g_generation.load()) continue; // 作り直した後の古い仕事
        HBITMAP bmp = MakePathThumbnail(job.path, job.cx, job.cy, g_stop, job.bk);
        if (bmp) bmp = FitToCover(bmp, job.cx, job.cy, job.bk);
        if (!bmp) continue;
        auto* r = new ShelfCoverResult{ job.row, bmp };
        if (g_stop.load() || job.gen != g_generation.load() ||
            !PostMessageW(g_notify, WM_SHELF_COVER_DONE, job.gen, (LPARAM)r))
        {
            DeleteObject(bmp);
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
        const std::wstring& text = I18nGet(g_categoryId.empty() ? L"shelf.none" : L"shelf.empty");
        DrawTextW(dc, text.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, oldFont);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_ERASEBKGND && ListView_GetItemCount(hwnd) == 0) return 1;
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, ShelfListProc, id);
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static void EnsureWindow(HWND parent)
{
    if (g_list) return;
    g_notify = parent;
    g_list = CreateWindowExW(0, WC_LISTVIEWW, nullptr,
        WS_CHILD | WS_CLIPSIBLINGS | LVS_ICON | LVS_SINGLESEL | LVS_AUTOARRANGE,
        0, 0, 100, 100, parent, nullptr, (HINSTANCE)GetWindowLongPtrW(parent, GWLP_HINSTANCE), nullptr);
    SendMessageW(g_list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_DOUBLEBUFFER);
    SetWindowTheme(g_list, L"DarkMode_Explorer", nullptr); // 黒い地に合う選択の色とスクロールバー
    ListView_SetBkColor(g_list, kShelfBack);
    ListView_SetTextBkColor(g_list, kShelfBack);
    ListView_SetTextColor(g_list, kShelfText);
    SetWindowSubclass(g_list, ShelfListProc, 0x5348, 0);
}

// 並べるもの1つ分
struct ShelfRow { std::wstring name, key, coverPath; };

// 今の階層に並べるもの。棚の一覧はツリーと同じ名前順、本は登録順
static std::vector<ShelfRow> CollectRows()
{
    std::vector<ShelfRow> rows;
    if (g_categoryId.empty())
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
        for (auto& item : cat->items) rows.push_back({ DisplayName(item), item.path, item.path });
    }
    return rows;
}

static std::vector<std::wstring> SignatureOf(const std::vector<ShelfRow>& rows)
{
    std::vector<std::wstring> sig;
    for (auto& r : rows) sig.push_back(r.name + L"\n" + r.key + L"\n" + r.coverPath);
    return sig;
}

static void Rebuild()
{
    if (!g_list) return;
    const std::vector<ShelfRow> rows = CollectRows();

    // 新しい世代にして、残っている仕事を捨てる
    const unsigned gen = ++g_generation;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_jobs.clear();
    }

    const UINT dpi = GetDpiForWindow(g_list);
    g_coverW = MulDiv(260, dpi, 96);
    g_coverH = MulDiv(364, dpi, 96);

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

    SendMessageW(g_list, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_list);
    HIMAGELIST old = g_images;
    g_images = ImageList_Create(g_coverW, g_coverH, ILC_COLOR32, (int)rows.size() + 1, 16);
    {
        // 0 番: 表紙ができるまで（空の棚では、ずっと）の暗い灰色の四角
        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = g_coverW; bmi.bmiHeader.biHeight = -g_coverH;
        bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32;
        void* bits = nullptr;
        if (HBITMAP ph = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0))
        {
            memset(bits, kPlaceholderGray, (size_t)g_coverW * g_coverH * 4);
            ImageList_Add(g_images, ph, nullptr);
            DeleteObject(ph);
        }
    }
    ListView_SetImageList(g_list, g_images, LVSIL_NORMAL);
    if (old) ImageList_Destroy(old);
    const int padX = MulDiv(32, dpi, 96), textH = lineH * 2 + MulDiv(16, dpi, 96); // 名前は2行まで
    ListView_SetIconSpacing(g_list, g_coverW + padX, g_coverH + textH);

    g_paths.clear();
    std::vector<ShelfCoverJob> jobs;
    for (auto& row : rows)
    {
        LVITEMW lvi = {};
        lvi.mask = LVIF_TEXT | LVIF_IMAGE | LVIF_PARAM;
        lvi.iItem = (int)g_paths.size();
        lvi.pszText = (LPWSTR)row.name.c_str();
        lvi.iImage = 0;
        lvi.lParam = (LPARAM)g_paths.size();
        ListView_InsertItem(g_list, &lvi);
        if (!row.coverPath.empty())
            jobs.push_back({ gen, (int)g_paths.size(), row.coverPath, g_coverW, g_coverH, kShelfBack });
        g_paths.push_back(row.key);
    }
    g_signature = SignatureOf(rows);
    SendMessageW(g_list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_list, nullptr, TRUE);

    if (!jobs.empty())
    {
        StartWorkers();
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            for (auto& j : jobs) g_jobs.push_back(std::move(j));
        }
        g_wake.notify_all();
    }
}

void ShelfViewOpen(HWND parent, const std::wstring& categoryId)
{
    EnsureWindow(parent);
    g_categoryId = categoryId;
    if (!categoryId.empty()) g_lastCategory = categoryId;
    g_open = true;
    Rebuild();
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
    if (g_list) ShowWindow(g_list, SW_HIDE);
    if (relayout && g_notify) LayoutChildren(g_notify);
}

void ShelfViewRefresh()
{
    if (!g_open) return;
    if (!g_categoryId.empty() && !FindCategory(g_categoryId))
    {
        ShelfViewGoUp(); // 見ていた棚が消えた
        return;
    }
    // ツリーを作り直すと選択が外れるので、今の階層に合わせ直す
    SelectBookshelfNode(g_categoryId.empty() ? L"BOOKSHELF_ROOT" : L"CAT:" + g_categoryId);
    // 中身が同じなら作り直さない（表紙を作り直すとちらつく）
    if (SignatureOf(CollectRows()) != g_signature) Rebuild();
}

void ShelfViewGoUp()
{
    if (!g_open || g_categoryId.empty()) return;
    SelectBookshelfNode(L"BOOKSHELF_ROOT");
    ShowShelfLevel(L"");
}

bool ShelfViewReturnToShelf()
{
    if (g_open || GetTreeMode() != 1) return false;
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

bool ShelfViewIsOpen() { return g_open; }

bool IsShelfPlace(const std::wstring& place) { return place.compare(0, 6, L"SHELF:") == 0; }
std::wstring ShelfViewPlace() { return g_open ? L"SHELF:" + g_categoryId : L""; }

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
std::wstring ShelfViewCategory() { return g_open ? g_categoryId : L""; }
HWND ShelfViewWindow() { return g_list; }

void ShelfViewOnCoverDone(WPARAM wParam, LPARAM lParam)
{
    auto* r = (ShelfCoverResult*)lParam;
    if (!r) return;
    if ((unsigned)wParam == g_generation.load() && g_open && g_images && g_list)
    {
        const int img = ImageList_Add(g_images, r->bmp, nullptr);
        if (img >= 0)
        {
            LVFINDINFOW fi = {};
            fi.flags = LVFI_PARAM;
            fi.lParam = r->row;
            const int idx = ListView_FindItem(g_list, -1, &fi);
            if (idx >= 0)
            {
                LVITEMW lvi = {};
                lvi.mask = LVIF_IMAGE;
                lvi.iItem = idx;
                lvi.iImage = img;
                ListView_SetItem(g_list, &lvi);
                ListView_RedrawItems(g_list, idx, idx);
            }
        }
    }
    DeleteObject(r->bmp);
    delete r;
}

static std::wstring RowKey(int item)
{
    if (item < 0) return L"";
    LVITEMW lvi = {};
    lvi.mask = LVIF_PARAM;
    lvi.iItem = item;
    if (!ListView_GetItem(g_list, &lvi)) return L"";
    return (lvi.lParam >= 0 && lvi.lParam < (LPARAM)g_paths.size()) ? g_paths[lvi.lParam] : L"";
}

static bool IsShelfKey(const std::wstring& key) { return key.size() > 4 && key.compare(0, 4, L"CAT:") == 0; }

// 棚なら中に入り、本なら開く
static void Activate(const std::wstring& key)
{
    if (key.empty()) return;
    if (IsShelfKey(key))
    {
        SelectBookshelfNode(key);
        ShowShelfLevel(key.substr(4));
    }
    else
        NavigateTo(key);
}

bool ShelfViewNotify(LPNMHDR pnm, LRESULT& result)
{
    if (!g_list || pnm->hwndFrom != g_list) return false;
    result = 0;
    switch (pnm->code)
    {
    case NM_CLICK: // 1回のクリックで開く
        Activate(RowKey(((LPNMITEMACTIVATE)pnm)->iItem));
        return true;
    case LVN_KEYDOWN:
    {
        const WORD key = ((LPNMLVKEYDOWN)pnm)->wVKey;
        if (key == VK_RETURN) Activate(RowKey(ListView_GetNextItem(g_list, -1, LVNI_FOCUSED)));
        else if (key == VK_BACK) ShelfViewGoUp();
        return true;
    }
    case NM_RCLICK:
    {
        const std::wstring key = RowKey(((LPNMITEMACTIVATE)pnm)->iItem);
        if (!key.empty() && !IsShelfKey(key))
        {
            POINT pt;
            GetCursorPos(&pt);
            const std::wstring catId = g_categoryId; // メニューの間に変わってもよいように
            ShowFileContextMenu(g_notify, key, pt, catId);
            ShelfViewRefresh(); // 解除した時など
        }
        return true;
    }
    }
    return false;
}
