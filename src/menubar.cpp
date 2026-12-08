#include "menubar.h"
#include "i18n.h"
#include "settings.h"
#include "text_format.h"
#include "window.h"

static HMENU g_hMainMenu = nullptr;
static std::wstring g_updateVersion; // 案内する新しい版（なければ空）

static void AppendUpdateNotice(HMENU hMain)
{
    if (g_updateVersion.empty()) return;
    wchar_t text[128];
    swprintf_s(text, I18nGet(L"help.update.available").c_str(), g_updateVersion.c_str());
    AppendMenuW(hMain, MF_STRING, IDM_HELP_UPDATE, text);
}

std::wstring LabelWithKey(const std::wstring& label, const wchar_t* actionName)
{
    return LabelWithKeyIn(GetKeyBindings(), label, actionName, KeyBindingToString);
}

HMENU BuildMainMenu()
{
    if (g_hMainMenu)
    {
        DestroyMenu(g_hMainMenu);
        g_hMainMenu = nullptr;
    }

    HMENU hMain = CreateMenu();

    // ファイルメニュー（開く系は一時的に非表示、終了のみ）
    HMENU hFile = CreatePopupMenu();
    AppendMenuW(hFile, MF_STRING, IDM_FILE_EXIT, I18nGet(L"menu.exit").c_str());
    AppendMenuW(hMain, MF_POPUP, (UINT_PTR)hFile, I18nGet(L"menu.file").c_str());

    // 表示メニュー
    HMENU hView = CreatePopupMenu();
    AppendMenuW(hView, MF_STRING, IDM_VIEW_SINGLE,
                LabelWithKey(I18nGet(L"kb.view_single"), L"view_single").c_str());
    AppendMenuW(hView, MF_STRING, IDM_VIEW_SPREAD,
                LabelWithKey(I18nGet(L"kb.view_spread"), L"view_spread").c_str());
    AppendMenuW(hView, MF_STRING, IDM_VIEW_AUTO,
                LabelWithKey(I18nGet(L"kb.view_auto"), L"view_auto").c_str());
    AppendMenuW(hView, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hView, MF_STRING, IDM_VIEW_FIT_WINDOW,
                LabelWithKey(I18nGet(L"kb.fit_window"), L"fit_window").c_str());
    AppendMenuW(hView, MF_STRING, IDM_VIEW_FIT_WIDTH, I18nGet(L"kb.fit_width").c_str());
    AppendMenuW(hView, MF_STRING, IDM_VIEW_FIT_HEIGHT, I18nGet(L"kb.fit_height").c_str());
    AppendMenuW(hView, MF_STRING, IDM_VIEW_ORIGINAL, I18nGet(L"kb.original").c_str());
    // ウィンドウに合わせる〜等倍は CheckMenuRadioItem の並びなので、その間には挟まない
    AppendMenuW(hView, MF_STRING, IDM_VIEW_ENLARGE,
                LabelWithKey(I18nGet(L"settings.enlarge"), L"toggle_enlarge").c_str());
    AppendMenuW(hView, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hView, MF_STRING, IDM_VIEW_ROTATE_CW,
                LabelWithKey(I18nGet(L"kb.rotate"), L"rotate_cw").c_str());
    AppendMenuW(hView, MF_STRING, IDM_VIEW_BINDING,
                LabelWithKey(I18nGet(L"kb.binding"), L"toggle_binding").c_str());
    AppendMenuW(hView, MF_STRING, IDM_VIEW_ARCHIVE_LIST,
                LabelWithKey(I18nGet(L"settings.archivelist"), L"toggle_archive_list").c_str());
    AppendMenuW(hView, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hView, MF_STRING, IDM_VIEW_FULLSCREEN,
                LabelWithKey(I18nGet(L"kb.fullscreen"), L"fullscreen").c_str());
    AppendMenuW(hView, MF_STRING, IDM_NAV_SIMPLE_MODE,
                LabelWithKey(I18nGet(L"menu.simple_mode"), L"simple_mode").c_str());
    AppendMenuW(hView, MF_STRING, IDM_NAV_TOGGLE_SIDEBAR,
                LabelWithKey(I18nGet(L"nav.toggle_sidebar"), L"toggle_sidebar").c_str());
    AppendMenuW(hView, MF_STRING, IDM_NAV_TOGGLE_NAVBAR,
                LabelWithKey(I18nGet(L"nav.toggle_navbar"), L"toggle_navbar").c_str());
    AppendMenuW(hView, MF_STRING, IDM_NAV_TOGGLE_BARS,
                LabelWithKey(I18nGet(L"nav.toggle_bars"), L"toggle_bars").c_str());
    AppendMenuW(hMain, MF_POPUP, (UINT_PTR)hView, I18nGet(L"menu.view").c_str());

    // ヘルプメニュー
    HMENU hHelp = CreatePopupMenu();
    AppendMenuW(hHelp, MF_STRING, IDM_NAV_HELP,
                LabelWithKey(I18nGet(L"ui.help"), L"help").c_str());
    AppendMenuW(hHelp, MF_STRING, IDM_HELP_ABOUT, I18nGet(L"menu.about").c_str());
    AppendMenuW(hMain, MF_POPUP, (UINT_PTR)hHelp, I18nGet(L"menu.help").c_str());

    AppendUpdateNotice(hMain);

    g_hMainMenu = hMain;
    return hMain;
}

