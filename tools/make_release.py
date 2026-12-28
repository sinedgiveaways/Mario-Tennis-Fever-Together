#!/usr/bin/env python3
"""Package a clean, game-free MTF Recomp source/launcher release archive."""

from __future__ import annotations

import argparse
import concurrent.futures
import io
import json
import re
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

INCLUDE_DIRS = [
    "docs",
    "installer",
    "profiles",
    "recomp",
    "runtime",
    "tests",
    "tools",
]

INCLUDE_FILES = [
    "AGENTS.md",
    "LICENSE",
    "README.md",
    "THIRD_PARTY_NOTICES.md",
    "CMakeLists.txt",
    "VERSION",
    "config.example.toml",
]

SKIP_PARTS = {
    "__pycache__",
    ".git",
    "build",
    "generated",
    "work",
    "bin",
    "obj",
}


def should_skip(path: Path) -> bool:
    if any(part in SKIP_PARTS for part in path.parts):
        return True
    if path.suffix.lower() in {".exe", ".dll", ".o", ".obj", ".spv", ".nro", ".nso", ".sqlite"}:
        return True
    return False


def make_release(version: str, out_dir: Path) -> Path:
    stage = out_dir / f"mtf-recomp-{version}-src"
    if stage.exists():
        shutil.rmtree(stage)
    stage.mkdir(parents=True, exist_ok=True)

    for rel in INCLUDE_FILES:
        src = ROOT / rel
        if src.is_file():
            shutil.copy2(src, stage / rel)

    for rel in INCLUDE_DIRS:
        src_dir = ROOT / rel
        if not src_dir.is_dir():
            continue
        for p in src_dir.rglob("*"):
            if p.is_dir():
                continue
            rel_p = p.relative_to(ROOT)
            if should_skip(rel_p):
                continue
            dst = stage / rel_p
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(p, dst)

    # Verify zero game content inside staged directory using tools/check_content.py
    subprocess.check_call([sys.executable, str(ROOT / "tools" / "check_content.py")], cwd=str(stage))

    zip_path = out_dir / f"mtf-recomp-{version}-src.zip"
    if zip_path.exists():
        zip_path.unlink()
    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED, strict_timestamps=False) as zf:
        for p in sorted(stage.rglob("*")):
            if p.is_file():
                zf.write(p, p.relative_to(out_dir))
    return zip_path


SETUP_SRC_DIRS = [
    "installer",
    "profiles",
    "recomp",
    "runtime",
    "tools",
]

SETUP_SRC_FILES = [
    "CMakeLists.txt",
    "VERSION",
]

ROOT_FILES = [
    "LICENSE",
    "README.md",
    "THIRD_PARTY_NOTICES.md",
]

# llvm-mingw's C++ runtime, which the program's C++ files (the menus, ImGui, Vulkan Memory Allocator) need beside it
CXX_RUNTIME = ("libc++.dll", "libunwind.dll", "libwinpthread-1.dll")
# Steam Remote Play Together: Valve's library, fetched by tools/steamlib.py (pinned SHA-256), not built here
STEAM_DLL = ROOT / "build" / "steam" / "steam_api64.dll"
# Internet play's helper: its scripts (internet/), and Node.js with its npm packages fetched by tools/nodelib.py
INTERNET_SCRIPTS = ("lan_peer.cjs", "lan_route.cjs", "lan_lobby.cjs", "README.md")
INTERNET_NODE = ROOT / "build" / "internet"
# RecompLauncher's file (recomplauncher.com/sdk-files/guide.md): at the top of the zip, beside the program
LAUNCHER_MANIFEST = ROOT / "tools" / "recomplauncher.json"


def launcher_manifest() -> str:
    """tools/recomplauncher.json with the program's version after its setup's arguments ("--port", VERSION): the start
    screen reads it to tell a setup/ left by another version (runtime/ui/launcher/launcher_setup.cpp tools_match), and
    prepare.py keeps it. VERSION, as the runtime's own (build_runtime_lib), so that a test build's matches too."""
    manifest = json.loads(LAUNCHER_MANIFEST.read_text(encoding="utf-8"))
    port = (ROOT / "VERSION").read_text(encoding="utf-8").strip() if (ROOT / "VERSION").is_file() else "0.1.0"
    manifest["prepare"]["args"] += ["--port", port]
    return json.dumps(manifest, indent=2, ensure_ascii=False) + "\n"


