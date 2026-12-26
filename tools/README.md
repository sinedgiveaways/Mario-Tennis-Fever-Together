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
| `make_release.py` | Pre-compile runtime C/C++ sources (except loader.c/memory.c which include layout.h) into libmtfrt.a + mtf.rc.obj |
| `prepare/` | The start screen's setup (`prepare.py`) |
| `nup_audit.py` | Read-only inventory and identity checks for the supplied MTF NUP |
| `nup_extract.py` | Extract matching base/update NUP packages to ignored build content |
| `nup_types.py` | Data types shared by the local NUP audit and extraction commands |
| `requirements.txt` | Python packages the tools need (numpy, zstandard...) |
| `shaders/` | Extraction of the game's shaders and their translation to SPIR-V, run by the installer. |
| `vendor/` | Vendored tools, unmodified: `nup/` (the .nup reader, MIT) and `macnativegames/` (the system fonts, MIT) |
