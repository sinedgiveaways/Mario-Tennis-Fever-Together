"""Steam Remote Play Together's runtime side (runtime/steam_rpt.c) against a mock of Steam, on the host.

steam_rpt.c and ui_text.c are built with tests/steam/harness.c, which stands in for steam_api64.dll (Steam's flat API,
steam_flat.h) and for the runtime functions they call. Each case runs in its own process and folder: starting Steam's
API happens once per process, and Automatic keeps the App ID in the program's cache/ folder. Nothing of the game.

Usage: python tests/steam/run.py   (CC: a clang with __builtin_elementwise_sqrt, clang 17 or newer; default "clang")
"""

import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent

# menu.h names six Vulkan types (the overlay's target); steam_rpt.c needs only menu_notice from it
VULKAN_STUB = """typedef struct VkInstance_T *VkInstance;
typedef struct VkPhysicalDevice_T *VkPhysicalDevice;
typedef struct VkDevice_T *VkDevice;
typedef struct VkQueue_T *VkQueue;
typedef struct VkCommandBuffer_T *VkCommandBuffer;
typedef int VkFormat;
"""

# case: the environment it starts with (the settings come from it as from MTF_* variables)
CASES = {
    "off": {},
    "missing": {"MTF_STEAM_APPID": "1118310"},
    "old": {"MTF_STEAM_APPID": "1118310"},
    "noclient": {"MTF_STEAM_APPID": "1118310"},
    "notnumber": {"MTF_STEAM_APPID": "abc"},
    "autonone": {"MTF_STEAM_APPID": "auto"},
    "session": {"MTF_STEAM_APPID": "1118310"},
    "auto": {"MTF_STEAM_APPID": "auto", "SteamAppId": "985890"},
}


def build(work: Path) -> Path:
    cc = os.environ.get("CC", "clang")
    (work / "vulkan").mkdir()
    (work / "vulkan" / "vulkan.h").write_text(VULKAN_STUB, encoding="utf-8")
    exe = work / "harness"
    cmd = [
        *cc.split(), "-std=gnu17", "-O1", "-g", "-Wall", "-Werror", "-pthread",
        f"-I{ROOT / 'runtime'}", f"-I{work}",
        str(HERE / "harness.c"), str(ROOT / "runtime" / "steam_rpt.c"), str(ROOT / "runtime" / "ui_text.c"),
        "-o", str(exe),
    ]
    subprocess.run(cmd, check=True)
    return exe


def main() -> int:
    work = Path(tempfile.mkdtemp(prefix="mtf-steam-test-"))
    try:
        exe = build(work)
        base = {k: v for k, v in os.environ.items()
                if not k.startswith(("MTF_", "Steam", "SDL_"))}   # the case's environment only
        bad = 0
        for case, env in CASES.items():
            folder = work / case
            folder.mkdir()
            runs = [(case, env)]
            if case == "auto":   # the same folder started again without Steam: the App ID it remembered
                runs.append(("autoremembered", {"MTF_STEAM_APPID": "auto"}))
            for name, run_env in runs:
                r = subprocess.run([str(exe), name, str(folder)], env={**base, **run_env},
                                   capture_output=True, text=True, timeout=60)
                sys.stdout.write(r.stdout)
                if r.returncode:
                    bad += 1
                    sys.stdout.write(r.stderr)
        print(f"{len(CASES) + 1 - bad} passed, {bad} failed")
        return 1 if bad else 0
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
