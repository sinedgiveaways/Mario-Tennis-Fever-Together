// nn::hid for MTF: controller state, six-axis sensor, vibration and the controller applets, answered from
// the host input (input.c) as one player's controller. On the console these read hid shared memory or call the hid
// service, neither of which the host has.
//
// One controller is connected: player 1, as a Pro Controller (full key, on npad No1) when docked, or the console's own
// Joy-Cons (handheld, npad 0x20) with MTF_OPERATION_MODE=handheld.
#include <math.h>
#include <string.h>

#include "host.h"
#include "input.h"
#include "steam_rpt.h"
#include "ov.h"
#include "platform/platform.h"
#include "ui/menu.h"
#include "ui_text.h"

enum { NPAD_NO1 = 0, NPAD_HANDHELD = 0x20 };
enum { STYLE_FULLKEY = 1u << 0, STYLE_HANDHELD = 1u << 1, STYLE_JOYDUAL = 1u << 2, STYLE_JOYLEFT = 1u << 3,
       STYLE_JOYRIGHT = 1u << 4 };
enum { ATTR_CONNECTED = 1u << 0, ATTR_WIRED = 1u << 1, ATTR_LEFT_CONN = 1u << 2, ATTR_LEFT_WIRED = 1u << 3,
       ATTR_RIGHT_CONN = 1u << 4, ATTR_RIGHT_WIRED = 1u << 5 };
#define STICK_THRESH 0x4000            // stick direction pseudo buttons (16..23) past half travel
#define SIX_PERIOD_NS 5000000ull       // six-axis samples 5 ms apart
#define SHAKE_G 3.0                    // the shake: side-to-side acceleration, G
#define SHAKE_HZ 6.0
#define SHAKE_REV 1.5                  // its yaw rate, revolutions/s
#define RES_OK 0u
#define RES_CTRL_CANCELED (202u | 3101u << 9)

// nn::hid::NpadFullKeyState and the other styles' states share one layout.
typedef struct { int64_t sampling; uint64_t buttons; int32_t lx, ly, rx, ry; uint32_t attributes, pad; } NpadState;
_Static_assert(sizeof(NpadState) == 0x28, "NpadState");

static volatile int64_t sampling;
static volatile uint32_t styles_supported = 0xffffffffu;
static volatile uint64_t shake_t0;

static uint32_t connected_id(void) { return ov_handheld() ? NPAD_HANDHELD : NPAD_NO1; }
static uint32_t style_of(uint32_t id) {
    if (ov_handheld()) return id == NPAD_HANDHELD ? STYLE_HANDHELD : 0;
    if (id < INPUT_MAX_PLAYERS && input_player_connected((int)id)) return STYLE_FULLKEY;
    return 0;
}

