"""RecompLauncher support on the host: where the game keeps its files, the setup step's lines and the manifest.

RecompLauncher (recomplauncher.com/sdk-files/guide.md) replaces the program's folder at every update and keeps, backs
up and moves only {data} (RECOMPLAUNCHER_DATA). So:

- runtime/cfg.c's game folder is RECOMPLAUNCHER_DATA when it is set, else the program's folder as before: mtf.ini is read
  and written there, caches go to its cache/ (cfg_harness.c, cfg.c built for Linux with the llvm-mingw clang or $CC);
- tools/prepare/prepare.py --recomplauncher prints "progress <0..1> <text>", "wrong-input game <reason>" for a copy it
  cannot read, "progress 1 Already built" when nothing had to be done, and needs RECOMPLAUNCHER_DATA without --game;
- the installer builds only mtf-game.dll into a game folder that is not the program's, and keeps RecompLauncher's
  variables out of its tools (the capture step's first build would write into {data});
- the manifest tools/make_release.py puts in the zip names only {install} and {data}, the program's version after
  "--port" (the start screen's launcher_setup.cpp reads it), the 1.1.1 build id of profiles/, and settings whose keys
  and values the in-game menu knows, with its defaults.

Nothing of the game. Usage: CC=<clang> python tests/recomplauncher/run.py
"""
import io
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "prepare"))

import make_release  # noqa: E402
import prepare  # noqa: E402
from installer import events, steps  # noqa: E402

failed = []


def check(ok, what):
    print(("ok   " if ok else "FAIL ") + what)
    if not ok:
        failed.append(what)


def build(work: Path) -> Path:
    cc = os.environ.get("CC", "clang")
    exe = work / "cfg_harness"
    subprocess.run([*cc.split(), "-std=gnu17", "-O1", "-Wall", "-Werror", f"-I{ROOT / 'runtime'}",
                    str(HERE / "cfg_harness.c"), str(ROOT / "runtime" / "cfg.c"), "-o", str(exe)], check=True)
    return exe


def harness(exe, program, *args, data=None):
    env = {k: v for k, v in os.environ.items() if not k.startswith(("MTF_", "RECOMPLAUNCHER"))}
    if data is not None:
        env["RECOMPLAUNCHER_DATA"] = str(data)
    p = subprocess.run([str(exe), str(program), *args], env=env, capture_output=True, text=True, timeout=30)
    if p.returncode:
        return {"exit": str(p.returncode), "stderr": p.stderr}
    return dict(line.split("=", 1) for line in p.stdout.splitlines())


def game_folder(exe, work):
    program = work / "Mtf together ñ" / "Mtf-together.exe"
    program.parent.mkdir()
    (program.parent / "mtf.ini").write_text("VOLUME = 40\n", encoding="utf-8")
    data = work / "Mtf together ñ" / "recompdata"

    check(harness(exe, program, "dir") == {"dir": str(program.parent)}, "without RecompLauncher: the program's folder")
    check(harness(exe, program, "get", "MTF_VOLUME") == {"value": "40"}, "without RecompLauncher: its mtf.ini")
    check(harness(exe, program, "cache", "pipeline-cache.bin") ==
          {"ok": "1", "path": str(program.parent / "pipeline-cache.bin")},
          "without RecompLauncher: the pipeline cache where it was")
    check(harness(exe, program, "dir", data="") == {"dir": str(program.parent)}, "an empty RECOMPLAUNCHER_DATA is unset")

    check(harness(exe, program, "dir", data=str(data) + "/") == {"dir": str(data)} and data.is_dir(),
          "RECOMPLAUNCHER_DATA is the game folder, made, without its trailing separator")
    check((data / "profile").is_dir() and (data / "inet").is_dir(),
          "the manifest's saves folders are made at the start (the Developer tab's \"isn't there yet\")")
    check(not (program.parent / "inet").exists(), "without RecompLauncher no inet/ is made at the start")
    check(harness(exe, program, "get", "MTF_VOLUME", data=data) == {"value": ""},
          "under RecompLauncher the program's mtf.ini is not read")
    (data / "mtf.ini").write_text("VOLUME = 70\n", encoding="utf-8")
    check(harness(exe, program, "get", "MTF_VOLUME", data=data) == {"value": "70"}, "{data}/mtf.ini is read")
    check(harness(exe, program, "save", "MTF_HDR", "1", data=data) == {"saved": "1"}, "the menu saves")
    saved = (data / "mtf.ini").read_text(encoding="utf-8")
    check("HDR = 1" in saved and "VOLUME = 70" in saved, "into {data}/mtf.ini")
    check((program.parent / "mtf.ini").read_text(encoding="utf-8") == "VOLUME = 40\n",
          "the program's mtf.ini is left as it was")
    got = harness(exe, program, "cache", "pipeline-cache.bin", data=data)
    check(got == {"ok": "1", "path": str(data / "cache" / "pipeline-cache.bin")} and (data / "cache").is_dir(),
          "caches go to {data}/cache, which RecompLauncher's backups leave out")


