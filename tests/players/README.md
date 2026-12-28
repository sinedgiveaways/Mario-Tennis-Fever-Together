# tests/players

The players of one install, `runtime/players.c` (from Orbitals Together), built for the host: the first player is the
profile folder itself, the others `profile/players/<n>/`, names cut to the console's 10 characters, a removed player
moved to `players/deleted/` with its save, and mtf.ini's `PLAYER` choosing the folder the game plays. Nothing of the
game. Run with `python tests/players/run.py` (clang 17 or newer, `CC` to choose another); the CI's Checks run it.

| File | What it is |
|---|---|
| `harness.c` | `runtime/players.c` with the platform calls it makes: list, create, rename, remove, the folder played, a name cleaned |
| `run.py` | Builds the harness and runs every case in a temporary profile folder |