void SetMenuUpdateNotice(HWND hwnd, const std::wstring& version)
{
    if (!g_hMainMenu || version == g_updateVersion) return;
    g_updateVersion = version;
    DeleteMenu(g_hMainMenu, IDM_HELP_UPDATE, MF_BYCOMMAND);
    AppendUpdateNotice(g_hMainMenu);
    ApplyMenuBarVisibility(hwnd); // 案内はメニューバーに出すので、隠していても案内がある間は出す
    if (GetMenu(hwnd)) DrawMenuBar(hwnd); // 全画面中は外してあり、戻すときに出る
}

bool MenuHasUpdateNotice()
{
    return !g_updateVersion.empty();
}

HMENU GetMainMenu()
{
    return g_hMainMenu;
}

void RebuildMainMenu(HWND hwnd)
{
    BuildMainMenu();
    ApplyMenuBarVisibility(hwnd); // 隠している時は出さない
    if (GetMenu(hwnd)) DrawMenuBar(hwnd);
}

void UpdateMenuCheckStates(HMENU hMenu)
{
    if (!hMenu) return;

    // 表示モード（単独/見開き/自動）: radio (●)
    UINT viewModeId = IDM_VIEW_AUTO;
    if (g_app.viewer.viewMode == 1) viewModeId = IDM_VIEW_SINGLE;
    else if (g_app.viewer.viewMode == 2) viewModeId = IDM_VIEW_SPREAD;
    CheckMenuRadioItem(hMenu, IDM_VIEW_SINGLE, IDM_VIEW_AUTO, viewModeId, MF_BYCOMMAND);

    // スケールモード: radio (●)
    UINT scaleId = IDM_VIEW_FIT_WINDOW;
    switch (g_app.viewer.scaleMode)
    {
    case FitWindow: scaleId = IDM_VIEW_FIT_WINDOW; break;
    case FitWidth:  scaleId = IDM_VIEW_FIT_WIDTH;  break;
    case FitHeight: scaleId = IDM_VIEW_FIT_HEIGHT; break;
    case Original:  scaleId = IDM_VIEW_ORIGINAL;   break;
    }
    CheckMenuRadioItem(hMenu, IDM_VIEW_FIT_WINDOW, IDM_VIEW_ORIGINAL, scaleId, MF_BYCOMMAND);

    // トグル (✓)
    auto setCheck = [hMenu](UINT id, bool state) {
        CheckMenuItem(hMenu, id, MF_BYCOMMAND | (state ? MF_CHECKED : MF_UNCHECKED));
    };
    setCheck(IDM_VIEW_ENLARGE,         GetCachedSettings().enlargeSmallImages);
    setCheck(IDM_VIEW_ARCHIVE_LIST,    GetCachedSettings().archiveOpenList);
    EnableMenuItem(hMenu, IDM_VIEW_ENLARGE,
                   MF_BYCOMMAND | (g_app.viewer.scaleMode == FitWindow ? MF_ENABLED : MF_GRAYED));
    setCheck(IDM_VIEW_FULLSCREEN,      g_app.isFullscreen);
    setCheck(IDM_NAV_SIMPLE_MODE,      g_app.simpleMode);
    setCheck(IDM_NAV_TOGGLE_SIDEBAR,   !g_app.showSidebar); // 「サイドバー非表示」なので隠れている時にチェック
    setCheck(IDM_NAV_TOGGLE_NAVBAR,    !g_app.showNavBar);  // 「ナビバー非表示」なので隠れている時にチェック
    setCheck(IDM_NAV_TOGGLE_BARS,      !g_app.showBars);    // 「ツールバー非表示」なので隠れている時にチェック
}
