#include "network.h"
#include "settings.h"
#include "task_pool.h"
#include <lm.h>
#include <mutex>
#include <thread>
#include <shlobj.h>
#include <shlwapi.h>
#include <winnetwk.h>
#include <wincred.h>
#include <wrl/client.h>
#pragma comment(lib, "netapi32.lib")
#pragma comment(lib, "mpr.lib")
#pragma comment(lib, "credui.lib")
#pragma comment(lib, "advapi32.lib")

using Microsoft::WRL::ComPtr;

// エクスプローラーの「ネットワーク」と同じ一覧から、\\名前 の形の物（NAS・パソコン）だけを取る
static void EnumNetworkFolder(std::vector<std::wstring>& out)
{
    ComPtr<IShellItem> item;
    if (FAILED(SHGetKnownFolderItem(FOLDERID_NetworkFolder, KF_FLAG_DEFAULT, nullptr, IID_PPV_ARGS(&item)))) return;
    ComPtr<IShellFolder> folder;
    if (FAILED(item->BindToHandler(nullptr, BHID_SFObject, IID_PPV_ARGS(&folder)))) return;
    ComPtr<IEnumIDList> list;
    if (folder->EnumObjects(nullptr, SHCONTF_FOLDERS | SHCONTF_NONFOLDERS, &list) != S_OK) return;
    PITEMID_CHILD id = nullptr;
    while (!TaskIsShuttingDown() && list->Next(1, &id, nullptr) == S_OK)
    {
        STRRET ret = {};
        wchar_t* name = nullptr;
        if (SUCCEEDED(folder->GetDisplayNameOf(id, SHGDN_FORPARSING, &ret)) && SUCCEEDED(StrRetToStrW(&ret, id, &name)))
        {
            if (IsServerPath(name))
            {
                out.push_back(ServerOf(name));
                // 全部終わるまで 30 秒ほどかかることがあるので、見つかった物から出す
                auto* one = new std::vector<std::wstring>{ out.back() };
                if (!PostMessageW(g_app.wnd.hwndMain, WM_NETWORK_FOUND, 1, (LPARAM)one)) delete one;
            }
            CoTaskMemFree(name);
        }
        CoTaskMemFree(id);
        id = nullptr;
    }
}

void NetworkSearchStart()
{
    const bool submitted = TaskSubmit([](void*) {
        auto* found = new std::vector<std::wstring>;
        const HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        EnumNetworkFolder(*found);
        if (SUCCEEDED(hr)) CoUninitialize();
        if (!PostMessageW(g_app.wnd.hwndMain, WM_NETWORK_FOUND, 0, (LPARAM)found)) delete found;
    }, nullptr);
    if (!submitted) PostMessageW(g_app.wnd.hwndMain, WM_NETWORK_FOUND, 0, (LPARAM)new std::vector<std::wstring>);
}

DWORD NetworkListShares(const std::wstring& server, std::vector<std::wstring>& names)
{
    std::wstring name = ServerOf(server);
    DWORD resume = 0;
    NET_API_STATUS st;
    do
    {
        SHARE_INFO_1* info = nullptr;
        DWORD read = 0, total = 0;
        st = NetShareEnum(name.data(), 1, (LPBYTE*)&info, MAX_PREFERRED_LENGTH, &read, &total, &resume);
        if (st == NERR_Success || st == ERROR_MORE_DATA)
            for (DWORD i = 0; i < read; i++)
            {
                const std::wstring share = info[i].shi1_netname;
                // フォルダの共有だけ（プリンターなどを除く）。最後が $ の物は隠し共有
                if ((info[i].shi1_type & 0xFF) != STYPE_DISKTREE || (info[i].shi1_type & STYPE_SPECIAL)) continue;
                if (!share.empty() && share.back() != L'$') names.push_back(share);
            }
        if (info) NetApiBufferFree(info);
        if (st == ERROR_MORE_DATA && read == 0) break;
    } while (st == ERROR_MORE_DATA);
    return st;
}

static bool NeedsPassword(DWORD e)
{
    switch (e)
    {
    case ERROR_ACCESS_DENIED: case ERROR_LOGON_FAILURE: case ERROR_INVALID_PASSWORD: case ERROR_NETWORK_ACCESS_DENIED:
    case ERROR_ACCOUNT_RESTRICTION: case ERROR_NO_SUCH_USER: case ERROR_BAD_USERNAME: case ERROR_LOGON_TYPE_NOT_GRANTED:
    case ERROR_PASSWORD_EXPIRED: case ERROR_ACCOUNT_DISABLED: case ERROR_SMB_GUEST_LOGON_BLOCKED:
        return true;
    }
    return false;
}

