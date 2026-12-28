# tests/update

The start screen's update, test channel (`tools/prepare/update.py`): since 28/12/2026 the test builds of our three
games share the private `sinedgiveaways/Together-analysis`, and this game takes only its own `tennis-test-<commit>`
builds, never another game's; which release a build is offered. No network, nothing of the game. Run with
`python tests/update/run.py`; the CI's Checks run it.

| File | What it is |
|---|---|
| `run.py` | The checks: the repository and prefix, the other games' builds refused, the commit read after the prefix, the offers |
