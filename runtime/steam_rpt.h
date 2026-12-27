// Steam Remote Play Together (steam_rpt.c): Steam streams the game's window and sound to friends, and each guest's
// controller becomes a player of local multiplayer (their keyboards play no one). Off unless MTF_STEAM_APPID (steam_appid in mtf.ini)
// names the Steam App ID to run as (auto: the one Steam passes to a game it starts); steam_api64.dll is loaded at run
// time from the program's folder (steam_flat.h), so nothing changes for a player without it. docs/remote-play.md has
// the set-up.
// From MKW Together (sinedgiveaways/mkw-remote-together 6d11f17, runtime/steam/steam_rpt.h, MIT, the maintainer's own
// code), adapted: MTF_ settings, no typed App ID list, no question when controllers are missing (the invite list opens),
// no guest keyboards.
#pragma once
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    STEAM_RPT_OFF,       // no App ID set
    STEAM_RPT_IDLE,      // an App ID is set but this process does not run the game (the start screen)
    STEAM_RPT_FAILED,    // Steam could not be used: steam_rpt_reason says why
    STEAM_RPT_READY,     // running as the App ID: guests can join
};

// Main thread, once, before the game boots (main.c): before any Vulkan device, so the Steam overlay can attach, and
// before the first gamepad scan, so SDL lists Steam's virtual gamepads. Starts the "steam" thread when Steam is ready.
void steam_rpt_start(void);

// Any thread.
int steam_rpt_state(void);
const char *steam_rpt_reason(void);   // STEAM_RPT_FAILED: why, in English, for the log and the menu; "" otherwise
const char *steam_rpt_app_id(void);   // the App ID set (auto: Steam's, "auto" while Steam gave none), "" when none
int steam_rpt_guests(void);           // guests connected now

// The menu's buttons (any thread; the steam thread carries them out). invite: the Steam overlay's Remote Play Together
// friends list. link: a guest link anyone can open (browser, Steam Link), which steam_rpt_take_link hands out once.
void steam_rpt_invite(void);
void steam_rpt_request_link(void);
// 1 with the new link in out (once per request), 0 while none came, -1 when Steam refused the request.
int steam_rpt_take_link(char *out, size_t cap);
// 1 after steam_rpt_invite found no overlay to show (cleared by the next request).
int steam_rpt_invite_failed(void);

// Local multiplayer (ov_hid.c, the controller applet): the game asks for need players and have of them have a
// controller. With need >= 2 and a controller for every player, ask (below) asks too: Play with the connected
// controllers, Steam or a browser; it returns 2 (the applet closes as canceled: the game goes back, and its answer lets
// the next request within 10 minutes start the game) or 0 (answered, friends in, auto, off: the game starts).
// With need >= 2 and too few controllers, MTF_STEAM_INVITE (steam_invite in mtf.ini) = ask (the default)
// asks how the others join (menu_choice): local players, Steam Remote Play Together (when Steam is ready) or a friend in
// a browser (stream/stream.h); each answer does it and a notice says what to do next, and no new question comes for
// 15 s (the game asks every frame). auto opens Steam's invite list at once (at most every 3 s), off does nothing. While
// friends are connected but some have no player yet, only a notice. Returns 1 when it asked or showed a notice (the
// applet then closes as canceled). Any thread.
int steam_rpt_multiplayer(int need, int have);

// Steam Input's virtual gamepad (Valve's USB vendor id and the virtual pad's product id, as SDL's
// SDL_IsJoystickSteamVirtualGamepad tests them on Windows): what a guest's controller is on the host.
enum { STEAM_VENDOR_ID = 0x28DE, STEAM_VIRTUAL_PAD_ID = 0x11FF };

#ifdef __cplusplus
}
#endif
