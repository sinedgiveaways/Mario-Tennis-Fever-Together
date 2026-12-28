// Online play in a browser (runtime/stream/stream_win.c): the game's picture and sound stream to a friend's browser
// through a Cloudflare quick tunnel, and each browser's gamepads or touch controls drive the first players without a
// controller (players 2 to 4 with one local controller: up to three browsers). F1 > Multiplayer > Online play in a
// browser starts it (ui/menu.cpp); Steam Remote Play Together stays as it was (steam_rpt.c). Windows only.
// From MKW Together (sinedgiveaways/mkw-remote-together 6d11f17, runtime/stream/stream.h, MIT, the maintainer's own code).
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { WEBPLAY_OFF, WEBPLAY_STARTING, WEBPLAY_READY, WEBPLAY_FAILED };

// Online play asked for (Orbitals Together's ov_online_call; not hooked in MKW Together): starts the stream if it is
// off, else copies its link again. One start per burst of such calls. Any thread.
void webplay_online(const char *what);
// The menu's Start / copy the link (1: started or copied) and Stop. Any thread.
int webplay_start(void);
// The same for GameShare (ov_net.c): the link's notice is link_notice (a UiTextId whose text has one %s), and it is said
// at once when the link is already known.
int webplay_start_as(int link_notice);
void webplay_stop(void);
int webplay_state(void);                     // STREAM_*
int webplay_available(void);                 // 1 where the stream is built (Windows), 0 elsewhere
int webplay_clients(void);                   // browsers connected: 0 to 3 (players 2 to 4)
void webplay_link(char *out, size_t cap);    // the tunnel's https address, "" before it is known
const char *webplay_reason(void);            // why it failed (English, for the log and the menu), "" otherwise

// The present path (gfx_present.c): 1 while a browser is connected, with the picture size it wants;
// each captured frame is handed over with webplay_push_video (bytes in B, G, R, A order, or R, G, B, A with rgba set).
// The copy is all the caller pays: the conversion and VP8 run on the stream's own thread.
int webplay_video_wanted(int *w, int *h);
void webplay_push_video(const uint8_t *px, int w, int h, int stride, int rgba);
// The mixer's output (audio_mixer.c): interleaved float samples; only 48 kHz is sent (Opus, stereo).
// GameShare (ov_net.c, nvn_api_obj.c, vk_guest_cap.c): the browser in slot n is the game's guest n. webplay_guest_mask:
// bit n set while that browser is in. webplay_guest_take: 1 when a picture of guest n is due now (its browser is in, at
// the F1 > Multiplayer frame rate), with the size it wants at most; webplay_push_guest_video hands it over (as
// webplay_push_video). That browser sees it instead of the host's picture while such pictures keep coming.
int webplay_guest_mask(void);
int webplay_guest_player(int guest);   // the player (0-based) of guest n's browser, -1 none
int webplay_guest_take(int guest, int *w, int *h);
void webplay_push_guest_video(int guest, const uint8_t *px, int w, int h, int stride, int rgba);
int webplay_audio_wanted(void);
void webplay_push_audio(const float *pcm, uint32_t frames, int channels, int rate);

#ifdef __cplusplus
}
#endif
