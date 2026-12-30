# Mario Tennis Fever Together

<a href="https://recomplauncher.com/game/mario-tennis-fever-together"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
<a href="https://recompstore.com/dev/sinedgiveaways"><img alt="Verified developer on RecompStore" src="https://recompstore.com/assets/press/verified-dark.svg" height="48"></a>

**English** · [Français](README.fr.md)

**Mario Tennis Fever on PC, with your friends: on one PC, with GameShare, Steam Remote Play Together, in a friend's
browser, or in Jeu en local between PCs, also over the internet.**

Mario Tennis Fever Together is a static recompilation of Mario Tennis Fever (Nintendo Switch 2) for Windows: the game's
code is recompiled for PC from **your own copy of the game**, and it renders through Vulkan. There is no emulator and no
game file in this repository.

- Current version: **1.0.0** ([download](https://github.com/sinedgiveaways/Mario-Tennis-Fever-Together/releases/latest))
- Supported game: **Mario Tennis Fever with update 1.1.1**
- System: Windows 10 or 11, 64-bit

This repository holds the full source code: anyone can fork it to improve it ([see part
11](#11-fork-and-improve-the-project)). Development, test builds and bug reports happen here too. The base comes from
[MTF Recomp](https://github.com/rafael-fj/mtf-recompiled) (MIT): only what this project needs, cited in
[docs/research.md](docs/research.md).

---

## Contents

1. [What you need](#1-what-you-need)
2. [Download the build](#2-download-the-build)
3. [Install and set up the game](#3-install-and-set-up-the-game)
4. [Features](#4-features)
5. [Jeu en local, also over the internet](#5-jeu-en-local-also-over-the-internet)
6. [GameShare](#6-gameshare)
7. [Local play with remote friends: Steam Remote Play Together](#7-local-play-with-remote-friends-steam-remote-play-together)
8. [Online play in a browser](#8-online-play-in-a-browser)
9. [The F1 menu](#9-the-f1-menu)
10. [If something goes wrong](#10-if-something-goes-wrong)
11. [Fork and improve the project](#11-fork-and-improve-the-project)
12. [Patch notes](#12-patch-notes)
- [Together games](#together-games)

---

## 1. What you need

- A PC with **Windows 10 or 11 (64-bit)** and an x86-64 processor with **AVX2**.
- A **Vulkan 1.3 graphics card** (NVIDIA, AMD or a recent Intel) with its latest drivers.
- **Your own copy of Mario Tennis Fever with update 1.1.1**, dumped from your Switch 2:
  - either a **`.nup`** file;
  - or the **`exefs`** and **`romfs`** folders.

  The game is not provided and never will be: you must own it and dump it yourself.
- To play with friends through Steam: **Steam** installed and signed in ([part 7](#7-local-play-with-remote-friends-steam-remote-play-together)).
  GameShare, online play in a browser and Jeu en local over the internet need nothing more (parts
  [5](#5-jeu-en-local-also-over-the-internet), [6](#6-gameshare) and [8](#8-online-play-in-a-browser)).

## 2. Download the build

Download `mario-tennis-fever-together-1.0.0-windows-x64.zip` from the [latest release](https://github.com/sinedgiveaways/Mario-Tennis-Fever-Together/releases/latest) and unpack it
into a folder. Or install the game from [RecompLauncher](https://recomplauncher.com) ([part 3](#3-install-and-set-up-the-game)).

A build is one folder, for example `C:\Users\<you>\Downloads\Mtf-together`. Avoid `C:\Program Files`: the program writes
its files into its own folder.

| File | What it is |
|---|---|
| `Mtf-together.exe` | the start screen and the game |
| `steam_api64.dll` | Steam's library, **needed for Remote Play Together** |
| `setup/` | the tools that prepare the game on your machine |
| `internet/` | Jeu en local over the internet: its helper (Node.js and node-datachannel) |

## 3. Install and set up the game

The setup runs **once**, on your PC, from the start screen.

1. Run **`Mtf-together.exe`**. The start screen opens.
2. Open **Game files** and pick your copy of the game (**Choose the .nup**, or **Choose a folder** that holds `exefs`
   and `romfs`).
3. Press **Set up**. The start screen shows each step: the game's code is recompiled for your PC and its shaders
   translated for your graphics card. The first setup takes a while; nothing of the game is sent anywhere.
4. When it is done, go back to the start screen and press **Play**.

In the game, **F1** opens the settings menu ([part 9](#9-the-f1-menu)). New builds install themselves: the start screen
offers each one, and the setup then redoes only what changed. The start screen also offers to allow the game in
Windows' firewall, for Jeu en local.

**With [RecompLauncher](https://recomplauncher.com)**: add the game, pick your `.nup` (or the folder) when it asks, and
it runs the same setup by itself; tick **NVIDIA DLSS** there if you want it. **Play** then opens the game straight
away, and RecompLauncher installs the new versions. The game, its settings, saves and logs are in the `recompdata`
folder of the game's folder, which RecompLauncher keeps through updates and backs up.

## 4. Features

### Playing together
- **Up to 4 players on one PC**, one controller each.
- **Jeu en local** between PCs, each running its own game: on one network, or **over the internet** with a public list
  of games and a password or none, up to 4 PCs, with no VPN and no server. The game's **Jeu en ligne** leads there
  ([part 5](#5-jeu-en-local-also-over-the-internet)).
- **GameShare**, local or via GameChat: up to 3 friends without the game join from a link, each with **their own
  view** ([part 6](#6-gameshare)).
- **Steam Remote Play Together**: your friends join the local game from Steam, without owning the game ([part 7](#7-local-play-with-remote-friends-steam-remote-play-together)).
- **Online play in a browser**: up to 3 friends play from a plain link, with their controller or their phone's touch
  screen ([part 8](#8-online-play-in-a-browser)).
- Nothing goes through Nintendo's servers. Match classé is not supported: a ranking would need a server, and this
  project runs none.

### Controllers
- **Xbox, PlayStation and Switch controllers**, the button layout by the labels or by position, rumble, motion, and
  the game's button icons for the controller in use.
- The keyboard drives the F1 menu only; every player needs a controller.

### Picture
- **Output up to 8K**, the 3D resolution from 50 to 200 %, **NVIDIA DLAA and DLSS** (optional, downloaded by the
  setup), AMD FSR 1, SMAA and FXAA.
- **Wide screens** (21:9 and 32:9), the field of view, **HDR**, colour presets.
- A frame rate limit from 30 to 120 frames a second, or your monitor's.

### Comfort
- **Profiles**, as on a console: **Profile** on the start screen gives each player of the PC their own name and save;
  the game shows that name.
- The game's 14 languages; the F1 menu in English or French.
- **Automatic updates**: the start screen offers the new build and installs it.
- Mode dynamique and GameShare's Commandes dynamiques are turned off: they need the console's motion controllers.

## 5. Jeu en local, also over the internet

Each player plays on their own PC, with their screen and controller. Mario Tennis Fever Together must be installed and
set up on each PC ([part 3](#3-install-and-set-up-the-game)), with the same version of the program and of the game.

### On the PCs of one network

1. If Windows asks whether the game may use the network, allow it (the start screen offers to add the rule).
2. In the main menu, pick **Jeu en local** on each PC. One PC hosts the room, the others join it, up to 4 PCs.

### Over the internet

The same between PCs on different networks, up to 4 PCs (the host and 3 friends), with no VPN and no server.

1. The host opens **F1 > Multiplayer > Jeu en local over the internet**, types a **player name**, and a **password**
   if they want one (empty: none), then clicks **Create a game**. A notice says the game is in the list.
2. Each friend opens the same section and clicks **Find a game**. The host's game shows with its name and its places
   ("password" beside it when it asks one). They type the password if there is one and click **Join**. A notice says when
   they are connected.
3. Everyone picks **Jeu en local** (or **Jeu en ligne**, which leads there) in the main menu, then the host creates the
   room and the others join it.

- The host's list shows each player with their ping, and **Kick**.
- The list goes through Nostr's public relays, with no sign-up. It holds no address; players who join each other see
  the other PC's IP address. A public STUN server only tells each PC its own address, and no game data goes through it.
- Windows may ask to let `node.exe` (the helper in the `internet` folder) use the network: allow it.

## 6. GameShare

The game's own mode for friends who do not have it: your PC runs the match for everyone, and each friend sees their
own view. **Your friends only need a browser** (Chrome, Edge or Firefox, also on a phone).

1. In the main menu, pick **GameShare**. The browser stream starts by itself: a few seconds later a notice gives the
   link, already copied. **Send it to your friends**, up to 3.
2. Pick **Jouer en local** or **Jouer via GameChat** (both work the same here), then **Commandes par boutons**.
3. The game waits until a friend has opened the link (**B** cancels). Then pick **Joueur individuel** or **Joueurs en
   équipe**, **Simple** or **Double**, and play.

- Each friend plays with one controller (or the phone's touch controls) and sees their own side of the court.
- In GameShare only your first controller and the friends of the link play: Steam guests and your other controllers
  wait until you leave it.
- Leaving GameShare for the main menu stops the browser stream it started.

## 7. Local play with remote friends: Steam Remote Play Together

Steam streams the game's picture and sound to your friends, and their controllers become players 2, 3 and 4. **Your
friends do not need the game**, only Steam, the Steam Link app, or a browser with a guest link.

The game presents itself to Steam as a game of your library that supports Remote Play Together: **RetroArch** by
default (App ID `1118310`, free). Your friends therefore see that game's name in Steam.

### Once: the setup

1. **The Steam game used as the identity**: install RetroArch (or another game whose Steam page says "Remote Play
   Together") in Steam, and pick its App ID in **F1 > Multiplayer > Steam Remote Play Together > Steam App ID**. It
   applies at the next start.
2. **Start it from Steam**, so that your friends' controllers reach the game: in your library, right-click that game >
   **Properties** > **General** > **Launch options**, then enter the path of `Mtf-together.exe` in quotes, followed by
   `%command%`:

   ```
   "C:\Users\<you>\Downloads\Mtf-together\Mtf-together.exe" %command%
   ```

   Clear the launch options to get the real game back. A "non-Steam game" shortcut does not work.

### Each time you play

1. Press **Play** on that game in Steam.
2. Pick a mode for several players: when a controller is missing, the game asks how the other players join. Pick
   **Steam Remote Play Together** and invite your friends (or **F1 > Multiplayer > Invite friends**, or **Copy guest
   link** for a friend who is not on your friends list). In **Jeu libre** and **Jeux spéciaux**, raise the number of
   players with RB on the character select, then press Start (Menu on an Xbox controller).
3. Once your friends have joined and pressed a button on their controller, pick the mode again.

Player 1 is your first controller, then your friends in the order they came, then your other controllers. The detailed
guide: [docs/remote-play.md](docs/remote-play.md).

## 8. Online play in a browser

The game is streamed to your friends' browser through a Cloudflare link. **Your friends only need a browser** (Chrome,
Edge or Firefox, also on a phone): no Steam, no game. On your side there is nothing to set up: no port to open.

1. **F1 > Multiplayer > Online play in a browser > Start and copy the link**, or pick a mode for several players, then
   **A friend in a browser**. The first time, `cloudflared.exe` (55 MB, Cloudflare's official program, checked) is
   downloaded next to `Mtf-together.exe`.
2. A few seconds later, a notice says the link is copied. **Send it to your friends**, up to 3 on the same link.
3. Each friend opens the link and presses a button on their controller (or uses the touch controls on a phone): they
   become the next free player.

- **Quality** (F1 > Multiplayer, under the stream): 480p to 1080p, 2 to 12 Mb/s, 30 or 60 frames a second; 720p,
  4.5 Mb/s and 30 frames a second by default. A friend whose link is slower goes down alone.
- **The link is the key**: anyone who has it can join while the stream runs. **Stop** ends it, and so does quitting
  the game.
- The detailed guide: [docs/browser-play.md](docs/browser-play.md).

## 9. The F1 menu

Open the menu with **F1**. Each setting starts from what the console does; the lighter settings are for less powerful
PCs. The line under each setting says what it does and when it applies.

| Tab | What is in it |
|---|---|
| **Screen** | window mode and size, graphics card, presentation, frame rate limit, performance overlay |
| **Graphics** | output resolution, wide screens, field of view, 3D resolution, quality preset, DLAA and DLSS, FSR 1, SMAA, colours, HDR |
| **Game** | the game's language, TV or handheld mode; whether this save still earns achievements |
| **Sound** | volume, speakers (stereo or 5.1) |
| **Controls** | button layout and icons, rumble, motion, stick dead zone, remapping |
| **Multiplayer** | **Steam Remote Play Together**; **Online play in a browser**; **Jeu en local over the internet** |
| **Menu** | the menu's language |
| **Advanced** | the engine's troubleshooting settings |
| **Together** | our three games, MKW Together, Orbitals Together and Mario Tennis Fever Together, each with the link to its GitHub page |

## 10. If something goes wrong

Open an [issue](https://github.com/sinedgiveaways/Mario-Tennis-Fever-Together/issues) and attach the logs of the
game's `logs` folder:

- `mtf-together-<date>.log` (the game) and `mtf-together-launcher-<date>.log` (the start screen);
- `setup-<date>.log` (the setup);
- `inet.log` for Jeu en local over the internet.

Say what you were doing, and add a screenshot or a video if you can.

## 11. Fork and improve the project

Anyone can **fork** this repository (the **Fork** button at the top of the page), change the code and publish their own
version, under the GPL-3.0-or-later: what you publish stays open for everyone.

- **The source code** is in this repository:

  | File or folder | What it is |
  |---|---|
  | `recomp/` | The recompiler: the game's AArch64 code to C, run on the player's PC |
  | `runtime/` | The host runtime that replaces the console under the lifted code |
  | `profiles/` | What is specific to Mario Tennis Fever 1.1.1 |
  | `installer/` | The setup's steps that build the game from the player's .nup (from MTF Recomp; the start screen runs them) |
  | `internet/` | Jeu en local over the internet: the helper that links the players' PCs and its public list |
  | `tools/` | Tools for the setup, the release and diagnostics |
  | `tests/` | Tests |
  | `docs/` | The documentation, with the shared memory ([docs/README.md](docs/README.md)) |
  | `licenses/` | Licence texts of the third-party code and tools |
  | `CMakeLists.txt` | The build of the runtime and the game (its list of runtime sources is also read by the setup) |
  | `config.example.toml` | Example of `config.local.toml`, a developer's paths to their own game files (git-ignored) |
  | `VERSION` | The version |
  | `THIRD_PARTY_NOTICES.md` | Per-file notices of the code MTF Recomp took from other projects |
  | `LICENSE` | The GPL-3.0 |
  | `README.md`, `README.fr.md` | This page, in English and French |
  | `.githooks/` | Git hooks (`git config core.hooksPath .githooks`) |
  | `.gitattributes`, `.gitignore` | Git settings: line endings; nothing of the game or of the build is committed |

- **Before changing anything**, read [AGENTS.md](AGENTS.md): no emulation, **no game file in git**, GPL-3.0-compatible
  licenses only, the console's behaviour by default, and a test for each fix.
- **Propose an improvement here**: open a pull request from your fork. The improvements taken are tried in a test
  build first.
- **The AI assistants** read [AGENTS.md](AGENTS.md) first, then the shared memory
  [docs/ai-memory.md](docs/ai-memory.md), and write what they establish there. The files of each tool all point to
  those two:

  | File | Read by |
  |---|---|
  | `AGENTS.md` | Kiro, ChatGPT/Codex, Cursor, Jules and the tools that follow the AGENTS.md convention: the common rules |
  | `CLAUDE.md` | Claude Code |
  | `GEMINI.md` | Gemini CLI |
  | `.github/copilot-instructions.md` | GitHub Copilot |
  | `.cursorrules` | Cursor (old format) |
  | `.kiro/steering/shared-memory.md` | Kiro |

---

## 12. Patch notes

- **1.0.0** (28/12/2026): the first public version. Everything below, and: **RecompLauncher** (the game, its settings
  and saves in `recompdata`), **profiles** with their own name and save, the start screen's new picture, the F1
  menu's **Together** tab with our three games.

Before 1.0.0, the test builds, newest first:

- **28/12/2026**: **GameShare** through the browser link, each friend with their own view; **Jeu en ligne** leads to
  Jeu en local; the password of Jeu en local over the internet fixed; the F1 menu's new colours.
- **27/12/2026**: **Jeu en local** between PCs on one network, then **over the internet** with a public list of games;
  the firewall rule from the start screen; Steam Remote Play Together and online play in a browser.

---

## Together games

Our three games, to play with your friends:

**MKW Together**\
https://github.com/sinedgiveaways/mkw-remote-together

**Orbitals Together**\
https://github.com/sinedgiveaways/Orbitals-Together

**Mario Tennis Fever Together**\
https://github.com/sinedgiveaways/Mario-Tennis-Fever-Together

---

## License and origin

Mario Tennis Fever Together is free software under the **GPL-3.0-or-later** (see [LICENSE](LICENSE)).

It is developed by sinedgiveaways with the help of the Kiro AI assistant. It started from
[MTF Recomp](https://github.com/rafael-fj/mtf-recompiled) by rafael-fj (MIT), from which only what this project needs is
taken, each piece cited in [docs/research.md](docs/research.md). Multiplayer code comes from MKW Together and Orbitals
Together, the maintainer's other projects.

Mario Tennis Fever is the property of Nintendo. This project is neither affiliated with nor endorsed by Nintendo,
Camelot, Valve or Cloudflare. No game data is distributed: you must own the game.
