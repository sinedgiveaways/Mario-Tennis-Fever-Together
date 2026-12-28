# Research and sources

Every piece of code taken from another project, with its source, the revision it was taken from and its licence.
The per-file detail of what MTF Recomp itself took from others is in [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md),
kept as MTF Recomp wrote it.

## Sources

| Source | Revision | Licence | Taken |
|---|---|---|---|
| [rafael-fj/mtf-recompiled](https://github.com/rafael-fj/mtf-recompiled) (MTF Recomp 1.0.2), Copyright (c) 2026 Kayo Chiaradia and the MTF Recomp contributors | `abdf720` (29/11/2026) | MIT ([text](../licenses/MTF-Recomp.txt)) | `recomp/`, `runtime/`, `profiles/`, `installer/`, `tests/diff/`, `tools/` (but `tools/docs/`), `licenses/`, `.githooks/`, `CMakeLists.txt`, `config.example.toml`, `THIRD_PARTY_NOTICES.md`, `VERSION`, `.gitattributes`, `.gitignore`: copied unmodified on 26/12/2026, then changed by later commits of this repository |
| [sinedgiveaways/mkw-remote-together](https://github.com/sinedgiveaways/mkw-remote-together) (MKW Together) | `afab0c58` | MIT, the maintainer's own code | `tools/docs/check.py` (adapted) |
| [sinedgiveaways/mkw-remote-together](https://github.com/sinedgiveaways/mkw-remote-together) (MKW Together), online play in a browser | `6d11f17` (27/12/2026) | MIT, the maintainer's own code | `runtime/stream/` (adapted in `stream_win.c`: MTF_ settings, the page without the keyboard, no rumble for the browsers; the rest unchanged but for a note), its players in `runtime/input.c` (`input_remote_*`), the expected values of `tests/stream/run.py` (from its `tests/runtime/stream/`). It replaces MTF Recomp's `stream_host.c`, `stream_webrtc.cpp` and `stream_hwenc.cpp`, which MKW Together's came from through Orbitals Together |
| [sinedgiveaways/mkw-remote-together](https://github.com/sinedgiveaways/mkw-remote-together) (MKW Together), Steam Remote Play Together | `6d11f17` (27/12/2026) | MIT, the maintainer's own code | `runtime/steam_flat.h` (unchanged), `runtime/steam_rpt.c`, `runtime/steam_rpt.h` (adapted: MTF_ settings, no typed App ID list, no question when controllers are missing), the guests' controllers and keyboards in `runtime/input.c`, `steam_command_arg` in `runtime/main.c`, `tools/steamlib.py` (adapted from `tools/build/steamlib.py`, standard library only). The idea of the guests as players comes from [damienjacinto/eglantine-remote-play-together](https://github.com/damienjacinto/eglantine-remote-play-together) (GPL-3.0), ideas only, as MKW Together says |
| [sinedgiveaways/Orbitals-Together](https://github.com/sinedgiveaways/Orbitals-Together) (Orbitals Together) | `7bd0cf1` | GPL-3.0, the maintainer's own code | `runtime/ui/launcher/launcher.cpp` (adapted: the main page, the Play button, the menu rows, the Game files page and its step list), `runtime/ui/launcher/launcher_process.cpp` |
| [sinedgiveaways/mkw-remote-together](https://github.com/sinedgiveaways/mkw-remote-together) (MKW Together), the Internet LAN | `6d11f17b` (27/12/2026) | MIT, the maintainer's own code | `internet/lan_peer.cjs`, `internet/lan_route.cjs` (4 PCs, the app `mtf-lan`, `MTF_INET_*`), `runtime/inet.c`, `runtime/inet.h`, `runtime/inet_win.c` (from `ov_inet*`: no mods, no LAN switch, the program's folder; `inet_host_public`: a game created goes in the list at once, with its password), the menu rows in `runtime/ui/menu.cpp` (`inet_section`, after `rows_inet`), `tools/nodelib.py` (the pins of `tools/build/dist.py` `internet_helper`), `tests/internet/` (from `tests/internet/test_lan_peer_public.py`). Jeu en local's sockets go through it in `runtime/ldn.c` (its own code) |
| `sinedgiveaways/bibliotheque-commune` (private, the library shared with MKW Together and Orbitals Together) | `e5c35f2` | MIT, the maintainer's own code | copies by `tools/common/sync.py` (`tools/common/common.lock.json`): `runtime/ui/launcher/launcher_look.*`, `launcher_setup.*`, `launcher_lastrun.*`, `launcher_players.*`, `internet/lan_lobby.cjs`, `tools/common/sync.py` |
| [nothings/stb](https://github.com/nothings/stb) stb_image | `6b5799b` (v2.34), as Orbitals Together carries it | public domain or MIT (in the file) | `runtime/third_party/stb/stb_image.h`, unmodified |
| [Dear ImGui](https://github.com/ocornut/imgui) SDL3 and SDL_Renderer back ends | `v1.91.9` | MIT (`runtime/third_party/imgui/LICENSE.txt`) | `runtime/third_party/imgui/backends/imgui_impl_sdl3.*`, `imgui_impl_sdlrenderer3.*`, unmodified |

Not taken from MTF Recomp `abdf720` (the maintainer, 26/12/2026: take only what we need): its README and docs, its
`AGENTS.md` and `CONTRIBUTING.md`, its bundled CMake modules (`cmake/`), its workflows, `recomplauncher.json`, the Linux
bundle (`tools/make_linux_bundle.py`) and its developer build scripts (`tools/build_fork.py`, `build_stage1.py`,
`build_stage2.py`, `mtf_launcher.py`, `check_dump.py`, `build_xlate.py`).

## Binaries the build uses

MTF Recomp builds its release from the previous release's binaries, not from source: its Windows zip carries the
shader translator (`bin/xlate/dmsh_xlate.exe`: Ryujinx's shader compiler with nxnative's `dmsh_xlate` front end and
changes of MTF Recomp, all MIT, the changes not published), the C compiler (llvm-mingw 20261104), Python, Ninja, and
the libraries (`deps/`: SDL3, libvpx, Opus, zstd, libiconv, the Vulkan loader, libdatachannel and MbedTLS, from MSYS2
UCRT64 packages by its CMakeLists). Until we build them ourselves, this project takes the same binaries from
`MTF-Recomp-v1.0.2-Windows-x64.zip` of MTF Recomp's v1.0.2 release, pinned by its SHA-256 `c3c10c75dd7070350c744bbf4ab2fdc08d6926d04e6a926cdf0147afd3040e5f`.
The runtime itself is compiled in the CI with the full llvm-mingw 20261104
(`llvm-mingw-20261104-ucrt-x86_64.zip`, SHA-256 `552191b5754c49a5a20723276a6fc56541ea1922c4c50b7b669022333fc1b40f`): the
zip's `llvm/` is trimmed for the players' build of the game and has no C++ headers.

Steam's `steam_api64.dll` (Steamworks SDK 1.65, for Steam Remote Play Together) goes into the zip next to the program:
`tools/steamlib.py` takes it from the Steamworks.NET 2025.165.0 standalone archive (SHA-256
`9b86dda48b257013a350c8fea87edf3ab3f6f8fd6a812563fddec73fb1189fee`), whose copy is byte-identical to Valve's
(SHA-256 `e6d9bafb9a41e42fba7b21553db49f8719027af3f0deb23ff86cfc44d60e776d`), as MKW Together and Orbitals Together do.
