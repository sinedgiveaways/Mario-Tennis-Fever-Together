// The firewall rule of Jeu en local. Between two PCs the station found and joined the host's game, but Windows' firewall
// dropped the host's game packets until the maintainer allowed Mtf-together.exe on the second PC (27/12/2026); the
// maintainer chose that the start screen adds the rule itself (option 2). The rule: inbound, allow, this program, on the
// private and public networks, every protocol (Jeu en local's UDP, and what playing over the internet will use).
// Reading the rules needs no rights; adding one does, so the start screen starts itself again elevated
// (ShellExecuteEx "runas", Windows' permission prompt) with --add-firewall-rule, which adds it through the firewall's
// COM interface (INetFwPolicy2) and exits. A rule of the same name for another path (the folder moved) is replaced.
#include "ui/launcher/launcher_firewall.h"

#include <SDL3/SDL.h>

extern "C" void rt_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#include <netfw.h>

static const wchar_t kRuleName[] = L"Mario Tennis Fever Together";
static const long kProfiles = NET_FW_PROFILE2_PRIVATE | NET_FW_PROFILE2_PUBLIC;
static const long kAnyProtocol = 256;   // NET_FW_IP_PROTOCOL_ANY, which mingw's netfw.h does not name

static int exe_path(wchar_t *out, DWORD n) {
    DWORD k = GetModuleFileNameW(NULL, out, n);
    return k > 0 && k < n;
}

static INetFwPolicy2 *policy(void) {
    INetFwPolicy2 *p = NULL;
    if (FAILED(CoCreateInstance(__uuidof(NetFwPolicy2), NULL, CLSCTX_INPROC_SERVER, __uuidof(INetFwPolicy2),
                                (void **)&p)))
        return NULL;
    return p;
}

// The rule of this name lets this program in on the private and public networks.
static int rule_fits(INetFwRule *r, const wchar_t *exe) {
    BSTR app = NULL;
    VARIANT_BOOL on = VARIANT_FALSE;
    NET_FW_RULE_DIRECTION dir = NET_FW_RULE_DIR_OUT;
    NET_FW_ACTION act = NET_FW_ACTION_BLOCK;
    long prof = 0;
    int ok = SUCCEEDED(r->get_ApplicationName(&app)) && app && !_wcsicmp(app, exe) && SUCCEEDED(r->get_Enabled(&on)) &&
             on == VARIANT_TRUE && SUCCEEDED(r->get_Direction(&dir)) && dir == NET_FW_RULE_DIR_IN &&
             SUCCEEDED(r->get_Action(&act)) && act == NET_FW_ACTION_ALLOW && SUCCEEDED(r->get_Profiles(&prof)) &&
             ((prof & kProfiles) == kProfiles || prof == NET_FW_PROFILE2_ALL);
    if (app) SysFreeString(app);
    return ok;
}

// One pass over the rules: those named kRuleName (several may share it), whether one fits.
static int check_now(void) {
    wchar_t exe[MAX_PATH * 2];
    if (!exe_path(exe, MAX_PATH * 2)) return FW_UNKNOWN;
    HRESULT co = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    int st = FW_UNKNOWN;
    INetFwPolicy2 *p = policy();
    INetFwRules *rules = NULL;
    IUnknown *en = NULL;
    IEnumVARIANT *it = NULL;
    if (p && SUCCEEDED(p->get_Rules(&rules)) && SUCCEEDED(rules->get__NewEnum(&en)) &&
        SUCCEEDED(en->QueryInterface(__uuidof(IEnumVARIANT), (void **)&it))) {
        st = FW_MISSING;
        VARIANT v;
        VariantInit(&v);
        while (st == FW_MISSING && it->Next(1, &v, NULL) == S_OK) {
            INetFwRule *r = NULL;
            BSTR name = NULL;
            if (v.vt == VT_DISPATCH && v.pdispVal &&
                SUCCEEDED(v.pdispVal->QueryInterface(__uuidof(INetFwRule), (void **)&r)) &&
                SUCCEEDED(r->get_Name(&name)) && name && !wcscmp(name, kRuleName) && rule_fits(r, exe))
                st = FW_OK;
            if (name) SysFreeString(name);
            if (r) r->Release();
            VariantClear(&v);
        }
    }
    if (it) it->Release();
    if (en) en->Release();
    if (rules) rules->Release();
    if (p) p->Release();
    if (SUCCEEDED(co)) CoUninitialize();
    return st;
}

