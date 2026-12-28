// Test harness for runtime/steam_rpt.c (tests/steam/run.py): steam_rpt.c and ui_text.c built for the host (Linux), with
// a mock of Steam's flat API in place of steam_api64.dll and stubs for the runtime functions they call (platform,
// settings, menu). Each case runs in its own process, since steam_rpt_start runs once per process.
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

// ---- the clock: real time plus a skip the cases add (the 15 s without a new question after an answer)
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
// the program in program/ of the case's folder, the game folder (cfg_game_dir: RecompLauncher's {data}) the folder
// itself: the App ID cache is the game's, steam_api64.dll the program's
int plat_exe_path(char *out, size_t cap) { return snprintf(out, cap, "%s/program/Mtf-together.exe", g_dir) < (int)cap; }
const char *cfg_game_dir(void) { return g_dir; }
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

// the question (ui/menu.h menu_choice): one up at a time, answered by the cases (answer)
static int q_up, q_n, q_asked, browser_ok = 1, browser_starts, browser_clients;
static char q_title[320], q_labels[4][128];
static void (*q_done)(int, void *);
static void *q_ctx;
int menu_choice(const char *title, const char *const *labels, int n, void (*done)(int, void *), void *ctx) {
    if (q_up) return -1;
    snprintf(q_title, sizeof q_title, "%s", title);
    for (int i = 0; i < n && i < 4; i++) snprintf(q_labels[i], sizeof q_labels[i], "%s", labels[i]);
    q_n = n, q_done = done, q_ctx = ctx, q_up = 1, q_asked++;
    return 1;
}
static void answer(int i) {
    q_up = 0;
    if (q_done) q_done(i, q_ctx);
}
int webplay_available(void) { return browser_ok; }
int webplay_start(void) { browser_starts++; return 1; }
int webplay_clients(void) { return browser_clients; }

void menu_notice(const char *text, int seconds) {
    (void)seconds;
    append(notices, sizeof notices, &notice_n, text);
}

