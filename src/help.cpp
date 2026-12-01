#include "help.h"
#include "theme.h"
#include "shell_open.h"
#include "update_check.h"
#include "app.h"
#include "i18n.h"
#include "text_format.h"
#include <uxtheme.h>
#include <commctrl.h>
#include <string>

// タブのi18nキー
static const wchar_t* g_tabKeys[] = {
    L"help.tab.basic", L"help.tab.view", L"help.tab.tree",
    L"help.tab.file", L"help.tab.settings", L"help.tab.about"
};
// テキストタブのi18nキー
static const wchar_t* g_helpTextKeys[] = {
    L"help.text.basic", L"help.text.view", L"help.text.tree",
    L"help.text.file", L"help.text.settings"
};
static constexpr int TAB_COUNT = _countof(g_tabKeys);
static constexpr int TAB_ABOUT = TAB_COUNT - 1;
static constexpr int TEXT_TAB_COUNT = _countof(g_helpTextKeys);

// コントロールID
enum {
    IDC_HELP_TAB      = 1100,
    IDC_HELP_CLOSE    = 1110,
    IDC_CHECK_UPDATE  = 1120,
};

// 更新確認結果をUIスレッドに通知するメッセージ
static constexpr UINT WM_UPDATE_CHECK_RESULT = WM_USER + 500;

static HWND g_helpTabCtrl = nullptr;
static HFONT g_helpFont = nullptr;
static HFONT g_helpFontBold = nullptr;
static HFONT g_helpTitleFont = nullptr;
static std::vector<HWND> g_helpTabControls[TAB_COUNT];
static HWND g_updateBtn = nullptr;
static HWND g_updateLabel = nullptr;
static std::wstring g_downloadUrl; // UIスレッドのみで読み書き

// ヘルパー
static HWND MkLabel(HWND hParent, int x, int y, int w, int h, const wchar_t* text, bool bold = false)
{
    HWND hw = CreateWindowExW(0, L"STATIC", text,
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        x, y, w, h, hParent, nullptr, g_app.hInstance, nullptr);
    SendMessageW(hw, WM_SETFONT, (WPARAM)(bold ? g_helpFontBold : g_helpFont), TRUE);
    return hw;
}

static HWND MkButton(HWND hParent, int x, int y, int w, int h, UINT id, const wchar_t* text)
{
    HWND hw = CreateWindowExW(0, L"BUTTON", text,
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        x, y, w, h, hParent, (HMENU)(INT_PTR)id, g_app.hInstance, nullptr);
    SendMessageW(hw, WM_SETFONT, (WPARAM)g_helpFont, TRUE);
    return hw;
}

// タブ切替
static void ShowHelpTabPage(int tabIndex)
{
    for (int i = 0; i < TAB_COUNT; i++)
        for (auto h : g_helpTabControls[i])
            ShowWindow(h, (i == tabIndex) ? SW_SHOW : SW_HIDE);
}

// ダイアログプロシージャ
static INT_PTR CALLBACK HelpDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_NOTIFY:
    {
        LPNMHDR pnm = (LPNMHDR)lParam;
        if (pnm->idFrom == IDC_HELP_TAB && pnm->code == TCN_SELCHANGE)
        {
            int sel = (int)SendMessageW(g_helpTabCtrl, TCM_GETCURSEL, 0, 0);
            ShowHelpTabPage(sel);
        }
        // SysLinkクリック
        if ((pnm->code == NM_CLICK || pnm->code == NM_RETURN) &&
            pnm->hwndFrom == g_updateLabel && !g_downloadUrl.empty())
        {
            OpenReleasePage(g_downloadUrl);
        }
        break;
    }
    case WM_CTLCOLORSTATIC:
        return FALSE; // 既定に任せる（タブの地が下に描かれる。EnableThemeDialogTexture）
    case WM_COMMAND:
        if (LOWORD(wParam) == IDC_HELP_CLOSE || LOWORD(wParam) == IDCANCEL)
        {
            DestroyWindow(hDlg);
            return TRUE;
        }
        if (LOWORD(wParam) == IDC_CHECK_UPDATE)
        {
            // ボタンを無効化して確認中表示
            EnableWindow(g_updateBtn, FALSE);
            SetWindowTextW(g_updateBtn, I18nGet(L"help.update.checking").c_str());
            if (g_updateLabel) { SetWindowTextW(g_updateLabel, L""); ShowWindow(g_updateLabel, SW_HIDE); }
            g_downloadUrl.clear();
            // バックグラウンドスレッドで確認
            StartUpdateCheck(hDlg, WM_UPDATE_CHECK_RESULT, 10000);
            return TRUE;
        }
        break;
    case WM_UPDATE_CHECK_RESULT:
    {
        // ボタンを再度有効化
        SetWindowTextW(g_updateBtn, I18nGet(L"help.checkupdate").c_str());
        EnableWindow(g_updateBtn, TRUE);

        const UpdateResult result = TakeUpdateResult(hDlg);
        std::wstring text;
        if (!result.ok) {
            text = I18nGet(L"help.update.error");
        } else if (!IsNewerVersion(result.version, KARIKARI_VERSION)) {
            text = I18nGet(L"help.update.latest");
        } else {
            g_downloadUrl = result.url;
            wchar_t verBuf[128];
            swprintf_s(verBuf, I18nGet(L"help.update.available").c_str(),
                       StripVersionPrefix(result.version).c_str());
            text = std::wstring(L"<a>") + verBuf + L"</a>";
        }
        if (g_updateLabel) {
            SetWindowTextW(g_updateLabel, text.c_str());
            ShowWindow(g_updateLabel, TabCtrl_GetCurSel(g_helpTabCtrl) == TAB_ABOUT ? SW_SHOW : SW_HIDE);
        }
        return TRUE;
    }
    case WM_CLOSE:
        DestroyWindow(hDlg);
        return TRUE;
    }
    return FALSE;
}

