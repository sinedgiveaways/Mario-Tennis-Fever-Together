"""The browser stream's parts that run without Windows (runtime/stream/), and what its code must never do.

- stream_rate.c (also the GameShare browser's source): the rate goes down when a browser's round trip grows well past its resting value or frames are dropped,
  back up after calm seconds, between a third of the chosen rate and the chosen rate; the capture cadence takes 30 or
  60 frames a second from the game's presents however they jitter.
- stream_scale.c: a browser that fell behind steps down to 30 a second, then one resolution at a time; the scaled
  picture keeps its colours.
- h264_annexb.c: the WebCodecs codec string from the SPS, and the picture as NV12 (limited range) for the GPU encoder.
- log_redact.c: a notice's link (menu_notice logs each notice) reaches the log as "<link>".
- stream_win.c: the link (the room's secret: whoever has it takes a free player) is never logged, a gamepad refused for
  want of a free player is told once, and the page sends no keyboard (the maintainer, 27/12/2026: the keyboard plays no
  one). steam_rpt.c: Steam's guest link is never logged either. ov_net.c: choosing GameShare starts the stream and
  gives its link in a GameShare notice (from the game's mode word, at the choice in the main menu), the host's screen goes on while the game waits for a friend, the connection
  event is signalled at once when a friend is there, motion controls cancel the session, and leaving GameShare stops
  the stream it started. patches.txt: Jeu en ligne opens Jeu en local.

The expected values are MKW Together's tests (tests/runtime/stream/, 6d11f17), where this code comes from.
Usage: python tests/stream/run.py   (CC: a C compiler, default "clang")
"""

import os
import random
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
STREAM = ROOT / "runtime" / "stream"

RATE = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stream/stream_rate.h"
int main(int argc, char **argv) {
    if (!strcmp(argv[1], "rest")) { printf("%d\n", stream_rtt_rest(atoi(argv[2]), atoi(argv[3]))); return 0; }
    if (!strcmp(argv[1], "late")) { printf("%d\n", stream_rtt_late(atoi(argv[2]), atoi(argv[3]))); return 0; }
    if (!strcmp(argv[1], "calm")) { printf("%d\n", stream_rtt_calm(atoi(argv[2]), atoi(argv[3]))); return 0; }
    if (!strcmp(argv[1], "cadence")) {   /* cadence FPS FILE: a frame time in microseconds per line, how many taken */
        uint64_t due = 0;
        int taken = 0, fps = atoi(argv[2]);
        FILE *f = fopen(argv[3], "r");
        char line[64];
        while (f && fgets(line, sizeof line, f)) taken += stream_cadence_take(&due, (uint64_t)strtoll(line, NULL, 10) * 1000, fps);
        if (f) fclose(f);
        printf("%d\n", taken);
        return 0;
    }
    if (!strcmp(argv[1], "source")) {   /* source SLOT NOW_MS AT0_MS AT1_MS AT2_MS (0: never) */
        uint64_t at[STREAM_GUESTS];
        for (int g = 0; g < STREAM_GUESTS; g++) at[g] = (uint64_t)strtoll(argv[4 + g], NULL, 10) * 1000000;
        printf("%d\n", stream_source_pick(atoi(argv[2]), at, (uint64_t)strtoll(argv[3], NULL, 10) * 1000000));
        return 0;
    }
    if (!strcmp(argv[1], "per")) { printf("%d\n", (int)(stream_per_browser(atoi(argv[2]), atoi(argv[3])) + 0.5)); return 0; }
    /* steps CUR TARGET then per second "drops,late,calm": the rate after each */
    StreamRate st = {0};
    int cur = atoi(argv[2]), target = atoi(argv[3]);
    for (int i = 4; i < argc; i++) {
        char *e;
        int d = (int)strtol(argv[i], &e, 10), l = (int)strtol(e + 1, &e, 10), c = (int)strtol(e + 1, &e, 10);
        cur = stream_rate_next(&st, cur, target, d, l, c);
        printf("%d ", cur);
    }
    printf("\n");
    return 0;
}
"""

SCALE = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stream/stream_scale.h"
int main(int argc, char **argv) {
    if (!strcmp(argv[1], "level")) {   /* level W H KBPS FPS LEVEL */
        StreamQuality q = {atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), atoi(argv[5])};
        StreamQuality o = stream_level(q, atoi(argv[6]));
        printf("%d %d %d %d\n", o.w, o.h, o.kbps, o.fps);
        return 0;
    }
    /* scale: a 1920x1080 picture, its left half red and right half blue (BGRA), its top row white, to 1280x720 */
    int sw = 1920, sh = 1080, dw = 1280, dh = 720;
    unsigned char *src = malloc((size_t)sw * sh * 4), *dst = malloc((size_t)dw * dh * 4);
    for (int y = 0; y < sh; y++)
        for (int x = 0; x < sw; x++) {
            unsigned char *p = src + ((size_t)y * sw + x) * 4;
            if (y == 0) p[0] = p[1] = p[2] = 255;
            else if (x < sw / 2) p[0] = 0, p[1] = 0, p[2] = 255;
            else p[0] = 255, p[1] = 0, p[2] = 0;
            p[3] = 255;
        }
    stream_scale(src, sw * 4, sw, sh, dst, dw, dh);
    const unsigned char *a = dst + ((size_t)400 * dw + 100) * 4, *b = dst + ((size_t)400 * dw + 1200) * 4;
    const unsigned char *m = dst + ((size_t)400 * dw + 639) * 4, *n = dst + ((size_t)400 * dw + 640) * 4;
    printf("%d %d %d %d | %d %d %d %d | %d %d | %d\n", a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3], m[2], n[2], dst[3]);
    return 0;
}
"""

