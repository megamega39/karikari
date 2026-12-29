#include "help.h"
#include "theme.h"
#include "shell_open.h"
#include "update_check.h"
#include "utils.h"
#include "app.h"
#include "detach.h"
#include "i18n.h"
#include "text_format.h"
#include "modal_loop.h"
#include <uxtheme.h>
#include <commctrl.h>
#include <richedit.h>
#include <vector>
#include <algorithm>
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

// === 説明の文章 ===
// 訳文は「■ 見出し」「  ・項目」「    続きの行」の形で書いてある。これを読み取り、
// 見出しは太く大きく、項目は行頭の点と、折り返した行が点の右にそろう字下げで出す
struct HelpPara { bool heading; std::wstring text; };

static std::vector<HelpPara> ParseHelpText(const std::wstring& text)
{
    std::vector<HelpPara> paras;
    size_t pos = 0;
    while (pos <= text.size())
    {
        size_t end = text.find(L'\n', pos);
        if (end == std::wstring::npos) end = text.size();
        std::wstring line = text.substr(pos, end - pos);
        pos = end + 1;
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        const size_t first = line.find_first_not_of(L" \t　");
        if (first == std::wstring::npos) continue; // 空行（見出しの上の間は書式で空ける）
        const std::wstring body = line.substr(first);
        // 行頭の印（■ / ・）と、その後の空白を外す
        auto afterMark = [&body]() {
            const size_t p = body.find_first_not_of(L" 　", 1);
            return p == std::wstring::npos ? std::wstring() : body.substr(p);
        };
        if (body[0] == L'■') // ■
            paras.push_back({ true, afterMark() });
        else if (body[0] == L'・') // ・
            paras.push_back({ false, afterMark() });
        else if (!paras.empty() && !paras.back().heading)
            paras.back().text += L"\v" + body; // 続きの行: 同じ項目の中で改行する
        else
            paras.push_back({ false, body });
    }
    return paras;
}

