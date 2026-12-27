// Test harness for runtime/steam_rpt.c (tests/steam/run.py): steam_rpt.c and ui_text.c built for the host (Linux), with
// a mock of Steam's flat API in place of steam_api64.dll and stubs for the runtime functions they call (platform,
// settings, input, menu). Each case runs in its own process, since steam_rpt_start runs once per process.
// Usage: harness <case> <folder of the "program">; prints "ok <case>" or "FAIL <case>: ..." and exits 0 or 1.
#define _GNU_SOURCE
#include <pthread.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "input.h"
#include "nvn_api.h"
#include "platform/platform.h"
#include "steam_flat.h"
#include "steam_rpt.h"
#include "ui_text.h"

static const char *g_case, *g_dir;
static int failed;

#define CHECK(cond, ...)                                                                                               \
    do {                                                                                                               \
        if (!(cond)) {                                                                                                 \
            printf("FAIL %s: line %d: ", g_case, __LINE__);                                                            \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
            failed = 1;                                                                                                \
        }                                                                                                              \
    } while (0)

// ---- what the runtime records: log lines, notices, input calls
static pthread_mutex_t rec_lock = PTHREAD_MUTEX_INITIALIZER;
static char logbuf[1 << 16], notices[1 << 14];
static size_t log_n, notice_n;
static int attach_calls, detach_player = -1, key_player = -1, key_id, key_down, next_attach = 1;
static atomic_int guest_pads;

static void append(char *buf, size_t cap, size_t *n, const char *text) {
    pthread_mutex_lock(&rec_lock);
    *n += (size_t)snprintf(buf + *n, *n < cap ? cap - *n : 0, "%s\n", text);
    if (*n > cap) *n = cap;
    pthread_mutex_unlock(&rec_lock);
}

static int count(const char *buf, const char *text) {
    pthread_mutex_lock(&rec_lock);
    int n = 0;
    for (const char *p = buf; (p = strstr(p, text)); p += strlen(text)) n++;
    pthread_mutex_unlock(&rec_lock);
    return n;
}

static int has(const char *buf, const char *text) {
    pthread_mutex_lock(&rec_lock);
    int r = strstr(buf, text) != NULL;
    pthread_mutex_unlock(&rec_lock);
    return r;
}

// ---- the clock: real time plus a skip the cases add (the 5 s a guest's keys wait)
static atomic_ullong skip_ns;
uint64_t plat_now_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec + skip_ns;
}
void plat_wait_ns(uint64_t ns) {
    struct timespec t = {(time_t)(ns / 1000000000ull), (long)(ns % 1000000000ull)};
    nanosleep(&t, NULL);
}

// Waits up to 3 s for cond (the steam thread ticks every 8 ms, sessions sync every second).
#define WAIT_FOR(cond)                                                                                                 \
    do {                                                                                                               \
        for (int w_ = 0; w_ < 300 && !(cond); w_++) plat_wait_ns(10000000);                                            \
    } while (0)

// ---- platform stubs
static pthread_mutex_t plat_lock = PTHREAD_MUTEX_INITIALIZER;   // one for every PlatMutex: steam_rpt.c nests none
void plat_mutex_lock(PlatMutex *m) { (void)m; pthread_mutex_lock(&plat_lock); }
void plat_mutex_unlock(PlatMutex *m) { (void)m; pthread_mutex_unlock(&plat_lock); }
int plat_thread_spawn(PlatThreadFn fn, void *arg, const char *name, size_t stack) {
    (void)name, (void)stack;
    pthread_t t;
    if (pthread_create(&t, NULL, (void *(*)(void *))(void *)fn, arg)) return 0;
    pthread_detach(t);
    return 1;
}
size_t plat_getenv(const char *name, char *out, size_t cap) {
    const char *v = getenv(name);
    if (!v) return 0;
    snprintf(out, cap, "%s", v);
    return strlen(v);
}
int plat_setenv(const char *name, const char *value) { return value ? !setenv(name, value, 1) : !unsetenv(name); }
int plat_exe_path(char *out, size_t cap) { return snprintf(out, cap, "%s/Mtf-together.exe", g_dir) < (int)cap; }
int plat_fs_mkdir(const char *path) { return mkdir(path, 0755) == 0; }
const char *plat_user_locale(void) { return "en-US"; }