def python_pth(text: str) -> str:
    """The embedded Python's search path (python3XX._pth) with ../src: its ".." was MTF Recomp's release folder, where
    tools/ and recomp/ were; here they are in setup/src, and the setup's `python -m tools.nup_audit` found no module
    named tools (the maintainer's first setup with the start screen, 26/12/2026). A ._pth file ignores PYTHONPATH."""
    lines = text.splitlines()
    if "../src" not in lines:
        lines.insert(lines.index("..") + 1 if ".." in lines else len(lines), "../src")
    return "\n".join(lines) + "\n"


def make_windows_zip(version: str, out_dir: Path, bundle_dir: Path) -> Path:
    """Package mario-tennis-fever-together-<version>-windows-x64.zip for players, everything in its Mtf-together/:

        Mtf-together.exe, its DLLs    the program: the start screen (runtime/ui/launcher), then the game
        steam_api64.dll               Steam's library for Remote Play Together, when tools/steamlib.py fetched it
        internet/                     internet play's helper (runtime/inet_win.c): its scripts, and runtime/node.exe
                                      and node_modules/ when tools/nodelib.py fetched them
        recomplauncher.json           RecompLauncher's file (tools/recomplauncher.json, with the version)
        LICENSE, README.md, THIRD_PARTY_NOTICES.md, licenses/
        setup/python, llvm, bin, deps  the tools the start screen's setup runs (bin: ninja and the shader translator)
        setup/src/                     installer/, profiles/, recomp/, runtime/, tools/, CMakeLists.txt, VERSION:
                                       what tools/prepare/prepare.py builds the game from

    The setup builds the game into the same folder: mtf-game.dll, game/, shaders/, profile/, mtf.ini, logs/; under
    RecompLauncher into its recompdata/ ({data}, runtime/cfg.c cfg_game_dir)."""
    win_zip = out_dir / f"mario-tennis-fever-together-{version}-windows-x64.zip"
    top = Path("Mtf-together")   # always the same folder once extracted (the maintainer, 26/12/2026): no version in it
    if win_zip.exists():
        win_zip.unlink()
    deps_bin = bundle_dir / "deps" / "bin"
    with zipfile.ZipFile(win_zip, "w", compression=zipfile.ZIP_DEFLATED, strict_timestamps=False) as zf:
        zf.writestr(str(top / "recomplauncher.json"), launcher_manifest())
        for rel in ROOT_FILES:
            if (ROOT / rel).is_file():
                zf.write(ROOT / rel, top / rel)
        for p in sorted((ROOT / "licenses").rglob("*")):
            if p.is_file():
                zf.write(p, top / p.relative_to(ROOT))
        for p in sorted(deps_bin.glob("*")):   # the program and its DLLs at the top
            if p.is_file() and p.suffix.lower() in (".exe", ".dll"):
                zf.write(p, top / p.name)
        for name in CXX_RUNTIME:
            p = bundle_dir / "llvm" / "x86_64-w64-mingw32" / "bin" / name
            if p.is_file():
                zf.write(p, top / name)
        if STEAM_DLL.is_file():   # loaded at run time beside the program (runtime/steam_rpt.c)
            zf.write(STEAM_DLL, top / STEAM_DLL.name)
        for name in INTERNET_SCRIPTS:   # started by the game for internet play (runtime/inet_win.c)
            zf.write(ROOT / "internet" / name, top / "internet" / name)
        for p in sorted(INTERNET_NODE.rglob("*")) if INTERNET_NODE.is_dir() else ():
            if p.is_file():
                zf.write(p, top / "internet" / p.relative_to(INTERNET_NODE))
        for p in sorted(bundle_dir.rglob("*")):   # setup/python, llvm, bin, deps
            if not p.is_file():
                continue
            rel = p.relative_to(bundle_dir)
            if rel.parent == Path("python") and p.suffix == "._pth":
                zf.writestr(str(top / "setup" / rel), python_pth(p.read_text(encoding="utf-8")))
            else:
                zf.write(p, top / "setup" / rel)
        for rel in SETUP_SRC_FILES:
            if (ROOT / rel).is_file():
                zf.write(ROOT / rel, top / "setup" / "src" / rel)
        for rel in SETUP_SRC_DIRS:
            for p in sorted((ROOT / rel).rglob("*")):
                if p.is_file() and not should_skip(p.relative_to(ROOT)):
                    zf.write(p, top / "setup" / "src" / p.relative_to(ROOT))
    return win_zip


