// Internet play (inet.c): Jeu en local with friends over the internet, through the helper (internet/lan_peer.cjs, a
// WebRTC data channel to each friend's PC; the players find each other in the public list, with a password or none).
// While a session runs, Jeu en local's sockets (ldn.c) talk to the helper on loopback instead of the network, each PC
// at its session address: 10.77.0.1 for the host, 10.77.0.2 to 10.77.0.4 for the friends (Jeu en local's 4 consoles).
// From MKW Together's runtime/sdk/ov/ov_inet.h (sinedgiveaways/mkw-remote-together @ 6d11f17b, the maintainer's, MIT;
// here GPL-3.0-or-later): the names changed, 4 PCs.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---- between a game socket and the helper, on loopback (internet/lan_route.cjs: the same layout): "MKI1", the
// session's token (16), the type, the socket's virtual port (2), the other end's address (4) and port (2), all network
// order, then the datagram.
#define INET_HEADER 29
#define INET_MAX (65507 - INET_HEADER)
enum { INET_REGISTER = 1, INET_CLOSE = 2, INET_DATA = 3 };

static inline void inet_frame(uint8_t *b, const uint8_t token[16], uint8_t type, uint16_t lport, uint32_t rip,
                                 uint16_t rport) {
    memcpy(b, "MKI1", 4);
    memcpy(b + 4, token, 16);
    b[20] = type;
    memcpy(b + 21, &lport, 2);
    memcpy(b + 23, &rip, 4);
    memcpy(b + 27, &rport, 2);
}

// A data frame of this session for the socket of virtual port lport: 1 with the other end in rip, rport.
static inline int inet_unframe(const uint8_t *b, size_t n, const uint8_t token[16], uint16_t lport, uint32_t *rip,
                                  uint16_t *rport) {
    if (n < INET_HEADER || memcmp(b, "MKI1", 4) || memcmp(b + 4, token, 16) || b[20] != INET_DATA) return 0;
    uint16_t to;
    memcpy(&to, b + 21, 2);
    if (to != lport) return 0;
    memcpy(rip, b + 23, 4);
    memcpy(rport, b + 27, 2);
    return 1;
}

// ---- the session
enum { INET_OFF, INET_STARTING, INET_HOST, INET_JOINING, INET_GUEST, INET_FAILED };
int inet_state(void);
// The game's sockets go through the helper: its loopback port (network order) and token, and this PC's address.
int inet_active(void);
uint32_t inet_address(void);   // network order; 0 when no session has one
int inet_bridge(uint16_t *port, uint8_t token[16]);
int inet_peers(void);   // the PCs connected (host: its friends; a friend: 1 once the host is reached)
const char *inet_reason(void);   // why the session failed, in English ("" none)

// The menu's buttons (any thread): each answers through notices and the clipboard. 1 when the request went out.
int inet_host(void);                // host a session (the helper starts)
// host a session that goes in the public list once ready; password: the one typed, "" or NULL for none
int inet_host_public(const char *password);
int inet_invite(void);              // host: an invitation for the next friend, copied
int inet_answer(const char *code);  // host: a friend's response
int inet_join(const char *code);    // a friend: the host's invitation; the response is copied
void inet_stop(void);
// ---- the public games (internet/lan_lobby.cjs, over Nostr's public relays): a host lists its game; a player of the same
// game (version, game version, mods) sees the list and joins one, with no code to copy.
int inet_public(int on);         // host: the game in the public list (1) or out of it (0)
int inet_is_public(void);
int inet_browse(void);           // a player: the helper starts and lists the public games
int inet_browsing(void);
int inet_public_count(void);     // the public games seen, at most INET_LIST
#define INET_LIST 16
// A player's name (MTF_INET_NAME): at most INET_NAME_CHARS characters, in INET_NAME bytes with its NUL
#define INET_NAME_CHARS 16
#define INET_NAME 65
// 1 with the game's id, its PCs (the host and its friends), its places (PCs at most) and its host's name ("" none)
// locked: its host asks a password
int inet_public_game(int i, char id[17], int *pcs, int *places, char name[INET_NAME], int *locked);
// a player: ask that game to join; password: the one typed, for a locked game (none: a notice, 0)
int inet_pick(int i, const char *password);
#define INET_PASSWORD 64   // characters at most
// a host: its public game's password for this session (typed in the menu; never saved): set or replaced as it is
// typed, or with nothing in text removed (asked: Enter on an empty row with none set, a notice that one is needed);
// the helper's word (MKI password on|off) sets has_password
int inet_set_password(const char *text, int asked);
int inet_has_password(void);
int inet_asking(void);      // a player: a pick waits for its answer (the Join rows wait too)
int inet_host_ping(void);   // a friend: its round trip to the host in ms, -1 not yet or not a friend
// The Internet LAN's file name in inet/ of the game folder (the folder made): blocked.txt, identity.key. 0 too long.
int inet_file(const char *name, char *out, size_t cap);
const char *inet_game_dir(void);   // the game folder (cfg_game_dir)
// ---- a host's friends and the players it blocked. A public player is known by its own key (the identity line: the
// same from one session to the next, seen by the host only), shown by its first four letters.
#define INET_FRIENDS 3
int inet_friend_count(void);
// 1 with its address, tag ("" for a friend by codes), name ("" when it gave none) and round trip in ms (-1 not yet)
int inet_friend(int i, char addr[16], char tag[5], char name[INET_NAME], int *ping);
int inet_kick(const char *addr, int block);           // that friend leaves; block: and its key is refused
#define INET_BLOCKED 64
int inet_blocked_count(void);
// 1 with its tag, the day it was blocked (YYYY-MM-DD) and its name then ("" none)
int inet_blocked(int i, char tag[5], char date[11], char name[INET_NAME]);
int inet_unblock(int i);
int inet_new_identity(void);   // off only: this PC's player key is erased, the next session makes another
// This player's name: text cleaned (out: what is left, "" none; 1 when something is); set: cleaned into MTF_INET_NAME
// ("" none) and told to a running session, as it is typed; said: a notice with it (Enter). A host's places
// (MTF_INET_PLACES, 2 to 4 PCs) changed: told to its session.
int inet_clean_name(const char *text, char out[INET_NAME]);
void inet_game_nickname(char out[33]);   // the nickname the game shows: the player name, 10 characters, or "Local"
int inet_set_name(const char *text, int said);
void inet_places_changed(void);

// For the platform's side (inet_win.c) and the tests: one line the helper printed, and its end.
void inet_line(const char *line);
void inet_ended(void);
// The platform's side: start the helper for role ("host" or "guest"), send it a line, stop it. 0 / -1.
int inet_proc_start(const char *role, char *why, size_t cap);
// This player's own key (32 bytes), made once and kept by the platform's side; 0 when there is none to give.
int inet_identity(uint8_t key[32]);
int inet_identity_forget(void);   // the key is removed: the next session makes another (blocks on it no longer apply)
int inet_proc_send(const char *line);
void inet_proc_stop(void);

#ifdef __cplusplus
}
#endif