// ---- runtime stubs
void rt_log(const char *fmt, ...) {
    char line[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    append(logbuf, sizeof logbuf, &log_n, line);
}
__attribute__((noreturn)) void rt_fatal(const char *fmt, ...) {
    printf("FAIL %s: rt_fatal %s\n", g_case, fmt);
    exit(1);
}
GfxStats gfx_counters = {.frames = 1};   // the game shows a picture: a failure's notice comes 2 s after the start

const char *cfg_get(const char *name) {
    const char *v = getenv(name);   // the cases set MTF_STEAM_APPID / MTF_STEAM_INVITE as the environment would
    return v && *v ? v : NULL;
}
unsigned cfg_version(void) { return 1; }
const char *cfg_value(const char *name) {
    const char *v = cfg_get(name);
    return v ? v : "";
}

void menu_notice(const char *text, int seconds) {
    (void)seconds;
    append(notices, sizeof notices, &notice_n, text);
}

// input.h: the guests' keyboards, and how many players a guest's gamepad has
int input_guest_pads(void) { return guest_pads; }
int input_remote_attach(void) {
    attach_calls++;
    return next_attach;
}
void input_remote_detach(int player) { detach_player = player; }
void input_remote_key(int player, int key, int down) { key_player = player, key_id = key, key_down = down; }
int input_key_of_usb(int usage) { return usage >= 4 && usage <= 29 ? KEY_A + (usage - 4) : 0; }   // letters only

// ---- the mock of Steam's flat API
static int lib_present = 1, lib_old, init_result = STEAM_INIT_OK, show_ui_ok = 1, send_invite_ok = 1;
static atomic_int show_ui_calls, send_invite_calls;
static SteamId last_invite_friend = 1;
static pthread_mutex_t mock_lock = PTHREAD_MUTEX_INITIALIZER;
static SteamSession sessions[8];
static int n_sessions;
static struct { int id; union { SteamSessionEvent ev; SteamGuestInvite link; } p; int size; } cbq[16];
static int cbq_n, cb_cur = -1;
static SteamRemoteInput inq[16];
static int inq_n;
static const char *const LINK = "https://s.team/rp/secret-guest-link";
static char mock_rp, mock_friends;   // the interface pointers' targets

static int STEAM_CALL m_init(const char *interfaces, SteamErrMsg *err) {
    if (strcmp(interfaces, "SteamFriends018") || strcmp(interfaces + 16, "STEAMREMOTEPLAY_INTERFACE_VERSION004"))
        snprintf(*err, sizeof *err, "unexpected interfaces");
    else if (init_result != STEAM_INIT_OK) snprintf(*err, sizeof *err, "mock: 100%% refused");
    return init_result;
}
static void STEAM_CALL m_shutdown(void) {}
static SteamPipe STEAM_CALL m_pipe(void) { return 3; }
static void STEAM_CALL m_dispatch_init(void) {}
static void STEAM_CALL m_dispatch_frame(SteamPipe p) { (void)p; }
static bool STEAM_CALL m_dispatch_next(SteamPipe p, SteamCallbackMsg *msg) {
    (void)p;
    pthread_mutex_lock(&mock_lock);
    int any = cbq_n > 0;
    if (any) {
        cb_cur = 0;
        *msg = (SteamCallbackMsg){.user = 1, .id = cbq[0].id, .param = (uint8_t *)&cbq[0].p, .size = cbq[0].size};
    }
    pthread_mutex_unlock(&mock_lock);
    return any;
}
static void STEAM_CALL m_dispatch_free(SteamPipe p) {
    (void)p;
    pthread_mutex_lock(&mock_lock);
    if (cb_cur == 0 && cbq_n) memmove(cbq, cbq + 1, sizeof cbq[0] * (size_t)--cbq_n);
    cb_cur = -1;
    pthread_mutex_unlock(&mock_lock);
}
static void *STEAM_CALL m_friends(void) { return &mock_friends; }
static const char *STEAM_CALL m_persona(void *f, SteamId id) {
    (void)f;
    return id == 7007 ? "Alice" : id == 8008 ? "Bob" : "";
}
static void *STEAM_CALL m_remote_play(void) { return &mock_rp; }
static uint32_t STEAM_CALL m_session_count(void *rp) {
    (void)rp;
    pthread_mutex_lock(&mock_lock);
    uint32_t n = (uint32_t)n_sessions;
    pthread_mutex_unlock(&mock_lock);
    return n;
}
static SteamSession STEAM_CALL m_session_id(void *rp, int i) {
    (void)rp;
    pthread_mutex_lock(&mock_lock);
    SteamSession s = i >= 0 && i < n_sessions ? sessions[i] : 0;
    pthread_mutex_unlock(&mock_lock);
    return s;
}
static SteamId STEAM_CALL m_session_steam_id(void *rp, SteamSession s) { (void)rp; return (SteamId)s * 1001; }
static const char *STEAM_CALL m_client_name(void *rp, SteamSession s) { (void)rp, (void)s; return "Steam Link"; }
static bool STEAM_CALL m_show_ui(void *rp) { (void)rp; show_ui_calls++; return show_ui_ok; }
static bool STEAM_CALL m_send_invite(void *rp, SteamId f) {
    (void)rp;
    send_invite_calls++;
    last_invite_friend = f;
    if (!send_invite_ok) return false;
    pthread_mutex_lock(&mock_lock);
    cbq[cbq_n].id = STEAM_CB_GUEST_INVITE, cbq[cbq_n].size = sizeof(SteamGuestInvite);
    snprintf(cbq[cbq_n].p.link.url, sizeof cbq[cbq_n].p.link.url, "%s", LINK);
    cbq_n++;
    pthread_mutex_unlock(&mock_lock);
    return true;
}
static bool STEAM_CALL m_direct_on(void *rp) { (void)rp; return true; }
static void STEAM_CALL m_direct_off(void *rp) { (void)rp; }
static uint32_t STEAM_CALL m_get_input(void *rp, SteamRemoteInput *ev, uint32_t max) {
    (void)rp;
    pthread_mutex_lock(&mock_lock);
    uint32_t n = (uint32_t)inq_n < max ? (uint32_t)inq_n : max;
    memcpy(ev, inq, sizeof *ev * n);
    memmove(inq, inq + n, sizeof *inq * (size_t)(inq_n - (int)n));
    inq_n -= (int)n;
    pthread_mutex_unlock(&mock_lock);
    return n;
}
static void STEAM_CALL m_mouse_visible(void *rp, SteamSession s, bool v) { (void)rp, (void)s, (void)v; }

static const struct { const char *name; void *fn; } symbols[] = {
    {"SteamInternal_SteamAPI_Init", (void *)m_init}, {"SteamAPI_Shutdown", (void *)m_shutdown},
    {"SteamAPI_GetHSteamPipe", (void *)m_pipe}, {"SteamAPI_ManualDispatch_Init", (void *)m_dispatch_init},
    {"SteamAPI_ManualDispatch_RunFrame", (void *)m_dispatch_frame},
    {"SteamAPI_ManualDispatch_GetNextCallback", (void *)m_dispatch_next},
    {"SteamAPI_ManualDispatch_FreeLastCallback", (void *)m_dispatch_free},
    {"SteamAPI_SteamFriends_v018", (void *)m_friends}, {"SteamAPI_ISteamFriends_GetFriendPersonaName", (void *)m_persona},
    {"SteamAPI_SteamRemotePlay_v004", (void *)m_remote_play},
    {"SteamAPI_ISteamRemotePlay_GetSessionCount", (void *)m_session_count},
    {"SteamAPI_ISteamRemotePlay_GetSessionID", (void *)m_session_id},
    {"SteamAPI_ISteamRemotePlay_GetSessionSteamID", (void *)m_session_steam_id},
    {"SteamAPI_ISteamRemotePlay_GetSessionClientName", (void *)m_client_name},
    {"SteamAPI_ISteamRemotePlay_ShowRemotePlayTogetherUI", (void *)m_show_ui},
    {"SteamAPI_ISteamRemotePlay_BSendRemotePlayTogetherInvite", (void *)m_send_invite},
    {"SteamAPI_ISteamRemotePlay_BEnableRemotePlayTogetherDirectInput", (void *)m_direct_on},
    {"SteamAPI_ISteamRemotePlay_DisableRemotePlayTogetherDirectInput", (void *)m_direct_off},
    {"SteamAPI_ISteamRemotePlay_GetInput", (void *)m_get_input},
    {"SteamAPI_ISteamRemotePlay_SetMouseVisibility", (void *)m_mouse_visible},
};

static char lib_tried[4096];
void *plat_lib_open(const char *name) {
    if (!lib_tried[0]) snprintf(lib_tried, sizeof lib_tried, "%s", name);
    return lib_present ? (void *)symbols : NULL;
}
void *plat_lib_sym(void *lib, const char *name) {
    (void)lib;
    if (lib_old && !strcmp(name, "SteamAPI_ISteamRemotePlay_GetInput")) return NULL;   // a library before SDK 1.62
    for (size_t i = 0; i < sizeof symbols / sizeof *symbols; i++)
        if (!strcmp(symbols[i].name, name)) return symbols[i].fn;
    return NULL;
}

static void session_join(SteamSession s) {
    pthread_mutex_lock(&mock_lock);
    sessions[n_sessions++] = s;
    cbq[cbq_n].id = STEAM_CB_SESSION_CONNECTED, cbq[cbq_n].size = sizeof(SteamSessionEvent);
    cbq[cbq_n].p.ev.session = s;
    cbq_n++;
    pthread_mutex_unlock(&mock_lock);
}
static void session_gone_silently(SteamSession s) {   // no callback: the once-a-second sync must see it
    pthread_mutex_lock(&mock_lock);
    for (int i = 0; i < n_sessions; i++)
        if (sessions[i] == s) sessions[i] = sessions[--n_sessions];
    pthread_mutex_unlock(&mock_lock);
}
static void key(SteamSession s, int usage, int down) {
    pthread_mutex_lock(&mock_lock);
    inq[inq_n++] = (SteamRemoteInput){.session = s, .type = down ? STEAM_RP_KEY_DOWN : STEAM_RP_KEY_UP,
                                      .key = {.scancode = usage}};
    pthread_mutex_unlock(&mock_lock);
}

// ---- the cases
static void expect_failed(const char *reason) {
    steam_rpt_start();
    CHECK(steam_rpt_state() == STEAM_RPT_FAILED, "state %d, expected FAILED", steam_rpt_state());
    CHECK(strstr(steam_rpt_reason(), reason), "reason \"%s\", expected \"%s\" in it", steam_rpt_reason(), reason);
    CHECK(has(logbuf, "steam: Remote Play Together is off:"), "no log line saying it is off");
    WAIT_FOR(has(notices, "Steam Remote Play Together is off: "));   // 2 s after the first picture
    CHECK(has(notices, "Steam Remote Play Together is off: "), "no notice saying why");
}

static void case_session(void) {
    steam_rpt_start();
    CHECK(steam_rpt_state() == STEAM_RPT_READY, "state %d, reason %s", steam_rpt_state(), steam_rpt_reason());
    CHECK(strstr(lib_tried, "/Mtf-together.exe") == NULL && strstr(lib_tried, "/" STEAM_LIBRARY),
          "library looked for as %s", lib_tried);
    CHECK(!strcmp(getenv("SteamAppId"), "1118310") && !strcmp(getenv("SteamGameId"), "1118310"), "SteamAppId not set");
    const char *hint = getenv("SDL_GAMECONTROLLER_ALLOW_STEAM_VIRTUAL_GAMEPAD");
    CHECK(hint && !strcmp(hint, "1"), "SDL is not told to list Steam's virtual gamepads");
    CHECK(has(logbuf, "steam: running as App ID 1118310; Remote Play Together ready (guest keyboards as players of their own)"),
          "no ready line");

    // the game lacks a controller, no guest yet: the invite list, once for a burst of requests
    CHECK(steam_rpt_multiplayer(2, 1) == 1, "too few controllers: not handled");
    WAIT_FOR(show_ui_calls == 1);
    CHECK(show_ui_calls == 1, "invite list opened %d times", (int)show_ui_calls);
    CHECK(has(notices, "2 players, 1 with a controller: Steam's invite list is open."), "no invite notice");
    for (int i = 0; i < 200; i++)   // the game asks every frame while it waits (2482 times in a run, 27/12/2026)
        CHECK(steam_rpt_multiplayer(2, 1) == 1, "request %d not handled", i);
    plat_wait_ns(100000000);
    CHECK(show_ui_calls == 1, "a second overlay within 3 s");
    CHECK(count(logbuf, "opening the Remote Play Together invite list") == 1, "%d log lines for one burst",
          count(logbuf, "opening the Remote Play Together invite list"));
    CHECK(count(notices, "Steam's invite list is open") == 1, "%d notices for one burst",
          count(notices, "Steam's invite list is open"));
    CHECK(steam_rpt_multiplayer(2, 2) == 0 && steam_rpt_multiplayer(1, 0) == 0, "handled with enough controllers");
    setenv("MTF_STEAM_INVITE", "off", 1);
    CHECK(steam_rpt_multiplayer(2, 1) == 0, "steam_invite = off still opens the list");
    unsetenv("MTF_STEAM_INVITE");

    // a guest joins
    session_join(7);
    WAIT_FOR(steam_rpt_guests() == 1);
    CHECK(steam_rpt_guests() == 1, "guests %d", steam_rpt_guests());
    WAIT_FOR(has(notices, "Alice joined through Steam Remote Play Together"));
    CHECK(has(notices, "Alice joined through Steam Remote Play Together"), "no join notice");
    int shown = show_ui_calls;
    for (int i = 0; i < 200; i++) CHECK(steam_rpt_multiplayer(2, 1) == 1, "with a guest: request %d not handled", i);
    CHECK(count(notices, "your guests press a button") == 1, "%d wait notices", count(notices, "your guests press a button"));
    CHECK(count(logbuf, "waiting for their buttons") == 1, "%d wait log lines", count(logbuf, "waiting for their buttons"));
    plat_wait_ns(100000000);
    CHECK(show_ui_calls == shown, "the overlay opened over a guest already in");

    // the guest's keys: nothing in the first 5 s, then a player of their own
    key(7, 4, 1);
    plat_wait_ns(100000000);
    CHECK(attach_calls == 0, "a key in the first 5 s gave a player");
    skip_ns += 6000000000ull;
    key(7, 4, 1);
    WAIT_FOR(key_player == 1);
    CHECK(attach_calls == 1 && key_player == 1 && key_id == KEY_A && key_down == 1, "attach %d, key %d/%d/%d",
          attach_calls, key_player, key_id, key_down);
    CHECK(has(notices, "Alice plays player 2 with the keyboard"), "no keyboard notice");
    key(7, 4, 0);
    WAIT_FOR(key_down == 0);
    CHECK(key_down == 0, "key not released");
    key(7, 41, 1);   // Esc: the host's
    plat_wait_ns(100000000);
    CHECK(key_id == KEY_A, "a key without an id reached the player");

    // a second guest with a controller: their keys give no player
    session_join(8);
    WAIT_FOR(steam_rpt_guests() == 2);
    guest_pads = 1;
    skip_ns += 6000000000ull;
    key(8, 5, 1);
    WAIT_FOR(has(logbuf, "keys give no player"));
    CHECK(attach_calls == 1, "a guest with a controller got a keyboard player too");
    CHECK(has(logbuf, "steam: Bob's keys give no player: every guest plays already"), "no log line for it");

    // a guest link, for anyone (friend 0), never logged
    steam_rpt_request_link();
    char url[1024] = "";
    int got = 0;
    for (int i = 0; i < 300 && !got; i++) got = steam_rpt_take_link(url, sizeof url), plat_wait_ns(10000000);
    CHECK(got == 1 && !strcmp(url, LINK), "link %d \"%s\"", got, url);
    CHECK(send_invite_calls == 1 && last_invite_friend == 0, "%d link requests, for friend %llu", (int)send_invite_calls,
          (unsigned long long)last_invite_friend);
    CHECK(steam_rpt_take_link(url, sizeof url) == 0, "the link handed out twice");
    CHECK(!has(logbuf, "secret-guest-link"), "the guest link is in the log");
    send_invite_ok = 0;
    steam_rpt_request_link();
    got = 0;
    for (int i = 0; i < 300 && !got; i++) got = steam_rpt_take_link(url, sizeof url), plat_wait_ns(10000000);
    CHECK(got == -1, "a refused link gave %d", got);

    // the invite list without an overlay
    show_ui_ok = 0;
    steam_rpt_invite();
    WAIT_FOR(steam_rpt_invite_failed());
    CHECK(steam_rpt_invite_failed() == 1, "no overlay not seen");
    CHECK(has(notices, "The Steam overlay did not open"), "no notice for it");

    // Alice leaves without a callback: the sync frees her keyboard's player
    session_gone_silently(7);
    WAIT_FOR(detach_player == 1);
    CHECK(detach_player == 1 && steam_rpt_guests() == 1, "detach %d, guests %d", detach_player, steam_rpt_guests());
    CHECK(has(notices, "Alice left"), "no leave notice");
}

static void case_auto(int remembered) {
    steam_rpt_start();
    CHECK(steam_rpt_state() == STEAM_RPT_READY, "state %d, reason %s", steam_rpt_state(), steam_rpt_reason());
    CHECK(!strcmp(steam_rpt_app_id(), "985890"), "App ID %s", steam_rpt_app_id());
    char p[4096], line[32] = "";
    snprintf(p, sizeof p, "%s/cache/steam-appid", g_dir);
    FILE *f = fopen(p, "r");
    if (f) fgets(line, sizeof line, f), fclose(f);
    CHECK(!strcmp(line, "985890\n"), "cache/steam-appid has \"%s\"", line);
    CHECK(has(logbuf, "the one Steam passed last time") == remembered, "remembered %d", remembered);
}

int main(int argc, char **argv) {
    if (argc != 3) return 2;
    g_case = argv[1], g_dir = argv[2];
    const char *c = g_case;
    if (!strcmp(c, "off")) {
        steam_rpt_start();
        CHECK(steam_rpt_state() == STEAM_RPT_OFF, "state %d", steam_rpt_state());
        CHECK(steam_rpt_multiplayer(2, 1) == 0, "off but handled");
        CHECK(!getenv("SDL_GAMECONTROLLER_ALLOW_STEAM_VIRTUAL_GAMEPAD"), "hint set while off");
        CHECK(log_n == 0, "off logs: %s", logbuf);
    } else if (!strcmp(c, "missing")) {
        lib_present = 0;
        expect_failed("Steam's library is missing: put " STEAM_LIBRARY " next to Mtf-together.exe");
    } else if (!strcmp(c, "old")) {
        lib_old = 1;
        expect_failed("older than Steamworks SDK 1.62 (it lacks SteamAPI_ISteamRemotePlay_GetInput)");
    } else if (!strcmp(c, "noclient")) {
        init_result = STEAM_INIT_NO_CLIENT;
        expect_failed("Steam is not running or not signed in (App ID 1118310) (Steam: mock: 100  refused)");
    } else if (!strcmp(c, "notnumber")) {
        expect_failed("steam_appid = abc is not a Steam App ID");
    } else if (!strcmp(c, "autonone")) {
        expect_failed("Steam passed no App ID and none is remembered");
    } else if (!strcmp(c, "session")) {
        case_session();
    } else if (!strcmp(c, "auto")) {
        case_auto(0);
    } else if (!strcmp(c, "autoremembered")) {
        case_auto(1);
    } else {
        printf("FAIL %s: no such case\n", c);
        return 1;
    }
    if (!failed) printf("ok %s\n", c);
    return failed;
}
