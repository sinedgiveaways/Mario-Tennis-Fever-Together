# tools/prepare

| File | What it is |
|---|---|
| `update.py` | The start screen's update (Orbitals Together's, adapted): `check` the newest test build of this repository with the key on stdin, `fetch` it (SHA-256 checked) into `update/`, `clean` the `*.old` files the swap left |
| `prepare.py` | The start screen's setup: the player's .nup to a game in the install folder by the installer's steps, with the event lines the shared `launcher_setup.cpp` reads (`step`, `skip`, `progress`, `error`, `done`); its log is `<game>/logs/setup-<date>-<time>.log` |
