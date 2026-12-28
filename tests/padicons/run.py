"""The game's button-prompt pictures for the controller in use (runtime/pad_icons.c): the six pictures are known by the
FNV-1a hash of their deswizzled BC4 blocks, our icon is drawn for Xbox and PlayStation controllers and not for
Nintendo ones, each player gets their own controller's (the setting can force one kind), its BC4 encoding decodes back to the drawing, and the face button follows the button layout setting.

Why: most of the game's prompts stayed Nintendo's with an Xbox controller (the maintainer, 28/12/2026): "Servir" in a
match shows the Switch's face-button diamond, a picture of the game, not a font glyph.
Usage: python tests/padicons/run.py   (CC: a C compiler, default "clang")
"""

import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
RT = ROOT / "runtime"

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "input.h"
#include "input_map.h"
#include "pad_icons.h"
static const char *icons = "auto", *layout = "auto";
static int dev = INPUT_DEV_XBOX;
const char *cfg_value(const char *n) { return !strcmp(n, "MTF_BUTTON_ICONS") ? icons : !strcmp(n, "MTF_PAD_LAYOUT") ? layout : ""; }
int input_last_device(void) { return dev; }
static int pdev[4] = {INPUT_DEV_PLAYSTATION, INPUT_DEV_XBOX, -1, -1};
int input_player_device(int p) { return p >= 0 && p < 4 ? pdev[p] : -1; }
static unsigned char *ttf;
const unsigned char *menu_roboto_ttf(void) { return ttf; }
/* BC4 back to 86x86 bytes */
static void unbc4(const unsigned char *b, unsigned char *px) {
    for (int by = 0; by < 22; by++) for (int bx = 0; bx < 22; bx++) {
        const unsigned char *q = b + (by * 22 + bx) * 8; int a0 = q[0], a1 = q[1], pal[8] = {a0, a1};
        for (int i = 1; i < 7; i++) pal[i + 1] = a0 > a1 ? ((7 - i) * a0 + i * a1) / 7 : i < 5 ? ((5 - i) * a0 + i * a1) / 5 : (i == 5 ? 0 : 255);
        unsigned long long bits = 0; for (int i = 0; i < 6; i++) bits |= (unsigned long long)q[2 + i] << (8 * i);
        for (int i = 0; i < 16; i++) { int x = bx * 4 + i % 4, y = by * 4 + i / 4; if (x < 86 && y < 86) px[y * 86 + x] = (unsigned char)pal[(bits >> (3 * i)) & 7]; }
    }
}
int main(int argc, char **argv) {
    FILE *f = fopen(argv[1], "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    ttf = malloc(n); fread(ttf, 1, n, f); fclose(f);
    unsigned char blocks[3872], px[86 * 86];
    memset(blocks, 0, sizeof blocks);
    printf("nomatch %d\n", pad_icon_match(blocks, sizeof blocks, 86, 86));
    printf("nintendo %d\n", pad_icon_bc4(0, INPUT_DEV_NINTENDO, blocks, sizeof blocks));
    for (int icon = 0; icon < 6; icon++) {
        int ok = pad_icon_bc4(icon, INPUT_DEV_XBOX, blocks, sizeof blocks);
        unbc4(blocks, px);
        long sum = 0, centre = 0, corner = 0;
        for (int i = 0; i < 86 * 86; i++) sum += px[i];
        for (int y = 38; y < 48; y++) for (int x = 20; x < 30; x++) centre += px[y * 86 + x];
        for (int y = 0; y < 6; y++) for (int x = 0; x < 6; x++) corner += px[y * 86 + x];
        printf("xbox %d %d %ld %ld %ld\n", icon, ok, sum / (86 * 86), centre / 100, corner / 36);
        printf("ps %d %d\n", icon, pad_icon_bc4(icon, INPUT_DEV_PLAYSTATION, blocks, sizeof blocks));
    }
    printf("face %d %d %d %d | %d %d %d %d\n", pad_icon_face(B_A, 0), pad_icon_face(B_B, 0), pad_icon_face(B_X, 0),
           pad_icon_face(B_Y, 0), pad_icon_face(B_A, 1) == B_B, pad_icon_face(B_B, 1) == B_A,
           pad_icon_face(B_X, 1) == B_Y, pad_icon_face(B_L, 1) == B_L);
    printf("ids %d %d %d %d\n", B_A, B_B, B_X, B_Y);
    /* the maintainer's PC 2 (28/12/2026): a DualSense as player 1, an Xbox controller as player 2 */
    printf("players %d %d %d %d | %d %d\n", pad_icon_device_for(1), INPUT_DEV_XBOX, pad_icon_device_for(2), dev,
           pad_icon_device_for(0) == dev, INPUT_DEV_PLAYSTATION);
    icons = "playstation"; printf("forced %d %d\n", pad_icon_device_for(1), INPUT_DEV_PLAYSTATION); icons = "auto";
    icons = "nintendo"; printf("dev %d", pad_icon_device()); icons = "auto"; dev = INPUT_DEV_KEYBOARD;
    printf(" %d %d\n", pad_icon_device(), INPUT_DEV_NINTENDO);
    return 0;
}
"""

failures = []


def check(cond, what):
    print(("ok   " if cond else "FAIL ") + what)
    if not cond:
        failures.append(what)


def main() -> int:
    cc = os.environ.get("CC", "clang").split()
    work = Path(tempfile.mkdtemp(prefix="mtf-padicons-test-"))
    try:
        (work / "d.c").write_text(DRIVER, encoding="utf-8")
        exe = work / "d"
        subprocess.run([*cc, "-O1", "-Wall", f"-I{RT}", str(work / "d.c"), str(RT / "pad_icons.c"),
                        str(RT / "glyph_draw.c"), "-lm", "-o", str(exe)], check=True)
        out = subprocess.run([str(exe), str(RT / "ui" / "fonts" / "Roboto-Medium.ttf")], capture_output=True, text=True,
                             check=True).stdout.splitlines()
        kv = {}
        for line in out:
            k, _, v = line.partition(" ")
            kv.setdefault(k, []).append(v)
        check(kv["nomatch"] == ["-1"], "another texture is not a prompt picture")
        check(kv["nintendo"] == ["0"], "a Nintendo controller keeps the game's own pictures")
        xb = [list(map(int, v.split())) for v in kv["xbox"]]
        check(all(r[1] == 1 for r in xb) and all(r[1] == "1" for r in [v.split() for v in kv["ps"]]),
              "every picture is redrawn for Xbox and PlayStation controllers")
        check(all(20 < r[2] < 200 and r[4] < 10 for r in xb), "the redrawn picture has a body and clear corners")
        ids = list(map(int, kv["ids"][0].split()))
        face = kv["face"][0].split("|")
        check(list(map(int, face[0].split())) == ids, "by the labels, Switch A is the controller's A")
        check(face[1].split() == ["1", "1", "1", "1"], "by position, Switch A is the east button (Xbox B)")
        pl = kv["players"][0].split("|")
        a = pl[0].split()
        check(a[0] == a[1] and a[2] == a[3], "each player gets their own controller's icons, player 1's last device without one")
        f = kv["forced"][0].split()
        check(f[0] == f[1], "the Button icons setting picks one kind for every player")
        d = kv["dev"][0].split()
        check(d[0] == d[2] and d[1] == d[2], "the Nintendo setting and the keyboard keep the game's pictures")
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print(f"{len(failures)} failed" if failures else "all passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
