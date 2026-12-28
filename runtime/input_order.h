// Which player each gamepad is (input_order.c), apart from SDL so tests/input builds it alone. The maintainer's rule
// (27/12/2026, option 1): player 1 is the host's first gamepad; then the friends, in the order they came (a Steam Remote
// Play guest's gamepad, a friend's browser); then the host's other gamepads, in the order they came. Past the players
// the game has, the host's other gamepads play no one first. A browser keeps its number while it is connected
// (stream/stream_win.c holds it); gamepads move.
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t guest;    // a Steam Remote Play guest's (a friend's), else the host's
    uint64_t seq;     // when it came: lower is earlier
} InputDev;

// slot_of[i]: the player (0-based) of dev[i], or -1 when it plays no one. remote[p] != 0: player p is a browser's.
void input_order(const InputDev *dev, int n, const uint8_t *remote, int players, int *slot_of);
// The player a browser that comes now takes: the first after the host's first gamepad that is neither a browser's nor a
// guest's gamepad (a host's other gamepad there moves on); -1 when every player is a friend's or the host's first.
int input_order_remote(const InputDev *dev, int n, const int *slot_of, const uint8_t *remote, int players);

// GameShare (the maintainer, 28/12/2026: « en gameshare on oublie steam et on désactive la 2e manette branchée en
// local »): after input_order, only the host's first gamepad keeps its player; the host's other gamepads and Steam
// guests' play no one, so the players after 1 are the friends of the browser link only.
void input_order_gameshare(int n, int *slot_of);

#ifdef __cplusplus
}
#endif
