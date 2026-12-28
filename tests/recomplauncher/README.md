# tests/recomplauncher

RecompLauncher support, on the host: `runtime/cfg.c`'s game folder (RecompLauncher's `{data}` when
`RECOMPLAUNCHER_DATA` is set, else the program's folder: `mtf.ini` read and written there, caches in its `cache/`),
the lines of `tools/prepare/prepare.py --recomplauncher` (`progress <0..1> <text>`, `wrong-input game <reason>`,
`progress 1 Already built`), the installer's side (only `mtf-game.dll` built into `{data}`, no RecompLauncher variable
for its tools), and the manifest `tools/make_release.py` puts in the zip (paths, `--port` and the version, the copy's
build id, settings the in-game menu knows with its defaults). Nothing of the game. Run with
`python tests/recomplauncher/run.py` (clang 17 or newer, `CC` to choose another); the CI's Checks run it.

| File | What it is |
|---|---|
| `cfg_harness.c` | `runtime/cfg.c` with the platform calls it makes: the game folder, a cache path, a key of `mtf.ini`, a save, a menu row |
| `run.py` | Builds the harness and runs every case: the game folder, the setup's lines, the installer's side, the manifest |