ANNEXB = r"""
#include <stdio.h>
#include <string.h>
#include "stream/h264_annexb.h"
int main(void) {
    /* an access delimiter, then an SPS: profile 0x42 (baseline), constraints 0xE0, level 0x1F */
    const unsigned char au[] = {0, 0, 0, 1, 0x09, 0xF0, 0, 0, 1, 0x67, 0x42, 0xE0, 0x1F, 0xAB};
    const unsigned char slice[] = {0, 0, 1, 0x65, 0x88, 0x84, 0x00, 0x33};
    char c[16] = "";
    printf("%d %s\n", h264_codec_string(au, sizeof au, c), c);
    printf("%d %d\n", h264_has_sps(au, sizeof au), h264_has_sps(slice, sizeof slice));
    printf("%d\n", h264_codec_string(slice, sizeof slice, c));
    /* 4x2 BGRA: white, black, red, blue on both rows */
    unsigned char px[2][16];
    const unsigned char row[16] = {255, 255, 255, 255, 0, 0, 0, 255, 0, 0, 255, 255, 255, 0, 0, 255};
    memcpy(px[0], row, 16), memcpy(px[1], row, 16);
    unsigned char nv12[12];
    h264_nv12(&px[0][0], 16, 4, 2, 0, nv12);
    for (int i = 0; i < 12; i++) printf("%d ", nv12[i]);
    printf("\n");
    /* the same as RGBA: red and blue swap places */
    const unsigned char rgba[16] = {255, 0, 0, 255, 255, 0, 0, 255, 255, 0, 0, 255, 255, 0, 0, 255};
    memcpy(px[0], rgba, 16), memcpy(px[1], rgba, 16);
    h264_nv12(&px[0][0], 16, 4, 2, 1, nv12);
    for (int i = 0; i < 12; i++) printf("%d ", nv12[i]);
    printf("\n");
    return 0;
}
"""

REDACT = r"""
#include <stdio.h>
#include "log_redact.h"
int main(int argc, char **argv) {
    char out[256];
    printf("%s\n", log_redact_links(argv[1], out, sizeof out));
    char small[10];
    printf("%s\n", log_redact_links("abc https://x.trycloudflare.com", small, sizeof small));
    return 0;
}
"""

failures: list[str] = []


def check(cond: bool, what: str) -> None:
    print(("ok   " if cond else "FAIL ") + what)
    if not cond:
        failures.append(what)


def build(work: Path, name: str, driver: str, source: str, base: Path = STREAM) -> Path:
    cc = os.environ.get("CC", "clang").split()
    (work / f"{name}.c").write_text(driver, encoding="utf-8")
    exe = work / name
    cmd = [*cc, "-O1", "-Wall", "-Werror", f"-I{ROOT / 'runtime'}", str(work / f"{name}.c"), str(base / source),
           "-o", str(exe)]
    subprocess.run(cmd, check=True)
    return exe