static DWORD Probe(const std::wstring& root)
{
    if (IsServerPath(root))
    {
        std::vector<std::wstring> names;
        return NetworkListShares(root, names);
    }
    return GetFileAttributesW(root.c_str()) != INVALID_FILE_ATTRIBUTES ? ERROR_SUCCESS : GetLastError();
}

struct Password
{
    std::wstring server;       // 画面に出す名前
    DWORD error = 0;           // 前の失敗の理由（画面に出る）
    bool ok = false, save = false;
    wchar_t user[CREDUI_MAX_USERNAME_LENGTH + 1] = {};
    wchar_t password[CREDUI_MAX_PASSWORD_LENGTH + 1] = {};
    ~Password() { SecureZeroMemory(password, sizeof(password)); }
};

// Windows のパスワードの画面を出し、答えを待つ。画面は中で STA のスレッドを作る。スレッドプールのスレッドは画像の読み込みで
// MTA になっていることがあるので、専用のスレッドで出す
static void AskPassword(Password& r)
{
    std::thread([&r] {
        CREDUI_INFOW ui = { sizeof(ui), g_app.wnd.hwndMain };
        ui.pszMessageText = r.server.c_str();
        ui.pszCaptionText = L"karikari";
        ULONG package = 0, size = 0;
        void* blob = nullptr;
        BOOL save = FALSE;
        if (CredUIPromptForWindowsCredentialsW(&ui, r.error, &package, nullptr, 0, &blob, &size, &save,
                                               CREDUIWIN_GENERIC | CREDUIWIN_CHECKBOX) == ERROR_SUCCESS)
        {
            DWORD userLen = _countof(r.user), passLen = _countof(r.password), domainLen = 0;
            r.ok = CredUnPackAuthenticationBufferW(0, blob, size, r.user, &userLen, nullptr, &domainLen, r.password, &passLen) != FALSE;
            r.save = save != FALSE;
            SecureZeroMemory(blob, size);
            CoTaskMemFree(blob);
        }
    }).join();
}

// 「記憶する」に印が付いていれば、Windows の資格情報マネージャーに覚えてもらう（エクスプローラーと同じ所。karikari の設定には残さない）
static void RememberPassword(Password& r)
{
    std::wstring target = r.server.substr(2);
    CREDENTIALW c = {};
    c.Type = CRED_TYPE_DOMAIN_PASSWORD;
    c.TargetName = target.data();
    c.UserName = r.user;
    c.CredentialBlob = (LPBYTE)r.password;
    c.CredentialBlobSize = (DWORD)(wcslen(r.password) * sizeof(wchar_t));
    c.Persist = CRED_PERSIST_ENTERPRISE;
    CredWriteW(&c, 0);
}

DWORD NetworkReach(const std::wstring& path, bool ask)
{
    const std::wstring root = ShareRootOf(path);
    DWORD e = Probe(root);
    if (!ask || !NeedsPassword(e)) return e;

    static std::mutex asking; // 画面は 1 つずつ。待つ間に入れてもらっていたら、もう聞かない
    std::lock_guard<std::mutex> lock(asking);
    e = Probe(root);
    std::wstring remote = IsServerPath(root) ? root + L"\\IPC$" : root;
    for (DWORD shown = 0; NeedsPassword(e) && !TaskIsShuttingDown(); shown = e)
    {
        Password r;
        r.server = ServerOf(root);
        r.error = shown;
        AskPassword(r);
        if (!r.ok) return ERROR_CANCELLED;

        NETRESOURCEW nr = {};
        nr.dwType = IsServerPath(root) ? RESOURCETYPE_ANY : RESOURCETYPE_DISK;
        nr.lpRemoteName = remote.data();
        e = WNetAddConnection2W(&nr, r.password, r.user, CONNECT_TEMPORARY);
        if (e != NO_ERROR) continue; // 違っていたら、理由を添えてもう一度聞く
        if (r.save) RememberPassword(r);
        return Probe(root);
    }
    return e;
}

const wchar_t* NetworkErrorKey(DWORD e)
{
    return NeedsPassword(e) || e == ERROR_CANCELLED || e == ERROR_SESSION_CREDENTIAL_CONFLICT ? L"net.denied" : L"net.offline";
}

std::vector<std::wstring> NetworkSavedServers() { return SplitServerList(GetCachedSettings().networkServers); }

void NetworkSaveServer(const std::wstring& server, bool add)
{
    std::vector<std::wstring> list = NetworkSavedServers();
    list.erase(std::remove_if(list.begin(), list.end(), [&](auto& s) { return _wcsicmp(s.c_str(), server.c_str()) == 0; }), list.end());
    if (add) list.push_back(server);
    AppSettings s;
    LoadSettings(s);
    s.networkServers = JoinServerList(list);
    SaveSettings(s);
    InvalidateSettingsCache();
}