static SDL_AtomicInt g_state, g_error;

int firewall_check(void) {
    int st = check_now();
    SDL_SetAtomicInt(&g_state, st);
    rt_log("firewall: Jeu en local's rule %s", st == FW_OK ? "present" : st == FW_MISSING ? "missing" : "unknown");
    return st;
}

int firewall_state(void) { return SDL_GetAtomicInt(&g_state); }
int firewall_error(void) { return SDL_GetAtomicInt(&g_error); }

static int SDLCALL allow_thread(void *arg) {
    (void)arg;
    wchar_t exe[MAX_PATH * 2];
    if (!exe_path(exe, MAX_PATH * 2)) {
        SDL_SetAtomicInt(&g_error, (int)GetLastError());
        SDL_SetAtomicInt(&g_state, FW_FAILED);
        return 0;
    }
    SHELLEXECUTEINFOW sei = {};
    sei.cbSize = sizeof sei;
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
    sei.lpVerb = L"runas";
    sei.lpFile = exe;
    sei.lpParameters = L"--add-firewall-rule";
    sei.nShow = SW_HIDE;
    if (!ShellExecuteExW(&sei)) {
        DWORD e = GetLastError();
        rt_log("firewall: the permission prompt %s (%lu)", e == ERROR_CANCELLED ? "was refused" : "failed", e);
        SDL_SetAtomicInt(&g_error, (int)e);
        SDL_SetAtomicInt(&g_state, e == ERROR_CANCELLED ? FW_REFUSED : FW_FAILED);
        return 0;
    }
    DWORD code = 1;
    if (sei.hProcess) {
        WaitForSingleObject(sei.hProcess, 30000);
        GetExitCodeProcess(sei.hProcess, &code);
        CloseHandle(sei.hProcess);
    }
    int st = check_now();
    rt_log("firewall: the elevated process ended with %#lx; the rule is %s", code, st == FW_OK ? "present" : "still missing");
    SDL_SetAtomicInt(&g_error, (int)code);
    SDL_SetAtomicInt(&g_state, st == FW_OK ? FW_OK : FW_FAILED);
    return 0;
}

void firewall_allow_start(void) {
    if (SDL_GetAtomicInt(&g_state) == FW_ASKING) return;
    SDL_SetAtomicInt(&g_state, FW_ASKING);
    SDL_Thread *t = SDL_CreateThread(allow_thread, "firewall", nullptr);
    if (t) SDL_DetachThread(t);
    else SDL_SetAtomicInt(&g_state, FW_FAILED);
}

int firewall_add_rule_main(void) {
    wchar_t exe[MAX_PATH * 2];
    if (!exe_path(exe, MAX_PATH * 2)) return 2;
    HRESULT co = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    HRESULT hr = E_FAIL;
    INetFwPolicy2 *p = policy();
    INetFwRules *rules = NULL;
    INetFwRule *r = NULL;
    BSTR name = SysAllocString(kRuleName), app = SysAllocString(exe),
         desc = SysAllocString(L"Jeu en local between PCs: the game's packets from the other players");
    if (p && SUCCEEDED(hr = p->get_Rules(&rules))) {
        rules->Remove(name);   // a rule of this name for another folder; every one of them goes
        if (SUCCEEDED(hr = CoCreateInstance(__uuidof(NetFwRule), NULL, CLSCTX_INPROC_SERVER, __uuidof(INetFwRule),
                                            (void **)&r))) {
            r->put_Name(name);
            r->put_Description(desc);
            r->put_ApplicationName(app);
            r->put_Protocol(kAnyProtocol);
            r->put_Direction(NET_FW_RULE_DIR_IN);
            r->put_Action(NET_FW_ACTION_ALLOW);
            r->put_Profiles(kProfiles);
            r->put_Enabled(VARIANT_TRUE);
            hr = rules->Add(r);
        }
    }
    if (r) r->Release();
    if (rules) rules->Release();
    if (p) p->Release();
    SysFreeString(name), SysFreeString(app), SysFreeString(desc);
    if (SUCCEEDED(co)) CoUninitialize();
    return SUCCEEDED(hr) ? 0 : (int)hr;
}

#else   // no Windows firewall: nothing to add

int firewall_check(void) { return FW_UNKNOWN; }
void firewall_allow_start(void) {}
int firewall_state(void) { return FW_UNKNOWN; }
int firewall_error(void) { return 0; }
int firewall_add_rule_main(void) { return 0; }

#endif