def build_runtime_lib(llvm_dir: Path, deps_dir: Path, out_lib_dir: Path) -> None:
    """Pre-compile runtime C/C++ sources (except loader.c/memory.c which include layout.h) into libmtfrt.a + mtf.rc.obj."""
    cmake_text = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    m = re.search(r"set\(MTF_RUNTIME_SOURCES\s+(.*?)\r?\n\)", cmake_text, re.S)
    if not m:
        raise RuntimeError("MTF_RUNTIME_SOURCES not found in CMakeLists.txt")
    sources = []
    for raw in m.group(1).splitlines():
        line = raw.split("#", 1)[0].strip()
        if line:
            sources.append(line)
    m_win = re.search(r"if\(WIN32\)\s+list\(APPEND MTF_RUNTIME_SOURCES\s+(.*?)\r?\n\s*\)", cmake_text, re.S)
    if m_win:
        for raw in m_win.group(1).splitlines():
            line = raw.split("#", 1)[0].strip()
            if line:
                sources.append(line)

    obj_root = ROOT / "build" / "rt-objs"
    if obj_root.exists():
        shutil.rmtree(obj_root)
    obj_root.mkdir(parents=True, exist_ok=True)
    out_lib_dir.mkdir(parents=True, exist_ok=True)

    cc = str(llvm_dir / "bin" / "clang.exe")
    cxx_exe = llvm_dir / "bin" / "clang++.exe"
    cxx_cmd = [str(cxx_exe)] if cxx_exe.is_file() else [cc, "--driver-mode=g++"]
    rc = str(llvm_dir / "bin" / "llvm-windres.exe")
    ar = str(llvm_dir / "bin" / "llvm-ar.exe")
    port_ver = (ROOT / "VERSION").read_text(encoding="utf-8").strip() if (ROOT / "VERSION").is_file() else "0.1.0"
    common = [
        "--target=x86_64-w64-windows-gnu", "-O2", "-g", "-Wall", "-fno-strict-aliasing",
        "-march=x86-64-v2", "-D_WIN32_WINNT=0x0A00", "-DWINVER=0x0A00", "-DNDEBUG",
        f'-DMTF_PORT_VERSION="{port_ver}"',
        f"-ffile-prefix-map={ROOT.as_posix()}=.",
        f"-I{(ROOT / 'runtime').as_posix()}",
        f"-I{(ROOT / 'runtime' / 'third_party' / 'imgui').as_posix()}",
        "-isystem", (deps_dir / "include").as_posix(),
        "-isystem", (deps_dir / "include" / "vma").as_posix(),
    ]

    ar_objs: list[str] = []
    split_objs: list[str] = []
    rc_obj_path = out_lib_dir / "mtf.rc.obj"
    tasks: list[tuple[list[str], Path, bool, str]] = []
    for rel in sources:
        src = ROOT / rel
        obj = (obj_root / rel).with_suffix(".obj")
        obj.parent.mkdir(parents=True, exist_ok=True)
        ext = src.suffix.lower()
        if ext == ".rc":
            tasks.append(([rc, "--target=pe-x86-64", "-O", "coff", "-i", str(src), "-o", str(rc_obj_path)], obj, False, rel))
        elif ext == ".cpp":
            if rel == "runtime/vk_vma.cpp":
                extra = ["-std=c++17", "-Wno-nullability-completeness"]
            elif rel in ("runtime/ui/menu.cpp", "runtime/ui/menu_win.cpp", "runtime/ui/option_rows.cpp"):
                extra = ["-std=c++20"]
            elif rel.startswith("runtime/third_party/imgui/"):
                extra = ["-std=c++17", "-w"]
            else:
                extra = ["-std=c++17"]
            tasks.append(([*cxx_cmd, *common, *extra, "-c", str(src), "-o", str(obj)], obj, True, rel))
        elif rel == "runtime/game_host.c":
            split_obj = (obj_root / "runtime" / "game_host_split.obj")
            tasks.append(([cc, *common, "-std=gnu17", "-c", str(src), "-o", str(obj)], obj, "ar", rel))
            tasks.append(([cc, *common, "-DMTF_RUNTIME_SPLIT", "-std=gnu17", "-c", str(src), "-o", str(split_obj)], split_obj, "split", rel))
        else:
            tasks.append(([cc, *common, "-std=gnu17", "-c", str(src), "-o", str(obj)], obj, True, rel))

    def _run(cmd_obj: tuple[list[str], Path, bool, str]) -> tuple[Path, bool, str]:
        cmd, obj, is_ar, rel = cmd_obj
        subprocess.check_call(cmd)
        return obj, is_ar, rel

    with concurrent.futures.ThreadPoolExecutor() as pool:
        for obj, kind, rel in pool.map(_run, tasks):
            if kind == "split":
                split_objs.append(str(obj))
            elif kind == "ar":
                ar_objs.append(str(obj))
            elif kind:
                split_objs.append(str(obj))
                if rel not in ("runtime/loader.c", "runtime/memory.c"):
                    ar_objs.append(str(obj))

    lib_path = out_lib_dir / "libmtfrt.a"
    if lib_path.exists():
        lib_path.unlink()
    subprocess.check_call([ar, "rcs", str(lib_path), *ar_objs])
    print(f"Built {lib_path} ({lib_path.stat().st_size / (1024 * 1024):.2f} MiB)")

    rt_exe = out_lib_dir.parent / "bin" / "Mtf-together.exe"   # installer/steps.py EXE and IMPLIB
    rt_implib = out_lib_dir / "libmtf-together.dll.a"
    rt_exe.parent.mkdir(parents=True, exist_ok=True)
    rt_rsp = obj_root / "rt_split.rsp"
    rt_rsp.write_text("\n".join(f'"{Path(o).as_posix()}"' for o in [*split_objs, str(rc_obj_path)]) + "\n", encoding="utf-8")
    subprocess.check_call([
        *cxx_cmd, "--target=x86_64-w64-windows-gnu", "-O2", "-g", "-march=x86-64-v2",
        "-fuse-ld=lld", "-Wl,--stack,16777216", "-Wl,--error-limit=0",
        # a Windows program, not a console one: started from Explorer it opened a black console window beside the start
        # screen (the maintainer, 26/12/2026); the log goes to logs/ (main.c log_open) and Python's children have none
        "-mwindows",
        f"-Wl,--export-all-symbols,--out-implib,{rt_implib.as_posix()}",
        f"@{rt_rsp.as_posix()}", f"-L{out_lib_dir.as_posix()}",
        "-lvulkan-1", "-lSDL3", "-lopus", "-lvpx", "-ldatachannel", "-ljuice", "-lsrtp2",
        "-lusrsctp", "-lmbedtls", "-lmbedx509", "-lmbedcrypto", "-leverest", "-lp256m",
        "-liphlpapi", "-lpsapi", "-lbcrypt", "-luser32", "-lgdi32", "-ldwmapi", "-limm32",
        "-lwinmm", "-lole32", "-loleaut32", "-lmfplat", "-lmfuuid", "-lshell32", "-luuid",
        "-lpdh", "-lrstrtmgr", "-lws2_32", "-lwinhttp", "-ldnsapi", "-o", str(rt_exe),
    ])
    print(f"Built split runtime {rt_exe} ({rt_exe.stat().st_size / (1024 * 1024):.2f} MiB)")
    shutil.rmtree(obj_root, ignore_errors=True)



