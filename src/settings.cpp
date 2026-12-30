#include "correction_dialog.h"
#include "settings.h"
#include "command.h"
#include "upscale.h"
#include "rating.h"
#include "initial_language.h"
#include "window_place.h"
#include "utils.h"
#include "input_utils.h"
#include "i18n.h"
#include "cache.h"
#include "prefetch.h"
#include "nav.h"
#include "window.h"
#include "detach.h"
#include "filelist.h"
#include "hover_preview.h"
#include "theme.h"
#include "viewer_toolbar.h"
#include "toolbar_custom.h"
#include "update_check.h"
#include "gesture_overlay.h"
#include "modal_loop.h"
#include "thumb_disk.h"
#include "file_utils.h"
#include "text_format.h"
#include "click_zones.h"
#include "viewer.h"
#include "navbar.h"
#include <shlwapi.h>
#include <windowsx.h>
#include <commctrl.h>
#include <uxtheme.h>
#pragma comment(lib, "uxtheme.lib")

std::wstring GetSettingsPath()
{
    return GetDataDir() + L"\\settings.json";
}

// JSON関数は utils.h に共通化済み

// === 設定キャッシュ ===
static AppSettings g_cachedSettings;
static std::atomic<bool> g_settingsLoaded{false};

const AppSettings& GetCachedSettings()
{
    if (!g_settingsLoaded)
    {
        LoadSettings(g_cachedSettings);
        g_settingsLoaded = true;
    }
    return g_cachedSettings;
}

void InvalidateSettingsCache()
{
    g_settingsLoaded = false;
}

static int LanguageIndex(const std::wstring& code)
{
    for (int i = 0; i < (int)_countof(kLanguageCodes); i++)
        if (code == kLanguageCodes[i]) return i;
    return 0;
}

// 初回の言語。インストーラーで選んだもの、なければ Windows の表示言語
static std::wstring InitialLanguage()
{
    static const std::wstring cached = []() -> std::wstring {
        wchar_t exe[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        PathRemoveFileSpecW(exe);
        HANDLE h = CreateFileW((std::wstring(exe) + L"\\install_language.txt").c_str(), GENERIC_READ,
                               FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h != INVALID_HANDLE_VALUE)
        {
            char buf[16] = {};
            DWORD n = 0;
            const BOOL ok = ReadFile(h, buf, sizeof(buf), &n, nullptr);
            CloseHandle(h);
            std::wstring code(buf, buf + n);
            while (!code.empty() && (code.back() == L'\r' || code.back() == L'\n')) code.pop_back();
            if (ok && IsLanguageCode(code)) return code;
        }
        wchar_t locale[LOCALE_NAME_MAX_LENGTH] = {};
        LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT), locale, _countof(locale), 0);
        return MatchLanguage(locale);
    }();
    return cached;
}

bool LoadSettings(AppSettings& s)
{
    std::wstring json = ReadFileToWString(GetSettingsPath());
    if (json.empty())
    {
        // 設定がある人の言語は変えない（読めなかっただけの場合も含む）
        if (GetFileAttributesW(GetSettingsPath().c_str()) == INVALID_FILE_ATTRIBUTES) s.language = InitialLanguage();
        return false;
    }

    int x, y, w, h;
    if (JsonGetInt(json, L"windowX", x) && JsonGetInt(json, L"windowY", y) &&
        JsonGetInt(json, L"windowW", w) && JsonGetInt(json, L"windowH", h) &&
        IsSaneWindowPlace(x, y, w, h))
        s.windowRect = { x, y, x + w, y + h };

    JsonGetBool(json, L"maximized", s.maximized);
    JsonGetInt(json, L"mainSplitPos", s.mainSplitPos);
    JsonGetInt(json, L"sidebarSplitPos", s.sidebarSplitPos);
    if (s.mainSplitPos <= 0) s.mainSplitPos = AppSettings().mainSplitPos;       // 壊れた値
    if (s.sidebarSplitPos <= 0) s.sidebarSplitPos = AppSettings().sidebarSplitPos;
    JsonGetString(json, L"lastPath", s.lastPath);
    JsonGetInt(json, L"lastFileIndex", s.lastFileIndex);
    JsonGetString(json, L"lastImagePath", s.lastImagePath);
    JsonGetInt(json, L"lastTreeMode", s.lastTreeMode);
    if (s.lastTreeMode < 0 || s.lastTreeMode > 3) s.lastTreeMode = 0; // 壊れた値
    JsonGetString(json, L"lastShelfPlace", s.lastShelfPlace);
    int cacheVersion = 0; // 印がなければ、以前の版が保存した設定
    JsonGetInt(json, L"cacheDefaultVersion", cacheVersion);
    if (JsonGetInt(json, L"cacheSizeMB", s.cacheSizeMB)) s.cacheSizeMB = MigrateCacheMB(s.cacheSizeMB, cacheVersion);
    JsonGetInt(json, L"prefetchCount", s.prefetchCount);
    JsonGetString(json, L"language", s.language);
    JsonGetBool(json, L"wrapNavigation", s.wrapNavigation);
    JsonGetBool(json, L"keepZoom", s.keepZoom);
    JsonGetBool(json, L"spreadFirstSingle", s.spreadFirstSingle);
    JsonGetBool(json, L"recursiveLoad", s.recursiveLoad);
    JsonGetBool(json, L"autoPlayMedia", s.autoPlayMedia);
    JsonGetBool(json, L"loopMedia", s.loopMedia);
    JsonGetBool(json, L"continuousMedia", s.continuousMedia);
    JsonGetFloat(json, L"spreadThreshold", s.spreadThreshold);
    JsonGetInt(json, L"thumbnailSize", s.thumbnailSize);
    JsonGetInt(json, L"shelfCoverWidth", s.shelfCoverWidth);
    JsonGetInt(json, L"previewSize", s.previewSize);
    JsonGetBool(json, L"thumbDiskCache", s.thumbDiskCache);
    JsonGetInt(json, L"thumbDiskCacheMB", s.thumbDiskCacheMB);
    JsonGetInt(json, L"fontSize", s.fontSize);
    JsonGetInt(json, L"navBarScale", s.navBarScale);
    JsonGetInt(json, L"theme", s.theme);
    JsonGetString(json, L"treeSortMode", s.treeSortMode);
    JsonGetString(json, L"navBarButtons", s.navBarButtons);
    JsonGetString(json, L"networkServers", s.networkServers);
    JsonGetString(json, L"viewerToolbarButtons", s.viewerToolbarButtons);
    JsonGetBool(json, L"treeSortDescending", s.treeSortDescending);
    JsonGetInt(json, L"viewMode", s.viewMode);
    JsonGetBool(json, L"isRTL", s.isRTL);
    JsonGetInt(json, L"scaleMode", s.scaleMode);
    JsonGetBool(json, L"enlargeSmallImages", s.enlargeSmallImages);
    JsonGetBool(json, L"archiveOpenList", s.archiveOpenList);
    JsonGetIntArray(json, L"columnOrder", s.columnOrder);
    JsonGetIntArray(json, L"columnWidths", s.columnWidths);
    JsonGetBool(json, L"showBars", s.showBars);
    JsonGetBool(json, L"showSidebar", s.showSidebar);
    JsonGetBool(json, L"hideFileList", s.hideFileList);
    JsonGetBool(json, L"hideViewerToolbar", s.hideViewerToolbar);
    JsonGetBool(json, L"showNavBar", s.showNavBar);
    JsonGetBool(json, L"showAddressBar", s.showAddressBar);
    JsonGetBool(json, L"showStatusBar", s.showStatusBar);
    JsonGetBool(json, L"autoHideViewerToolbar", s.autoHideViewerToolbar);
    JsonGetBool(json, L"simpleHideSideNav", s.simpleHideSideNav);
    JsonGetBool(json, L"detachedViewer", s.detachedViewer);
    JsonGetBool(json, L"detachedMaximized", s.detachedMaximized);
    JsonGetBool(json, L"keepRotation", s.keepRotation);
    JsonGetBool(json, L"detachedToolbarAlways", s.detachedToolbarAlways);
    {
        int dx, dy, dw, dh;
        if (JsonGetInt(json, L"detachedX", dx) && JsonGetInt(json, L"detachedY", dy) &&
            JsonGetInt(json, L"detachedW", dw) && JsonGetInt(json, L"detachedH", dh) && IsSaneWindowPlace(dx, dy, dw, dh))
            s.detachedRect = { dx, dy, dx + dw, dy + dh };
    }
    JsonGetBool(json, L"pageGauge", s.pageGauge);
    JsonGetBool(json, L"pageGaugeAlways", s.pageGaugeAlways);
    JsonGetBool(json, L"hideCursor", s.hideCursor);
    JsonGetBool(json, L"aiUpscale", s.aiUpscale);
    JsonGetBool(json, L"starRating", s.starRating);
    JsonGetInt(json, L"starFolded", s.starFolded);
    JsonGetBool(json, L"mouseGesture", s.mouseGesture);
    JsonGetBool(json, L"gestureTrail", s.gestureTrail);
    JsonGetInt(json, L"gestureButton", s.gestureButton);
    JsonGetBool(json, L"viewerContextMenu", s.viewerContextMenu);
    JsonGetInt(json, L"gestureColor", s.gestureColor);
    s.gestureColor = SanitizeGestureColor(s.gestureColor);
    s.gestureButton = SanitizeGestureButton(s.gestureButton);
    JsonGetBool(json, L"simpleMode", s.simpleMode);
    JsonGetBool(json, L"simpleViewerToolbar", s.simpleViewerToolbar);
    JsonGetBool(json, L"reversePageButtons", s.reversePageButtons);
    JsonGetBool(json, L"clickZones", s.clickZones);
    JsonGetBool(json, L"clickZonesMore", s.clickZonesMore);
    JsonGetInt(json, L"clickZoneEdge", s.clickZoneEdge);
    s.clickZoneEdge = ClickZoneClampEdge(s.clickZoneEdge);
    JsonGetInt(json, L"slideshowSeconds", s.slideshowSeconds);
    JsonGetBool(json, L"slideshowShuffle", s.slideshowShuffle);
    {
        // マスの操作は「,」で区切った1つの文字列（操作の名前に「,」は無い）
        std::wstring zones;
        if (JsonGetString(json, L"clickZoneActions", zones))
        {
            std::vector<std::wstring> items;
            size_t start = 0;
            while (start <= zones.size())
            {
                size_t end = zones.find(L',', start);
                if (end == std::wstring::npos) end = zones.size();
                items.push_back(zones.substr(start, end - start));
                start = end + 1;
            }
            ClickZoneMigrate(items, s.clickZoneActions); // 前の版の 13 か所・9 か所の形も今の形へ
        }
    }
    JsonGetBool(json, L"checkUpdate", s.checkUpdate);
    JsonGetInt(json, L"lastUpdateCheckDay", s.lastUpdateCheckDay);
    JsonGetString(json, L"notifiedVersion", s.notifiedVersion);

    // 設定値の範囲クランプ
    s.prefetchCount = std::max(1, std::min(s.prefetchCount, 50));
    s.thumbnailSize = std::max(kThumbSizeMin, std::min(s.thumbnailSize, kThumbSizeMax));
    s.shelfCoverWidth = std::max(kShelfCoverMin, std::min(s.shelfCoverWidth, kShelfCoverMax));
    s.previewSize = std::max(100, std::min(s.previewSize, 1024));
    s.thumbDiskCacheMB = std::max(50, std::min(s.thumbDiskCacheMB, 10000));
    s.fontSize = std::max(6, std::min(s.fontSize, 24));
    s.navBarScale = std::max(kNavBarScaleMin, std::min(s.navBarScale, kNavBarScaleMax));
    s.cacheSizeMB = std::max(50, std::min(s.cacheSizeMB, 2000));
    s.theme = SanitizeThemeMode(s.theme);
    s.viewMode = std::max(0, std::min(s.viewMode, 2));
    s.scaleMode = std::max(0, std::min(s.scaleMode, 3));

    return true;
}

