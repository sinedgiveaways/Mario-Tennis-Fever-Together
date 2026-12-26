# installer

The setup's steps, from MTF Recomp `abdf720`: they build the game from the player's .nup. The start screen runs them
through `tools/prepare/prepare.py` (its window, MTF Recomp's `MTF-Recomp-Setup.exe`, is gone); `python -m installer`
runs them from a command line.

| File | What it is |
|---|---|
| `__init__.py` | MTF Recomp installer: builds a playable MTF Recomp folder from the player's own Mario Tennis Fever .nup |
| `__main__.py` | python -m installer: runs cli.py |
| `cli.py` | Command line: python -m installer (--nup FILE \| --content DIR) --dest DIR [options] |
| `events.py` | Progress events: one JSON object per line on stdout, the same in English to a log file (`prepare.py` turns them into the start screen's lines) |
| `layout.py` | Where the installer finds what it runs: a release folder or a repository checkout (`prepare.py` gives its own, the package's `setup/`) |
| `runner.py` | Which steps run, in what order, and the bookkeeping around them: fresh install, resume and update are one rule |
| `state.py` | mtf-install.json in the install folder: what built it and which steps finished |
| `steps.py` | The installer's steps: check, extract, fonts (not run), lift, capture, lift-nro, build, shaders, dlss, finish |
| `text/` | The steps' messages in English (`en.json`), for the logs and the start screen's error lines |
