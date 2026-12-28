// Which player each gamepad is (input_order.h).
#include "input_order.h"

// The index in dev of the earliest one that is not taken and is (guest) a guest's or (!guest) the host's; -1 none.
static int earliest(const InputDev *dev, int n, const uint8_t *taken, int guest) {
    int best = -1;
    for (int i = 0; i < n; i++)
        if (!taken[i] && !dev[i].guest == !guest && (best < 0 || dev[i].seq < dev[best].seq)) best = i;
    return best;
}

void input_order(const InputDev *dev, int n, const uint8_t *remote, int players, int *slot_of) {
    uint8_t taken[64] = {0};
    if (n > 64) n = 64;
    for (int i = 0; i < n; i++) slot_of[i] = -1;
    if (players <= 0) return;
    int host = earliest(dev, n, taken, 0);   // player 1: the host's first gamepad, never a friend's
    if (host >= 0) slot_of[host] = 0, taken[host] = 1;
    for (int p = 1; p < players; p++) {
        if (remote && remote[p]) continue;     // a browser's: it keeps it
        int i = earliest(dev, n, taken, 1);    // the friends first, then the host's other gamepads
        if (i < 0) i = earliest(dev, n, taken, 0);
        if (i < 0) break;
        slot_of[i] = p, taken[i] = 1;
    }
}

int input_order_remote(const InputDev *dev, int n, const int *slot_of, const uint8_t *remote, int players) {
    for (int p = 1; p < players; p++) {
        if (remote && remote[p]) continue;
        int guest = 0;
        for (int i = 0; i < n; i++) guest |= slot_of[i] == p && dev[i].guest;
        if (!guest) return p;
    }
    return -1;
}

void input_order_gameshare(int n, int *slot_of) {
    for (int i = 0; i < n; i++)
        if (slot_of[i] > 0) slot_of[i] = -1;
}