bool SaveSettings(const AppSettings& s)
{
    int w = s.windowRect.right - s.windowRect.left;
    int h = s.windowRect.bottom - s.windowRect.top;

    wchar_t threshBuf[32];
    swprintf_s(threshBuf, _countof(threshBuf), L"%.2f", s.spreadThreshold);

    std::wstring json;
    json += L"{\n";
    json += L"  \"windowX\": " + std::to_wstring(s.windowRect.left) + L",\n";
    json += L"  \"windowY\": " + std::to_wstring(s.windowRect.top) + L",\n";
    json += L"  \"windowW\": " + std::to_wstring(w) + L",\n";
    json += L"  \"windowH\": " + std::to_wstring(h) + L",\n";
    json += L"  \"maximized\": " + std::wstring(s.maximized ? L"true" : L"false") + L",\n";
    json += L"  \"mainSplitPos\": " + std::to_wstring(s.mainSplitPos) + L",\n";
    json += L"  \"sidebarSplitPos\": " + std::to_wstring(s.sidebarSplitPos) + L",\n";
    json += L"  \"lastPath\": \"" + EscapeJsonPath(s.lastPath) + L"\",\n";
    json += L"  \"lastFileIndex\": " + std::to_wstring(s.lastFileIndex) + L",\n";
    json += L"  \"lastImagePath\": \"" + EscapeJsonPath(s.lastImagePath) + L"\",\n";
    json += L"  \"lastTreeMode\": " + std::to_wstring(s.lastTreeMode) + L",\n";
    json += L"  \"lastShelfPlace\": \"" + EscapeJsonPath(s.lastShelfPlace) + L"\",\n";
    json += L"  \"cacheDefaultVersion\": " + std::to_wstring(kCacheDefaultVersion) + L",\n";
    json += L"  \"cacheSizeMB\": " + std::to_wstring(s.cacheSizeMB) + L",\n";
    json += L"  \"prefetchCount\": " + std::to_wstring(s.prefetchCount) + L",\n";
    json += L"  \"language\": \"" + EscapeJsonPath(s.language) + L"\",\n";
    json += L"  \"wrapNavigation\": " + std::wstring(s.wrapNavigation ? L"true" : L"false") + L",\n";
    json += L"  \"keepZoom\": " + std::wstring(s.keepZoom ? L"true" : L"false") + L",\n";
    json += L"  \"spreadFirstSingle\": " + std::wstring(s.spreadFirstSingle ? L"true" : L"false") + L",\n";
    json += L"  \"recursiveLoad\": " + std::wstring(s.recursiveLoad ? L"true" : L"false") + L",\n";
    json += L"  \"autoPlayMedia\": " + std::wstring(s.autoPlayMedia ? L"true" : L"false") + L",\n";
    json += L"  \"continuousMedia\": " + std::wstring(s.continuousMedia ? L"true" : L"false") + L",\n";
    json += L"  \"loopMedia\": " + std::wstring(s.loopMedia ? L"true" : L"false") + L",\n";
    json += L"  \"spreadThreshold\": " + std::wstring(threshBuf) + L",\n";
    json += L"  \"thumbnailSize\": " + std::to_wstring(s.thumbnailSize) + L",\n";
    json += L"  \"shelfCoverWidth\": " + std::to_wstring(s.shelfCoverWidth) + L",\n";
    json += L"  \"previewSize\": " + std::to_wstring(s.previewSize) + L",\n";
    json += L"  \"thumbDiskCache\": " + std::wstring(s.thumbDiskCache ? L"true" : L"false") + L",\n";
    json += L"  \"thumbDiskCacheMB\": " + std::to_wstring(s.thumbDiskCacheMB) + L",\n";
    json += L"  \"fontSize\": " + std::to_wstring(s.fontSize) + L",\n";
    json += L"  \"navBarScale\": " + std::to_wstring(s.navBarScale) + L",\n";
    json += L"  \"theme\": " + std::to_wstring(s.theme) + L",\n";
    json += L"  \"treeSortMode\": \"" + EscapeJsonPath(s.treeSortMode) + L"\",\n";
    json += L"  \"navBarButtons\": \"" + EscapeJsonPath(s.navBarButtons) + L"\",\n";
    json += L"  \"networkServers\": \"" + EscapeJsonPath(s.networkServers) + L"\",\n";
    json += L"  \"viewerToolbarButtons\": \"" + EscapeJsonPath(s.viewerToolbarButtons) + L"\",\n";
    json += L"  \"treeSortDescending\": " + std::wstring(s.treeSortDescending ? L"true" : L"false") + L",\n";
    json += L"  \"viewMode\": " + std::to_wstring(s.viewMode) + L",\n";
    json += L"  \"isRTL\": " + std::wstring(s.isRTL ? L"true" : L"false") + L",\n";
    json += L"  \"enlargeSmallImages\": " + std::wstring(s.enlargeSmallImages ? L"true" : L"false") + L",\n";
    json += L"  \"archiveOpenList\": " + std::wstring(s.archiveOpenList ? L"true" : L"false") + L",\n";
    json += L"  \"scaleMode\": " + std::to_wstring(s.scaleMode) + L",\n";

    // 列順序
    json += L"  \"columnOrder\": [";
    for (size_t i = 0; i < s.columnOrder.size(); i++)
    {
        if (i > 0) json += L",";
        json += std::to_wstring(s.columnOrder[i]);
    }
    json += L"],\n";

    // 列幅
    json += L"  \"columnWidths\": [";
    for (size_t i = 0; i < s.columnWidths.size(); i++)
    {
        if (i > 0) json += L",";
        json += std::to_wstring(s.columnWidths[i]);
    }
    json += L"],\n";

    json += L"  \"showBars\": " + std::wstring(s.showBars ? L"true" : L"false") + L",\n";
    json += L"  \"hideViewerToolbar\": " + std::wstring(s.hideViewerToolbar ? L"true" : L"false") + L",\n";
    json += L"  \"hideFileList\": " + std::wstring(s.hideFileList ? L"true" : L"false") + L",\n";
    json += L"  \"showSidebar\": " + std::wstring(s.showSidebar ? L"true" : L"false") + L",\n";
    json += L"  \"showNavBar\": " + std::wstring(s.showNavBar ? L"true" : L"false") + L",\n";
    json += L"  \"showAddressBar\": " + std::wstring(s.showAddressBar ? L"true" : L"false") + L",\n";
    json += L"  \"showStatusBar\": " + std::wstring(s.showStatusBar ? L"true" : L"false") + L",\n";
    json += L"  \"autoHideViewerToolbar\": " + std::wstring(s.autoHideViewerToolbar ? L"true" : L"false") + L",\n";
    json += L"  \"simpleHideSideNav\": " + std::wstring(s.simpleHideSideNav ? L"true" : L"false") + L",\n";
    json += L"  \"detachedViewer\": " + std::wstring(s.detachedViewer ? L"true" : L"false") + L",\n";
    json += L"  \"detachedMaximized\": " + std::wstring(s.detachedMaximized ? L"true" : L"false") + L",\n";
    json += L"  \"keepRotation\": " + std::wstring(s.keepRotation ? L"true" : L"false") + L",\n";
    json += L"  \"detachedToolbarAlways\": " + std::wstring(s.detachedToolbarAlways ? L"true" : L"false") + L",\n";
    if (!IsRectEmpty(&s.detachedRect))
    {
        json += L"  \"detachedX\": " + std::to_wstring(s.detachedRect.left) + L",\n";
        json += L"  \"detachedY\": " + std::to_wstring(s.detachedRect.top) + L",\n";
        json += L"  \"detachedW\": " + std::to_wstring(s.detachedRect.right - s.detachedRect.left) + L",\n";
        json += L"  \"detachedH\": " + std::to_wstring(s.detachedRect.bottom - s.detachedRect.top) + L",\n";
    }
    json += L"  \"pageGauge\": " + std::wstring(s.pageGauge ? L"true" : L"false") + L",\n";
    json += L"  \"pageGaugeAlways\": " + std::wstring(s.pageGaugeAlways ? L"true" : L"false") + L",\n";
    json += L"  \"hideCursor\": " + std::wstring(s.hideCursor ? L"true" : L"false") + L",\n";
    json += L"  \"aiUpscale\": " + std::wstring(s.aiUpscale ? L"true" : L"false") + L",\n";
    json += L"  \"starRating\": " + std::wstring(s.starRating ? L"true" : L"false") + L",\n";
    json += L"  \"starFolded\": " + std::to_wstring(s.starFolded) + L",\n";
    json += L"  \"mouseGesture\": " + std::wstring(s.mouseGesture ? L"true" : L"false") + L",\n";
    json += L"  \"gestureTrail\": " + std::wstring(s.gestureTrail ? L"true" : L"false") + L",\n";
    json += L"  \"gestureButton\": " + std::to_wstring(s.gestureButton) + L",\n";
    json += L"  \"gestureColor\": " + std::to_wstring(s.gestureColor) + L",\n";
    json += L"  \"viewerContextMenu\": "+ std::wstring(s.viewerContextMenu ? L"true" : L"false") + L",\n";
    json += L"  \"reversePageButtons\": " + std::wstring(s.reversePageButtons ? L"true" : L"false") + L",\n";
    json += L"  \"slideshowSeconds\": " + std::to_wstring(s.slideshowSeconds) + L",\n";
    json += L"  \"slideshowShuffle\": " + std::wstring(s.slideshowShuffle ? L"true" : L"false") + L",\n";
    json += L"  \"clickZones\": " + std::wstring(s.clickZones ? L"true" : L"false") + L",\n";
    json += L"  \"clickZonesMore\": " + std::wstring(s.clickZonesMore ? L"true" : L"false") + L",\n";
    json += L"  \"clickZoneEdge\": " + std::to_wstring(s.clickZoneEdge) + L",\n";
    {
        std::wstring zones;
        for (int i = 0; i < kClickZoneCount; i++) zones += (i ? L"," : L"") + s.clickZoneActions[i];
        json += L"  \"clickZoneActions\": \"" + EscapeJsonPath(zones) + L"\",\n";
    }
    json += L"  \"simpleMode\": " + std::wstring(s.simpleMode ? L"true" : L"false") + L",\n";
    json += L"  \"simpleViewerToolbar\": " + std::wstring(s.simpleViewerToolbar ? L"true" : L"false") + L",\n";
    json += L"  \"checkUpdate\": " + std::wstring(s.checkUpdate ? L"true" : L"false") + L",\n";
    json += L"  \"lastUpdateCheckDay\": " + std::to_wstring(s.lastUpdateCheckDay) + L",\n";
    json += L"  \"notifiedVersion\": \"" + EscapeJsonPath(s.notifiedVersion) + L"\"\n";

    json += L"}\n";

    bool result = WriteWStringToFile(GetSettingsPath(), json);
    g_settingsLoaded = false; // 次回 GetCachedSettings で再読み込み
    return result;
}

// === キーバインディング ===

static std::vector<KeyBinding> g_keyBindings;

static std::wstring GetKeyBindingsPath()
{
    return GetDataDir() + L"\\keybindings.json";
}

std::vector<KeyBinding>& GetKeyBindings() { return g_keyBindings; }

std::wstring FindAction(const KeyCombo& kc) { return FindActionIn(g_keyBindings, kc); }

std::wstring FindAction(UINT vk, bool ctrl, bool shift, bool alt)
{
    return FindAction(KeyCombo{ vk, ctrl, shift, alt });
}

void InitDefaultKeyBindings() { g_keyBindings = DefaultKeyBindings(); }

std::wstring KeyComboToString(const KeyCombo& kc) { return ComboToString(kc, I18nGet); }

std::wstring KeyBindingToString(const KeyBinding& kb)
{
    std::wstring result;
    for (size_t i = 0; i < kb.keys.size(); i++)
    {
        if (i > 0) result += L", ";
        result += KeyComboToString(kb.keys[i]);
    }
    return result;
}

void LoadKeyBindings()
{
    InitDefaultKeyBindings();

    std::wstring json = ReadFileToWString(GetKeyBindingsPath());
    if (!json.empty())
        g_keyBindings = ParseKeyBindings(json);
}

void SaveKeyBindings()
{
    WriteWStringToFile(GetKeyBindingsPath(), SerializeKeyBindings(g_keyBindings));
}

// === 設定ダイアログ ===

// コントロールID
enum {
    IDC_TAB = 200,
    // 一般タブ
    IDC_LANG_COMBO = 201,
    IDC_WRAP_NAV = 202,
    IDC_SPREAD_FIRST = 203,
    IDC_RECURSIVE = 204,
    IDC_AUTOPLAY = 205,
    IDC_CACHE_EDIT = 206,
    IDC_THRESH_EDIT = 207,
    IDC_THUMB_EDIT = 208,
    IDC_PREVIEW_EDIT = 209,
    IDC_FONT_EDIT = 210,
    // 211 は「小さい画像も拡大」のチェックに使っていた（今はビューアーツールバーのボタン）
    IDC_THEME_COMBO = 212,
    IDC_REVERSE_PAGE = 213,
    // 214 は「拡大率を保つ」に使っていた（今はビューアーのツールバーの鍵のボタン）
    IDC_SHOW_ADDRESS = 215,
    IDC_GESTURE = 217,
    IDC_GESTURE_TRAIL = 218,
    IDC_CHECK_UPDATE_ON_START = 219,
    // ショートカットタブ
    IDC_KEY_LIST = 220,
    IDC_KEY_ADD = 221,
    IDC_KEY_REMOVE = 222,
    IDC_KEY_RESET = 223,
    IDC_DEFAULTS = 230,
    // マウスジェスチャーのタブ
    IDC_GESTURE_LIST = 240,
    IDC_GESTURE_ADD = 241,
    IDC_GESTURE_EDIT = 242,
    IDC_GESTURE_REMOVE = 243,
    IDC_GESTURE_RESET = 244,
    IDC_GESTURE_BUTTON = 245,
    IDC_VIEWER_MENU = 246,
    IDC_GESTURE_COLOR = 247,
    IDC_THUMB_DISK = 248,
    IDC_THUMB_DISK_MB = 249,
    IDC_THUMB_DISK_USED = 250,
    IDC_THUMB_DISK_CLEAR = 251,
    IDC_SHOW_STATUS = 252,
    IDC_AUTOHIDE_TOOLBAR = 253,
    IDC_PAGE_GAUGE = 254,
    IDC_CLICK_ZONES = 255,
    IDC_ZONE_FIRST = 256, // マスのコンボ（256〜276。click_zones.h の並び）
    IDC_ZONE_EDGE = 280,  // 操作する場所の広さ（%）
    IDC_ZONE_PREVIEW = 281, // その広さの図
    IDC_ZONE_MORE = 282,  // 場所を増やす
    IDC_NAVBAR_SCALE = 283, // ナビバーのボタンの大きさ（%）
    IDC_SIMPLE_HIDE_SIDENAV = 284, // シンプルモードで上の小さなボタンの列も隠す
    IDC_STAR_RATING = 285, // 5 段階の星を使う
    IDC_EDIT_TOOLBARS = 286, // ツールバーのボタンの編集を始める
    IDC_CORRECTION = 287,    // 画像の補正の窓を開く
    IDC_HIDE_CURSOR = 288,   // 動かさないでいるとカーソルを隠す
    IDC_AI_UPSCALE = 289,    // AI で高画質にする
    IDC_PAGE_GAUGE_ALWAYS = 290, // ページゲージを常に表示する
    IDC_KEEP_ROTATION = 292,     // 同じ本の中では回転を保つ
    IDC_HIDE_FILELIST = 293,     // ファイル一覧だけを隠す
    IDC_DETACHED_TOOLBAR = 291,  // 切り離した窓でもツールバーを常に表示する
};

static HFONT g_dlgFont = nullptr;
static HWND g_hTab = nullptr;
static std::vector<HWND> g_generalControls;
static std::vector<HWND> g_shortcutControls;
static std::vector<HWND> g_gestureControls;
static std::vector<HWND> g_clickControls;

// クリックのタブの並べ方。説明の高さを文の長さから計り、下の部品をその分ずらす（言語を切り替えた時も）
struct ClickTabLayout {
    HWND help = nullptr, frame = nullptr, edgeLabel = nullptr, edgeEdit = nullptr, edgeUpDown = nullptr, preview = nullptr;
    int left = 0, width = 0, top = 0;
};
static ClickTabLayout g_clickLayout;
static std::vector<HWND> g_perfControls;
static std::vector<HWND> g_displayControls; // 表示のタブ（一般から分けた）
static HWND g_hKeyList = nullptr;
static HWND g_hGestureList = nullptr;
static std::vector<GestureEntry> g_gestureRows; // 一覧の行と同じ並び

static HFONT g_dlgFontBold = nullptr;

static HWND MkLabel(HWND hDlg, int x, int y, int w, int h, const wchar_t* text, bool bold = false)
{
    HWND hw = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE, x, y, w, h, hDlg, nullptr, g_app.hInstance, nullptr);
    SendMessageW(hw, WM_SETFONT, (WPARAM)(bold && g_dlgFontBold ? g_dlgFontBold : g_dlgFont), TRUE);
    return hw;
}

static HWND MkEdit(HWND hDlg, int x, int y, int w, int h, int id, DWORD style = ES_NUMBER)
{
    HWND hw = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | style, x, y, w, h, hDlg, (HMENU)(INT_PTR)id, g_app.hInstance, nullptr);
    SendMessageW(hw, WM_SETFONT, (WPARAM)g_dlgFont, TRUE);
    return hw;
}

static HWND MkUpDown(HWND hDlg, HWND hBuddy, int id, int lo, int hi, int val)
{
    HWND hw = CreateWindowExW(0, UPDOWN_CLASSW, L"",
        WS_CHILD | WS_VISIBLE | UDS_SETBUDDYINT | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_NOTHOUSANDS,
        0, 0, 0, 0, hDlg, (HMENU)(INT_PTR)id, g_app.hInstance, nullptr);
    SendMessageW(hw, UDM_SETBUDDY, (WPARAM)hBuddy, 0);
    SendMessageW(hw, UDM_SETRANGE32, lo, hi);
    SendMessageW(hw, UDM_SETPOS32, 0, val);
    return hw;
}

static HWND MkCombo(HWND hDlg, int x, int y, int w, int h, int id, DWORD extraStyle = 0)
{
    HWND hw = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | extraStyle, x, y, w, h, hDlg, (HMENU)(INT_PTR)id, g_app.hInstance, nullptr);
    SendMessageW(hw, WM_SETFONT, (WPARAM)g_dlgFont, TRUE);
    return hw;
}

static HWND MkCheck(HWND hDlg, int x, int y, int w, int h, int id, const wchar_t* text)
{
    HWND hw = CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, x, y, w, h, hDlg, (HMENU)(INT_PTR)id, g_app.hInstance, nullptr);
    SendMessageW(hw, WM_SETFONT, (WPARAM)g_dlgFont, TRUE);
    return hw;
}

static HWND MkButton(HWND hDlg, int x, int y, int w, int h, int id, const wchar_t* text)
{
    HWND hw = CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, x, y, w, h, hDlg, (HMENU)(INT_PTR)id, g_app.hInstance, nullptr);
    SendMessageW(hw, WM_SETFONT, (WPARAM)g_dlgFont, TRUE);
    return hw;
}

static int g_settingsDpi = 96;
static int DlgPx(int v) { return MulDiv(v, g_settingsDpi, 96); }

// 文を幅 w で折り返した時の高さ
static int LabelHeightFor(HWND h, int w)
{
    wchar_t buf[2048] = {};
    GetWindowTextW(h, buf, _countof(buf));
    HDC dc = GetDC(h);
    HGDIOBJ old = SelectObject(dc, (HGDIOBJ)SendMessageW(h, WM_GETFONT, 0, 0));
    RECT r = { 0, 0, w, 0 };
    DrawTextW(dc, buf, -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, old);
    ReleaseDC(h, dc);
    return r.bottom;
}

// 項目の下の説明文。灰色で描く（地は親が描くタブの地。ダークでも同じ）
static LRESULT CALLBACK NoteProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
    switch (msg)
    {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        DrawThemeParentBackground(hwnd, dc, &rc);
        wchar_t buf[1024] = {};
        GetWindowTextW(hwnd, buf, _countof(buf));
        HGDIOBJ old = SelectObject(dc, (HGDIOBJ)SendMessageW(hwnd, WM_GETFONT, 0, 0));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, ThemeIsDark() ? RGB(160, 160, 160) : GetSysColor(COLOR_GRAYTEXT));
        DrawTextW(dc, buf, -1, &rc, DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(dc, old);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SETTEXT:
    {
        const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        InvalidateRect(hwnd, nullptr, FALSE);
        return r;
    }
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, NoteProc, id);
        break;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static HWND MkNote(HWND hDlg, int x, int y, int w, const wchar_t* text)
{
    HWND hw = MkLabel(hDlg, x, y, w, DlgPx(18), text);
    SetWindowSubclass(hw, NoteProc, 0x4E54, 0);
    return hw;
}

