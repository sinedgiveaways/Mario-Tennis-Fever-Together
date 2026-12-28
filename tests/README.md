# tests

| Folder | What it is |
|---|---|
| `diff/` | Differential tests of the recompiler against Unicorn |
| `stream/` | The browser stream's parts that run without Windows (`runtime/stream/`) and what its code must never do (`python tests/stream/run.py`) |
| `input/` | Which player each gamepad is (`runtime/input_order.c`): the host's first, then the friends, then the host's others (`python tests/input/run.py`) |
| `internet/` | Internet play's helper end to end on this PC: the public list, passwords, kick and block, through a Nostr relay on loopback (`python tests/internet/run.py`; needs Node.js with node-datachannel and @noble/curves) |
| `ldn/` | Jeu en local between two PCs (`runtime/ldn.c`): the host reached where its packets come from, and only games of the same version listed (`python tests/ldn/run.py`) |
| `update/` | The start screen's update, test channel: this game's test builds only, from `Together-analysis` (`python tests/update/run.py`) |
| `players/` | The players of the start screen's Profiles page (`runtime/players.c`): folders, names, the one played (`python tests/players/run.py`) |
| `recomplauncher/` | RecompLauncher support: the game folder in `{data}`, the setup step's lines and the manifest (`python tests/recomplauncher/run.py`) |
| `padicons/` | The game's button-prompt pictures redrawn for the controller in use (`runtime/pad_icons.c`; `python tests/padicons/run.py`) |
| `steam/` | Steam Remote Play Together's runtime side (`runtime/steam_rpt.c`) against a mock of Steam (`python tests/steam/run.py`) |
