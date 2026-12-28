"""The players of one install (runtime/players.c, from Orbitals Together), on the host.

The start screen's Profiles page (ui/launcher/launcher_players.cpp, shared) lists, makes, renames and removes players
through players.c, and the game plays the one mtf.ini's PLAYER names (main.c player_active_dir): its account, its
nickname and its save are in its folder. Checked here: the first player is the profile folder itself (a save made
before profiles stays the first player's), the others are profile/players/<n>/, a name is cut to what the console
takes, a removed player's folder is moved to players/deleted/ and never deleted, and a PLAYER whose folder is gone plays
the first player. Nothing of the game. Usage: CC=<clang> python tests/players/run.py
"""
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
failed = []


def check(ok, what):
    print(("ok   " if ok else "FAIL ") + what)
    if not ok:
        failed.append(what)


def build(work: Path) -> Path:
    cc = os.environ.get("CC", "clang")
    exe = work / "harness"
    subprocess.run([*cc.split(), "-std=gnu17", "-O1", "-Wall", "-Werror", f"-I{ROOT / 'runtime'}",
                    str(HERE / "harness.c"), str(ROOT / "runtime" / "players.c"), "-o", str(exe)], check=True)
    return exe


def run(exe, base, *args, player=None):
    env = {k: v for k, v in os.environ.items() if not k.startswith("MTF_")}
    if player is not None:
        env["MTF_PLAYER"] = player
    p = subprocess.run([str(exe), str(base), *args], env=env, capture_output=True, text=True, timeout=30)
    if p.returncode:
        return {"exit": str(p.returncode), "stderr": p.stderr}
    return dict(line.split("=", 1) for line in p.stdout.splitlines())


def main() -> int:
    work = Path(tempfile.mkdtemp(prefix="mtf-players-test-"))
    try:
        exe = build(work)
        base = work / "recompdata ñ" / "profile"
        base.mkdir(parents=True)
        (base / "account.uid").write_bytes(b"\x01" * 16)   # a player from before profiles: its account stays

        check(run(exe, base, "list") == {"n": "1", "id0": "", "name0": "Player"},
              "before any profile: one player, the profile folder itself, named Player")
        check(run(exe, base, "active") == {"dir": str(base)}, "it plays the profile folder, where its save already is")

        got = run(exe, base, "create", "Denis")
        check(got == {"ok": "1", "id": "2"} and (base / "players" / "2" / "nickname.txt").read_text() == "Denis",
              "a new profile: players/2 with its name")
        check(run(exe, base, "create", "Une   très longue   ") == {"ok": "1", "id": "3"}
              and (base / "players" / "3" / "nickname.txt").read_text(encoding="utf-8") == "Une   très",
              "a name is cut to the console's 10 characters, spaces trimmed")
        check(run(exe, base, "create", "   ") == {"ok": "0", "id": ""}, "an empty name makes no profile")
        check(run(exe, base, "clean", "a\tb\x01c") == {"name": "abc"}, "control characters are dropped")
        check(run(exe, base, "rename", "", "Maison") == {"ok": "1"}
              and (base / "nickname.txt").read_text() == "Maison", "the first player can be named")
        listed = run(exe, base, "list")
        check(listed.get("n") == "3" and [listed[f"name{i}"] for i in range(3)] == ["Maison", "Denis", "Une   très"],
              "the list: the first player, then by number")

        check(run(exe, base, "active", player="2") == {"dir": str(base / "players" / "2")},
              "PLAYER = 2 plays players/2: its account and save")
        check(run(exe, base, "active", player="9") == {"dir": str(base)}, "a PLAYER without a folder plays the first")
        check(run(exe, base, "active", player="../x") == {"dir": str(base)}, "a PLAYER that is not a number is ignored")

        (base / "players" / "2" / "save").mkdir()
        (base / "players" / "2" / "save" / "data.bin").write_bytes(b"progress")
        check(run(exe, base, "remove", "2") == {"ok": "1"} and not (base / "players" / "2").exists(),
              "a removed profile leaves the list")
        kept = list((base / "players" / "deleted").glob("2-*/save/data.bin"))
        check(len(kept) == 1 and kept[0].read_bytes() == b"progress", "its save is kept in players/deleted/")
        check(run(exe, base, "remove", "") == {"ok": "0"} and (base / "account.uid").is_file(),
              "the first player cannot be removed")
        check(run(exe, base, "list").get("n") == "2", "deleted/ is not a player")
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print(f"{len(failed)} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
