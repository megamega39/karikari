// 自動ページ送り（スライドショー）
// - 間隔は設定 slideshowSeconds（ツールバーのボタンの右クリックで選ぶ）。動いているかどうかは覚えない
// - 最後のページでは「端でループする」に従う（GoToNextView が見る）。ループしない時は止まる
// - 手でページを替えても続け、待ち時間は最初から（GoToFile から SlideshowOnPageShown）
// - シャッフル（設定 slideshowShuffle）: 送るたびに今のフォルダ・書庫の中からくじで選ぶ。止まらない。手でめくる時は普通の順
#include "slideshow.h"
#include "slideshow_logic.h"
#include "app.h"
#include "detach.h"
#include "settings.h"
#include "nav.h"
#include "i18n.h"
#include "shelfview.h"
#include "viewer_toolbar.h"
#include <string>
#include <random>

static bool g_running = false;

static int IntervalMs()
{
    return SlideshowClampSeconds(GetCachedSettings().slideshowSeconds) * 1000;
}

static void ArmTimer()
{
    if (!g_app.wnd.hwndMain) return;
    SetTimer(g_app.wnd.hwndMain, kSlideshowTimer, IntervalMs(), nullptr);
}

bool SlideshowIsRunning() { return g_running; }

void SlideshowStop()
{
    if (!g_running) return;
    g_running = false;
    if (g_app.wnd.hwndMain) KillTimer(g_app.wnd.hwndMain, kSlideshowTimer);
    UpdateViewerToolbarState();
}

void SlideshowToggle()
{
    if (g_running) { SlideshowStop(); return; }
    if (g_app.nav.viewableFiles.empty()) return; // 送る物が無い
    g_running = true;
    ArmTimer();
    UpdateViewerToolbarState();
}

void SlideshowOnPageShown()
{
    if (g_running) ArmTimer();
}

void SlideshowTick()
{
    if (!g_running) { if (g_app.wnd.hwndMain) KillTimer(g_app.wnd.hwndMain, kSlideshowTimer); return; }
    const SlideshowStep step = SlideshowDecide((int)g_app.nav.viewableFiles.size(), ShelfViewIsOpen(),
        g_app.nav.isMediaMode, !g_app.viewer.missingPath.empty());
    if (step == SlideshowStep::Stop) { SlideshowStop(); return; }
    if (step == SlideshowStep::Wait) return; // 次の時間にもう一度見る
    if (GetCachedSettings().slideshowShuffle)
    {
        static std::mt19937 rng{ std::random_device{}() };
        GoToFile(SlideshowRandomIndex((int)g_app.nav.viewableFiles.size(), (unsigned)rng()));
        return;
    }
    const int before = g_app.nav.currentFileIndex;
    GoToNextView();
    if (SlideshowReachedEnd(before, g_app.nav.currentFileIndex)) SlideshowStop();
}

void SlideshowShowIntervalMenu(POINT pt)
{
    static const int kSeconds[] = { 1, 2, 3, 5, 10, 15, 20, 30, 60 };
    const int cur = SlideshowClampSeconds(GetCachedSettings().slideshowSeconds);
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, I18nGet(L"slideshow.interval").c_str());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    for (int i = 0; i < (int)_countof(kSeconds); i++)
    {
        wchar_t buf[64];
        swprintf_s(buf, I18nGet(kSeconds[i] == 1 ? L"slideshow.second1" : L"slideshow.seconds").c_str(), kSeconds[i]); // 1 は単数形
        AppendMenuW(menu, MF_STRING | (kSeconds[i] == cur ? MF_CHECKED : 0), 100 + i, buf);
    }
    constexpr int kShuffleCmd = 200;
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING | (GetCachedSettings().slideshowShuffle ? MF_CHECKED : 0), kShuffleCmd,
        I18nGet(L"slideshow.shuffle").c_str());
    const int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, PopupOwner(g_app.wnd.hwndMain), nullptr);
    DestroyMenu(menu);
    if (cmd == kShuffleCmd) { SlideshowToggleShuffle(); return; }
    if (cmd < 100 || cmd >= 100 + (int)_countof(kSeconds)) return;
    AppSettings s;
    LoadSettings(s);
    s.slideshowSeconds = kSeconds[cmd - 100];
    SaveSettings(s);
    InvalidateSettingsCache();
    if (g_running) ArmTimer(); // 新しい間隔で待ち直す
}

void SlideshowToggleShuffle()
{
    AppSettings s;
    LoadSettings(s);
    s.slideshowShuffle = !s.slideshowShuffle;
    SaveSettings(s);
    InvalidateSettingsCache();
}
