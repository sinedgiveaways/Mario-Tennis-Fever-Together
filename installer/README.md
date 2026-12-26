# installer

The setup (MTF-Recomp-Setup.exe) that builds the game from the player's .nup. From MTF Recomp `abdf720`; to be replaced by our launcher.

| File | What it is |
|---|---|
| `__init__.py` | MTF Recomp installer: builds a playable MTF Recomp folder from the player's own Mario Tennis Fever .nup |
| `__main__.py` | python -m installer: runs cli.py |
| `assets/` | The setup window's pictures. |
| `cli.py` | Command line: python -m installer (--nup FILE \| --content DIR) --dest DIR [options] |
| `dpi.py` | The display scale of the installer window: process DPI awareness and the pixel sizes that follow it |
| `events.py` | Progress events: one JSON object per line on stdout for the window and tests, the same in English to a log file |
| `exe_entry.py` | Frozen (.exe) entry point for MTF-Recomp-Setup.exe (PyInstaller) |
| `gui.py` | The installer window: python -m installer.gui |
| `guilogic.py` | The installer window without Tk: text catalogs, the form, the event model and the CLI subprocess |
| `launcher.c` | Tiny native launcher for MTF-Recomp-Setup.exe |
| `layout.py` | Where the installer finds what it runs: the one place that maps the release folder and a repository checkout |
| `runner.py` | Which steps run, in what order, and the bookkeeping around them: fresh install, resume and update are one rule |
| `state.py` | mtf-install.json in the install folder: what built it and which steps finished |
| `steps.py` | The installer's steps (docs/installer.md): check, extract, fonts, lift, capture, lift-nro, shaders, build, dlss, finish |
| `text/` | The setup window's texts. |