// What the game sees of its controllers, for the log: the npads it finds connected (each change), and the first button
// each npad presses after that change. Some modes pick their players without the controller applet (27/12/2026: in one
// mode the host's second controller was player 2 while a friend's browser was): these lines say what the game had.
static void note_read(uint32_t id);
static volatile uint32_t seen_conn = 0xffffffffu, seen_press;
static void note_npad(uint32_t id, int connected, uint64_t buttons) {
    if (id >= INPUT_MAX_PLAYERS) return;
    uint32_t bit = 1u << id, was = __atomic_load_n(&seen_conn, __ATOMIC_RELAXED);
    uint32_t now = connected ? was | bit : was & ~bit;
    if (was == 0xffffffffu) now = connected ? bit : 0;
    if (now != was && __atomic_compare_exchange_n(&seen_conn, &was, now, 0, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) {
        __atomic_store_n(&seen_press, 0, __ATOMIC_RELAXED);
        char list[32];
        size_t n = 0;
        for (int i = 0; i < INPUT_MAX_PLAYERS; i++)
            if (now & 1u << i) n += (size_t)snprintf(list + n, sizeof list - n, " %d", i + 1);
        rt_log("hid: the game finds the controllers of players%s connected", n ? list : " (none)");
    }
    if (connected && (buttons & 0xffffu) && !(__atomic_fetch_or(&seen_press, bit, __ATOMIC_RELAXED) & bit))
        rt_log("hid: player %u's controller pressed a button (first since the controllers changed)", id + 1);
}

static void fill(NpadState *s, uint32_t id, uint32_t style) {
    memset(s, 0, sizeof *s);
    note_read(id);
    if (!ov_handheld() && id < INPUT_MAX_PLAYERS && !(style_of(id) & style)) note_npad(id, style_of(id) != 0, 0);
    s->sampling = __atomic_add_fetch(&sampling, 1, __ATOMIC_RELAXED);
    if (!(style_of(id) & style)) return;   // no controller of this id and style: attributes 0
    uint64_t b = 0;
    int player = (id < INPUT_MAX_PLAYERS) ? (int)id : 0;
    input_poll_player(player, &b, &s->lx, &s->ly, &s->rx, &s->ry);
    b &= 0xffffull;
    if (s->lx < -STICK_THRESH) b |= 1u << 16;
    if (s->ly > STICK_THRESH) b |= 1u << 17;
    if (s->lx > STICK_THRESH) b |= 1u << 18;
    if (s->ly < -STICK_THRESH) b |= 1u << 19;
    if (s->rx < -STICK_THRESH) b |= 1u << 20;
    if (s->ry > STICK_THRESH) b |= 1u << 21;
    if (s->rx > STICK_THRESH) b |= 1u << 22;
    if (s->ry < -STICK_THRESH) b |= 1u << 23;
    s->buttons = b;
    if (!ov_handheld()) note_npad(id, 1, b);
    s->attributes = ATTR_CONNECTED | (id == NPAD_HANDHELD ? ATTR_WIRED | ATTR_LEFT_CONN | ATTR_LEFT_WIRED |
                                                               ATTR_RIGHT_CONN | ATTR_RIGHT_WIRED
                                                         : ATTR_LEFT_CONN | ATTR_RIGHT_CONN);
}

static uint32_t id_arg(Cpu *c, int i) {
    const uint32_t *p = arg_p(c, i);
    return p ? *p : 0xffffffffu;
}

static void state_full_key(Cpu *c) { fill(arg_p(c, 0), id_arg(c, 1), STYLE_FULLKEY); }
static void state_handheld(Cpu *c) { fill(arg_p(c, 0), id_arg(c, 1), STYLE_HANDHELD); }
static void state_joy_dual(Cpu *c) { fill(arg_p(c, 0), id_arg(c, 1), STYLE_JOYDUAL); }
static void state_joy_left(Cpu *c) { fill(arg_p(c, 0), id_arg(c, 1), STYLE_JOYLEFT); }
static void state_joy_right(Cpu *c) { fill(arg_p(c, 0), id_arg(c, 1), STYLE_JOYRIGHT); }

static void initialize_npad(Cpu *c) {
    (void)c;
    rt_log("hid: player 1 on npad %#x (%s)", connected_id(), ov_handheld() ? "handheld" : "Pro Controller");
}
// The game's controller settings, logged when they change: a mode that picks its players without the controller applet
// (Free play, Special games, 27/12/2026) may show itself here.
static void set_styles(Cpu *c) {
    uint32_t v = (uint32_t)arg_x(c, 0), was = __atomic_exchange_n(&styles_supported, v, __ATOMIC_RELAXED);
    if (v != was) rt_log("hid: the game supports the styles %#x (was %#x)", v, was);
}
static void set_ids(Cpu *c) {
    const uint32_t *ids = arg_p(c, 0);
    uint64_t n = arg_x(c, 1);
    static uint64_t last = ~0ull;
    uint64_t key = n << 40;
    char list[96] = "";
    size_t len = 0;
    for (uint64_t i = 0; ids && i < n && i < 10; i++) {
        key ^= (uint64_t)ids[i] << (4 * i);
        len += (size_t)snprintf(list + len, sizeof list - len, " %#x", ids[i]);
    }
    if (key != last) last = key, rt_log("hid: the game supports the npads%s", n ? list : " (none)");
}
static void set_hold(Cpu *c) {
    static int64_t last = -1;
    int64_t v = (int64_t)arg_x(c, 0);
    if (v != last) last = v, rt_log("hid: the game sets the Joy-Con hold type %lld", (long long)v);
}
// The npads whose state the game reads, and those whose style it asks, each logged when the set changes (over 2 s
// windows). In Free play the player count at the bottom of the character select (LB, RB) goes above the controllers
// connected without any other nn::hid call (27/12/2026, test-f368b1c): the style asks may show it.
typedef struct { volatile uint32_t mask, logged; volatile uint64_t t0; const char *what; } NpadSet;
static NpadSet reads = {0, 0xffffffffu, 0, "reads the controllers"}, styles_asked = {0, 0xffffffffu, 0, "asks the style of"};
static void note_set(NpadSet *w, uint32_t id) {
    if (id < 32) __atomic_fetch_or(&w->mask, 1u << id, __ATOMIC_RELAXED);
    uint64_t now = kern_now_ns(), t0 = __atomic_load_n(&w->t0, __ATOMIC_RELAXED);
    if (now - t0 < 2000000000ull || !__atomic_compare_exchange_n(&w->t0, &t0, now, 0, __ATOMIC_RELAXED, __ATOMIC_RELAXED))
        return;
    uint32_t m = __atomic_exchange_n(&w->mask, 0, __ATOMIC_RELAXED);
    if (m == __atomic_exchange_n(&w->logged, m, __ATOMIC_RELAXED)) return;
    char list[96] = "";
    size_t len = 0;
    for (int i = 0; i < 32; i++)
        if (m & 1u << i) len += (size_t)snprintf(list + len, sizeof list - len, " %d", i < 8 ? i + 1 : i);
    rt_log("hid: the game %s players%s", w->what, m ? list : " (none)");
}
static void note_read(uint32_t id) { note_set(&reads, id); }
static void get_styles(Cpu *c) { ret_x(c, __atomic_load_n(&styles_supported, __ATOMIC_RELAXED)); }
static void get_style(Cpu *c) {
    uint32_t id = id_arg(c, 0);
    note_set(&styles_asked, id);
    ret_x(c, style_of(id));
}
static void nothing(Cpu *c) { (void)c; }
static void ok(Cpu *c) { ret_x(c, RES_OK); }

// Single Joy-Con assignment returning the other half's id: there is no other half (false)
static void joy_single_out(Cpu *c) { ret_x(c, 0); }

// ControllerSupportArg starts { int8 min, max }; ControllerSupportResultInfo is { int count; uint32 selected id }.
// With fewer players than the minimum the console's applet waits, and closing it reads as canceled. With Steam Remote
// Play Together ready (steam_rpt.h), the invite list opens instead of the console's wait: the game does not wait
// inside the applet, since the picture (and with it the overlay and the guests' stream) would freeze meanwhile.
// Mode dynamique (the maintainer, 27/12/2026, choice A: « il faut le désactiver »): on entry it supports single Joy-Cons
// only (styles 0x18, held upright, for their motion) and asks the applet for 1 player; with a PC controller only the
// d-pad answers there and the mode cannot be played. That applet closes as canceled, with a notice, to keep the game
// out of the mode.
static int motion_only(void) {
    uint32_t s = __atomic_load_n(&styles_supported, __ATOMIC_RELAXED);
    return s != 0xffffffffu && !(s & (STYLE_FULLKEY | STYLE_HANDHELD | STYLE_JOYDUAL));
}

static void controller_support(Cpu *c) {
    int32_t *info = arg_p(c, 0);
    const int8_t *arg = arg_p(c, 1);
    if (motion_only()) {
        static uint64_t said_ns;
        uint64_t t = kern_now_ns();
        if (!said_ns || t - said_ns >= 5000000000ull) {
            said_ns = t;
            rt_log("hid: controller applet with single Joy-Cons only (styles %#x, Mode dynamique): closed as canceled",
                   __atomic_load_n(&styles_supported, __ATOMIC_RELAXED));
            menu_notice(menu_text(UI_NOTICE_MOTION_ONLY), 8);
        }
        if (info) info[0] = 0, info[1] = 0;
        ret_x(c, RES_CTRL_CANCELED);
        return;
    }
    int count = input_connected_count();
    // the question (steam_rpt.h): local players, Steam or a browser; 2: asked with a controller for every player, the
    // game goes back too and starts at the next request once it is answered
    int asked = arg ? steam_rpt_multiplayer(arg[0], count) : 0;
    int canceled = arg && (arg[0] > count || asked == 2);
    // A canceled applet is asked for again at once, every frame while the game waits for players (2482 times in one
    // of the maintainer's runs, 27/12/2026): the same request is logged once per 10 s, with how many came between.
    static int32_t last_key, repeats;
    static uint64_t last_ns;
    int32_t key = arg ? (arg[0] & 0xff) | (arg[1] & 0xff) << 8 | count << 16 : -1;
    uint64_t now = kern_now_ns();
    if (arg && (key != last_key || now - last_ns >= 10000000000ull)) {
        rt_log("hid: controller applet wants %d to %d players, %d connected%s (asked %d more times since the last line)",
               arg[0], arg[1], count, asked == 2 ? ": asked how the others join, closed as canceled"
                                      : canceled ? ": too few, closed as canceled" : "", repeats);
        last_key = key, last_ns = now, repeats = 0;
    } else if (arg) {
        repeats++;
    }
    if (info) {
        info[0] = count;
        info[1] = (int32_t)connected_id();
    }
    ret_x(c, canceled ? RES_CTRL_CANCELED : RES_OK);
}

// Pro Controller grey body, black buttons
static void color(uint32_t *c) {
    if (c) c[0] = 0xff828282u, c[1] = 0xff0f0f0fu;
}
static void controller_color(Cpu *c) {
    color(arg_p(c, 0));
    ret_x(c, RES_OK);
}
static void controller_color2(Cpu *c) {
    color(arg_p(c, 0));
    color(arg_p(c, 1));
    ret_x(c, RES_OK);
}

// ---- six-axis sensor
// SixAxisSensorHandle: byte 0 the style's bit number, byte 1 the npad id, byte 2 the device (left or right Joy-Con of a
// pair). Two-Joy-Con styles (handheld, dual) have two sensors, the others one.
static void six_handles(Cpu *c) {
    uint32_t *h = arg_p(c, 0);
    int n = (int)arg_x(c, 1);
    uint32_t id = id_arg(c, 2), style = (uint32_t)arg_x(c, 3);
    int k = style & (STYLE_HANDHELD | STYLE_JOYDUAL) ? 2 : 1;
    if (k > n) k = n;
    for (int i = 0; i < k; i++) h[i] = (uint32_t)(style ? __builtin_ctz(style) : 0) | (id & 0xff) << 8 | (uint32_t)i << 16;
    ret_x(c, (uint64_t)(k > 0 ? k : 0));
}

static int six_connected(uint32_t h) { return (h & 0xff) < 32 && (style_of(h >> 8 & 0xff) >> (h & 0xff) & 1); }

static int shaking(void) {
    int held = input_shake_held();
    uint64_t t0 = __atomic_load_n(&shake_t0, __ATOMIC_RELAXED);
    if (held && !t0) __atomic_store_n(&shake_t0, kern_now_ns(), __ATOMIC_RELAXED);
    if (!held && t0) __atomic_store_n(&shake_t0, 0, __ATOMIC_RELAXED);
    return held;
}

// At rest the controller lies flat: gravity (0, 0, -1) G, no rotation, identity direction. The gamepad's sensors replace
// that when it has them (motion_fusion.c); the shake key adds a side-to-side swing on top.
static void six_sample(MotionState *s, int64_t samp, const MotionState *live, int shake) {
    if (live) *s = *live;
    else {
        memset(s, 0, sizeof *s);
        s->acc[2] = -1;
        s->dir[0] = s->dir[4] = s->dir[8] = 1;
    }
    s->delta_ns = (int64_t)SIX_PERIOD_NS;
    s->sampling = samp;
    s->attributes = 1;
    if (shake) {
        double ph = 2 * M_PI * SHAKE_HZ * (double)(kern_now_ns() - __atomic_load_n(&shake_t0, __ATOMIC_RELAXED)) / 1e9;
        s->acc[0] += (float)(SHAKE_G * sin(ph));
        s->gyro[2] += (float)(SHAKE_REV * sin(ph));
    }
}

static int six_states(MotionState *out, int n, uint32_t h) {
    if (n <= 0) return 0;
    if (!six_connected(h)) {
        memset(out, 0, sizeof *out * (size_t)n);
        return 0;
    }
    int64_t samp = (int64_t)(kern_now_ns() / SIX_PERIOD_NS);
    MotionState live;
    int have = motion_read(motion_global(), &live, 1, kern_now_ns()) > 0, shake = shaking();
    for (int i = 0; i < n; i++) six_sample(&out[i], samp - i, have ? &live : NULL, shake);
    return n;
}

static void six_state(Cpu *c) { six_states(arg_p(c, 0), 1, id_arg(c, 1)); }
static void six_states_n(Cpu *c) { ret_x(c, (uint64_t)six_states(arg_p(c, 0), (int)arg_x(c, 1), id_arg(c, 2))); }

// ---- vibration
// VibrationDeviceHandle: byte 0 the SDK style index (full key 3, handheld 4), byte 1 the npad id, byte 2 the motor
// (0 left, 1 right). VibrationValue { float amplitude_low, frequency_low, amplitude_high, frequency_high }.
typedef struct { float amp_low, freq_low, amp_high, freq_high; } VibrationValue;
static float motor_amp[2][2];   // [motor][low, high]
static PlatMutex vib_lock = PLAT_MUTEX_INIT;

static void vib_handles(Cpu *c) {
    uint32_t *h = arg_p(c, 0);
    int n = (int)arg_x(c, 1);
    uint32_t id = id_arg(c, 2), style = (uint32_t)arg_x(c, 3);
    if (!h || n <= 0 || !(style & style_of(id))) {
        ret_x(c, 0);
        return;
    }
    uint32_t base = id << 8 | (id == NPAD_HANDHELD ? 4u : 3u);
    int count = n < 2 ? n : 2;
    for (int i = 0; i < count; i++) h[i] = base | (uint32_t)i << 16;
    ret_x(c, (uint64_t)count);
}

static void vib_send(const uint32_t *h, const VibrationValue *v, int n) {
    if (!h || !v || n <= 0) return;
    plat_mutex_lock(&vib_lock);
    for (int i = 0; i < n; i++) {
        int motor = h[i] >> 16 & 1;
        motor_amp[motor][0] = v[i].amp_low;
        motor_amp[motor][1] = v[i].amp_high;
    }
    // The pad has a heavy (low) and a light (high) motor; the two Joy-Con motors' low and high bands mix into them.
    float low = fmaxf(motor_amp[0][0], motor_amp[1][0]), high = fmaxf(motor_amp[0][1], motor_amp[1][1]);
    plat_mutex_unlock(&vib_lock);
    input_rumble(low, high, 200);
}

static void vib_init(Cpu *c) {
    static const VibrationValue idle = {0, 160, 0, 320};
    vib_send(arg_p(c, 0), &idle, 1);
}
static void vib_send_one(Cpu *c) { vib_send(arg_p(c, 0), arg_p(c, 1), 1); }
static void vib_send_many(Cpu *c) {
    vib_send(arg_p(c, 0), arg_p(c, 1), (int)arg_x(c, 2));
    ret_x(c, RES_OK);
}
static void vib_permitted(Cpu *c) { ret_x(c, 1); }

HOST_OVERRIDE("_ZN2nn3hid12GetNpadStateEPNS0_16NpadFullKeyStateERKj", state_full_key);
HOST_OVERRIDE("_ZN2nn3hid12GetNpadStateEPNS0_17NpadHandheldStateERKj", state_handheld);
HOST_OVERRIDE("_ZN2nn3hid12GetNpadStateEPNS0_16NpadJoyDualStateERKj", state_joy_dual);
HOST_OVERRIDE("_ZN2nn3hid12GetNpadStateEPNS0_16NpadJoyLeftStateERKj", state_joy_left);
HOST_OVERRIDE("_ZN2nn3hid12GetNpadStateEPNS0_17NpadJoyRightStateERKj", state_joy_right);
HOST_OVERRIDE("_ZN2nn3hid14InitializeNpadEv", initialize_npad);
HOST_OVERRIDE("_ZN2nn3hid14DisconnectNpadERKj", nothing);
HOST_OVERRIDE("_ZN2nn3hid15GetNpadStyleSetERKj", get_style);
HOST_OVERRIDE("_ZN2nn3hid24SetSupportedNpadStyleSetENS_4util10BitFlagSetILi32ENS0_12NpadStyleTagEEE", set_styles);
HOST_OVERRIDE("_ZN2nn3hid24GetSupportedNpadStyleSetEv", get_styles);
HOST_OVERRIDE("_ZN2nn3hid22SetSupportedNpadIdTypeEPKjm", set_ids);
HOST_OVERRIDE("_ZN2nn3hid18SetNpadJoyHoldTypeENS0_15NpadJoyHoldTypeE", set_hold);
HOST_OVERRIDE("_ZN2nn3hid29SetNpadHandheldActivationModeENS0_26NpadHandheldActivationModeE", nothing);
HOST_OVERRIDE("_ZN2nn3hid28SetNpadJoyAssignmentModeDualERKj", nothing);
HOST_OVERRIDE("_ZN2nn3hid30SetNpadJoyAssignmentModeSingleERKj", nothing);
HOST_OVERRIDE("_ZN2nn3hid30SetNpadJoyAssignmentModeSingleERKjNS0_17NpadJoyDeviceTypeE", nothing);
HOST_OVERRIDE("_ZN2nn3hid30SetNpadJoyAssignmentModeSingleEPjRKjNS0_17NpadJoyDeviceTypeE", joy_single_out);
HOST_OVERRIDE("_ZN2nn3hid23MergeSingleJoyAsDualJoyERKjS2_", ok);
HOST_OVERRIDE("_ZN2nn3hid18SwapNpadAssignmentERKjS2_", nothing);
HOST_OVERRIDE("_ZN2nn3hid15InitializeMouseEv", nothing);
HOST_OVERRIDE("_ZN2nn3hid18InitializeKeyboardEv", nothing);
HOST_OVERRIDE("_ZN2nn3hid21InitializeTouchScreenEv", nothing);
HOST_OVERRIDE("_ZN2nn3hid21ShowControllerSupportEPNS0_27ControllerSupportResultInfoERKNS0_20ControllerSupportArgE",
              controller_support);
HOST_OVERRIDE("_ZN2nn3hid24ShowControllerStrapGuideEv", ok);
HOST_OVERRIDE("_ZN2nn3hid22GetNpadControllerColorEPNS0_19NpadControllerColorERKj", controller_color);
HOST_OVERRIDE("_ZN2nn3hid22GetNpadControllerColorEPNS0_19NpadControllerColorES2_RKj", controller_color2);
HOST_OVERRIDE("_ZN2nn3hid23GetSixAxisSensorHandlesEPNS0_19SixAxisSensorHandleEiRKjNS_4util10BitFlagSetILi32ENS0_12NpadStyleTagEEE",
              six_handles);
HOST_OVERRIDE("_ZN2nn3hid18StartSixAxisSensorERKNS0_19SixAxisSensorHandleE", nothing);
HOST_OVERRIDE("_ZN2nn3hid25SetGyroscopeZeroDriftModeERKNS0_19SixAxisSensorHandleERKNS0_22GyroscopeZeroDriftModeE", nothing);
HOST_OVERRIDE("_ZN2nn3hid21GetSixAxisSensorStateEPNS0_18SixAxisSensorStateERKNS0_19SixAxisSensorHandleE", six_state);
HOST_OVERRIDE("_ZN2nn3hid22GetSixAxisSensorStatesEPNS0_18SixAxisSensorStateEiRKNS0_19SixAxisSensorHandleE", six_states_n);
HOST_OVERRIDE("_ZN2nn3hid25GetVibrationDeviceHandlesEPNS0_21VibrationDeviceHandleEiRKjNS_4util10BitFlagSetILi32ENS0_12NpadStyleTagEEE",
              vib_handles);
HOST_OVERRIDE("_ZN2nn3hid25InitializeVibrationDeviceERKNS0_21VibrationDeviceHandleE", vib_init);
HOST_OVERRIDE("_ZN2nn3hid18SendVibrationValueERKNS0_21VibrationDeviceHandleERKNS0_14VibrationValueE", vib_send_one);
HOST_OVERRIDE("_ZN2nn3hid6detail19SendVibrationValuesEPKNS0_21VibrationDeviceHandleEPKNS0_14VibrationValueEi",
              vib_send_many);
HOST_OVERRIDE("_ZN2nn3hid20IsVibrationPermittedEv", vib_permitted);
