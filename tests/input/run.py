"""Which player each gamepad is (runtime/input_order.c), the maintainer's rule of 27/12/2026: player 1 is the host's
first gamepad, then the friends in the order they came (Steam Remote Play guests' gamepads, browsers), then the host's
other gamepads; a browser keeps its number; past four players the host's other gamepads play no one first.

Why: with two gamepads of his own and a friend in a browser, the friend was player 3 and a two-player match took the
host's second gamepad (the maintainer, 27/12/2026: « il a donné la priorité à ma 2e manette branchée en local »).
Usage: python tests/input/run.py   (CC: a C compiler, default "clang")
"""

import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

# Tokens, one step each: L (a host's gamepad comes), G (a guest's gamepad comes), B (a browser comes), -NAME (that
# gamepad or browser goes). After each step: players 1 to 4 ("-" none), then "|" and the gamepads that play no one.
DRIVER = r"""
#include <stdio.h>
#include <string.h>
#include "input_order.h"
static InputDev dev[16];
static char name[16][8];
static int n, slot_of[16], nl, ng, nb;
static uint8_t remote[4];
static char rname[4][8];
static int share;
static void order(void) { input_order(dev, n, remote, 4, slot_of); if (share) input_order_gameshare(n, slot_of); }
int main(int argc, char **argv) {
    unsigned long long seq = 0;
    for (int a = 1; a < argc; a++) {
        const char *t = argv[a];
        if (!strcmp(t, "L") || !strcmp(t, "G")) {
            dev[n] = (InputDev){(unsigned char)(t[0] == 'G'), ++seq};
            snprintf(name[n], 8, "%c%d", t[0], t[0] == 'G' ? ++ng : ++nl);
            n++;
            order();
        } else if (!strcmp(t, "B")) {
            int p = input_order_remote(dev, n, slot_of, remote, 4);
            if (p >= 0) remote[p] = 1, snprintf(rname[p], 8, "B%d", ++nb);
            else ++nb;
            order();
        } else if (!strcmp(t, "S") || !strcmp(t, "s")) {   /* GameShare on, off */
            share = t[0] == 'S';
            order();
        } else if (t[0] == '-') {
            for (int p = 0; p < 4; p++) if (remote[p] && !strcmp(rname[p], t + 1)) remote[p] = 0;
            for (int i = 0; i < n; i++)
                if (!strcmp(name[i], t + 1)) { dev[i] = dev[n - 1]; memcpy(name[i], name[n - 1], 8); n--; break; }
            order();
        }
    }
    for (int p = 0; p < 4; p++) {
        const char *who = remote[p] ? rname[p] : "-";
        for (int i = 0; i < n; i++) if (slot_of[i] == p) who = name[i];
        printf("%s ", who);
    }
    printf("|");
    for (int i = 0; i < n; i++) if (slot_of[i] < 0) printf(" %s", name[i]);
    printf("\n");
    return 0;
}
"""

CASES = [
    # the maintainer's scenario: two gamepads, a friend by Steam, a friend in a browser
    (["L", "L", "G", "B"], "L1 G1 B1 L2 |", "two gamepads, Steam then a browser: the friends are 2 and 3, the host's 2nd 4"),
    (["L", "L", "B"], "L1 B1 L2 - |", "two gamepads, a browser: the friend is player 2, the host's 2nd gamepad 3"),
    (["L", "L", "B", "G"], "L1 B1 G1 L2 |", "a browser first, then Steam: in the order they came"),
    (["L", "L", "G", "B", "G"], "L1 G1 B1 G2 | L2", "a third friend: the host's 2nd gamepad plays no one"),
    (["L", "L", "G", "B", "G", "-G1"], "L1 G2 B1 L2 |", "a friend leaves: the host's 2nd gamepad is back"),
    (["L", "L", "B", "-B1"], "L1 L2 - - |", "the browser leaves: the host's 2nd gamepad is player 2 again"),
    (["G"], "- G1 - - |", "player 1 is never a friend's"),
    (["L", "L", "B", "B", "B"], "L1 B1 B2 B3 | L2", "three browsers: the host's 2nd gamepad plays no one"),
    (["L", "B", "B", "B", "B"], "L1 B1 B2 B3 |", "a fourth browser finds no player"),
    (["L", "G", "L"], "L1 G1 L2 - |", "a host's gamepad plugged in after a friend comes after it"),
    (["L", "L", "L", "L"], "L1 L2 L3 L4 |", "the host's four gamepads, no friend: as they came"),
    # GameShare (the maintainer, 28/12/2026): Steam is forgotten and the host's second gamepad disabled
    (["L", "L", "G", "S", "B"], "L1 B1 - - | L2 G1", "GameShare: a Steam guest and the host's 2nd gamepad play no one"),
    (["L", "S", "B", "B", "L", "G"], "L1 B1 B2 - | L2 G1", "GameShare: gamepads that come later play no one"),
    (["L", "L", "S", "B", "s"], "L1 B1 L2 - |", "GameShare left: the host's 2nd gamepad plays again"),
]


def main() -> int:
    cc = os.environ.get("CC", "clang").split()
    work = Path(tempfile.mkdtemp(prefix="mtf-input-test-"))
    bad = 0
    try:
        (work / "driver.c").write_text(DRIVER, encoding="utf-8")
        exe = work / "order"
        subprocess.run([*cc, "-O1", "-Wall", "-Werror", f"-I{ROOT / 'runtime'}", str(work / "driver.c"),
                        str(ROOT / "runtime" / "input_order.c"), "-o", str(exe)], check=True)
        for steps, want, what in CASES:
            got = subprocess.run([str(exe), *steps], capture_output=True, text=True, check=True).stdout.strip()
            ok = got == want
            bad += not ok
            print(("ok   " if ok else "FAIL ") + what + ("" if ok else f": {' '.join(steps)} gave '{got}', not '{want}'"))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print(f"{bad} failed" if bad else "all passed")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
