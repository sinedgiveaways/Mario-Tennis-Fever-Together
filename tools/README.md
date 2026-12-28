# tools

Tools for the installer, the release and diagnostics.

| File | What it is |
|---|---|
| `__init__.py` | Makes tools/ a Python package |
| `analisis/` | Analysis of the game's executable. |
| `check_content.py` | Refuse files that look like game content, keys or generated game code |
| `common/` | The files shared with MKW Together and Orbitals Together (`sync.py`) |
| `cmake/` | CMake files. |
| `docs/` | Documentation checks. |
| `flight_view.py` | Reads a MTF_FLIGHT dump (runtime/flight.h): the frames around the worst interval |
| `hostmem.py` | Memory the machine can still give to new processes, for sizing worker pools (stdlib only, Windows) |
| `make_release.py` | Pre-compile runtime C/C++ sources (except loader.c/memory.c which include layout.h) into libmtfrt.a + mtf.rc.obj, and the players' zip with `recomplauncher.json` |
| `prepare/` | The start screen's setup (`prepare.py`) |
| `nup_audit.py` | Read-only inventory and identity checks for the supplied MTF NUP |
| `nup_extract.py` | Extract matching base/update NUP packages to ignored build content |
| `nup_types.py` | Data types shared by the local NUP audit and extraction commands |
| `recomplauncher.json` | RecompLauncher's file ([its guide](https://recomplauncher.com/sdk-files/guide.md)): `make_release.py` puts it at the top of the zip with the version after `--port`; the game's files go to `{data}` (`runtime/cfg.c` `cfg_game_dir`) |
| `requirements.txt` | Python packages the tools need (numpy, zstandard...) |
| `nodelib.py` | Node.js and the npm packages of internet play's helper, pinned by SHA-256, into `build/internet` for the zip |
| `steamlib.py` | Fetches Valve's `steam_api64.dll` (Steamworks SDK 1.65, pinned SHA-256) into `build/steam/`, which `make_release.py` puts next to the program, for Steam Remote Play Together |
| `shaders/` | Extraction of the game's shaders and their translation to SPIR-V, run by the installer. |
| `vendor/` | Vendored tools, unmodified: `nup/` (the .nup reader, MIT) and `macnativegames/` (the system fonts, MIT) |