def reporter_lines(events):
    out = io.StringIO()
    rep = prepare.RecompLauncherReporter(out, None)
    for kind, fields in events:
        rep.emit(kind, **fields)
    return out.getvalue().splitlines()


def setup_lines():
    lines = reporter_lines([
        ("plan", {"run": ["check", "extract", "build", "finish"], "skip": {}}),
        ("step", {"step": "check", "state": "started"}),
        ("step", {"step": "extract", "state": "started"}),
        ("progress", {"step": "extract", "phase": "extract", "done": 5, "total": 10, "unit": "bytes"}),
        ("step", {"step": "build", "state": "started"}),
        ("end", {"result": "ok", "seconds": 1}),
    ])
    values = [float(ln.split()[1]) for ln in lines if ln.startswith("progress ")]
    check(all(ln.startswith("progress ") for ln in lines) and values == sorted(values) and values[-1] == 1.0
          and all(0 <= v <= 1 for v in values), "a setup's lines are progress <0..1> <text>, rising to 1")
    check(lines[2] == "progress 0.3750 Extracting", f"the step's own progress inside its share ({lines[2]})")
    check(lines[-1] == "progress 1 Ready to play", "a setup that built says so")

    lines = reporter_lines([("plan", {"run": ["check", "finish"], "skip": {}}),
                            ("step", {"step": "check", "state": "started"}),
                            ("step", {"step": "finish", "state": "started"}),
                            ("end", {"result": "ok", "seconds": 1})])
    check(lines[-1] == "progress 1 Already built", "nothing to build: progress 1 Already built")

    lines = reporter_lines([("plan", {"run": ["check"], "skip": {}}),
                            ("error", {"id": "check.content_bad", "params": {"path": "D:/x", "update": "1.1.1"}}),
                            ("end", {"result": "failed", "seconds": 1})])
    check(lines[-1].startswith("wrong-input game D:/x is not a folder with the game's files"),
          "a folder without the game: wrong-input game <reason>")
    lines = reporter_lines([("error", {"id": "tool.failed", "params": {"tool": "nup_audit", "code": 1, "log": "l",
                                                                       "tail": "Traceback\nthe NUP does not hold the expected title"}}),
                            ("end", {"result": "failed", "seconds": 1})])
    check(lines[-1] == "wrong-input game the NUP does not hold the expected title",
          "a .nup the audit refuses: wrong-input game with its last line")
    lines = reporter_lines([("error", {"id": "check.no_vulkan", "params": {}}),
                            ("end", {"result": "failed", "seconds": 1})])
    check(lines == ["No Vulkan driver was found. The game needs a graphics card with Vulkan 1.3 and its current driver."],
          "any other failure: its reason last, in words")

    env = {k: v for k, v in os.environ.items() if not k.startswith("RECOMPLAUNCHER")}
    p = subprocess.run([sys.executable, "-I", str(ROOT / "tools" / "prepare" / "prepare.py"), "--recomplauncher"],
                       env=env, capture_output=True, text=True, timeout=60)
    check(p.returncode == 2 and "RECOMPLAUNCHER_DATA" in p.stderr, "--recomplauncher without --game needs RECOMPLAUNCHER_DATA")