// マスの選択欄を置く所。場所を増やす形は 5 段 × 7 列（左右の列は 1〜3 段目の両端）、ふつうは 3 段 × 5 列（前の並び）。
// その形で使わないマス（真ん中・ふつうの形の増やした 8 か所）は false
static int ZoneGridRows(bool more) { return more ? 5 : 3; }
static int ZoneGridCols(bool more) { return more ? 7 : 5; }
static bool ZoneGridCell(int zone, bool more, int& row, int& col)
{
    const ClickZone z = static_cast<ClickZone>(zone);
    if (!ClickZoneUsed(z, more)) return false;
    const int lastRow = ZoneGridRows(more) - 1, lastCol = ZoneGridCols(more) - 1;
    switch (ClickZoneRow(z))
    {
    case 0:
    case 2:
    {
        const int c = zone - (ClickZoneRow(z) == 0 ? 0 : static_cast<int>(ClickZone::BottomFarLeft));
        row = ClickZoneRow(z) == 0 ? 0 : lastRow;
        col = c;
        if (!more)
            for (int k = 0; k < 5; k++)
                if (kClickZoneBasicCols[k] == c) col = k;
        return true;
    }
    default:
    {
        const bool left = zone < static_cast<int>(ClickZone::Center);
        row = more ? 1 + zone - (left ? static_cast<int>(ClickZone::LeftTop) : static_cast<int>(ClickZone::RightTop)) : 1;
        col = left ? 0 : lastCol;
        return true;
    }
    }
}
static int ZoneGridCellWidth(int width, bool more) { const int n = ZoneGridCols(more); return (width - DlgPx(6) * (n - 1)) / n; }