def run(exe: Path, *args: object) -> str:
    return subprocess.run([str(exe), *map(str, args)], capture_output=True, text=True, check=True).stdout.strip()


def ints(exe: Path, *args: object) -> list[int]:
    return [int(x) for x in run(exe, *args).split()]


def presents(rate: float, secs: int, jitter_us: int, seed: int = 1) -> list[int]:
    rnd, step = random.Random(seed), 1e6 / rate
    return [int(1_000_000 + i * step + rnd.uniform(-jitter_us, jitter_us)) for i in range(int(secs * rate))]


def test_rate(exe: Path, work: Path) -> None:
    check(ints(exe, "rest", 0, 60) == [60] and ints(exe, "rest", 60, 40) == [40] and ints(exe, "rest", 60, 380) == [70],
          "rate: the resting round trip is the lowest and drifts up slowly")
    check(ints(exe, "late", 60, 199) == [0] and ints(exe, "late", 60, 201) == [1] and ints(exe, "late", 300, 401) == [1]
          and ints(exe, "calm", 60, 99) == [1] and ints(exe, "calm", 60, 120) == [0], "rate: late and calm")
    check(ints(exe, "steps", 4500, 4500, *["0,1,0"] * 6) == [3375, 2531, 1898, 1500, 1500, 1500],
          "rate: a late browser brings the rate down to a third at least")
    check(ints(exe, "steps", 4500, 4500, "1,0,1", "2,0,1") == [4500, 3375], "rate: two drops bring it down, one does not")
    up = ints(exe, "steps", 3000, 4500, *["0,0,1"] * 15)
    check(up[:4] == [3000] * 4 and up[4] == 3350 and up[9] == 3735 and up[14] == 4158
          and ints(exe, "steps", 4400, 4500, *["0,0,1"] * 5)[-1] == 4500,
          "rate: back up after five calm seconds, never past the target")
    check(ints(exe, "per", 500, 10000) == [50] and ints(exe, "per", 1100, 20000) == [55] and ints(exe, "per", 300, 0) == [0],
          "rate: frames a second are a browser's average")

    def cadence(fps: int, times: list[int]) -> int:
        f = work / "times.txt"
        f.write_text("".join(f"{t}\n" for t in times), encoding="ascii")
        return ints(exe, "cadence", fps, f)[0]

    times = presents(60, 10, 4000)
    check(297 <= cadence(30, times) <= 301 and 597 <= cadence(60, times) <= 600,
          "cadence: a game at 60 with 4 ms of jitter gives 30 and 60")
    check(cadence(30, presents(25, 10, 3000)) == 250, "cadence: a game at 25 gives every frame at 30")
    # GameShare: the browser in slot n sees guest n's own picture while it keeps coming, the host's otherwise
    check(ints(exe, "source", 0, 5000, 4990, 0, 0) == [1] and ints(exe, "source", 2, 5000, 0, 0, 4500) == [3],
          "source: a browser sees its guest's picture while one came in the last second")
    check(ints(exe, "source", 1, 5000, 4990, 0, 0) == [0] and ints(exe, "source", 0, 5000, 3900, 0, 0) == [0]
          and ints(exe, "source", 0, 5000, 0, 0, 0) == [0] and ints(exe, "source", 3, 5000, 4990, 4990, 4990) == [0],
          "source: the host's picture without its guest's, after a second without one, or past the guests")
    pause = presents(60, 5, 1000) + [t + 7_000_000 for t in presents(60, 5, 1000)]
    check(296 <= cadence(30, pause) <= 302, "cadence: no burst after a pause")