static void FillHelpText(HWND re, const std::wstring& text, int dpi)
{
    const bool dark = ThemeIsDark();
    const COLORREF fg = dark ? ThemeColor(ThemeRole::Text) : GetSysColor(COLOR_WINDOWTEXT);
    const COLORREF bk = dark ? ThemeColor(ThemeRole::Panel) : GetSysColor(COLOR_WINDOW);
    SendMessageW(re, EM_SETBKGNDCOLOR, 0, bk);
    const int margin = MulDiv(16, dpi, 96);
    SendMessageW(re, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(margin, margin));

    const std::vector<HelpPara> paras = ParseHelpText(text);
    std::wstring all;
    for (size_t i = 0; i < paras.size(); i++)
    {
        if (i) all += L'\r';
        all += paras[i].text;
    }
    SetWindowTextW(re, all.c_str());

    // 全体: 文字の色と大きさ
    CHARFORMAT2W cf = {};
    cf.cbSize = sizeof(cf);
    cf.dwMask = CFM_COLOR | CFM_SIZE | CFM_FACE | CFM_BOLD;
    cf.crTextColor = fg;
    cf.yHeight = 10 * 20; // 10pt
    wcscpy_s(cf.szFaceName, L"Segoe UI");
    SendMessageW(re, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&cf);

    LONG start = 0;
    for (size_t i = 0; i < paras.size(); i++)
    {
        const LONG len = (LONG)paras[i].text.size();
        CHARRANGE cr = { start, start + len };
        SendMessageW(re, EM_EXSETSEL, 0, (LPARAM)&cr);

        PARAFORMAT2 pf = {};
        pf.cbSize = sizeof(pf);
        pf.dwMask = PFM_SPACEBEFORE | PFM_SPACEAFTER | PFM_LINESPACING | PFM_NUMBERING | PFM_STARTINDENT | PFM_OFFSET;
        pf.bLineSpacingRule = 0; // 1 行（間を足さない）
        pf.dyLineSpacing = 0;
        if (paras[i].heading)
        {
            pf.dySpaceBefore = i ? 12 * 20 : 0;
            pf.dySpaceAfter = 3 * 20;
            SendMessageW(re, EM_SETPARAFORMAT, 0, (LPARAM)&pf);
            CHARFORMAT2W hf = {};
            hf.cbSize = sizeof(hf);
            hf.dwMask = CFM_WEIGHT | CFM_SIZE;
            hf.wWeight = FW_SEMIBOLD; // 太字（700）はくどいので一段細く
            hf.yHeight = 12 * 20; // 12pt
            SendMessageW(re, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&hf);
        }
        else
        {
            pf.wNumbering = PFN_BULLET;
            pf.dxStartIndent = 12 * 20; // 点の位置
            pf.dxOffset = 14 * 20;      // 折り返した行を点の右にそろえる
            pf.dySpaceAfter = 1 * 20;
            SendMessageW(re, EM_SETPARAFORMAT, 0, (LPARAM)&pf);
        }
        start += len + 1; // 段落の区切り（CR）
    }
    CHARRANGE top = { 0, 0 };
    SendMessageW(re, EM_EXSETSEL, 0, (LPARAM)&top);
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
    hwndParent = PopupOwner(hwndParent);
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
    // 太字（700）はくどいので一段細い Semibold にする
    g_helpFontBold = CreateFontW(-S(13), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
        0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_helpTitleFont = CreateFontW(-S(20), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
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
        static HMODULE richEdit = LoadLibraryW(L"Msftedit.dll");
        (void)richEdit;
        HWND hEdit = CreateWindowExW(0, MSFTEDIT_CLASS, L"",
            WS_CHILD | ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL,
            tx, ty, contentW, contentH, hDlg, nullptr, g_app.hInstance, nullptr);
        FillHelpText(hEdit, ExpandTextKeys(I18nGet(g_helpTextKeys[i]), I18nGet), dpi);
        g_helpTabControls[i].push_back(hEdit);
    }

    // 「このアプリについて」タブ: 名前と一行説明を大きく出し、その下に「作者」「説明」を左に名前・右に中身の2列で並べる
    {
        int ay = ty + S(24);
        const int ax = tx + S(12);
        const int aw = contentW - S(24);
        auto AL = [&](HWND h) { g_helpTabControls[TAB_ABOUT].push_back(h); return h; };

        HWND hTitle = CreateWindowExW(0, L"STATIC", L"karikari",
            WS_CHILD | SS_LEFT, ax, ay, aw, S(32), hDlg, nullptr, g_app.hInstance, nullptr);
        SendMessageW(hTitle, WM_SETFONT, (WPARAM)g_helpTitleFont, TRUE);
        AL(hTitle);
        ay += S(36);
        AL(MkLabel(hDlg, ax, ay, aw, S(18), I18nGet(L"help.subtitle").c_str()));
        ay += S(22);

        // バージョン表示（訳文の数字を今の版に置き換える）
        std::wstring verText = I18nGet(L"help.version");
        {
            size_t lastSpace = verText.rfind(L' ');
            if (lastSpace != std::wstring::npos)
                verText = verText.substr(0, lastSpace + 1) + KARIKARI_VERSION;
        }
        AL(MkLabel(hDlg, ax, ay, aw, S(18), verText.c_str()));
        ay += S(40);

        // 見出しの末尾の「:」は外し、いちばん長い見出しに合わせて中身の左端をそろえる
        auto Bare = [](std::wstring t) {
            while (!t.empty() && (t.back() == L':' || t.back() == L'\uFF1A' || t.back() == L' ')) t.pop_back();
            return t;
        };
        const std::wstring authorLabel = Bare(I18nGet(L"help.authorlabel"));
        const std::wstring descLabel = Bare(I18nGet(L"help.desclabel"));
        int labelW = S(60);
        {
            HDC dc = GetDC(hDlg);
            HGDIOBJ old = SelectObject(dc, g_helpFontBold);
            for (const std::wstring* t : { &authorLabel, &descLabel })
            {
                SIZE sz = {};
                GetTextExtentPoint32W(dc, t->c_str(), (int)t->size(), &sz);
                labelW = (std::max)(labelW, (int)sz.cx);
            }
            SelectObject(dc, old);
            ReleaseDC(hDlg, dc);
        }
        const int vx = ax + labelW + S(20);
        const int vw = ax + aw - vx;
        AL(MkLabel(hDlg, ax, ay, labelW, S(18), authorLabel.c_str(), true));
        AL(MkLabel(hDlg, vx, ay, vw, S(18), I18nGet(L"help.authorname").c_str()));
        ay += S(28);
        AL(MkLabel(hDlg, ax, ay, labelW, S(18), descLabel.c_str(), true));
        AL(MkLabel(hDlg, vx, ay, vw, S(40), I18nGet(L"help.desc1").c_str()));
        ay += S(64);

        const int tx = ax; // 下の更新確認の並びも同じ左端にそろえる

        // 更新確認ボタン（ストア版は更新をストアが配るので出さない）
        if (!IsPackagedApp())
        {
        g_updateBtn = MkButton(hDlg, tx, ay, S(160), S(28), IDC_CHECK_UPDATE,
            I18nGet(L"help.checkupdate").c_str());
        AL(g_updateBtn);

        // 結果表示（SysLink — 更新ありの場合クリックでリリースページを開く）
        g_updateLabel = CreateWindowExW(0, WC_LINK, L"",
            WS_CHILD, tx + S(170), ay + S(4), aw - S(170), S(20),
            hDlg, nullptr, g_app.hInstance, nullptr);
        SendMessageW(g_updateLabel, WM_SETFONT, (WPARAM)g_helpFont, TRUE);
        AL(g_updateLabel);
        }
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

    RunModalLoop(hDlg, true); // アプリの終了を受けたら本体へ渡し直す

    EnableWindow(hwndParent, TRUE);
    SetForegroundWindow(hwndParent);

    // フォント解放。アプリの終了で抜けた時は画面が残っていて、まだ使っている
    if (!IsWindow(hDlg))
    {
        if (g_helpFont) { DeleteObject(g_helpFont); g_helpFont = nullptr; }
        if (g_helpFontBold) { DeleteObject(g_helpFontBold); g_helpFontBold = nullptr; }
        if (g_helpTitleFont) { DeleteObject(g_helpTitleFont); g_helpTitleFont = nullptr; }
    }
}
