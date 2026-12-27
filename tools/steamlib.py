"""Fetch Steam's steam_api64.dll for Steam Remote Play Together (runtime/steam_rpt.c, docs/remote-play.md).

Why: the runtime loads steam_api64.dll at run time from the program's folder and links nothing of Valve's, so the build
does not need it; tools/make_release.py puts it next to Mtf-together.exe in the zip when this has fetched it. It comes
from the Steamworks.NET 2025.165.0 standalone archive, whose copy is byte-identical to Valve's Steamworks SDK 1.65
redistributable_bin/win64/steam_api64.dll (no Steamworks login needed); the archive and the library are checked against
pinned SHA-256s, the same as MKW Together's and Orbitals Together's tools/build/steamlib.py (sinedgiveaways/
mkw-remote-together 6d11f17, MIT, the maintainer's own code), from which this is adapted.

Usage: python tools/steamlib.py [--dest DIR]   (default build/steam)
"""

import argparse
import hashlib
import io
import sys
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ARCHIVE = (
    "https://github.com/rlabrecque/Steamworks.NET/releases/download/2025.165.0/Steamworks.NET-Standalone_2025.165.0.zip",
    "9b86dda48b257013a350c8fea87edf3ab3f6f8fd6a812563fddec73fb1189fee",
)
MEMBER = ("Windows-x64/steam_api64.dll", "e6d9bafb9a41e42fba7b21553db49f8719027af3f0deb23ff86cfc44d60e776d")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--dest", type=Path, default=ROOT / "build" / "steam", help="the folder (default build/steam)")
    args = ap.parse_args()
    url, want = ARCHIVE
    with urllib.request.urlopen(url, timeout=120) as r:
        data = r.read()
    got = hashlib.sha256(data).hexdigest()
    if got != want:
        sys.exit(f"{url}: sha256 {got}, expected {want}")
    member, want = MEMBER
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        dll = z.read(member)
    got = hashlib.sha256(dll).hexdigest()
    if got != want:
        sys.exit(f"{member}: sha256 {got}, expected {want}")
    args.dest.mkdir(parents=True, exist_ok=True)
    out = args.dest / Path(member).name
    out.write_bytes(dll)
    print(f"{out} (Steamworks SDK 1.65)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
