"""Internet play's helper (internet/lan_peer.cjs) end to end on this PC: a host makes its game public, a player of the
same game finds it in the list and joins with no code copied, through a small Nostr relay on loopback (no network).
A player of another version sees nothing; a game turned off or stopped leaves the list; a host with a password refuses
no password and a wrong one and takes the right one, which the helper never prints; a game with its places taken is
full; the host knows each player by its own key and can kick, block and unblock it; each side gets the other's round
trip. Jeu en local takes 4 PCs: the list says 4 places. The checks are MKW Together's tests/internet/
test_lan_peer_public.py (sinedgiveaways/mkw-remote-together @ 6d11f17b, the maintainer's, MIT), whose driver is
driver_public.cjs.

Needs Node.js with node-datachannel 0.33.7 and @noble/curves 1.9.7 (MTF_TEST_NODE_PATH: their node_modules folder).
Without them it says so and stops with 0, unless MTF_TEST_NODE_PATH is set (the CI's Checks), where that is a failure.
Usage: python tests/internet/run.py
"""
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def main() -> int:
    node = shutil.which("node")
    env = {**os.environ}
    wanted = os.environ.get("MTF_TEST_NODE_PATH")
    if wanted:
        env["NODE_PATH"] = wanted
    probe = node and subprocess.run([node, "-e", "require('node-datachannel'); require('@noble/curves/secp256k1')"],
                                    env=env, capture_output=True, check=False).returncode == 0
    if not probe:
        print("no Node.js with node-datachannel and @noble/curves: not run")
        return 1 if wanted else 0
    done = subprocess.run([node, str(HERE / "driver_public.cjs"), str(ROOT)], env=env, capture_output=True, text=True,
                          timeout=180, check=False)
    if done.returncode:
        print(done.stderr[-3000:])
        print("some failed")
        return 1
    out = json.loads(done.stdout.strip().splitlines()[-1])
    checks = {
        "a player sees the public game and joins with no code copied":
            out["friends"] == "0" and out["asked"] == "10.77.0.2" and out["places"] == "4" and
            out["host_name"] == "Hôte" and out["player_name"] == "Joueur 1" and out["connected"] and out["no_copy"],
        "kick, block and unblock by the player's own key":
            len(out["peer_id"]) == 64 and out["kicked_out"] and out["back_after_kick"] and out["blocked"] and
            out["refused"] == "that-host-refused-you" and out["back_after_unblock"] and out["forged"] == "ignored",
        "another version sees nothing, a game turned off leaves": out["other"] == 0 and out["after_off"] == 0,
        "a stopped game leaves the list, a silent one is dropped":
            out["after_quit"] == 0 and out["quit_ms"] < 2500 and out["no_answer"] == "no-answer-from-that-game" and
            out["forgot"],
        "a game with its places taken is full": out["small"] == "2" and out["full"] == "that-game-is-full",
        "a password, never printed, and the round trips":
            out["unlocked"] == "0" and out["pass_on"] == "on" and out["pass_said"] == 1 and
            out["no_pass"] == "wrong-password" and out["bad_pass"] == "wrong-password" and out["good_pass"] == "joined" and
            out["pass_secret"] and 0 <= out["ping"] < 1000 and 0 <= out["host_ping"] < 1000,
    }
    # the menu keeps the host's password while it is typed (28/12/2026: it was wiped at every frame, so every public
    # game went out without one): the buffer is cleared only where a session ends
    menu = (ROOT / "runtime" / "ui" / "menu.cpp").read_text(encoding="utf-8")
    sec = menu[menu.index("static void inet_section(float scale) {") :]
    sec = sec[: sec.index("InputTextWithHint(\"##inet_host_pass\"")]
    wipes = [l.strip() for l in sec.splitlines() if "memset(g_inet_host_pass" in l]
    checks["the host's password stays while it is typed"] = bool(wipes) and all(w.startswith("if (was_hosting && !") for w in wipes)
    for name, ok in checks.items():
        print(("ok " if ok else "FAIL ") + name)
    bad = not all(checks.values())
    if bad:
        print(json.dumps(out))
    print("some failed" if bad else "all passed")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
