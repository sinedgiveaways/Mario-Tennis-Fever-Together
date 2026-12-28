"""Fetch Node.js and the npm packages internet play's helper loads (internet/lan_peer.cjs, runtime/inet_win.c).
Why: the helper runs on the player's PC with its own Node.js, so nothing has to be installed; tools/make_release.py puts
build/internet/ in the zip beside the helper's scripts (Mtf-together/internet/). Official builds, each pinned by
sha256, the same files as MKW Together's tools/build/dist.py internet_helper (sinedgiveaways/mkw-remote-together
6d11f17b, MIT, the maintainer's own code), from which this is adapted: its sha256 were taken after checking nodejs.org's
SHASUMS256.txt and npm's own sha512 integrity of the same files. Licences: Node.js MIT (runtime/LICENSE),
node-datachannel and its Windows addon MPL-2.0, detect-libc Apache-2.0, @noble/curves and @noble/hashes MIT (each
package's own LICENSE file, kept in node_modules/).
Usage: python tools/nodelib.py [--dest DIR]   (default build/internet)
"""
import argparse
import hashlib
import io
import shutil
import sys
import tarfile
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NODE = ("https://nodejs.org/dist/v24.24.0/win-x64/node.exe",
        "48d1892809ac34d21aed7b21b3fbf6d6a4273b34a6637215e02f2d8fcefcb38e")
NODE_LICENSE = ("https://raw.githubusercontent.com/nodejs/node/v24.24.0/LICENSE",
                "0d3371e921ea91519c5fb046f169eb2fb3ac3a9cee53d06a7e87604425dc491b")
PACKAGES = {
    "node-datachannel": ("https://registry.npmjs.org/node-datachannel/-/node-datachannel-0.33.7.tgz",
                         "99210be8bda8d778d4f7f2663bed79ae15fbbe91fe162072e2d6d0cb7f51e545"),
    "@node-datachannel/win32-x64-msvc": (
        "https://registry.npmjs.org/@node-datachannel/win32-x64-msvc/-/win32-x64-msvc-0.33.7.tgz",
        "cd2fcd39789c914c661aa4b160ed26b2ea47ffd50b8a05ae46dd484f7cc465e9"),
    "detect-libc": ("https://registry.npmjs.org/detect-libc/-/detect-libc-2.1.2.tgz",
                    "270dec0fc06cff86481da8af2dd8f18dee6b602790b14ef0e1c2c18d7da39427"),
    "@noble/curves": ("https://registry.npmjs.org/@noble/curves/-/curves-1.9.7.tgz",
                      "c4c5545645b8d58a080d2faf84982f6fe5dc3a0516e11de8dc571b38cab565e9"),
    "@noble/hashes": ("https://registry.npmjs.org/@noble/hashes/-/hashes-1.8.0.tgz",
                      "e8a765d92c04faaccba8776411c5038cb195f812ee629fce07e1d2e6aec80ea0"),
}


def fetch(url: str, want: str) -> bytes:
    """url's bytes, checked against their sha256."""
    with urllib.request.urlopen(url, timeout=120) as r:
        data = r.read()
    got = hashlib.sha256(data).hexdigest()
    if got != want:
        sys.exit(f"{url}: sha256 {got}, expected {want}")
    return data


def unpack(tgz: bytes, target: Path) -> None:
    """An npm tarball's package/ into target (files and folders only, nothing outside it)."""
    target.mkdir(parents=True)
    with tarfile.open(fileobj=io.BytesIO(tgz)) as t:
        for m in t.getmembers():
            if not (m.isfile() or m.isdir()) or not m.name.startswith("package/") or ".." in Path(m.name).parts:
                continue
            rel = Path(m.name).relative_to("package")
            if m.isdir():
                (target / rel).mkdir(parents=True, exist_ok=True)
                continue
            (target / rel).parent.mkdir(parents=True, exist_ok=True)
            with t.extractfile(m) as f, (target / rel).open("wb") as o:
                shutil.copyfileobj(f, o)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--dest", type=Path, default=ROOT / "build" / "internet", help="the folder (default build/internet)")
    args = ap.parse_args()
    dst = args.dest
    shutil.rmtree(dst, ignore_errors=True)
    (dst / "runtime").mkdir(parents=True)
    (dst / "runtime" / "node.exe").write_bytes(fetch(*NODE))
    (dst / "runtime" / "LICENSE").write_bytes(fetch(*NODE_LICENSE))
    for pkg, (url, want) in PACKAGES.items():
        unpack(fetch(url, want), dst / "node_modules" / pkg)
    print(f"internet play's Node.js and {len(PACKAGES)} packages in {dst}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