// タブの部品は重なり順の一番上にあり（一番下に移すと見出しが描かれない）、自分だけ描き直すと白い地で中の欄を
// 塗りつぶす（カーソルを乗せるまで見えない）。確認のメッセージが閉じた後や並べ直した後は、タブを先に描き終えてから、
// 見えている部品を 1 つずつ描き直す（最後に描かれるのがいつも欄の方になる）
static void RepaintSettingsPage(HWND hDlg)
{
    if (!g_hTab) return;
    RedrawWindow(g_hTab, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
    for (HWND c = GetWindow(hDlg, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT))
        if (c != g_hTab && IsWindowVisible(c))
            RedrawWindow(c, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_UPDATENOW | RDW_ALLCHILDREN);
}

// 画面クリック操作のタブの欄を、その形で使う物だけ出す（タブが出ている時だけ）。並べ直しはしない
static void UpdateZoneComboVisibility(HWND hDlg)
{
    const bool more = IsDlgButtonChecked(hDlg, IDC_ZONE_MORE) == BST_CHECKED;
    const bool tabShown = g_hTab && SendMessageW(g_hTab, TCM_GETCURSEL, 0, 0) == 5; // 画面クリック操作のタブ
    for (int i = 0; i < kClickZoneCount; i++)
        if (HWND combo = GetDlgItem(hDlg, IDC_ZONE_FIRST + i))
            ShowWindow(combo, tabShown && ClickZoneUsed(static_cast<ClickZone>(i), more) ? SW_SHOWNA : SW_HIDE);
}

static void LayoutClickTab(HWND hDlg)
{
    auto& L = g_clickLayout;
    if (!L.help || !L.frame) return;
    auto move = [](HWND h, int x, int y, int w, int hgt) { SetWindowPos(h, nullptr, x, y, w, hgt, SWP_NOZORDER | SWP_NOACTIVATE); };
    const int helpH = std::max(LabelHeightFor(L.help, L.width), DlgPx(20));
    move(L.help, L.left, L.top, L.width, helpH);

    // 場所を増やすかどうかで、欄の並び（段・列の数）と、出す欄が変わる
    const bool more = IsDlgButtonChecked(hDlg, IDC_ZONE_MORE) == BST_CHECKED;
    const int gap = DlgPx(6), cellW = ZoneGridCellWidth(L.width, more), rowH = DlgPx(more ? 34 : 44);
    const int gridT = L.top + helpH + DlgPx(16);
    {
        const int fw = L.width + DlgPx(8), fh = rowH * ZoneGridRows(more) + DlgPx(more ? 4 : 0);
        move(L.frame, L.left - DlgPx(4), gridT - DlgPx(8), fw, fh);
        // 枠は縁の線だけの形（内側をくり抜く）。四角の板のままだと、描き直す時に中の欄を地の色で塗りつぶす
        // （描く順は決まっていないので、カーソルを乗せるまで欄が見えなくなる）
        const int b = 3; // 刻みの線（2px）より少し広く
        HRGN ring = CreateRectRgn(0, 0, fw, fh);
        HRGN inner = CreateRectRgn(b, b, fw - b, fh - b);
        CombineRgn(ring, ring, inner, RGN_DIFF);
        DeleteObject(inner);
        SetWindowRgn(L.frame, ring, TRUE); // ring は部品が持つので消さない
    }
    for (int i = 0; i < kClickZoneCount; i++)
    {
        HWND combo = GetDlgItem(hDlg, IDC_ZONE_FIRST + i);
        int row = 0, col = 0;
        if (combo && ZoneGridCell(i, more, row, col))
            SetWindowPos(combo, nullptr, L.left + col * (cellW + gap), gridT + row * rowH, cellW, DlgPx(320), SWP_NOZORDER | SWP_NOACTIVATE);
    }
    UpdateZoneComboVisibility(hDlg);

    // 広さの行: 名前（折り返す）・数字の欄・図（右端）
    const int rowY = gridT + rowH * ZoneGridRows(more) + DlgPx(10);
    const int prevW = DlgPx(112), prevH = DlgPx(70), editW = DlgPx(70), eh = DlgPx(24);
    const int prevX = L.left + L.width - prevW;
    const int editX = prevX - DlgPx(14) - editW;
    const int labelW = std::max(DlgPx(60), editX - DlgPx(10) - L.left);
    const int labelH = std::max(LabelHeightFor(L.edgeLabel, labelW), DlgPx(20));
    const int lineH = std::max(prevH, labelH);
    move(L.edgeLabel, L.left, rowY + (lineH - labelH) / 2, labelW, labelH);
    move(L.edgeEdit, editX, rowY + (lineH - eh) / 2, editW, eh);
    SendMessageW(L.edgeUpDown, UDM_SETBUDDY, (WPARAM)L.edgeEdit, 0); // 欄の右に付け直す
    // 付け直すと上下ボタンが出てしまうので、タブに合わせて出し入れする（別のタブに出ていた）
    ShowWindow(L.edgeUpDown, g_hTab && SendMessageW(g_hTab, TCM_GETCURSEL, 0, 0) == 5 ? SW_SHOWNA : SW_HIDE);
    move(L.preview, prevX, rowY + (lineH - prevH) / 2, prevW, prevH);
    if (L.preview) InvalidateRect(L.preview, nullptr, FALSE); // 図の区切り（増やすかどうか）を合わせる
}

// 操作する場所の広さの図。左右と上下の操作する場所を塗り、場所の区切り（増やすかどうかで変わる）を線で描く（何もしない真ん中は塗らない）
static void DrawZonePreview(const DRAWITEMSTRUCT* di, int edge, bool more)
{
    HDC dc = di->hDC;
    const RECT rc = di->rcItem;
    const int W = rc.right - rc.left, H = rc.bottom - rc.top;
    const bool dark = ThemeIsDark();
    const COLORREF bg = dark ? ThemeColor(ThemeRole::Panel) : RGB(255, 255, 255);
    const COLORREF fill = dark ? RGB(38, 79, 120) : RGB(190, 220, 250);
    const COLORREF line = dark ? RGB(140, 140, 140) : RGB(120, 120, 120);
    auto box = [&](int l, int t, int r, int b, COLORREF c) {
        RECT x = { rc.left + l, rc.top + t, rc.left + r, rc.top + b };
        HBRUSH br = CreateSolidBrush(c);
        FillRect(dc, &x, br);
        DeleteObject(br);
    };
    edge = ClickZoneClampEdge(edge);
    const int rowH = H * ClickZoneRowPermille(edge) / 1000, side = W * edge / 100;
    box(0, 0, W, H, bg);
    box(0, 0, W, rowH, fill);
    box(0, H - rowH, W, H, fill);
    box(0, rowH, side, H - rowH, fill);
    box(W - side, rowH, W, H - rowH, fill);
    HPEN pen = CreatePen(PS_SOLID, 1, line);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    auto seg = [&](int x1, int y1, int x2, int y2) { MoveToEx(dc, rc.left + x1, rc.top + y1, nullptr); LineTo(dc, rc.left + x2, rc.top + y2); };
    seg(0, rowH, W, rowH);
    seg(0, H - rowH, W, H - rowH);
    seg(side, rowH, side, H - rowH);
    seg(W - side, rowH, W - side, H - rowH);
    for (int c = 1; c < (more ? 7 : 5); c++) // 上下の段の 7 つ・5 つ（click_zones.h の区切り）
    {
        const int x = W * (more ? kClickZoneRowEighths[c] : kClickZoneRowEighthsBasic[c]) / 8;
        seg(x, 0, x, rowH);
        seg(x, H - rowH, x, H);
    }
    for (int k = 1; k < 3 && more; k++) // 左右の列の 3 つ
    {
        const int y = rowH + (H - 2 * rowH) * k / 3;
        seg(0, y, side, y);
        seg(W - side, y, W, y);
    }
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
    Rectangle(dc, rc.left, rc.top, rc.right, rc.bottom);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}

static void ShowTabPage(int tabIndex)
{
    // タブの並び: 一般・表示・パフォーマンス・ショートカット・マウスジェスチャー・画面クリック操作
    for (auto h : g_generalControls) ShowWindow(h, tabIndex == 0 ? SW_SHOW : SW_HIDE);
    for (auto h : g_displayControls) ShowWindow(h, tabIndex == 1 ? SW_SHOW : SW_HIDE);
    for (auto h : g_perfControls) ShowWindow(h, tabIndex == 2 ? SW_SHOW : SW_HIDE);
    for (auto h : g_shortcutControls) ShowWindow(h, tabIndex == 3 ? SW_SHOW : SW_HIDE);
    for (auto h : g_gestureControls) ShowWindow(h, tabIndex == 4 ? SW_SHOW : SW_HIDE);
    for (auto h : g_clickControls) ShowWindow(h, tabIndex == 5 ? SW_SHOW : SW_HIDE);
    if (tabIndex == 5 && g_hTab) UpdateZoneComboVisibility(GetParent(g_hTab)); // 場所を増やさない時の 8 つの欄を隠す（並べ直しはしない）
}

static std::wstring I18nKeyForAction(const std::wstring& action)
{
    // 既存 i18n キーが action 名と不一致の分を調整
    if (action == L"original_size")   return L"kb.original";
    if (action == L"toggle_enlarge")  return L"settings.enlarge";
    if (action == L"toggle_archive_list") return L"settings.archivelist";
    if (action == L"toggle_click_zones") return L"settings.clickzones";
    if (action == L"ai_upscale")      return L"settings.aiupscale";
    if (action == L"page_gauge_always") return L"settings.pagegaugealways";
    if (action == L"detached_toolbar") return L"settings.detachedtoolbar";
    if (action == L"toggle_binding")  return L"kb.binding";
    if (action == L"rotate_cw")       return L"kb.rotate";
    if (action == L"toggle_bars")     return L"nav.toggle_bars";
    if (action == L"toggle_sidebar")  return L"nav.toggle_sidebar";
    if (action == L"toggle_file_list") return L"settings.hidefilelist";
    if (action == L"toggle_viewer_toolbar") return L"nav.toggle_viewertb";
    if (action == L"toggle_navbar")   return L"nav.toggle_navbar";
    if (action == L"toggle_addressbar") return L"nav.toggle_addressbar";
    if (action == L"simple_mode")     return L"menu.simple_mode";
    if (action == L"file_open")       return L"menu.open";
    if (action == L"file_open_folder") return L"menu.open_folder";
    return L"kb." + action;
}

std::wstring ActionDisplayName(const std::wstring& action)
{
    if (action == kZonePrevBook) return I18nGet(L"settings.zone.prevbook");
    if (action == kZoneNextBook) return I18nGet(L"settings.zone.nextbook");
    const std::wstring& s = I18nGet(I18nKeyForAction(action));
    if (!s.empty()) return s;
    for (auto& kb : GetKeyBindings())
        if (kb.action == action) return kb.label;
    return action;
}

static int SelectedGestureRow()
{
    if (!g_hGestureList) return -1;
    const int sel = (int)SendMessageW(g_hGestureList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
    return sel >= 0 && sel < (int)g_gestureRows.size() ? sel : -1;
}

// ジェスチャーの一覧を作り直す。selectCode が 0 なら、今選んでいるジェスチャーを選び直す
static void PopulateGestureList(UINT selectCode = 0)
{
    if (!g_hGestureList) return;
    if (!selectCode)
    {
        const int sel = SelectedGestureRow();
        if (sel >= 0) selectCode = g_gestureRows[sel].code;
    }
    const auto& bindings = GetKeyBindings();
    g_gestureRows = CollectGestures(bindings);

    SendMessageW(g_hGestureList, LVM_DELETEALLITEMS, 0, 0);
    int selRow = -1;
    for (int i = 0; i < (int)g_gestureRows.size(); i++)
    {
        std::wstring arrows = GestureArrows(g_gestureRows[i].code);
        std::wstring action = ActionDisplayName(bindings[g_gestureRows[i].binding].action);
        LVITEMW lvi = {};
        lvi.mask = LVIF_TEXT;
        lvi.iItem = i;
        lvi.pszText = (LPWSTR)arrows.c_str();
        SendMessageW(g_hGestureList, LVM_INSERTITEMW, 0, (LPARAM)&lvi);
        lvi.iSubItem = 1;
        lvi.pszText = (LPWSTR)action.c_str();
        SendMessageW(g_hGestureList, LVM_SETITEMTEXTW, i, (LPARAM)&lvi);
        if (g_gestureRows[i].code == selectCode) selRow = i;
    }
    if (selRow >= 0)
    {
        ListView_SetItemState(g_hGestureList, selRow, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(g_hGestureList, selRow, FALSE);
    }
}

static void PopulateKeyList()
{
    PopulateGestureList(); // 同じ割り当てを2つのタブで編集するので、いつも両方を作り直す
    if (!g_hKeyList) return;
    int prevSel = (int)SendMessageW(g_hKeyList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);

    SendMessageW(g_hKeyList, WM_SETREDRAW, FALSE, 0);
    SendMessageW(g_hKeyList, LVM_DELETEALLITEMS, 0, 0);
    auto& bindings = GetKeyBindings();
    std::vector<std::wstring> labelBuf(bindings.size());
    for (int i = 0; i < (int)bindings.size(); i++)
    {
        labelBuf[i] = I18nGet(I18nKeyForAction(bindings[i].action));
        if (labelBuf[i].empty()) labelBuf[i] = bindings[i].label;

        LVITEMW lvi = {};
        lvi.mask = LVIF_TEXT;
        lvi.iItem = i;
        lvi.pszText = (LPWSTR)labelBuf[i].c_str();
        SendMessageW(g_hKeyList, LVM_INSERTITEMW, 0, (LPARAM)&lvi);

        std::wstring keyStr = KeyBindingToString(bindings[i]);
        lvi.iSubItem = 1;
        lvi.pszText = (LPWSTR)keyStr.c_str();
        SendMessageW(g_hKeyList, LVM_SETITEMTEXTW, i, (LPARAM)&lvi);
    }
    // 選択を復元（スクロールは再描画後に行う）
    if (prevSel >= 0 && prevSel < (int)bindings.size())
        ListView_SetItemState(g_hKeyList, prevSel, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);

    SendMessageW(g_hKeyList, WM_SETREDRAW, TRUE, 0);
    RedrawWindow(g_hKeyList, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);

    if (prevSel >= 0 && prevSel < (int)bindings.size())
        ListView_EnsureVisible(g_hKeyList, prevSel, FALSE);
}

// 入力待ちダイアログ — キャプチャした KeyCombo を GWLP_USERDATA に格納
static LRESULT CALLBACK KeyCaptureProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    auto accept = [hwnd](KeyCombo in) -> bool {
        in.ctrl = GetKeyState(VK_CONTROL) < 0;
        in.shift = GetKeyState(VK_SHIFT) < 0;
        in.alt = GetKeyState(VK_MENU) < 0;
        if (!IsAssignable(in)) return false;
        if (auto* kc = (KeyCombo*)GetWindowLongPtrW(hwnd, GWLP_USERDATA)) *kc = in;
        // 破棄前に親を有効化しないと、別アプリへフォーカスが移ることがある
        EnableWindow(GetWindow(hwnd, GW_OWNER), TRUE);
        DestroyWindow(hwnd);
        return true;
    };
    auto mouse = [&accept](MouseCode code) { return accept(MakeMouseCombo(code)); };
    static bool s_midDown = false; // 中ボタンは離した時に決める（押しながらホイールを回せば、そちらで決める）
    static bool s_gesture = false; // 修飾なしの右ボタンを押したまま動かしている（ジェスチャーとして受け付ける）
    static GestureTracker s_tracker;
    auto screenPt = [hwnd](LPARAM lp) { POINT p = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; ClientToScreen(hwnd, &p); return p; };

    switch (msg)
    {
    case WM_MOUSEMOVE:
        if (s_gesture)
        {
            s_tracker.Feed(screenPt(lParam), MulDiv(20, (int)GetDpiForWindow(hwnd), 96));
            return 0;
        }
        break;
    case WM_RBUTTONUP:
        if (s_gesture)
        {
            s_gesture = false;
            if (GetCapture() == hwnd) ReleaseCapture();
            if (s_tracker.code && !s_tracker.tooLong) accept(MakeGestureCombo(s_tracker.code));
            return 0;
        }
        break;
    case WM_CAPTURECHANGED:
        s_gesture = false;
        break;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
    {
        UINT vk = (UINT)wParam;
        if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU ||
            vk == VK_LWIN || vk == VK_RWIN || vk == VK_PROCESSKEY || vk == VK_PACKET)
            return 0;
        if (msg == WM_SYSKEYDOWN && vk == VK_F4) break; // Alt+F4 は閉じる
        KeyCombo kc;
        kc.vk = vk;
        accept(kc);
        return 0;
    }
    case WM_SYSKEYUP:
        return 0; // Alt 単独でシステムメニューに入らない
    case WM_LBUTTONDOWN: mouse(MouseCode::Left); return 0;
    case WM_LBUTTONDBLCLK:
        // 修飾付きの2打目は通常の修飾クリックとして扱う
        if (!mouse(MouseCode::DoubleClick)) mouse(MouseCode::Left);
        return 0;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
        if (mouse(MouseCode::Right)) return 0; // Ctrl などを押しながらの右クリック
        // 修飾なし: 押したまま動かせばジェスチャー
        s_gesture = true;
        s_tracker.Start(screenPt(lParam));
        SetCapture(hwnd);
        return 0;
    case WM_MBUTTONDOWN:
    case WM_MBUTTONDBLCLK:
        s_midDown = true;
        SetCapture(hwnd);
        return 0;
    case WM_MBUTTONUP:
        if (GetCapture() == hwnd) ReleaseCapture();
        if (s_midDown) { s_midDown = false; mouse(MouseCode::Middle); }
        return 0;
    case WM_XBUTTONDOWN:
    case WM_XBUTTONDBLCLK:
        mouse(GET_XBUTTON_WPARAM(wParam) == XBUTTON1 ? MouseCode::X1 : MouseCode::X2);
        return TRUE;
    case WM_MOUSEWHEEL:
        if (GET_KEYSTATE_WPARAM(wParam) & MK_MBUTTON)
        {
            s_midDown = false;
            if (GetCapture() == hwnd) ReleaseCapture();
            mouse(GET_WHEEL_DELTA_WPARAM(wParam) > 0 ? MouseCode::MidWheelUp : MouseCode::MidWheelDown);
        }
        else
            mouse(GET_WHEEL_DELTA_WPARAM(wParam) > 0 ? MouseCode::WheelUp : MouseCode::WheelDown);
        return 0;
    case WM_MOUSEHWHEEL:
        mouse(GET_WHEEL_DELTA_WPARAM(wParam) > 0 ? MouseCode::TiltRight : MouseCode::TiltLeft);
        return 0;
    case WM_APPCOMMAND:
        if (GET_DEVICE_LPARAM(lParam) != FAPPCOMMAND_MOUSE)
        {
            KeyCombo kc;
            kc.vk = AppCommandToVk(GET_APPCOMMAND_LPARAM(lParam));
            if (accept(kc)) return TRUE;
        }
        break;
    case WM_CTLCOLORSTATIC:
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    case WM_CLOSE:
        EnableWindow(GetWindow(hwnd, GW_OWNER), TRUE);
        DestroyWindow(hwnd);
        return 0;
    case WM_CHAR:
    case WM_SYSCHAR:
        return 0; // ビープ音抑制
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// 受付中だけ有効なマウスフック。カーソルが受付ウィンドウの外（無効化中の設定画面の上など）に
// あっても入力を拾う。左/右クリックは閉じるボタン等の操作のため対象外。
static HWND g_captureWnd = nullptr;

static LRESULT CALLBACK CaptureMouseHook(int code, WPARAM wParam, LPARAM lParam)
{
    if (code == HC_ACTION && g_captureWnd && GetForegroundWindow() == g_captureWnd)
    {
        auto* m = reinterpret_cast<const MSLLHOOKSTRUCT*>(lParam);
        switch (wParam)
        {
        case WM_MBUTTONDOWN:
        case WM_XBUTTONDOWN:
        case WM_MOUSEWHEEL:
        case WM_MOUSEHWHEEL:
            // mouseData の上位ワードは各メッセージの wParam と同じ形式（ボタン番号/デルタ）
            PostMessageW(g_captureWnd, (UINT)wParam, m->mouseData & 0xFFFF0000u, MAKELPARAM(m->pt.x, m->pt.y));
            return 1;
        case WM_MBUTTONUP:
        case WM_XBUTTONUP:
            return 1;
        }
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}

// キーキャプチャ。成功時 true を返し kc に結果を格納。
static bool ShowKeyCaptureDialog(HWND hParent, KeyCombo& kc)
{
    // キーキャプチャ用ウィンドウクラス登録（1回のみ）
    static bool registered = false;
    if (!registered)
    {
        WNDCLASSEXW wc = {}; wc.cbSize = sizeof(wc);
        wc.style = CS_DBLCLKS;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpfnWndProc = KeyCaptureProc;
        wc.hInstance = g_app.hInstance;
        wc.lpszClassName = L"KarikariKeyCapture";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassExW(&wc);
        registered = true;
    }

    kc = {};

    // 親ウィンドウの中央に配置
    RECT parentRc; GetWindowRect(hParent, &parentRc);
    UINT dpi = GetDpiForWindow(hParent);
    auto S = [dpi](int v) { return MulDiv(v, (int)dpi, 96); };
    RECT wr = { 0, 0, S(400), S(200) };
    AdjustWindowRectExForDpi(&wr, WS_POPUP | WS_CAPTION | WS_SYSMENU, FALSE, WS_EX_DLGMODALFRAME, dpi);
    int w = wr.right - wr.left, h = wr.bottom - wr.top;
    int x = parentRc.left + (parentRc.right - parentRc.left - w) / 2;
    int y = parentRc.top + (parentRc.bottom - parentRc.top - h) / 2;

    HWND hDlg = CreateWindowExW(WS_EX_DLGMODALFRAME, L"KarikariKeyCapture", I18nGet(L"settings.keycapture").c_str(),
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        x, y, w, h, hParent, nullptr, g_app.hInstance, nullptr);
    if (!hDlg) return false;

    SetWindowLongPtrW(hDlg, GWLP_USERDATA, (LONG_PTR)&kc);

    const std::wstring prompt = I18nGet(L"settings.keyprompt") + L"\n\n" + I18nGet(L"settings.keyprompt.gesture");
    HWND hLabel = CreateWindowExW(0, L"STATIC", prompt.c_str(),
        WS_CHILD | WS_VISIBLE | SS_CENTER,
        S(12), S(16), S(376), S(170), hDlg, nullptr, g_app.hInstance, nullptr);
    if (g_dlgFont) SendMessageW(hLabel, WM_SETFONT, (WPARAM)g_dlgFont, TRUE);

    ThemeApplyDialog(hDlg);
    ShowWindow(hDlg, SW_SHOW);
    EnableWindow(hParent, FALSE);
    SetFocus(hDlg);

    g_captureWnd = hDlg;
    HHOOK hook = SetWindowsHookExW(WH_MOUSE_LL, CaptureMouseHook, g_app.hInstance, 0);
    RunModalLoop(hDlg, false); // IsDialogMessageWを使わない（キー入力を食わないように）
    if (hook) UnhookWindowsHookEx(hook);
    g_captureWnd = nullptr;

    if (IsWindow(hParent))
    {
        EnableWindow(hParent, TRUE);
        SetForegroundWindow(hParent);
        InvalidateRect(hParent, NULL, TRUE);
        UpdateWindow(hParent);
    }
    return IsAssignable(kc);
}

static std::wstring ActionLabel(const KeyBinding& kb)
{
    const std::wstring& s = I18nGet(I18nKeyForAction(kb.action));
    return s.empty() ? kb.label : s;
}

// 選択アクションに入力を追加（重複時は確認して付け替え）
static void AddKeyToSelection(HWND hDlg)
{
    auto& bindings = GetKeyBindings();
    int sel = (int)SendMessageW(g_hKeyList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
    if (sel < 0 || sel >= (int)bindings.size()) return;

    KeyCombo kc;
    if (!ShowKeyCaptureDialog(hDlg, kc)) return;

    auto same = [&kc](const KeyCombo& k) { return SameCombo(k, kc); };
    for (int i = 0; i < (int)bindings.size(); i++)
    {
        auto& keys = bindings[i].keys;
        if (std::none_of(keys.begin(), keys.end(), same)) continue;
        if (i == sel) return; // 登録済み

        std::wstring text = KeyComboToString(kc) + L": " + ActionLabel(bindings[i])
            + L"\n\n" + I18nGet(L"settings.keyconflict");
        if (MessageBoxW(hDlg, text.c_str(), I18nGet(L"dlg.confirm").c_str(), MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
        break;
    }
    for (auto& kb : bindings)
        kb.keys.erase(std::remove_if(kb.keys.begin(), kb.keys.end(), same), kb.keys.end());
    bindings[sel].keys.push_back(kc);
    PopulateKeyList();
}

// 選択アクションから入力を削除（複数あればメニューで選択）
static void RemoveKeyFromSelection(HWND hDlg)
{
    auto& bindings = GetKeyBindings();
    int sel = (int)SendMessageW(g_hKeyList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
    if (sel < 0 || sel >= (int)bindings.size()) return;
    auto& keys = bindings[sel].keys;
    if (keys.empty()) return;

    int idx = 0;
    if (keys.size() > 1)
    {
        HMENU hMenu = CreatePopupMenu();
        for (size_t j = 0; j < keys.size(); j++)
            AppendMenuW(hMenu, MF_STRING, j + 1, KeyComboToString(keys[j]).c_str());
        RECT rc;
        GetWindowRect(GetDlgItem(hDlg, IDC_KEY_REMOVE), &rc);
        idx = (int)TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_NONOTIFY, rc.left, rc.bottom, 0, hDlg, nullptr) - 1;
        DestroyMenu(hMenu);
        if (idx < 0) return;
    }
    keys.erase(keys.begin() + idx);
    PopulateKeyList();
}

// === ジェスチャーの追加・変更の小窓 ===
enum { IDC_GE_ARROWS = 301, IDC_GE_CLEAR, IDC_GE_UP, IDC_GE_RIGHT, IDC_GE_DOWN, IDC_GE_LEFT, IDC_GE_ACTION, IDC_GE_PAD };

struct GestureEditState
{
    UINT code = 0;
    int action = -1;
    bool ok = false;
    bool drawing = false;
    int color = 0; // 設定画面のコンボで今選んでいる軌跡の色
    GestureTracker tracker;
    std::vector<POINT> trail; // 描く場所の座標
};

static GestureEditState* GestureEditOf(HWND hDlg) { return (GestureEditState*)GetWindowLongPtrW(hDlg, GWLP_USERDATA); }

static void GestureEditShowCode(HWND hDlg)
{
    auto* st = GestureEditOf(hDlg);
    if (!st) return;
    SetDlgItemTextW(hDlg, IDC_GE_ARROWS, (st->code ? GestureArrows(st->code) : I18nGet(L"gesture.none")).c_str());
}

static void PaintGesturePad(HWND hwnd, HDC hdc, const GestureEditState* st)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    const UINT dpi = GetDpiForWindow(hwnd);
    auto S = [dpi](int v) { return MulDiv(v, (int)dpi, 96); };
    const bool dark = ThemeIsDark();

    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    HBRUSH bg = CreateSolidBrush(dark ? RGB(32, 32, 32) : GetSysColor(COLOR_WINDOW));
    FillRect(mem, &rc, bg);
    DeleteObject(bg);
    HBRUSH frame = CreateSolidBrush(dark ? ThemeColor(ThemeRole::Border) : GetSysColor(COLOR_BTNSHADOW));
    FrameRect(mem, &rc, frame);
    DeleteObject(frame);

    // 描いていない時だけ案内を出す
    if (!st || st->trail.empty())
    {
        HGDIOBJ oldFont = SelectObject(mem, g_dlgFont);
        SetBkMode(mem, TRANSPARENT);
        SetTextColor(mem, dark ? RGB(160, 160, 160) : GetSysColor(COLOR_GRAYTEXT));
        const std::wstring& text = I18nGet(L"settings.gesture.draw");
        RECT tr = { S(12), 0, rc.right - S(12), 0 };
        DrawTextW(mem, text.c_str(), -1, &tr, DT_CALCRECT | DT_WORDBREAK | DT_CENTER | DT_NOPREFIX);
        const int h = tr.bottom - tr.top;
        tr = { S(12), (rc.bottom - h) / 2, rc.right - S(12), (rc.bottom + h) / 2 };
        DrawTextW(mem, text.c_str(), -1, &tr, DT_WORDBREAK | DT_CENTER | DT_NOPREFIX);
        SelectObject(mem, oldFont);
    }
    else
        GestureDrawTrail(mem, st->trail.data(), (int)st->trail.size(), dpi, st->color);

    BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

// 描く場所。左右どちらのボタンでも描ける
static LRESULT CALLBACK GesturePadProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HWND hDlg = GetParent(hwnd);
    GestureEditState* st = GestureEditOf(hDlg);
    const POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    switch (msg)
    {
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK:
        if (!st) break;
        st->drawing = true;
        st->tracker.Start(pt);
        st->trail.assign(1, pt);
        SetCapture(hwnd);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_MOUSEMOVE:
        if (st && st->drawing)
        {
            st->tracker.Feed(pt, MulDiv(20, (int)GetDpiForWindow(hwnd), 96));
            st->trail.push_back(pt);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
        if (st && st->drawing)
        {
            st->drawing = false;
            ReleaseCapture();
            if (st->tracker.tooLong) MessageBeep(MB_ICONWARNING); // 5画以上は付けられない
            else if (st->tracker.code)
            {
                st->code = st->tracker.code;
                GestureEditShowCode(hDlg);
            }
            if (!st->tracker.code || st->tracker.tooLong) st->trail.clear(); // 描いた線は、決まった時だけ残す
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_CAPTURECHANGED:
        if (st && st->drawing)
        {
            st->drawing = false;
            st->trail.clear();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_CONTEXTMENU:
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        PaintGesturePad(hwnd, hdc, st);
        EndPaint(hwnd, &ps);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void CloseGestureEdit(HWND hDlg)
{
    EnableWindow(GetWindow(hDlg, GW_OWNER), TRUE); // 破棄前に親を有効化（フォーカスが別アプリへ移らないように）
    DestroyWindow(hDlg);
}

static LRESULT CALLBACK GestureEditProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    GestureEditState* st = GestureEditOf(hwnd);
    switch (msg)
    {
    case WM_COMMAND:
        if (!st) break;
        switch (LOWORD(wParam))
        {
        case IDC_GE_CLEAR:
            st->code = 0;
            st->trail.clear();
            InvalidateRect(GetDlgItem(hwnd, IDC_GE_PAD), nullptr, FALSE);
            GestureEditShowCode(hwnd);
            return 0;
        case IDC_GE_UP: case IDC_GE_RIGHT: case IDC_GE_DOWN: case IDC_GE_LEFT:
        {
            // 矢印の順は GestureDir と同じ（↑=1 →=2 ↓=3 ←=4）。同じ向きを続けては足せない
            const int dir = LOWORD(wParam) - IDC_GE_UP + 1;
            if (GestureStrokeCount(st->code) >= kGestureMaxStrokes || (st->code && GestureLastDir(st->code) == dir))
            {
                MessageBeep(MB_OK);
                return 0;
            }
            st->code = st->code * 5 + dir;
            st->trail.clear(); // 描いた線とは別の形になる
            InvalidateRect(GetDlgItem(hwnd, IDC_GE_PAD), nullptr, FALSE);
            GestureEditShowCode(hwnd);
            return 0;
        }
        case IDOK:
        {
            HWND combo = GetDlgItem(hwnd, IDC_GE_ACTION);
            const int sel = (int)SendMessageW(combo, CB_GETCURSEL, 0, 0);
            if (!IsValidGesture(st->code) || sel < 0)
            {
                MessageBeep(MB_OK);
                return 0;
            }
            st->action = (int)SendMessageW(combo, CB_GETITEMDATA, sel, 0);
            st->ok = true;
            CloseGestureEdit(hwnd);
            return 0;
        }
        case IDCANCEL:
            CloseGestureEdit(hwnd);
            return 0;
        }
        break;
    case WM_CLOSE:
        CloseGestureEdit(hwnd);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ジェスチャーと操作（割り当ての位置）を選ばせる。OK なら true
static bool ShowGestureEditDialog(HWND hParent, UINT& code, int& action)
{
    static bool registered = false;
    if (!registered)
    {
        WNDCLASSEXW wc = {}; wc.cbSize = sizeof(wc);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hInstance = g_app.hInstance;
        wc.lpfnWndProc = GestureEditProc;
        wc.lpszClassName = L"KarikariGestureEdit";
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        RegisterClassExW(&wc);
        wc.style = CS_DBLCLKS;
        wc.lpfnWndProc = GesturePadProc;
        wc.lpszClassName = L"KarikariGesturePad";
        wc.hbrBackground = nullptr;
        wc.hCursor = LoadCursorW(nullptr, IDC_CROSS);
        RegisterClassExW(&wc);
        registered = true;
    }

    GestureEditState st;
    st.code = code;
    st.action = action;
    st.color = SanitizeGestureColor((int)SendDlgItemMessageW(hParent, IDC_GESTURE_COLOR, CB_GETCURSEL, 0, 0));

    const UINT dpi = GetDpiForWindow(hParent);
    auto S = [dpi](int v) { return MulDiv(v, (int)dpi, 96); };
    const int CW = S(400), CH = S(340);
    RECT wr = { 0, 0, CW, CH };
    AdjustWindowRectExForDpi(&wr, WS_POPUP | WS_CAPTION | WS_SYSMENU, FALSE, WS_EX_DLGMODALFRAME, dpi);
    const int w = wr.right - wr.left, h = wr.bottom - wr.top;
    RECT pr; GetWindowRect(hParent, &pr);
    const int x = pr.left + (pr.right - pr.left - w) / 2, y = pr.top + (pr.bottom - pr.top - h) / 2;

    HWND hDlg = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT, L"KarikariGestureEdit",
        I18nGet(L"settings.gesture.title").c_str(), WS_POPUP | WS_CAPTION | WS_SYSMENU,
        x, y, w, h, hParent, nullptr, g_app.hInstance, nullptr);
    if (!hDlg) return false;
    SetWindowLongPtrW(hDlg, GWLP_USERDATA, (LONG_PTR)&st);

    const int m = S(14), inner = CW - m * 2;
    auto font = [](HWND hw, HFONT f) { SendMessageW(hw, WM_SETFONT, (WPARAM)f, TRUE); return hw; };
    auto ctl = [&](const wchar_t* cls, const wchar_t* text, DWORD style, int cx, int cy, int cw, int chh, int id) {
        return font(CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, cx, cy, cw, chh,
            hDlg, (HMENU)(INT_PTR)id, g_app.hInstance, nullptr), g_dlgFont);
    };

    // 1行目: 「ジェスチャー: ↓→」と［クリア］
    int clearW = S(80);
    {
        const std::wstring& text = I18nGet(L"settings.gesture.clear");
        HDC hdc = GetDC(hDlg);
        HGDIOBJ old = SelectObject(hdc, g_dlgFont);
        SIZE size = {};
        GetTextExtentPoint32W(hdc, text.c_str(), (int)text.size(), &size);
        SelectObject(hdc, old);
        ReleaseDC(hDlg, hdc);
        clearW = std::max(clearW, (int)size.cx + S(16));
    }
    ctl(L"STATIC", (I18nGet(L"input.gesture") + L":").c_str(), SS_LEFT, m, S(17), S(110), S(20), -1);
    font(ctl(L"STATIC", L"", SS_LEFT | SS_NOPREFIX, m + S(112), S(14), inner - S(112) - clearW - S(8), S(24), IDC_GE_ARROWS),
         g_dlgFontBold ? g_dlgFontBold : g_dlgFont);
    ctl(L"BUTTON", I18nGet(L"settings.gesture.clear").c_str(), BS_PUSHBUTTON | WS_TABSTOP, CW - m - clearW, S(12), clearW, S(26), IDC_GE_CLEAR);

    // 描く場所
    CreateWindowExW(0, L"KarikariGesturePad", L"", WS_CHILD | WS_VISIBLE, m, S(48), inner, S(150),
        hDlg, (HMENU)(INT_PTR)(IDC_GE_PAD), g_app.hInstance, nullptr);

    // 矢印のボタン（1画ずつ足す）
    static const wchar_t* kArrows[] = { L"↑", L"→", L"↓", L"←" };
    for (int i = 0; i < 4; i++)
        ctl(L"BUTTON", kArrows[i], BS_PUSHBUTTON | WS_TABSTOP, m + i * S(46), S(208), S(40), S(28), IDC_GE_UP + i);
    // 足せない時はビープだけなので、決まりを横に書いておく
    ctl(L"STATIC", I18nGet(L"settings.gesture.limit").c_str(), SS_LEFT | SS_NOPREFIX,
        m + 4 * S(46) + S(4), S(206), inner - 4 * S(46) - S(4), S(34), -1);

    // 操作
    ctl(L"STATIC", (I18nGet(L"settings.action") + L":").c_str(), SS_LEFT, m, S(255), S(110), S(20), -1);
    HWND combo = ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, m + S(112), S(251), inner - S(112), S(320), IDC_GE_ACTION);
    const auto& bindings = GetKeyBindings();
    for (int i = 0; i < (int)bindings.size(); i++)
    {
        const int idx = (int)SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)ActionDisplayName(bindings[i].action).c_str());
        SendMessageW(combo, CB_SETITEMDATA, idx, i);
        if (i == action) SendMessageW(combo, CB_SETCURSEL, idx, 0);
    }
    if (SendMessageW(combo, CB_GETCURSEL, 0, 0) < 0) SendMessageW(combo, CB_SETCURSEL, 0, 0);

    // OK / キャンセル
    ctl(L"BUTTON", I18nGet(L"settings.ok").c_str(), BS_DEFPUSHBUTTON | WS_TABSTOP, CW - m - S(75) * 2 - S(8), CH - S(40), S(75), S(26), IDOK);
    ctl(L"BUTTON", I18nGet(L"settings.cancel").c_str(), BS_PUSHBUTTON | WS_TABSTOP, CW - m - S(75), CH - S(40), S(75), S(26), IDCANCEL);

    GestureEditShowCode(hDlg);
    ThemeApplyDialog(hDlg);
    ShowWindow(hDlg, SW_SHOW);
    EnableWindow(hParent, FALSE);
    SetFocus(combo);

    RunModalLoop(hDlg, true); // Tab・Enter・Esc
    if (IsWindow(hParent))
    {
        EnableWindow(hParent, TRUE);
        SetForegroundWindow(hParent);
    }
    if (!st.ok) return false;
    code = st.code;
    action = st.action;
    return true;
}

// 追加（row < 0）か変更
static void EditGestureRow(HWND hDlg, int row)
{
    auto& bindings = GetKeyBindings();
    if (bindings.empty()) return;
    const UINT oldCode = row >= 0 ? g_gestureRows[row].code : 0;
    UINT code = oldCode;
    int action = row >= 0 ? (int)g_gestureRows[row].binding : 0;
    if (!ShowGestureEditDialog(hDlg, code, action)) return;
    if (action < 0 || action >= (int)bindings.size()) return;

    // 別の操作に付いているジェスチャーなら、付け替えてよいか聞く（変更前の自分の行は除く）
    const int owner = FindGestureOwner(bindings, code);
    if (owner >= 0 && owner != action && code != oldCode)
    {
        std::wstring text = KeyComboToString(MakeGestureCombo(code)) + L": " + ActionLabel(bindings[owner])
            + L"\n\n" + I18nGet(L"settings.keyconflict");
        if (MessageBoxW(hDlg, text.c_str(), I18nGet(L"dlg.confirm").c_str(), MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
    }
    if (oldCode) RemoveGesture(bindings, oldCode);
    AssignGesture(bindings, code, (size_t)action);
    PopulateKeyList();
    PopulateGestureList(code);
}

static void RemoveGestureRow(int row)
{
    if (row < 0) return;
    RemoveGesture(GetKeyBindings(), g_gestureRows[row].code);
    PopulateKeyList();
}

static std::vector<KeyBinding> g_keyBindingsBackup;

// CreateDialog で作ったモードレスなので EndDialog では破棄されない。
// 破棄しないと ShowSettingsDialog のループが終わらず、メインループに戻れない。
static void CloseSettingsDialog(HWND hDlg)
{
    EnableWindow(GetWindow(hDlg, GW_OWNER), TRUE);
    DestroyWindow(hDlg);
    g_hKeyList = nullptr;
    g_hGestureList = nullptr;
    g_gestureRows.clear();
    g_hTab = nullptr;
}

static bool g_editToolbars = false; // 閉じた後、ツールバーの編集を始める
static bool g_openCorrection = false; // 閉じた後に画像の補正の窓を開く
static int g_themeOnOpen = ThemeLight; // キャンセルで戻す先
static bool g_addressOnOpen = true;    // キャンセルで戻す先（アドレスバーの表示）
static bool g_statusOnOpen = true;     // キャンセルで戻す先（ステータスバーの表示）

// ステータスバーの表示を、チェックした時にその場で見せる（保存は OK のとき）
static void PreviewStatusBar(bool show)
{
    if (g_app.showStatusBar == show) return;
    g_app.showStatusBar = show;
    LayoutChildren(g_app.wnd.hwndMain);
}

// アドレスバーの表示を、チェックした時にその場で見せる（保存は OK のとき）
static void PreviewAddressBar(bool show)
{
    if (g_app.showAddressBar == show) return;
    g_app.showAddressBar = show;
    LayoutChildren(g_app.wnd.hwndMain);
}

// 選んだテーマを、その場で見せる（保存は OK のとき）
static void PreviewTheme(HWND hDlg, int mode)
{
    if (!ThemeSetMode(mode)) return;
    ApplyThemeToMainWindow();
    ThemeApplyDialog(hDlg);
}

// === 言語をその場で切り替える ===
// 画面を作り直すと編集中の値が消えるので、文字だけを入れ替える
struct SettingsText { HWND hwnd; const wchar_t* key; };
static std::vector<SettingsText> g_settingsTexts;
static std::wstring g_langOnOpen; // キャンセルで戻す先

static const struct { UINT id; const wchar_t* key; int minW; } kKeyButtons[] = {
    { IDC_KEY_ADD, L"settings.addkey", 90 }, { IDC_KEY_REMOVE, L"settings.removekey", 90 }, { IDC_KEY_RESET, L"settings.resetkeys", 120 },
};
static const struct { UINT id; const wchar_t* key; int minW; } kGestureButtons[] = {
    { IDC_GESTURE_ADD, L"settings.gesture.add", 80 }, { IDC_GESTURE_EDIT, L"settings.gesture.edit", 80 },
    { IDC_GESTURE_REMOVE, L"settings.gesture.remove", 80 }, { IDC_GESTURE_RESET, L"settings.gesture.reset", 140 },
};

// ボタンの幅は文字に合わせる（言語で長さが違う）
static int SettingsButtonWidth(HWND hDlg, const wchar_t* key, int minW)
{
    const std::wstring& text = I18nGet(key);
    HDC hdc = GetDC(hDlg);
    HGDIOBJ old = SelectObject(hdc, g_dlgFont);
    SIZE size = {};
    GetTextExtentPoint32W(hdc, text.c_str(), (int)text.size(), &size);
    SelectObject(hdc, old);
    ReleaseDC(hDlg, hdc);
    return std::max(MulDiv(minW, g_settingsDpi, 96), (int)size.cx + MulDiv(16, g_settingsDpi, 96));
}

static void FillGestureButtonCombo(HWND combo, int sel)
{
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    for (const wchar_t* key : { L"settings.gesturebutton.right", L"settings.gesturebutton.left", L"settings.gesturebutton.both" })
        SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)I18nGet(key).c_str());
    SendMessageW(combo, CB_SETCURSEL, SanitizeGestureButton(sel), 0);
}

static void FillGestureColorCombo(HWND combo, int sel)
{
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    for (const wchar_t* key : { L"settings.gesturecolor.orange", L"settings.gesturecolor.green", L"settings.gesturecolor.cyan",
                                L"settings.gesturecolor.red", L"settings.gesturecolor.yellow", L"settings.gesturecolor.system" })
        SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)I18nGet(key).c_str());
    SendMessageW(combo, CB_SETCURSEL, SanitizeGestureColor(sel), 0);
}

static void FillThemeCombo(HWND combo, int sel)
{
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    for (const wchar_t* key : { L"settings.theme.light", L"settings.theme.dark" })
        SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)I18nGet(key).c_str());
    SendMessageW(combo, CB_SETCURSEL, sel, 0);
}

// サムネイルの保存に使っている量を出す
static void ShowThumbDiskUsage(HWND hDlg)
{
    const std::wstring text = InsertName(I18nGet(L"settings.thumbdiskused"), FormatFileSizeUtil(ThumbDiskUsage()));
    SetDlgItemTextW(hDlg, IDC_THUMB_DISK_USED, text.c_str());
}

// === クリックのタブ: マスのコンボ ===
// 中身は「なし」と操作の並び。既定のままのマスは、既定の操作の行を選んで出す（「既定」の行は置かない。ユーザーの希望）
static std::vector<std::wstring> g_zoneActions; // コンボの 2 番目からの操作の名前

// マスの選択肢に出す操作（ユーザーの指摘で、画像を見ている時のページ・本・移動・表示の切替だけにしぼる）
static const wchar_t* const kZoneActions[] = {
    L"prev_page", L"next_page", L"first_page", L"last_page", L"prev_archive", L"next_archive",
    kZonePrevBook, kZoneNextBook, L"slideshow",
    L"nav_back", L"nav_forward", L"nav_up", L"page_list",
    L"image_only", L"simple_mode", L"toggle_sidebar", L"toggle_bars",
    L"bookshelf", L"history", L"stars",
};

static std::wstring ZoneDefault(int zone)
{
    return ClickZoneDefaultAction(static_cast<ClickZone>(zone), GetCachedSettings().reversePageButtons);
}

static void FillZoneCombo(HWND combo, int zone, const std::wstring& value)
{
    if (g_zoneActions.empty())
        for (auto* a : kZoneActions) g_zoneActions.push_back(a);
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)I18nGet(L"settings.zone.none").c_str());
    const std::wstring shown = value == kZoneNone ? L"" : value.empty() ? ZoneDefault(zone) : value; // 空＝なし
    int sel = 0;
    for (size_t i = 0; i < g_zoneActions.size(); i++)
    {
        SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)ActionDisplayName(g_zoneActions[i]).c_str());
        if (!shown.empty() && shown == g_zoneActions[i]) sel = (int)i + 1;
    }
    SendMessageW(combo, CB_SETCURSEL, sel, 0);
}

