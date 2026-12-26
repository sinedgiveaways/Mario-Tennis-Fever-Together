"""Refuse a change whose docs no longer match the repo: every folder documented, links alive.

Checks, on the files git tracks (index):
  1. Every folder has a README.md, except third-party code (a folder with a LICENSE file, and below it: it keeps its
     upstream layout), .github/ and .kiro/.
  2. That README names each file and subfolder of its folder: by name, by a backticked glob (`*_spv.h`) or as `dir/`.
  3. Every relative link `[x](path)` of a .md points to a file that exists.

Adapted from MKW Together's tools/docs/check.py (sinedgiveaways/mkw-remote-together, the maintainer's own code).

Usage: python tools/docs/check.py          (exit 1 lists every problem)
"""

import fnmatch
import re
import subprocess
import sys
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parents[2]
LINK = re.compile(r"\]\(([^)\s]+)\)")
BACKTICK = re.compile(r"`([^`\s]+)`")


def git_files() -> list[str]:
    out = subprocess.run(["git", "-C", str(ROOT), "ls-files", "-z"], check=True, capture_output=True, text=True)
    return [f for f in out.stdout.split("\0") if f and (ROOT / f).exists()]


def tree(files: list[str]) -> dict[str, set[str]]:
    """Folder ('' for the root) -> names of its direct children, subfolders ending in '/'."""
    children: dict[str, set[str]] = {}
    for f in files:
        parts = f.split("/")
        for i, name in enumerate(parts):
            children.setdefault("/".join(parts[:i]), set()).add(name + ("/" if i < len(parts) - 1 else ""))
    return children


def exempt(folder: str, children: dict[str, set[str]]) -> bool:
    p = PurePosixPath(folder)
    if p.parts[:1] in ((".github",), (".kiro",)):
        return True
    for anc in [p, *p.parents][:-1]:   # the root's LICENSE is the project's own
        names = children.get(str(anc), set())
        if any(n.startswith("LICENSE") for n in names):
            return True
    return False


def named(name: str, text: str, globs: list[str]) -> bool:
    bare = name.rstrip("/")
    if re.search(r"(?<![\w./-])" + re.escape(bare) + r"(?![\w-]|\.\w)", text):
        return True
    return any(fnmatch.fnmatchcase(bare, g) for g in globs)


def check_folders(children: dict[str, set[str]]) -> list[str]:
    errors = []
    for folder, names in sorted(children.items()):
        if exempt(folder, children):
            continue
        if "README.md" not in names:
            errors.append(f"{folder or '.'}/: no README.md")
            continue
        text = (ROOT / folder / "README.md").read_text(encoding="utf-8")
        globs = [g for g in BACKTICK.findall(text) if "*" in g]
        missing = sorted(n for n in names if n != "README.md" and not named(n, text, globs))
        if missing:
            errors.append(f"{folder + '/' if folder else ''}README.md: does not name {', '.join(missing)}")
    return errors


def check_links(files: list[str]) -> list[str]:
    errors = []
    for md in files:
        if not md.endswith(".md"):
            continue
        for target in LINK.findall((ROOT / md).read_text(encoding="utf-8")):
            if re.match(r"[a-z]+:|#", target):
                continue
            if not ((ROOT / md).parent / target.split("#")[0]).exists():
                errors.append(f"{md}: broken link {target}")
    return errors


def main() -> int:
    files = git_files()
    errors = check_folders(tree(files)) + check_links(files)
    for e in errors:
        print(e)
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