def installer_side(work):
    program, data = work / "install", work / "install" / "recompdata"
    data.mkdir(parents=True)

    class Ctx:
        def __init__(self, runtime, dest):
            self.options = type("O", (), {"runtime": runtime})()
            self.dest = dest
    real = steps.IS_WIN
    try:
        steps.IS_WIN = True
        check(steps.separate_game_folder(Ctx(program, data)), "{data} is a game folder apart from the program's")
        check(not steps.separate_game_folder(Ctx(program, program)), "the start screen's own setup: the same folder")
        check(not steps.separate_game_folder(Ctx(None, data)), "the installer's window: no program folder given")
    finally:
        steps.IS_WIN = real
    old = dict(os.environ)
    try:
        os.environ.update(RECOMPLAUNCHER="1", RECOMPLAUNCHER_DATA=str(data))
        lay = type("L", (), {"llvm": work, "ninja": work / "ninja", "deps": work, "dev": True})()
        env = steps.tool_env(type("C", (), {"layout": lay, "temp": work, "dest": data})())
        check(not any(k.startswith("RECOMPLAUNCHER") for k in env), "the setup's tools get no RecompLauncher variable")
    finally:
        os.environ.clear()
        os.environ.update(old)


def manifest(exe, work):
    text = make_release.launcher_manifest()
    m = json.loads(text)
    version = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
    args = m["prepare"]["args"]
    check(args[-2:] == ["--port", version], "the setup's arguments end with --port and the program's version")
    check(m["start"]["program"] == [events.GAME_EXE] and m["start"].get("opens") == "game" and "--play" in m["start"]["args"],
          "Play starts the program straight into the game")
    check(m["prepare"]["program"] == ["setup/python/python.exe"] and "{install}/setup/src/tools/prepare/prepare.py" in args
          and (ROOT / "tools" / "prepare" / "prepare.py").is_file(), "the setup step is the release's prepare.py")
    check("--source={input:game}" in args, "the copy is one argument, left out when RecompLauncher rebuilds from game/")
    check(f"{{data}}/{prepare.READY}" in m["prepare"]["done"] and f"{{data}}/{steps.GAME_DLL}" in m["prepare"]["done"],
          "done lists the ready mark and the game's DLL in {data}")
    paths = [*m["prepare"]["done"], *m["saves"], *(f["path"] for e in m["config"] for f in e["file"]),
             *(f["path"] for v in m["folders"].values() for f in v)]
    check(all(p.startswith(("{data}/", "{install}/")) and ".." not in p for p in paths),
          "every path is under {install} or {data}")
    check(m["saves"] == ["{data}/profile", "{data}/inet"], "saves: the profile and internet play's key")
    profile = json.loads((ROOT / "profiles" / "0400D4201C6EA000" / "profile.json").read_text(encoding="utf-8"))
    build_id = m["inputs"][0]["check"]["nup_build_id"]
    check(profile["modules"]["main"]["build_id"].startswith(build_id) and len(build_id) >= 8,
          "the copy is checked by the build id of 1.1.1's main")
    dlss = [o for o in m["prepare"]["options"] if o["id"] == "dlss"]
    check(dlss and dlss[0]["args"] == ["--accept-nvidia-license"] and "license" in dlss[0],
          "NVIDIA DLSS is a ticked license, off until the player ticks it")
    program = work / "manifest" / "Mtf-together.exe"
    program.parent.mkdir()
    for s in m["settings"]:
        for key, default in s["defaults"].items():
            meta = harness(exe, program, "meta", key)
            values = meta.get("values", "").split("|")
            choices = [c["set"][key] for c in s["choices"]]
            check(meta.get("known") == "1" and all(c in values for c in choices),
                  f"setting {s['id']}: {key} and its choices are the menu's ({meta.get('values')})")
            check(default == meta.get("default"), f"setting {s['id']}: the game's own default ({meta.get('default')})")


def main() -> int:
    work = Path(tempfile.mkdtemp(prefix="mtf-recomplauncher-test-"))
    try:
        exe = build(work)
        game_folder(exe, work)
        setup_lines()
        installer_side(work)
        manifest(exe, work)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print(f"{len(failed)} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
