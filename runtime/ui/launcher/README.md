# runtime/ui/launcher

The start screen, before the game, and the setup of the game files: the same spirit as MKW Together's and Orbitals
Together's. A plain start of `mtf-recomp.exe` shows it (`main.c` `want_launcher`); **Play** starts the process again
with `MTF_LAUNCHED=1`, straight into the game. The game is set up in the program's folder: `mtf-game.dll`, `game/`,
`shaders/`, `profile/`, `mtf.ini`, `logs/`.

| File | What it is |
|---|---|
| `launcher.cpp`, `launcher.h` | The start screen in its own window with SDL_Renderer and Dear ImGui: the title, Play, Game files and Quit over the main page's picture, the game files' state at the lower left and the version at the lower right; the Game files page picks the .nup (or a folder with exefs/ and romfs/; set up already, the last copy), runs the setup and shows its steps, with the NVIDIA DLSS box (`MTF_SETUP_DLSS`) and the setup's error lines in the menu language (`MTF_SETUP_LANG`). After Orbitals Together's `launcher.cpp`. Test: `MTF_LAUNCHER_SHOT=<frame>[:files]` |
| `launcher_update.cpp`, `launcher_update.h` | The update, as Orbitals Together's (not shared): at start (`MTF_UPDATE_CHECK`), with **Receive the test builds** (`MTF_UPDATE_TEST`, the Game files page) the maintainer's newest `test-<commit>` of this private repository, read with the GitHub token saved encrypted (DPAPI) in `test-builds.key` beside the program; `tools/prepare/update.py` downloads it, the new files replace the old ones (renamed `*.old`), the program starts again and sets up again only what changed |
| `images/` | The logo beside the start screen's title and the main page's picture, built into the program |
| `launcher_firewall.cpp`, `launcher_firewall.h` | The rule of Windows' firewall that lets Jeu en local's packets in (inbound, this program, private and public networks): checked at start through the firewall's COM interface; while it is missing the start screen says so with **Allow in the firewall**, which starts the program again elevated (`--add-firewall-rule`, Windows' permission prompt) to add it. The maintainer's choice, 27/12/2026 |
| `launcher_process.cpp` | `launcher_process`: the start screen's child processes (the Python tools) without a console window on Windows, as Orbitals Together's |
| `common_config.h` | This project's settings for the shared files: `COMMON_KEY` (`MTF_`), `launcher_process`, `SDL_ReadProcess` and `SDL_WaitProcess`. Not shared |
| `launcher_look.cpp`, `launcher_look.h` | The start screen's palette and ImGui style. **Shared** with MKW Together and Orbitals Together (`sinedgiveaways/bibliotheque-commune`, copied by `tools/common/sync.py`: edit it there) |
| `launcher_setup.cpp`, `launcher_setup.h` | The setup: `setup/src/tools/prepare/prepare.py` in a child process with the package's Python, its event lines read into the state the page shows. **Shared** (edit it in the library) |
| `launcher_lastrun.cpp`, `launcher_lastrun.h` | How the last game ended (`tools/prepare/lastrun.py`). **Shared**; copied, not built yet |
| `launcher_players.cpp`, `launcher_players.h` | The Profiles page (the main page's « Profile: name » row): the players of `runtime/players.c`, the one the next start plays. **Shared** |