def main() -> int:
    ap = argparse.ArgumentParser(description="Create a clean MTF Recomp release archive")
    ap.add_argument("--version", default="0.1.0-dev", help="Release version tag")
    ap.add_argument("--out", type=Path, default=ROOT / "build" / "release", help="Output directory")
    ap.add_argument("--windows-zip", action="store_true", help="Also build mario-tennis-fever-together-<version>-windows-x64.zip")
    ap.add_argument("--bundle-dir", type=Path, default=None, help="The toolchain folder (python/, llvm/, bin/, deps/): setup/ of the Windows zip")
    ap.add_argument("--make-runtime-lib", action="store_true", help="Build libmtfrt.a + mtf.rc.obj into <bundle-dir>/deps/lib before packaging")
    args = ap.parse_args()
    if args.make_runtime_lib:
        bdir = (args.bundle_dir or (ROOT / "build" / "release-bundle")).resolve()
        llvm = next((p for p in (ROOT / "toolchain").glob("llvm-mingw-*") if p.is_dir()), bdir / "llvm")
        deps = (ROOT / "toolchain" / "deps-mingw") if (ROOT / "toolchain" / "deps-mingw").is_dir() else (bdir / "deps")
        build_runtime_lib(llvm, deps, bdir / "deps" / "lib")
    zip_path = make_release(args.version, args.out)
    size_mb = zip_path.stat().st_size / (1024 * 1024)
    print(f"Created clean release archive: {zip_path} ({size_mb:.2f} MiB)")
    if args.windows_zip:
        if args.bundle_dir is None:
            ap.error("--windows-zip needs --bundle-dir")
        win_zip = make_windows_zip(args.version, args.out, args.bundle_dir)
        win_mb = win_zip.stat().st_size / (1024 * 1024)
        print(f"Created Windows archive: {win_zip} ({win_mb:.2f} MiB)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
