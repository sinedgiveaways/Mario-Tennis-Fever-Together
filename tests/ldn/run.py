"""Jeu en local between two PCs (runtime/ldn.c, phase 2 of the plan, 27/12/2026): ldn.c built for the host with
tests/ldn/harness.c, which hands it the control packets of a host on another PC (127.0.0.2) and checks:

- a station reaches the host where the host's packets come from, although the host lists itself at 127.0.0.1 (MTF
  Recomp's code sent the host's game packets back to the station's own PC, and took the host's for a stranger's);
- a game packet to the host's virtual address 10.114.0.1 reaches the other PC, and its answer reads as from 10.114.0.1;
- a host of another version is not listed, with one log line and one notice (the maintainer: both PCs need the same
  game and launcher).

Usage: python tests/ldn/run.py   (CC: a C compiler, default "clang")
"""

import importlib.util
import os
import shutil
import socket
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def vulkan_stub() -> str:
    """The few Vulkan types ui/menu.h names, from tests/steam (ldn.c includes it for its notice)."""
    spec = importlib.util.spec_from_file_location("steam_run", HERE.parent / "steam" / "run.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod.VULKAN_STUB


def main() -> int:
    cc = os.environ.get("CC", "clang").split()
    work = Path(tempfile.mkdtemp(prefix="mtf-ldn-test-"))
    try:
        (work / "vulkan").mkdir()
        (work / "vulkan" / "vulkan.h").write_text(vulkan_stub(), encoding="utf-8")
        exe = work / "harness"
        subprocess.run([*cc, "-std=gnu17", "-O1", "-g", "-Wall", "-Werror", "-pthread", f"-I{ROOT / 'runtime'}", f"-I{work}",
                        str(HERE / "harness.c"), str(ROOT / "runtime" / "ui_text.c"), "-o", str(exe)], check=True)
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as free:   # the control port of case_host_after_scan
            free.bind(("0.0.0.0", 0))
            port = free.getsockname()[1]
        env = {**os.environ, "MTF_LDN_PORT": str(port)}
        r = subprocess.run([str(exe)], capture_output=True, text=True, timeout=60, env=env)
        print(r.stdout, end="")
        bad = r.returncode != 0 or "FAIL" in r.stdout
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print("some failed" if bad else "all passed")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