def test_scale(exe: Path) -> None:
    red, blue, edge, alpha = run(exe, "scale").split(" | ")
    left, right = map(int, edge.split())
    check(red == "0 0 255 255" and blue == "255 0 0 255" and left > 200 and right < 60 and alpha == "255",
          "scale: flat areas keep their colour and the edge stays sharp")
    top = (1920, 1080, 12000, 60)
    check([run(exe, "level", *top, k) for k in (0, 1, 2, 3, 4, 9)] ==
          ["1920 1080 12000 60", "1920 1080 12000 30", "1600 900 8333 30", "1280 720 5333 30", "854 480 2372 30",
           "854 480 2372 30"], "scale: levels go to 30, then down one resolution at a time, not below 480 lines")
    check(run(exe, "level", 1280, 720, 2000, 30, 1) == "854 480 1000 30"
          and run(exe, "level", 854, 480, 2000, 30, 1) == "854 480 2000 30",
          "scale: a 30 stream steps down resolution first and keeps 1000 kb/s")


def test_annexb(exe: Path) -> None:
    lines = run(exe).splitlines()
    check(lines[0] == "1 avc1.42E01F" and lines[1] == "1 0" and lines[2] == "0", "h264: the codec string from the SPS")
    y = [int(v) for v in lines[3].split()]
    check(y[:8] == [235, 16, 82, 41] * 2 and y[8:] == [128, 128, 165, 175], "h264: NV12 in limited range")
    y = [int(v) for v in lines[4].split()]
    check(y[:8] == [82] * 8 and y[8:] == [90, 240, 90, 240], "h264: RGBA swaps red and blue")


def test_redact(exe: Path) -> None:
    # the maintainer's log of 27/12/2026 had the link through the notice that shows it (menu_notice logs each notice)
    notice = ("Partie en ligne : lien copié, envoyez-le à vos amis (3 au maximum) : https://chassis-loved-one-sega"
              ".trycloudflare.com. Quand ils ont rejoint, choisissez à nouveau le mode.")
    out, small = run(exe, notice).splitlines()
    check("trycloudflare" not in out and ": <link>. Quand ils ont rejoint" in out, "notice log: the link is replaced")
    check(run(exe, "no link (http) here").splitlines()[0] == "no link (http) here", "notice log: other text is kept")
    check(small == "abc <link", "notice log: a short buffer keeps no part of the link")
    src = (ROOT / "runtime" / "ui" / "menu.cpp").read_text(encoding="utf-8")
    check('rt_log("notice: %s", log_redact_links(' in src and 'rt_log("notice: %s", text)' not in src,
          "notice log: menu_notice logs through log_redact_links")


def log_calls(path: Path) -> list[str]:
    return re.findall(r"rt_log\((.*?)\);", path.read_text(encoding="utf-8"), re.S)


