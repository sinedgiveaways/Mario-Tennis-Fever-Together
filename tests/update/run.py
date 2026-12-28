"""The start screen's update, test channel (tools/prepare/update.py): this game's test builds only, from
Together-analysis, and which release a build is offered.

Why: since 28/12/2026 the test builds of our three games share sinedgiveaways/Together-analysis (tennis-test-,
mkw-test-, orbitals-test-): offering another game's build would install it over this one. Nothing of the game, no
network. Usage: python tests/update/run.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools" / "prepare"))
import update  # noqa: E402

failed = []


def check(ok, what):
    print(("ok   " if ok else "FAIL ") + what)
    if not ok:
        failed.append(what)


def rel(tag, day, body=""):
    return {"tag_name": tag, "published_at": f"2026-12-{day:02d}T10:00:00Z", "body": body}


def main() -> int:
    check(update.TEST_REPO == "sinedgiveaways/Together-analysis", "the test builds come from Together-analysis")
    check(update.TEST_PREFIX == "tennis-test-", "this game's test builds are tennis-test-<commit>")
    check(update.REPO == "sinedgiveaways/Mario-Tennis-Fever-Together", "the final releases stay in this repository")
    for other in ("mkw-test-aaaaaaa", "orbitals-test-aaaaaaa", "test-aaaaaaa"):
        check(not other.startswith(update.TEST_PREFIX), f"{other} is not one of ours")
    check(update.same_commit("tennis-test-abcdef1", "abcdef1234"), "a test build's commit is read after the prefix")
    mine = update.own_commit("1.0.0-test.abcdef1")
    check(mine == "abcdef1", "a test build's program names its commit (1.0.0-test.<commit>)")
    offer = update.pick("1.0.0-test.aaaaaaa", rel("v1.0.0", 20), [rel("tennis-test-bbbbbbb", 22)])
    check(offer and offer["tag_name"] == "tennis-test-bbbbbbb", "a newer test build of this game is offered")
    offer = update.pick("1.0.0-test.bbbbbbb", rel("v1.0.0", 20), [rel("tennis-test-bbbbbbb", 22)])
    check(offer is None, "the build itself is not offered again")
    print(f"{len(failed)} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