// 既定の操作と同じなら空（既定）で保存する。左右逆の設定に合わせて入れ替わる動きを保つため
static std::wstring ZoneComboValue(HWND combo, int zone)
{
    if (!combo) return L""; // 真ん中のマスは選択欄が無い（いつも何もしない）
    const int sel = (int)SendMessageW(combo, CB_GETCURSEL, 0, 0);
    const std::wstring def = ZoneDefault(zone);
    std::wstring action;
    if (sel >= 1 && sel - 1 < (int)g_zoneActions.size()) action = g_zoneActions[sel - 1];
    if (action.empty()) return def.empty() ? L"" : kZoneNone; // なし
    return action == def ? L"" : action;
}

static void FillZoneCombos(HWND hDlg, const std::wstring (&values)[kClickZoneCount])
{
    for (int i = 0; i < kClickZoneCount; i++)
        if (HWND combo = GetDlgItem(hDlg, IDC_ZONE_FIRST + i)) FillZoneCombo(combo, i, values[i]);
}

static void UpdateSettingsTexts(HWND hDlg)
{
    SetWindowTextW(hDlg, I18nGet(L"ui.settings").c_str());
    for (auto& t : g_settingsTexts) SetWindowTextW(t.hwnd, I18nGet(t.key).c_str());
    LayoutClickTab(hDlg); // クリックのタブの説明の高さが変わる
    ShowThumbDiskUsage(hDlg);

    TCITEMW tci = {};
    tci.mask = TCIF_TEXT;
    tci.pszText = (LPWSTR)I18nGet(L"settings.tab.general").c_str();
    SendMessageW(g_hTab, TCM_SETITEMW, 0, (LPARAM)&tci);
    tci.pszText = (LPWSTR)I18nGet(L"settings.display").c_str();
    SendMessageW(g_hTab, TCM_SETITEMW, 1, (LPARAM)&tci);
    tci.pszText = (LPWSTR)I18nGet(L"settings.perf").c_str();
    SendMessageW(g_hTab, TCM_SETITEMW, 2, (LPARAM)&tci);
    tci.pszText = (LPWSTR)I18nGet(L"settings.tab.shortcuts").c_str();
    SendMessageW(g_hTab, TCM_SETITEMW, 3, (LPARAM)&tci);
    tci.pszText = (LPWSTR)I18nGet(L"settings.tab.gesture").c_str();
    SendMessageW(g_hTab, TCM_SETITEMW, 4, (LPARAM)&tci);
    tci.pszText = (LPWSTR)I18nGet(L"settings.tab.click").c_str();
    SendMessageW(g_hTab, TCM_SETITEMW, 5, (LPARAM)&tci);
    {
        std::wstring zones[kClickZoneCount];
        for (int i = 0; i < kClickZoneCount; i++) zones[i] = ZoneComboValue(GetDlgItem(hDlg, IDC_ZONE_FIRST + i), i);
        FillZoneCombos(hDlg, zones); // 言語を替えた時に名前を出し直す
    }

    HWND theme = GetDlgItem(hDlg, IDC_THEME_COMBO);
    FillThemeCombo(theme, (int)SendMessageW(theme, CB_GETCURSEL, 0, 0));
    HWND gbtn = GetDlgItem(hDlg, IDC_GESTURE_BUTTON);
    FillGestureButtonCombo(gbtn, (int)SendMessageW(gbtn, CB_GETCURSEL, 0, 0));
    HWND gcol = GetDlgItem(hDlg, IDC_GESTURE_COLOR);
    FillGestureColorCombo(gcol, (int)SendMessageW(gcol, CB_GETCURSEL, 0, 0));

    LVCOLUMNW lvc = {};
    lvc.mask = LVCF_TEXT;
    lvc.pszText = (LPWSTR)I18nGet(L"settings.action").c_str();
    SendMessageW(g_hKeyList, LVM_SETCOLUMNW, 0, (LPARAM)&lvc);
    lvc.pszText = (LPWSTR)I18nGet(L"settings.key").c_str();
    SendMessageW(g_hKeyList, LVM_SETCOLUMNW, 1, (LPARAM)&lvc);
    lvc.pszText = (LPWSTR)I18nGet(L"input.gesture").c_str();
    SendMessageW(g_hGestureList, LVM_SETCOLUMNW, 0, (LPARAM)&lvc);
    lvc.pszText = (LPWSTR)I18nGet(L"settings.action").c_str();
    SendMessageW(g_hGestureList, LVM_SETCOLUMNW, 1, (LPARAM)&lvc);
    const bool listVisible = IsWindowVisible(g_hKeyList) != FALSE;
    const int top = ListView_GetTopIndex(g_hKeyList);
    PopulateKeyList();
    ShowWindow(g_hKeyList, listVisible ? SW_SHOWNA : SW_HIDE); // WM_SETREDRAW が表示状態を変えるため
    ListView_EnsureVisible(g_hKeyList, ListView_GetItemCount(g_hKeyList) - 1, FALSE); // 一覧の位置を元に戻す
    ListView_EnsureVisible(g_hKeyList, top, FALSE);

    auto resize = [hDlg](UINT id, int x, int w) { // x < 0 なら今の位置のまま
        HWND h = GetDlgItem(hDlg, id);
        RECT r;
        GetWindowRect(h, &r);
        MapWindowPoints(nullptr, hDlg, (LPPOINT)&r, 2);
        if (x < 0) x = r.left;
        SetWindowPos(h, nullptr, x, r.top, w, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
        return x + w + MulDiv(6, g_settingsDpi, 96);
    };
    int x = -1;
    for (auto& k : kKeyButtons) x = resize(k.id, x, SettingsButtonWidth(hDlg, k.key, k.minW));
    x = -1;
    for (auto& k : kGestureButtons) x = resize(k.id, x, SettingsButtonWidth(hDlg, k.key, k.minW));
    resize(IDC_DEFAULTS, -1, SettingsButtonWidth(hDlg, L"settings.resetall", 120));
    {
        // サムネイルを削除するボタンは右端をそろえたまま幅を変え、左の使用量の欄をその手前までにする
        RECT btn, used;
        GetWindowRect(GetDlgItem(hDlg, IDC_THUMB_DISK_CLEAR), &btn);
        GetWindowRect(GetDlgItem(hDlg, IDC_THUMB_DISK_USED), &used);
        MapWindowPoints(nullptr, hDlg, (LPPOINT)&btn, 2);
        MapWindowPoints(nullptr, hDlg, (LPPOINT)&used, 2);
        const int bw = SettingsButtonWidth(hDlg, L"settings.thumbdiskclear", 90);
        resize(IDC_THUMB_DISK_CLEAR, btn.right - bw, bw);
        resize(IDC_THUMB_DISK_USED, -1, btn.right - bw - used.left - MulDiv(12, g_settingsDpi, 96));
        GetWindowRect(GetDlgItem(hDlg, IDC_EDIT_TOOLBARS), &btn);
        MapWindowPoints(nullptr, hDlg, (LPPOINT)&btn, 2);
        const int ew = SettingsButtonWidth(hDlg, L"toolbar.edit", 90);
        resize(IDC_EDIT_TOOLBARS, btn.right - ew, ew);
        const int cw = SettingsButtonWidth(hDlg, L"settings.correction.open", 90);
        resize(IDC_CORRECTION, btn.right - cw, cw);
    }
    RedrawWindow(hDlg, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

static void PreviewLanguage(HWND hDlg, const std::wstring& lang)
{
    if (lang == I18nGetLang()) return;
    I18nSetLang(lang);
    RebuildUI();
    UpdateSettingsTexts(hDlg);
}

// 設定画面のチェックと数値の欄。開いた時・初期値に戻す時・OK の時はこの表を回すので、
// 設定を1つ足す時は、画面に置く所とここに1行足せばよい
struct CheckSetting { int id; bool AppSettings::* member; bool inverted = false; }; // inverted: チェックありが false
static const CheckSetting kCheckSettings[] = {
    { IDC_WRAP_NAV,      &AppSettings::wrapNavigation },
    { IDC_SPREAD_FIRST,  &AppSettings::spreadFirstSingle },
    { IDC_REVERSE_PAGE,  &AppSettings::reversePageButtons, true }, // チェックあり＝右が次（中の値は「左が次」）
    { IDC_RECURSIVE,     &AppSettings::recursiveLoad },
    { IDC_AUTOPLAY,      &AppSettings::autoPlayMedia },
    { IDC_SHOW_ADDRESS,  &AppSettings::showAddressBar },
    { IDC_SHOW_STATUS,   &AppSettings::showStatusBar },
    { IDC_AUTOHIDE_TOOLBAR, &AppSettings::autoHideViewerToolbar },
    { IDC_KEEP_ROTATION, &AppSettings::keepRotation },
    { IDC_DETACHED_TOOLBAR, &AppSettings::detachedToolbarAlways },
    { IDC_HIDE_FILELIST, &AppSettings::hideFileList },
    { IDC_SIMPLE_HIDE_SIDENAV, &AppSettings::simpleHideSideNav },
    { IDC_PAGE_GAUGE,    &AppSettings::pageGauge },
    { IDC_PAGE_GAUGE_ALWAYS, &AppSettings::pageGaugeAlways },
    { IDC_HIDE_CURSOR,   &AppSettings::hideCursor },
    { IDC_AI_UPSCALE,    &AppSettings::aiUpscale },
    { IDC_STAR_RATING,   &AppSettings::starRating },
    { IDC_CLICK_ZONES,   &AppSettings::clickZones },
    { IDC_ZONE_MORE,     &AppSettings::clickZonesMore },
    { IDC_GESTURE,       &AppSettings::mouseGesture },
    { IDC_GESTURE_TRAIL, &AppSettings::gestureTrail },
    { IDC_VIEWER_MENU,   &AppSettings::viewerContextMenu },
    { IDC_THUMB_DISK,    &AppSettings::thumbDiskCache },
};
struct NumberSetting { int id; int AppSettings::* member; int lo, hi; };
static const NumberSetting kNumberSettings[] = {
    { IDC_CACHE_EDIT,   &AppSettings::cacheSizeMB,   50, 2000 },
    { IDC_THUMB_EDIT,   &AppSettings::thumbnailSize, kThumbSizeMin, kThumbSizeMax },
    { IDC_PREVIEW_EDIT, &AppSettings::previewSize,   64, 1024 },
    { IDC_FONT_EDIT,    &AppSettings::fontSize,      6, 24 },
    { IDC_NAVBAR_SCALE, &AppSettings::navBarScale,   kNavBarScaleMin, kNavBarScaleMax },
    { IDC_THUMB_DISK_MB, &AppSettings::thumbDiskCacheMB, 50, 10000 },
    { IDC_ZONE_EDGE,    &AppSettings::clickZoneEdge, kClickZoneEdgeMin, kClickZoneEdgeMax },
};

static const NumberSetting& FindNumberSetting(int id)
{
    for (const auto& n : kNumberSettings)
        if (n.id == id) return n;
    return kNumberSettings[0]; // 表にない ID は渡さない
}

static void PutSettingsToDialog(HWND hDlg, const AppSettings& s)
{
    for (const auto& c : kCheckSettings)
        CheckDlgButton(hDlg, c.id, (s.*c.member != c.inverted) ? BST_CHECKED : BST_UNCHECKED);
    for (const auto& n : kNumberSettings)
        SetDlgItemInt(hDlg, n.id, s.*n.member, FALSE);
    LayoutClickTab(hDlg); // 場所を増やすかどうかで欄の並びが変わる
}

static void TakeSettingsFromDialog(HWND hDlg, AppSettings& s)
{
    for (const auto& c : kCheckSettings)
        s.*c.member = ((IsDlgButtonChecked(hDlg, c.id) == BST_CHECKED) != c.inverted);
    for (const auto& n : kNumberSettings)
    {
        int v = (int)GetDlgItemInt(hDlg, n.id, nullptr, FALSE);
        s.*n.member = (std::max)(n.lo, (std::min)(n.hi, v));
    }
}

static INT_PTR CALLBACK SettingsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        AppSettings s;
        LoadSettings(s);

        // 一般タブの値を設定
        HWND hLang = GetDlgItem(hDlg, IDC_LANG_COMBO);
        static const struct { const wchar_t* label; const wchar_t* code; } langs[] = {
            { L"日本語",          L"ja" },
            { L"English",        L"en" },
            { L"简体中文",        L"zh-CN" },
            { L"繁體中文",        L"zh-TW" },
            { L"한국어",          L"ko" },
            { L"Español",        L"es" },
            { L"Português (BR)", L"pt-BR" },
            { L"Français",       L"fr" },
            { L"Deutsch",        L"de" },
            { L"Русский",        L"ru" },
            { L"Tiếng Việt",     L"vi" },
            { L"ภาษาไทย",        L"th" },
        };
        int langSel = 0;
        for (int i = 0; i < _countof(langs); i++)
        {
            SendMessageW(hLang, CB_ADDSTRING, 0, (LPARAM)langs[i].label);
            if (s.language == langs[i].code) langSel = i;
        }
        SendMessageW(hLang, CB_SETCURSEL, langSel, 0);

        HWND hTheme = GetDlgItem(hDlg, IDC_THEME_COMBO);
        FillThemeCombo(hTheme, s.theme);

        CheckDlgButton(hDlg, IDC_CHECK_UPDATE_ON_START, s.checkUpdate ? BST_CHECKED : BST_UNCHECKED);
        FillGestureButtonCombo(GetDlgItem(hDlg, IDC_GESTURE_BUTTON), s.gestureButton);
        FillGestureColorCombo(GetDlgItem(hDlg, IDC_GESTURE_COLOR), s.gestureColor);
        FillZoneCombos(hDlg, s.clickZoneActions);
        PutSettingsToDialog(hDlg, s);
        ShowThumbDiskUsage(hDlg);


        // 閾値はfloat文字列
        wchar_t buf[32];
        swprintf_s(buf, _countof(buf), L"%.2f", s.spreadThreshold);
        SetDlgItemTextW(hDlg, IDC_THRESH_EDIT, buf);


        // ショートカットリスト
        PopulateKeyList();

        return TRUE;
    }
    case WM_CTLCOLORSTATIC:
        return FALSE; // 既定に任せる（タブの地が下に描かれる。EnableThemeDialogTexture）
    case WM_DRAWITEM:
        if (wParam == IDC_ZONE_PREVIEW)
        {
            DrawZonePreview((const DRAWITEMSTRUCT*)lParam, (int)GetDlgItemInt(hDlg, IDC_ZONE_EDGE, nullptr, FALSE),
                IsDlgButtonChecked(hDlg, IDC_ZONE_MORE) == BST_CHECKED);
            return TRUE;
        }
        break;
    case WM_NOTIFY:
    {
        LPNMHDR pnm = (LPNMHDR)lParam;
        if (pnm->idFrom == IDC_TAB && pnm->code == TCN_SELCHANGE)
        {
            int sel = (int)SendMessageW(g_hTab, TCM_GETCURSEL, 0, 0);
            ShowTabPage(sel);
        }
        else if (pnm->idFrom == IDC_KEY_LIST && pnm->code == NM_DBLCLK)
        {
            AddKeyToSelection(hDlg);
        }
        else if (pnm->idFrom == IDC_GESTURE_LIST && pnm->code == NM_DBLCLK)
        {
            const int row = SelectedGestureRow();
            if (row >= 0) EditGestureRow(hDlg, row);
        }
        break;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == IDC_ZONE_EDGE && HIWORD(wParam) == EN_CHANGE && g_clickLayout.preview)
            InvalidateRect(g_clickLayout.preview, nullptr, FALSE); // 図をその場で合わせる
        if (LOWORD(wParam) == IDC_ZONE_MORE && HIWORD(wParam) == BN_CLICKED)
        {
            LayoutClickTab(hDlg); // 欄の並びと図をその場で替える
            RepaintSettingsPage(hDlg);
        }
        if (LOWORD(wParam) == IDC_THEME_COMBO)
        {
            if (HIWORD(wParam) == CBN_SELCHANGE)
                PreviewTheme(hDlg, (int)SendMessageW((HWND)lParam, CB_GETCURSEL, 0, 0));
        }
        else if (LOWORD(wParam) == IDC_LANG_COMBO)
        {
            const int i = (int)SendMessageW((HWND)lParam, CB_GETCURSEL, 0, 0);
            if (HIWORD(wParam) == CBN_SELCHANGE && i >= 0 && i < (int)_countof(kLanguageCodes))
                PreviewLanguage(hDlg, kLanguageCodes[i]);
        }
        else if (LOWORD(wParam) == IDC_SHOW_ADDRESS)
        {
            if (HIWORD(wParam) == BN_CLICKED)
                PreviewAddressBar(IsDlgButtonChecked(hDlg, IDC_SHOW_ADDRESS) == BST_CHECKED);
        }
        else if (LOWORD(wParam) == IDC_SHOW_STATUS)
        {
            if (HIWORD(wParam) == BN_CLICKED)
                PreviewStatusBar(IsDlgButtonChecked(hDlg, IDC_SHOW_STATUS) == BST_CHECKED);
        }
        else if (LOWORD(wParam) == IDC_KEY_ADD)
        {
            AddKeyToSelection(hDlg);
        }
        else if (LOWORD(wParam) == IDC_KEY_REMOVE)
        {
            RemoveKeyFromSelection(hDlg);
        }
        else if (LOWORD(wParam) == IDC_EDIT_TOOLBARS)
        {
            // この画面を開いたままだと後ろのツールバーに触れないので、保存して閉じてから始める
            g_editToolbars = true;
            SendMessageW(hDlg, WM_COMMAND, IDOK, 0);
            return TRUE;
        }
        else if (LOWORD(wParam) == IDC_CORRECTION)
        {
            g_openCorrection = true; // 同じ理由で、保存して閉じてから開く
            SendMessageW(hDlg, WM_COMMAND, IDOK, 0);
            return TRUE;
        }
        else if (LOWORD(wParam) == IDC_THUMB_DISK_CLEAR)
        {
            const std::wstring text = InsertName(I18nGet(L"settings.thumbdiskclearconfirm"), FormatFileSizeUtil(ThumbDiskUsage()));
            if (MessageBoxW(hDlg, text.c_str(), I18nGet(L"dlg.confirm").c_str(), MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES)
            {
                ThumbDiskClear();
                ShowThumbDiskUsage(hDlg);
            }
        }
        else if (LOWORD(wParam) == IDC_KEY_RESET)
        {
            InitDefaultKeyBindings();
            PopulateKeyList();
        }
        else if (LOWORD(wParam) == IDC_GESTURE_ADD)
        {
            EditGestureRow(hDlg, -1);
        }
        else if (LOWORD(wParam) == IDC_GESTURE_EDIT)
        {
            const int row = SelectedGestureRow();
            if (row >= 0) EditGestureRow(hDlg, row);
        }
        else if (LOWORD(wParam) == IDC_GESTURE_REMOVE)
        {
            RemoveGestureRow(SelectedGestureRow());
        }
        else if (LOWORD(wParam) == IDC_GESTURE_RESET)
        {
            ResetGestureBindings(GetKeyBindings());
            PopulateKeyList();
        }
        else if (LOWORD(wParam) == IDC_DEFAULTS)
        {
            if (MessageBoxW(hDlg, I18nGet(L"settings.resetconfirm").c_str(), I18nGet(L"dlg.confirm").c_str(), MB_YESNO | MB_ICONQUESTION) == IDYES)
            {
                // デフォルト値でUIを再設定
                AppSettings def; // コンストラクタでデフォルト値

                SendMessageW(GetDlgItem(hDlg, IDC_LANG_COMBO), CB_SETCURSEL, LanguageIndex(InitialLanguage()), 0);
                SendDlgItemMessageW(hDlg, IDC_THEME_COMBO, CB_SETCURSEL, def.theme, 0);
                PreviewTheme(hDlg, def.theme);
                PreviewLanguage(hDlg, InitialLanguage());
                CheckDlgButton(hDlg, IDC_CHECK_UPDATE_ON_START, def.checkUpdate ? BST_CHECKED : BST_UNCHECKED);
                SendDlgItemMessageW(hDlg, IDC_GESTURE_BUTTON, CB_SETCURSEL, def.gestureButton, 0);
                SendDlgItemMessageW(hDlg, IDC_GESTURE_COLOR, CB_SETCURSEL, def.gestureColor, 0);
                PutSettingsToDialog(hDlg, def);
                FillZoneCombos(hDlg, def.clickZoneActions);
                PreviewAddressBar(def.showAddressBar);
                PreviewStatusBar(def.showStatusBar);
                wchar_t threshBuf[32];
                swprintf_s(threshBuf, L"%.2f", def.spreadThreshold);
                SetDlgItemTextW(hDlg, IDC_THRESH_EDIT, threshBuf);

                // キーバインドもデフォルトに
                InitDefaultKeyBindings();
                PopulateKeyList();
                RepaintSettingsPage(hDlg); // 確認のメッセージの跡でタブが欄を塗りつぶさないように
            }
        }
        else if (LOWORD(wParam) == IDOK)
        {
            AppSettings s;
            LoadSettings(s);

            int langIdx = (int)SendMessageW(GetDlgItem(hDlg, IDC_LANG_COMBO), CB_GETCURSEL, 0, 0);
            static const wchar_t* langCodes[] = {
                L"ja", L"en", L"zh-CN", L"zh-TW", L"ko", L"es",
                L"pt-BR", L"fr", L"de", L"ru", L"vi", L"th"
            };
            s.language = (langIdx >= 0 && langIdx < _countof(langCodes)) ? langCodes[langIdx] : L"ja";
            s.theme = SanitizeThemeMode((int)SendDlgItemMessageW(hDlg, IDC_THEME_COMBO, CB_GETCURSEL, 0, 0));
            s.gestureColor = SanitizeGestureColor((int)SendDlgItemMessageW(hDlg, IDC_GESTURE_COLOR, CB_GETCURSEL, 0, 0));
            s.gestureButton = SanitizeGestureButton((int)SendDlgItemMessageW(hDlg, IDC_GESTURE_BUTTON, CB_GETCURSEL, 0, 0));
            if (!IsPackagedApp())
                s.checkUpdate = (IsDlgButtonChecked(hDlg, IDC_CHECK_UPDATE_ON_START) == BST_CHECKED);

            TakeSettingsFromDialog(hDlg, s);
            for (int i = 0; i < kClickZoneCount; i++)
                s.clickZoneActions[i] = ZoneComboValue(GetDlgItem(hDlg, IDC_ZONE_FIRST + i), i);

            wchar_t threshBuf[32];
            GetDlgItemTextW(hDlg, IDC_THRESH_EDIT, threshBuf, 32);
            s.spreadThreshold = (float)_wtof(threshBuf);
            if (s.spreadThreshold < 0.1f) s.spreadThreshold = 0.1f;
            if (s.spreadThreshold > 3.0f) s.spreadThreshold = 3.0f;


            const bool ratingChanged = s.starRating != GetCachedSettings().starRating;
            SaveSettings(s);
            SaveKeyBindings();

            // 即時反映（再起動不要）
            const bool langChanged = s.language != I18nGetLang(); // 選んだ時に切り替え済みなら、作り直さない
            if (langChanged) I18nSetLang(s.language);
            InvalidateSettingsCache();
            if (ThemeSetMode(s.theme)) ApplyThemeToMainWindow();
            ApplyFontSize(s.fontSize);
            ApplyNavBarScale(); // 列の高さが変わるので、下の LayoutChildren より前に
            ApplyThumbnailSize(s.thumbnailSize);
            ApplyPreviewSize(s.previewSize);
            if (g_app.showAddressBar != s.showAddressBar)
            {
                g_app.showAddressBar = s.showAddressBar;
                LayoutChildren(g_app.wnd.hwndMain);
            }
            if (g_app.showStatusBar != s.showStatusBar)
            {
                g_app.showStatusBar = s.showStatusBar;
                LayoutChildren(g_app.wnd.hwndMain);
            }
            FileListHiddenChanged(); // 配置もここで（ツールバーを重ねるか autoHideViewerToolbar の分も）
            if (ratingChanged) RatingSettingChanged();
            CacheInit((size_t)s.cacheSizeMB * 1024 * 1024);
            ThumbDiskConfigure(s.thumbDiskCache, s.thumbDiskCacheMB);
            ThumbDiskTrimAsync(); // 上限を下げた時のため
            PrefetchResetSettings();
            NavResetSettings();
            if (langChanged)
                RebuildUI(); // 言語変更時のみツリー・リスト再構築
            else
                InvalidateRect(g_app.wnd.hwndMain, nullptr, TRUE); // 再描画のみ
            InvalidateRect(g_app.wnd.hwndViewer, nullptr, FALSE); // 拡大設定の反映（親の再描画には含まれない）
            UpscaleSettingChanged();
            ViewerClickZonesChanged(); // クリックの割り当て・オフにした時に案内を出し直す
            UpdateViewerToolbarState(); // 「画像のクリックで操作する」のボタンの押し込み

            CloseSettingsDialog(hDlg);

            return TRUE;
        }
        else if (LOWORD(wParam) == IDCANCEL)
        {
            GetKeyBindings() = g_keyBindingsBackup; // 編集前に戻す
            PreviewTheme(hDlg, g_themeOnOpen);
            PreviewAddressBar(g_addressOnOpen);
            PreviewStatusBar(g_statusOnOpen);
            if (I18nGetLang() != g_langOnOpen)
            {
                I18nSetLang(g_langOnOpen);
                RebuildUI();
            }
            CloseSettingsDialog(hDlg);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void ShowSettingsDialog(HWND hwndParent)
{
    hwndParent = PopupOwner(hwndParent);
    // ピクセル指定でウィンドウ直接作成（DLGTEMPLATEのDLU変換問題を回避）
    // DPI対応
    int dpi = 96;
    HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
    if (hUser32) {
        auto fn = (UINT(WINAPI*)(HWND))GetProcAddress(hUser32, "GetDpiForWindow");
        if (fn) dpi = fn(hwndParent);
    }
    auto S = [dpi](int v) -> int { return MulDiv(v, dpi, 96); };
    int DW = S(700), DH = S(780); // 幅は画面クリックの 7 つ並び（場所を増やす時）に合わせて広げた

    // 親ウィンドウ中央に配置
    RECT parentRc;
    GetWindowRect(hwndParent, &parentRc);
    int px = parentRc.left + (parentRc.right - parentRc.left - DW) / 2;
    int py = parentRc.top + (parentRc.bottom - parentRc.top - DH) / 2;

    // ダイアログテンプレート（最小限、サイズは後でSetWindowPosで上書き）
    struct { DLGTEMPLATE dt; WORD menu, cls, title; wchar_t titleText[64]; } tmpl = {};
    tmpl.dt.style = DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    tmpl.dt.cx = 1; tmpl.dt.cy = 1;
    wcscpy_s(tmpl.titleText, I18nGet(L"ui.settings").c_str());

    HWND hDlg = CreateDialogIndirectW(g_app.hInstance, &tmpl.dt, hwndParent, SettingsDlgProc);
    if (!hDlg) return;
    SetWindowTextW(hDlg, I18nGet(L"ui.settings").c_str());
    EnableThemeDialogTexture(hDlg, ETDT_ENABLETAB);


    g_dlgFont = CreateFontW(-S(13), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    // 太字（700）はくどいので一段細い Semibold にする
    g_dlgFontBold = CreateFontW(-S(13), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");

    g_keyBindingsBackup = GetKeyBindings();
    g_themeOnOpen = GetCachedSettings().theme;
    g_addressOnOpen = g_app.showAddressBar;
    g_statusOnOpen = g_app.showStatusBar;
    g_generalControls.clear();
    g_settingsTexts.clear();
    g_settingsDpi = dpi;
    g_langOnOpen = I18nGetLang();
    g_shortcutControls.clear();
    g_gestureControls.clear();
    g_clickControls.clear();
    g_clickLayout = {}; // 前に開いた時の部品を指したままにしない
    g_zoneActions.clear();
    g_perfControls.clear();
    g_displayControls.clear();

    int W = DW - S(10);
    int lh = S(18);   // ラベル高さ
    int ch = S(20);   // チェックボックス高さ
    int eh = S(24);   // エディット高さ
    int pad = S(12);  // 見出しの下の字下げ

    // タブコントロール（高さは中身を並べ終えてから合わせる）
    g_hTab = CreateWindowExW(0, WC_TABCONTROLW, L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
        S(4), S(4), W, DH - S(44), hDlg, (HMENU)(INT_PTR)IDC_TAB, g_app.hInstance, nullptr);
    SendMessageW(g_hTab, WM_SETFONT, (WPARAM)g_dlgFont, TRUE);

    TCITEMW tci = {};
    tci.mask = TCIF_TEXT;
    tci.pszText = (LPWSTR)I18nGet(L"settings.tab.general").c_str();
    SendMessageW(g_hTab, TCM_INSERTITEMW, 0, (LPARAM)&tci);
    tci.pszText = (LPWSTR)I18nGet(L"settings.display").c_str(); // 表示（一般から分けた）
    SendMessageW(g_hTab, TCM_INSERTITEMW, 1, (LPARAM)&tci);
    tci.pszText = (LPWSTR)I18nGet(L"settings.perf").c_str();
    SendMessageW(g_hTab, TCM_INSERTITEMW, 2, (LPARAM)&tci);
    tci.pszText = (LPWSTR)I18nGet(L"settings.tab.shortcuts").c_str();
    SendMessageW(g_hTab, TCM_INSERTITEMW, 3, (LPARAM)&tci);
    tci.pszText = (LPWSTR)I18nGet(L"settings.tab.gesture").c_str();
    SendMessageW(g_hTab, TCM_INSERTITEMW, 4, (LPARAM)&tci);
    tci.pszText = (LPWSTR)I18nGet(L"settings.tab.click").c_str();
    SendMessageW(g_hTab, TCM_INSERTITEMW, 5, (LPARAM)&tci);

    int tx = S(16), ty = S(36);
    std::vector<HWND>* page = &g_generalControls; // 一般・パフォーマンスの部品を入れる先
    auto GL = [&](HWND h) { page->push_back(h); return h; };
    auto TX = [](HWND h, const wchar_t* key) { g_settingsTexts.push_back({ h, key }); return h; };

    // === 一般タブ ===
    // 見出しの下に、左に名前・右端に入力欄をそろえて並べる
    const int right = S(4) + W - S(18);           // 入力欄の右端
    const int comboW = S(180), editW = S(90);
    const int itemX = tx + pad;
    const int labelW = right - editW - itemX - S(12);
    bool firstSection = true;
    auto Section = [&](const wchar_t* key) {
        if (!firstSection) ty += S(14);
        firstSection = false;
        GL(TX(MkLabel(hDlg, tx, ty, right - tx, lh, I18nGet(key).c_str(), true), key));
        ty += S(26);
    };
    auto Check = [&](int id, const wchar_t* key) {
        GL(TX(MkCheck(hDlg, itemX, ty, right - itemX, ch, id, I18nGet(key).c_str()), key));
        ty += S(26);
    };
    auto Label = [&](const wchar_t* key, int w) {
        GL(TX(MkLabel(hDlg, itemX, ty + S(3), w, lh, I18nGet(key).c_str()), key));
    };
    auto Number = [&](int id, const wchar_t* key, bool updown, int lo, int hi, int def) {
        Label(key, labelW);
        HWND h = MkEdit(hDlg, right - editW, ty + S(2), editW, eh, id, updown ? ES_NUMBER : 0); // 名前の字と高さをそろえる（少し下げる）
        GL(h);
        if (updown) GL(MkUpDown(hDlg, h, 0, lo, hi, def));
        ty += S(32);
    };
    auto NumberOf = [&](int id, const wchar_t* key) { // 範囲は表（kNumberSettings）から
        const NumberSetting& n = FindNumberSetting(id);
        Number(id, key, true, n.lo, n.hi, AppSettings{}.*n.member);
    };
    // 直前の項目の下に、灰色の説明を付ける（名前だけでは分かりにくい項目）。checkbox は文字の位置にそろえる
    auto Note = [&](const wchar_t* key, bool underCheck) {
        const int x = itemX + (underCheck ? S(20) : 0);
        const int w = right - x;
        ty -= underCheck ? S(4) : S(6);
        HWND h = GL(TX(MkNote(hDlg, x, ty, w, I18nGet(key).c_str()), key));
        const int nh = std::max(LabelHeightFor(h, w), lh);
        SetWindowPos(h, nullptr, 0, 0, w, nh, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        ty += nh + S(8);
    };

    Section(L"settings.tab.general");
    {
        // 今の言語が読めなくても見つけられるように、英語の名前も添える
        std::wstring langLabel = I18nGet(L"settings.language");
        if (langLabel != L"Language") langLabel += L" (Language)";
        GL(MkLabel(hDlg, itemX, ty + S(3), right - comboW - itemX - S(12), lh, langLabel.c_str()));
        GL(MkCombo(hDlg, right - comboW, ty, comboW, S(300), IDC_LANG_COMBO));
        ty += S(32);
    }
    Label(L"settings.theme", right - comboW - itemX - S(12));
    GL(MkCombo(hDlg, right - comboW, ty, comboW, S(200), IDC_THEME_COMBO));
    ty += S(32);

    Section(L"settings.nav");
    Check(IDC_WRAP_NAV, L"settings.wrap");
    Check(IDC_SPREAD_FIRST, L"settings.spreadfirst");
    Note(L"settings.spreadfirst.note", true);
    Check(IDC_REVERSE_PAGE, L"settings.reversepage");
    Check(IDC_KEEP_ROTATION, L"settings.keeprotation");

    Section(L"settings.fileload");
    Check(IDC_RECURSIVE, L"settings.recursive");
    Note(L"settings.recursive.note", true);

    Section(L"settings.media");
    Check(IDC_AUTOPLAY, L"settings.autoplay");

    if (!IsPackagedApp()) // ストア版は更新をストアが配る
    {
        Section(L"settings.updates");
        Check(IDC_CHECK_UPDATE_ON_START, L"settings.checkupdate");
    }

    // === 表示タブ（一般が詰まっていたので、「表示」の見出しの項目をそのまま移した） ===
    int pagesBottom = ty;
    page = &g_displayControls;
    ty = S(36);
    firstSection = true;
    Section(L"settings.display");
    Number(IDC_THRESH_EDIT, L"settings.threshold", false, 0, 0, 0);
    Note(L"settings.threshold.note", false);
    NumberOf(IDC_THUMB_EDIT, L"settings.thumbsize");
    Note(L"settings.thumbsize.note", false);
    NumberOf(IDC_PREVIEW_EDIT, L"settings.previewsize");
    Note(L"settings.previewsize.note", false);
    NumberOf(IDC_FONT_EDIT, L"settings.fontsize");
    Note(L"settings.fontsize.note", false);
    NumberOf(IDC_NAVBAR_SCALE, L"settings.navbarscale");
    Note(L"settings.navbarscale.note", false);
    {
        const int bw = SettingsButtonWidth(hDlg, L"toolbar.edit", 90);
        Label(L"settings.toolbarbuttons", right - bw - itemX - S(12));
        HWND edit = GL(TX(MkButton(hDlg, right - bw, ty, bw, S(26), IDC_EDIT_TOOLBARS, I18nGet(L"toolbar.edit").c_str()), L"toolbar.edit"));
        EnableWindow(edit, AnyToolbarInUse()); // どちらも隠している時は、編集する物が見えない
        ty += S(32);
        Note(L"settings.toolbarbuttons.note", false);
        const int cw = SettingsButtonWidth(hDlg, L"settings.correction.open", 90);
        Label(L"corr.title", right - cw - itemX - S(12));
        GL(TX(MkButton(hDlg, right - cw, ty, cw, S(26), IDC_CORRECTION, I18nGet(L"settings.correction.open").c_str()), L"settings.correction.open"));
        ty += S(32);
        Note(L"settings.correction.note", false);
    }
    Section(L"settings.uisection"); // バーなどを出すかどうか
    Check(IDC_SHOW_ADDRESS, L"settings.showaddress");
    Check(IDC_SHOW_STATUS, L"settings.showstatus");
    Check(IDC_HIDE_FILELIST, L"settings.hidefilelist");
    Check(IDC_AUTOHIDE_TOOLBAR, L"settings.autohidetoolbar");
    Check(IDC_DETACHED_TOOLBAR, L"settings.detachedtoolbar");
    Check(IDC_SIMPLE_HIDE_SIDENAV, L"settings.simplehidesidenav");
    Note(L"settings.simplehidesidenav.note", true);
    Check(IDC_PAGE_GAUGE, L"settings.pagegauge");
    Check(IDC_PAGE_GAUGE_ALWAYS, L"settings.pagegaugealways");
    Check(IDC_HIDE_CURSOR, L"settings.hidecursor");
    Check(IDC_STAR_RATING, L"settings.starrating");
    Note(L"settings.starrating.note", true);

    // === パフォーマンスタブ（キャッシュとサムネイルの保存。一般が長くなったので分けた） ===
    pagesBottom = std::max(pagesBottom, ty);
    const int generalBottom = pagesBottom;
    page = &g_perfControls;
    ty = S(36);
    firstSection = true;
    Section(L"settings.memsection");
    NumberOf(IDC_CACHE_EDIT, L"settings.cache");
    Note(L"settings.cache.note", false);

    Section(L"settings.thumbdisksection");
    Check(IDC_THUMB_DISK, L"settings.thumbdisk");
    NumberOf(IDC_THUMB_DISK_MB, L"settings.thumbdiskmb");
    {
        // 使っている量と、消すボタン
        const int bw = SettingsButtonWidth(hDlg, L"settings.thumbdiskclear", 90);
        GL(MkLabel(hDlg, itemX, ty + S(4), right - bw - itemX - S(12), lh, L"", false));
        SetWindowLongPtrW(page->back(), GWLP_ID, IDC_THUMB_DISK_USED);
        GL(TX(MkButton(hDlg, right - bw, ty, bw, S(26), IDC_THUMB_DISK_CLEAR, I18nGet(L"settings.thumbdiskclear").c_str()), L"settings.thumbdiskclear"));
        ty += S(32);
        // 上限を超えた時にどうなるか（1行）
        GL(TX(MkLabel(hDlg, itemX, ty, right - itemX, lh, I18nGet(L"settings.thumbdisknote").c_str()), L"settings.thumbdisknote"));
        ty += S(24);
    }
    Section(L"settings.aisection"); // 説明が長いので、背の高い「表示」ではなくここに置く（窓を伸ばさない）
    Check(IDC_AI_UPSCALE, L"settings.aiupscale");
    Note(L"settings.aiupscale.note", true);
    ty = std::max(ty, generalBottom); // 窓の高さは、一般・表示・パフォーマンスの一番高いものに合わせる

    // 高さを中身に合わせる（下に大きな空きを残さない）
    DH = ty + S(12) + S(44);
    SetWindowPos(g_hTab, nullptr, 0, 0, W, DH - S(44), SWP_NOMOVE | SWP_NOZORDER);
    {
        px = parentRc.left + (parentRc.right - parentRc.left - DW) / 2;
        py = parentRc.top + (parentRc.bottom - parentRc.top - DH) / 2;
        RECT rc = { 0, 0, DW, DH };
        AdjustWindowRectEx(&rc, GetWindowLong(hDlg, GWL_STYLE), FALSE, GetWindowLong(hDlg, GWL_EXSTYLE));
        // 下の OK がタスクバーや画面の外に隠れないよう、画面の中に収める（入りきらない時は上をそろえる）
        MONITORINFO mi = { sizeof(mi) };
        if (GetMonitorInfoW(MonitorFromWindow(hwndParent, MONITOR_DEFAULTTONEAREST), &mi))
        {
            px = std::max((int)mi.rcWork.left, std::min(px, (int)(mi.rcWork.right - (rc.right - rc.left))));
            py = std::max((int)mi.rcWork.top, std::min(py, (int)(mi.rcWork.bottom - (rc.bottom - rc.top))));
        }
        SetWindowPos(hDlg, nullptr, px, py, rc.right - rc.left, rc.bottom - rc.top, SWP_NOZORDER);
    }
    tx = S(14);

    // === ショートカットタブ ===
    auto SL = [&](HWND h) { g_shortcutControls.push_back(h); return h; };

    int listH = DH - S(44) - S(32) - S(40);
    g_hKeyList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOSORTHEADER,
        tx, S(30), W - S(20), listH, hDlg, (HMENU)(INT_PTR)IDC_KEY_LIST, g_app.hInstance, nullptr);
    SendMessageW(g_hKeyList, WM_SETFONT, (WPARAM)g_dlgFont, TRUE);
    SendMessageW(g_hKeyList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    SL(g_hKeyList);

    LVCOLUMNW lvc = {};
    lvc.mask = LVCF_TEXT | LVCF_WIDTH;
    lvc.cx = (W - S(20)) / 2; lvc.pszText = (LPWSTR)I18nGet(L"settings.action").c_str();
    SendMessageW(g_hKeyList, LVM_INSERTCOLUMNW, 0, (LPARAM)&lvc);
    lvc.cx = (W - S(20)) / 2; lvc.pszText = (LPWSTR)I18nGet(L"settings.key").c_str();
    SendMessageW(g_hKeyList, LVM_INSERTCOLUMNW, 1, (LPARAM)&lvc);

    int btnY = S(30) + listH + S(4);
    int bx = tx;
    for (auto& k : kKeyButtons)
    {
        const std::wstring& text = I18nGet(k.key);
        const int w = SettingsButtonWidth(hDlg, k.key, k.minW);
        SL(TX(MkButton(hDlg, bx, btnY, w, S(26), k.id, text.c_str()), k.key));
        bx += w + S(6);
    }

    // === マウスジェスチャーのタブ ===
    auto GC = [&](HWND h) { g_gestureControls.push_back(h); return h; };
    GC(TX(MkCheck(hDlg, tx + S(4), S(36), W - S(28), ch, IDC_GESTURE, I18nGet(L"settings.gesture").c_str()), L"settings.gesture"));
    GC(TX(MkCheck(hDlg, tx + S(4), S(62), W - S(28), ch, IDC_GESTURE_TRAIL, I18nGet(L"settings.gesturetrail").c_str()), L"settings.gesturetrail"));
    GC(TX(MkCheck(hDlg, tx + S(4), S(88), W - S(28), ch, IDC_VIEWER_MENU, I18nGet(L"settings.viewermenu").c_str()), L"settings.viewermenu"));
    {
        const int comboW = S(260);
        const int comboX = tx + W - S(24) - comboW;
        GC(TX(MkLabel(hDlg, tx + S(4), S(119), comboX - tx - S(12), lh, I18nGet(L"settings.gesturebutton").c_str()), L"settings.gesturebutton"));
        GC(MkCombo(hDlg, comboX, S(115), comboW, S(200), IDC_GESTURE_BUTTON));
        GC(TX(MkLabel(hDlg, tx + S(4), S(151), comboX - tx - S(12), lh, I18nGet(L"settings.gesturecolor").c_str()), L"settings.gesturecolor"));
        GC(MkCombo(hDlg, comboX, S(147), comboW, S(240), IDC_GESTURE_COLOR));
    }
    const int gTop = S(182);
    g_hGestureList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOSORTHEADER,
        tx, gTop, W - S(20), S(30) + listH - gTop, hDlg, (HMENU)(INT_PTR)IDC_GESTURE_LIST, g_app.hInstance, nullptr);
    SendMessageW(g_hGestureList, WM_SETFONT, (WPARAM)g_dlgFont, TRUE);
    SendMessageW(g_hGestureList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    GC(g_hGestureList);
    lvc.cx = (W - S(20)) / 3; lvc.pszText = (LPWSTR)I18nGet(L"input.gesture").c_str();
    SendMessageW(g_hGestureList, LVM_INSERTCOLUMNW, 0, (LPARAM)&lvc);
    lvc.cx = (W - S(20)) - (W - S(20)) / 3 - S(24); lvc.pszText = (LPWSTR)I18nGet(L"settings.action").c_str();
    SendMessageW(g_hGestureList, LVM_INSERTCOLUMNW, 1, (LPARAM)&lvc);
    bx = tx;
    for (auto& k : kGestureButtons)
    {
        const int w = SettingsButtonWidth(hDlg, k.key, k.minW);
        GC(TX(MkButton(hDlg, bx, btnY, w, S(26), k.id, I18nGet(k.key).c_str()), k.key));
        bx += w + S(6);
    }

    // === クリックのタブ（画像の周りの 12 か所、増やすと 20 か所に左クリックの操作を割り当てる。click_zones.h） ===
    {
        auto CC = [&](HWND h) { g_clickControls.push_back(h); return h; };
        CC(TX(MkCheck(hDlg, tx + S(4), S(36), W - S(28), ch, IDC_CLICK_ZONES, I18nGet(L"settings.clickzones").c_str()), L"settings.clickzones"));
        CC(TX(MkCheck(hDlg, tx + S(4), S(62), W - S(28), ch, IDC_ZONE_MORE, I18nGet(L"settings.zonemore").c_str()), L"settings.zonemore"));
        g_clickLayout = {};
        g_clickLayout.help = CC(TX(MkLabel(hDlg, tx + S(4), S(92), W - S(28), S(36), I18nGet(L"settings.zone.help").c_str()), L"settings.zone.help"));
        g_clickLayout.left = tx + S(4);
        g_clickLayout.width = W - S(28);
        g_clickLayout.top = S(92);
        // 画面の形の並び: 上下の段は 7 つ、左右の列は 3 つずつを格子の左端・右端に（大きさは実際の割合ではなく、そろえて並べる）
        // 位置は LayoutClickTab が説明の高さに合わせて決める。ここでは大きさだけ
        const int gridL = tx + S(4), gridW = W - S(28);
        const int cellW = ZoneGridCellWidth(gridW, true);
        g_clickLayout.frame = CC(CreateWindowExW(0, L"STATIC", L"", WS_CHILD | SS_ETCHEDFRAME,
            gridL, 0, gridW, S(100), hDlg, nullptr, g_app.hInstance, nullptr));
        for (int i = 0; i < kClickZoneCount; i++)
        {
            if (i == static_cast<int>(ClickZone::Center)) continue; // 真ん中は選べない（ユーザーの希望。いつも何もしない場所）
            HWND combo = CC(MkCombo(hDlg, gridL, 0, cellW, S(320), IDC_ZONE_FIRST + i, WS_VSCROLL)); // 画面に入りきらない時だけスクロールバーが出る
            SendMessageW(combo, CB_SETDROPPEDWIDTH, std::max(cellW, S(240)), 0);
            SendMessageW(combo, CB_SETMINVISIBLE, _countof(kZoneActions) + 1, 0); // 「なし」も入れて全部の行を出す（足りないと先頭の「なし」が隠れる）
        }
        // 操作する場所の広さ（%）と、その広さの図。マスの下（位置は LayoutClickTab）
        g_clickLayout.edgeLabel = CC(TX(MkLabel(hDlg, gridL, 0, S(100), S(20), I18nGet(L"settings.zone.edge").c_str()), L"settings.zone.edge"));
        g_clickLayout.edgeEdit = CC(MkEdit(hDlg, gridL, 0, S(70), S(24), IDC_ZONE_EDGE));
        g_clickLayout.edgeUpDown = CC(MkUpDown(hDlg, g_clickLayout.edgeEdit, 0, kClickZoneEdgeMin, kClickZoneEdgeMax, kClickZoneEdgeDefault));
        g_clickLayout.preview = CC(CreateWindowExW(0, L"STATIC", L"", WS_CHILD | SS_OWNERDRAW,
            gridL, 0, S(112), S(70), hDlg, (HMENU)(INT_PTR)IDC_ZONE_PREVIEW, g_app.hInstance, nullptr));
        LayoutClickTab(hDlg);
    }

    // === デフォルト/OK/キャンセル ===
    TX(MkButton(hDlg, S(10), DH - S(34), SettingsButtonWidth(hDlg, L"settings.resetall", 120), S(26), IDC_DEFAULTS, I18nGet(L"settings.resetall").c_str()), L"settings.resetall");
    TX(MkButton(hDlg, DW - S(170), DH - S(34), S(75), S(26), IDOK, I18nGet(L"settings.ok").c_str()), L"settings.ok");
    TX(MkButton(hDlg, DW - S(88), DH - S(34), S(75), S(26), IDCANCEL, I18nGet(L"settings.cancel").c_str()), L"settings.cancel");

    ShowTabPage(0);
    SendMessageW(hDlg, WM_INITDIALOG, 0, 0);

    ThemeApplyDialog(hDlg);
    ShowWindow(hDlg, SW_SHOW);
    EnableWindow(hwndParent, FALSE);

    g_editToolbars = g_openCorrection = false;
    RunModalLoop(hDlg, true);

    EnableWindow(hwndParent, TRUE);
    SetForegroundWindow(hwndParent);
    if (g_editToolbars && !IsWindow(hDlg)) ToolbarArrangeBegin();
    if (g_openCorrection && !IsWindow(hDlg)) ShowCorrectionDialog();

    // フォント解放。アプリの終了で抜けた時は画面が残っていて、まだ使っている
    if (!IsWindow(hDlg))
    {
        if (g_dlgFont) { DeleteObject(g_dlgFont); g_dlgFont = nullptr; }
        if (g_dlgFontBold) { DeleteObject(g_dlgFontBold); g_dlgFontBold = nullptr; }
    }
}