def test_code() -> None:
    win = STREAM / "stream_win.c"
    calls = log_calls(win)
    check(any("link ready" in c for c in calls)
          and not [c for c in calls if re.search(r",\s*(link|g_link|pending|lc->link)\b", c)],
          "stream: the link is not logged")
    steam = log_calls(ROOT / "runtime" / "steam_rpt.c")
    check(any("guest link ready" in c for c in steam) and not [c for c in steam if "link_url" in c],
          "steam: the guest link is not logged")
    src = win.read_text(encoding="utf-8")
    i = src.index("if (!c->pad_told[pad]) {")
    block = src[i : src.index("}", i)]
    check("c->pad_told[pad] = 1;" in block and src.count("notice_text(UI_NOTICE_STREAM_FULL, NULL, 6)") == 1,
          "stream: a gamepad refused for want of a free player is told once")
    # GameShare starts the stream by itself (the maintainer, 28/12/2026) and gives the link in its own notice, which
    # ov_net.c and stream_win.c format with the link: one %s in every language, nothing else
    net = (ROOT / "runtime" / "ov_net.c").read_text(encoding="utf-8")
    disp = net[net.index("static void stpl_displays(Cpu *c) {") :]
    disp = disp[: disp.index("\n}\n")]
    texts = re.findall(r"\[UI_NOTICE_GAMESHARE_LINK\] = (\"(?:[^\"\\]|\\.)*\")",
                       (ROOT / "runtime" / "ui_text.c").read_text(encoding="utf-8"))
    check("stpl_stream_on();" in disp and "webplay_start_as(UI_NOTICE_GAMESHARE_LINK)" in net and len(texts) >= 2
          and all(t.count("%") == 1 and "%s" in t for t in texts),
          "gameshare: choosing it starts the browser stream, its link notice has one %s")
    # test-6ad0edd: the wait for a friend held the game 9 s without a frame, so its notices never showed
    wait = net[net.index("static void stpl_open_session(Cpu *c) {") :]
    wait = wait[: wait.index("\n}\n")]
    check("nvn_present_again();" in wait[wait.index("for (uint64_t next") :],
          "gameshare: the host's screen and its notices go on during the wait for a friend")

    def body(name: str) -> str:
        i = net.find(f"static void {name}(")
        b = net[i if i >= 0 else net.index(f"\nvoid {name}(") :]
        return b[: b.index("\n}\n")]

    # the game tries the event once, right after the session opened: not signalled, it left GameShare (28/12/2026)
    check("kern_signal_system_event(stpl_event)" in body("stpl_conn_event"),
          "gameshare: the connection event is signalled when a guest is already there")
    # the browser stream starts when GameShare is chosen in the main menu: the game's mode word is 9 (test-90d4c4c)
    obj = (ROOT / "runtime" / "nvn_api_obj.c").read_text(encoding="utf-8")
    check("#define STPL_MODE_OFF 0x190edb8u" in net and "#define STPL_MODE_GAMESHARE 9u" in net
          and "stpl_stream_on();" in body("stpl_frame") and "stpl_frame();" in obj,
          "gameshare: the stream starts when the game's mode turns to GameShare")
    # Jeu en ligne opens Jeu en local (the maintainer, 28/12/2026): the patch set online_local is index 2 (the third
    # "set" line), calls ov_online_as_local at the menu's dispatch, and the runtime switches that index
    pt = (ROOT / "profiles" / "0400D4201C6EA000" / "patches.txt").read_text(encoding="utf-8")
    sets = [l.split()[1] for l in pt.splitlines() if l.startswith("set ")]
    check(sets.index("online_local") == 2 and "host online_local nro c1b4dc b940e333 ov_online_as_local" in pt
          and "#define PATCH_ONLINE_LOCAL 2" in net and "c->x[19] = tile;" in body("ov_online_as_local")
          and "online_patch_sync();" in body("stpl_frame"),
          "online: Jeu en ligne's tile opens Jeu en local")
    # motion controls are off in GameShare (the maintainer, 28/12/2026): feature 1 cancels the session
    check("stpl_features);" in net and "stpl_motion, (f & 1) != 0" in body("stpl_features")
          and "ret_x(c, STPL_CANCELED)" in body("stpl_open_session").split("uint64_t t0")[0],
          "gameshare: motion controls cancel the session")
    # one gamepad per browser in GameShare (the maintainer, 28/12/2026: option 1), up to three outside it
    gs = src[src.index("if (input_gameshare_on()) {", src.index("static void apply_input(")) :]
    gs = gs[: gs.index("int p = c->pad_player[pad];")]
    check("input_remote_detach(had);" in gs and "return;" in gs and "input_remote_attach" not in gs,
          "gameshare: a browser's second gamepad plays no one")
    # leaving GameShare stops the stream GameShare started (the maintainer, 28/12/2026), not one started from F1
    check("stpl_stop_at_ns" in body("stpl_frame") and "stpl_stop_at_ns" not in body("stpl_fini")
          and "webplay_stop();" in body("stpl_watch")
          and "stpl_own_stream, 1" in body("stpl_stream_on") and "stpl_stop_at_ns, 0" in body("stpl_stream_on"),
          "gameshare: leaving it stops the browser stream it started")
    page = src[src.index("static const char k_page[]") : src.index("// ---- the browser's connection")]
    check("keys." not in page and "'keyup'" not in page and "keyboard" not in page.lower(),
          "stream: the page sends no keyboard")


def main() -> int:
    work = Path(tempfile.mkdtemp(prefix="mtf-stream-test-"))
    try:
        test_rate(build(work, "rate", RATE, "stream_rate.c"), work)
        test_scale(build(work, "scale", SCALE, "stream_scale.c"))
        test_annexb(build(work, "annexb", ANNEXB, "h264_annexb.c"))
        test_redact(build(work, "redact", REDACT, "log_redact.c", ROOT / "runtime"))
        test_code()
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print(f"{len(failures)} failed" if failures else "all passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