void ShowHelpDialog(HWND hwndParent, int initialTab)
{
    // DPI
    int dpi = 96;
    HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
    if (hUser32) {
        auto fn = (UINT(WINAPI*)(HWND))GetProcAddress(hUser32, "GetDpiForWindow");
        if (fn) dpi = fn(hwndParent);
    }
    auto S = [dpi](int v) -> int { return MulDiv(v, dpi, 96); };
    int DW = S(780), DH = S(660);

    RECT parentRc;
    GetWindowRect(hwndParent, &parentRc);
    int px = parentRc.left + (parentRc.right - parentRc.left - DW) / 2;
    int py = parentRc.top + (parentRc.bottom - parentRc.top - DH) / 2;

    struct { DLGTEMPLATE dt; WORD menu, cls, title; } tmpl = {};
    tmpl.dt.style = DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    tmpl.dt.cx = 1; tmpl.dt.cy = 1;

    HWND hDlg = CreateDialogIndirectW(g_app.hInstance, &tmpl.dt, hwndParent, HelpDlgProc);
    if (!hDlg) return;
    SetWindowTextW(hDlg, I18nGet(L"help.title").c_str());
    EnableThemeDialogTexture(hDlg, ETDT_ENABLETAB);

    RECT rc = { 0, 0, DW, DH };
    AdjustWindowRectEx(&rc, GetWindowLong(hDlg, GWL_STYLE), FALSE, GetWindowLong(hDlg, GWL_EXSTYLE));
    SetWindowPos(hDlg, nullptr, px, py, rc.right - rc.left, rc.bottom - rc.top, SWP_NOZORDER);

    // フォント作成（毎回DPIに合わせて作成、終了時に解放）
    g_helpFont = CreateFontW(-S(13), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
        0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_helpFontBold = CreateFontW(-S(13), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
        0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_helpTitleFont = CreateFontW(-S(20), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
        0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");

    for (int i = 0; i < TAB_COUNT; i++)
        g_helpTabControls[i].clear();

    // 静的変数リセット
    g_updateBtn = nullptr;
    g_updateLabel = nullptr;
    g_downloadUrl.clear();

    int W = DW - S(10);

    // タブコントロール
    g_helpTabCtrl = CreateWindowExW(0, WC_TABCONTROLW, L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
        S(4), S(4), W, DH - S(44), hDlg, (HMENU)(INT_PTR)IDC_HELP_TAB, g_app.hInstance, nullptr);
    SendMessageW(g_helpTabCtrl, WM_SETFONT, (WPARAM)g_helpFont, TRUE);

    TCITEMW tci = {};
    tci.mask = TCIF_TEXT;
    for (int i = 0; i < TAB_COUNT; i++)
    {
        tci.pszText = (LPWSTR)I18nGet(g_tabKeys[i]).c_str();
        SendMessageW(g_helpTabCtrl, TCM_INSERTITEMW, i, (LPARAM)&tci);
    }

    int tx = S(14), ty = S(30);
    int contentW = W - S(20);
    int contentH = DH - S(44) - S(32) - S(8);

    // テキストタブ: 読み取り専用のマルチラインEditコントロール
    for (int i = 0; i < TEXT_TAB_COUNT; i++)
    {
        HWND hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL,
            tx, ty, contentW, contentH, hDlg, nullptr, g_app.hInstance, nullptr);
        SetWindowTextW(hEdit, ExpandTextKeys(I18nGet(g_helpTextKeys[i]), I18nGet).c_str());
        SendMessageW(hEdit, WM_SETFONT, (WPARAM)g_helpFont, TRUE);
        g_helpTabControls[i].push_back(hEdit);
    }

    // 「このアプリについて」タブ
    {
        int ay = ty + S(20);
        auto AL = [&](HWND h) { g_helpTabControls[TAB_ABOUT].push_back(h); return h; };

        HWND hTitle = CreateWindowExW(0, L"STATIC", L"karikari",
            WS_CHILD | SS_LEFT, tx, ay, contentW, S(28), hDlg, nullptr, g_app.hInstance, nullptr);
        SendMessageW(hTitle, WM_SETFONT, (WPARAM)g_helpTitleFont, TRUE);
        AL(hTitle);
        ay += S(32);

        // バージョン表示（動的生成）
        std::wstring verText = I18nGet(L"help.version");
        {
            size_t lastSpace = verText.rfind(L' ');
            if (lastSpace != std::wstring::npos)
                verText = verText.substr(0, lastSpace + 1) + KARIKARI_VERSION;
        }
        AL(MkLabel(hDlg, tx, ay, contentW, S(16), verText.c_str()));
        ay += S(24);
        AL(MkLabel(hDlg, tx, ay, contentW, S(16), I18nGet(L"help.subtitle").c_str()));
        ay += S(36);
        AL(MkLabel(hDlg, tx, ay, contentW, S(16), I18nGet(L"help.authorlabel").c_str(), true));
        ay += S(20);
        AL(MkLabel(hDlg, tx + S(8), ay, contentW, S(16), I18nGet(L"help.authorname").c_str()));
        ay += S(32);
        AL(MkLabel(hDlg, tx, ay, contentW, S(16), I18nGet(L"help.desclabel").c_str(), true));
        ay += S(20);
        AL(MkLabel(hDlg, tx + S(8), ay, contentW, S(32),
            I18nGet(L"help.desc1").c_str()));
        ay += S(40);

        // 更新確認ボタン
        g_updateBtn = MkButton(hDlg, tx, ay, S(160), S(28), IDC_CHECK_UPDATE,
            I18nGet(L"help.checkupdate").c_str());
        AL(g_updateBtn);

        // 結果表示（SysLink — 更新ありの場合クリックでリリースページを開く）
        g_updateLabel = CreateWindowExW(0, WC_LINK, L"",
            WS_CHILD, tx + S(170), ay + S(4), contentW - S(170), S(20),
            hDlg, nullptr, g_app.hInstance, nullptr);
        SendMessageW(g_updateLabel, WM_SETFONT, (WPARAM)g_helpFont, TRUE);
        AL(g_updateLabel);
    }

    // 閉じるボタン
    int btnW = S(80), btnH = S(26);
    MkButton(hDlg, (DW - btnW) / 2, DH - S(34), btnW, btnH, IDC_HELP_CLOSE, I18nGet(L"help.close").c_str());

    // 初期タブ設定
    int tabToShow = (initialTab >= 0 && initialTab < TAB_COUNT) ? initialTab : 0;
    if (tabToShow != 0)
        SendMessageW(g_helpTabCtrl, TCM_SETCURSEL, tabToShow, 0);
    ShowHelpTabPage(tabToShow);

    // モーダル
    ThemeApplyDialog(hDlg);
    ShowWindow(hDlg, SW_SHOW);
    EnableWindow(hwndParent, FALSE);

    MSG msg;
    BOOL bRet;
    while (IsWindow(hDlg) && (bRet = GetMessageW(&msg, nullptr, 0, 0)) != 0)
    {
        if (bRet == -1) break;
        if (IsDialogMessageW(hDlg, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    EnableWindow(hwndParent, TRUE);
    SetForegroundWindow(hwndParent);

    // フォント解放
    if (g_helpFont) { DeleteObject(g_helpFont); g_helpFont = nullptr; }
    if (g_helpFontBold) { DeleteObject(g_helpFontBold); g_helpFontBold = nullptr; }
    if (g_helpTitleFont) { DeleteObject(g_helpTitleFont); g_helpTitleFont = nullptr; }
}