// ---- the mock of Steam's flat API
static int lib_present = 1, lib_old, init_result = STEAM_INIT_OK, show_ui_ok = 1, send_invite_ok = 1;
static atomic_int show_ui_calls, send_invite_calls, direct_on_calls;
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
static bool STEAM_CALL m_direct_on(void *rp) { (void)rp; direct_on_calls++; return true; }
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
static int queued_keys(void) {
    pthread_mutex_lock(&mock_lock);
    int n = inq_n;
    pthread_mutex_unlock(&mock_lock);
    return n;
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
    CHECK(has(logbuf, "steam: running as App ID 1118310; Remote Play Together ready (guest keyboards kept out of the game)"),
          "no ready line");

    // the game lacks a controller, no guest yet: the question, once for a burst of requests (the game asks every frame
    // while it waits: 2482 times in a run, 27/12/2026), with local players, Steam and a browser
    for (int i = 0; i < 200; i++) CHECK(steam_rpt_multiplayer(2, 1) == 1, "request %d not handled", i);
    CHECK(q_asked == 1 && q_n == 3, "%d questions, %d buttons", q_asked, q_n);
    CHECK(!strcmp(q_title, "2 players, 1 with a controller: how do the other players join?"), "title \"%s\"", q_title);
    CHECK(strstr(q_labels[0], "Local players") && strstr(q_labels[1], "Steam Remote Play Together") &&
          strstr(q_labels[2], "browser"), "buttons %s / %s / %s", q_labels[0], q_labels[1], q_labels[2]);
    CHECK(count(logbuf, "asked how the others join (local, Steam or a browser)") == 1, "%d log lines for one burst",
          count(logbuf, "asked how the others join"));
    CHECK(show_ui_calls == 0, "the invite list opened before an answer");
    CHECK(steam_rpt_multiplayer(1, 0) == 0, "a one-player mode handled");

    // Steam chosen: the invite list, once; no new question for a while although the game asks again at once
    answer(1);
    WAIT_FOR(show_ui_calls == 1);
    CHECK(show_ui_calls == 1, "invite list opened %d times", (int)show_ui_calls);
    CHECK(has(notices, "2 players, 1 with a controller: Steam's invite list is open."), "no invite notice");
    for (int i = 0; i < 200; i++) steam_rpt_multiplayer(2, 1);
    plat_wait_ns(100000000);
    CHECK(q_asked == 1 && show_ui_calls == 1, "%d questions, %d overlays right after the answer", q_asked, (int)show_ui_calls);

    // later: asked again; a browser chosen starts the stream
    skip_ns += 16000000000ull;
    steam_rpt_multiplayer(2, 1);
    CHECK(q_asked == 2, "no question 16 s after the answer");
    answer(2);
    CHECK(browser_starts == 1 && show_ui_calls == 1, "browser: %d starts, %d overlays", browser_starts, (int)show_ui_calls);
    // local players chosen: a notice, nothing opened
    skip_ns += 16000000000ull;
    steam_rpt_multiplayer(3, 1);
    answer(0);
    CHECK(has(notices, "3 players, 1 with a controller: connect the missing controllers"), "no notice for local players");
    CHECK(browser_starts == 1 && show_ui_calls == 1, "local players opened something");
    // closed with B or Esc: nothing done
    skip_ns += 16000000000ull;
    steam_rpt_multiplayer(2, 1);
    answer(-1);
    CHECK(has(logbuf, "closed without an answer") && browser_starts == 1 && show_ui_calls == 1, "a cancel did something");
    // Free play's « Synchroniser une manette » (27/12/2026): one request per press, so a request after a pause is the
    // player's, asked at once although a question closed 2 s before
    skip_ns += 2000000000ull;
    int pressed = q_asked;
    CHECK(steam_rpt_multiplayer(3, 2) == 1 && q_asked == pressed + 1, "a press 2 s after a closed question not asked");
    answer(-1);
    for (int i = 0; i < 200; i++) steam_rpt_multiplayer(3, 2);
    CHECK(q_asked == pressed + 1, "the game's repeats right after the close asked again");

    // a controller for every player (the maintainer, 27/12/2026: the same question with 2 controllers): asked too, the
    // game goes back (2); Play, then the next request starts the game (0), and the match after asks again
    skip_ns += 16000000000ull;
    // the "local players" answer above (then the controllers were connected): this request starts the game
    CHECK(steam_rpt_multiplayer(2, 2) == 0, "local players answered, controllers connected, but the game does not start");
    int before = q_asked;
    for (int i = 0; i < 50; i++) CHECK(steam_rpt_multiplayer(2, 2) == 2, "every controller: request %d not 2", i);
    CHECK(q_asked == before + 1 && q_n == 3 && strstr(q_labels[0], "Play with the connected controllers") &&
          strstr(q_labels[1], "Steam") && strstr(q_labels[2], "browser"), "every controller: %d questions, %s / %s / %s",
          q_asked - before, q_labels[0], q_labels[1], q_labels[2]);
    CHECK(!strcmp(q_title, "2 players, 2 with a controller: play now, or invite friends?"), "title \"%s\"", q_title);
    answer(0);
    CHECK(has(notices, "Choose the mode again to start the match."), "no notice after Play");
    CHECK(steam_rpt_multiplayer(2, 2) == 0, "after Play the game does not start");
    CHECK(steam_rpt_multiplayer(2, 2) == 2 && q_asked == before + 2, "the next match does not ask again");
    answer(1);   // Steam with every controller: the invite list, and a mode with more players for the friends
    WAIT_FOR(show_ui_calls == 2);
    CHECK(show_ui_calls == 2 && has(notices, "with more players for them"), "Steam with every controller: %d overlays",
          (int)show_ui_calls);
    CHECK(steam_rpt_multiplayer(2, 2) == 0, "after Steam the game does not start");
    // closed with B or Esc with every controller: the next request starts the game, the question does not come back
    CHECK(steam_rpt_multiplayer(2, 2) == 2, "the match after does not ask");
    answer(-1);
    CHECK(steam_rpt_multiplayer(2, 2) == 0 && !q_up, "the question came back after B with every controller");
    setenv("MTF_STEAM_INVITE", "auto", 1);
    CHECK(steam_rpt_multiplayer(2, 2) == 0, "auto with every controller asks");
    unsetenv("MTF_STEAM_INVITE");
    skip_ns += 16000000000ull;

    // steam_invite = auto: Steam's list at once, no question, one per burst; off: nothing
    skip_ns += 16000000000ull;
    setenv("MTF_STEAM_INVITE", "auto", 1);
    int asked = q_asked;
    for (int i = 0; i < 200; i++) CHECK(steam_rpt_multiplayer(2, 1) == 1, "auto: request %d not handled", i);
    WAIT_FOR(show_ui_calls == 3);
    plat_wait_ns(100000000);
    CHECK(q_asked == asked && show_ui_calls == 3, "auto: %d questions, %d overlays", q_asked - asked, (int)show_ui_calls);
    setenv("MTF_STEAM_INVITE", "off", 1);
    CHECK(steam_rpt_multiplayer(2, 1) == 0 && q_asked == asked, "steam_invite = off still asks");
    unsetenv("MTF_STEAM_INVITE");
    skip_ns += 16000000000ull;

    // a guest joins
    session_join(7);
    WAIT_FOR(steam_rpt_guests() == 1);
    CHECK(steam_rpt_guests() == 1, "guests %d", steam_rpt_guests());
    WAIT_FOR(has(notices, "Alice joined through Steam Remote Play Together"));
    CHECK(has(notices, "Alice joined through Steam Remote Play Together"), "no join notice");
    int shown = show_ui_calls;
    for (int i = 0; i < 200; i++) CHECK(steam_rpt_multiplayer(2, 1) == 1, "with a guest: request %d not handled", i);
    CHECK(count(notices, "your guests press a button") == 1, "%d wait notices", count(notices, "your guests press a button"));
    CHECK(!q_up, "a question over a guest already in");
    CHECK(count(logbuf, "waiting for their buttons") == 1, "%d wait log lines", count(logbuf, "waiting for their buttons"));
    plat_wait_ns(100000000);
    CHECK(show_ui_calls == shown, "the overlay opened over a guest already in");

    // the guests' keys play no one (the maintainer, 27/12/2026): direct input takes them away from the host's window,
    // and they are dropped, said once per guest
    CHECK(direct_on_calls == 1, "direct input asked for %d times", (int)direct_on_calls);
    for (int i = 0; i < 20; i++) key(7, 4 + i % 3, i % 2 == 0);
    WAIT_FOR(queued_keys() == 0);
    CHECK(queued_keys() == 0, "%d keys left in Steam's queue", queued_keys());
    CHECK(count(logbuf, "steam: Alice's keys play no one (a guest plays with a controller)") == 1, "%d lines for Alice's keys",
          count(logbuf, "Alice's keys play no one"));
    session_join(8);
    WAIT_FOR(steam_rpt_guests() == 2);
    key(8, 5, 1);
    WAIT_FOR(has(logbuf, "Bob's keys play no one"));
    CHECK(has(logbuf, "Bob's keys play no one"), "no line for Bob's keys");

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

    // Alice leaves without a callback: the once-a-second sync sees it
    session_gone_silently(7);
    WAIT_FOR(steam_rpt_guests() == 1);
    CHECK(steam_rpt_guests() == 1, "guests %d", steam_rpt_guests());
    WAIT_FOR(has(notices, "Alice left"));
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
        CHECK(!getenv("SDL_GAMECONTROLLER_ALLOW_STEAM_VIRTUAL_GAMEPAD"), "hint set while off");
        CHECK(log_n == 0, "off logs: %s", logbuf);
        // without Steam the question still comes, with local players and a browser; without a browser either, nothing
        CHECK(steam_rpt_multiplayer(2, 1) == 1 && q_asked == 1 && q_n == 2 && strstr(q_labels[1], "browser"),
              "without Steam: %d questions, %d buttons", q_asked, q_n);
        answer(1);
        CHECK(browser_starts == 1, "the browser not started");
        skip_ns += 16000000000ull;
        browser_ok = 0;
        CHECK(steam_rpt_multiplayer(2, 1) == 0 && q_asked == 1, "neither Steam nor a browser, but asked");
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
