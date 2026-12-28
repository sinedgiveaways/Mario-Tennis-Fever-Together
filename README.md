# Mario Tennis Fever Together

Mario Tennis Fever (Nintendo Switch 2) on PC, for playing with friends: a static recompilation for Windows, built from
**your own copy of the game**. Private, in preparation: nothing to download yet.

The base comes from [MTF Recomp](https://github.com/rafael-fj/mtf-recompiled) (MIT): only what this project needs,
cited in [docs/research.md](docs/research.md).

## Playing with friends

Four ways, none through Nintendo's servers (every mode: [docs/modes.md](docs/modes.md)):

- **Your PC for everyone**: friends who are not in the room join local multiplayer by **Steam Remote Play Together**
  ([docs/remote-play.md](docs/remote-play.md)) or from their **browser** ([docs/browser-play.md](docs/browser-play.md)),
  up to four players with your own controllers. Player 1 is your first controller, then your friends in the order they
  came, then your other controllers. When a mode asks for players, a question offers local players, Steam or a browser.
  In **Jeu libre** and **Jeux spéciaux**, raise the number of players with RB on the character select, then press Start
  (Menu on an Xbox controller): the same question comes. You can also invite your friends first, from F1 > Multiplayer.
- **GameShare** (local or via GameChat): the game's own mode for friends without the game. Choosing it starts the
  browser stream and copies its link: 1 to 3 friends open it, and each sees their own view and plays their own
  character with one controller. Steam guests and your second controller do not play in GameShare, and leaving it
  stops the stream. Button controls only: Commandes dynamiques are turned off.
- **Jeu en local**: each friend runs their own game on their own PC, on the same network (up to 4 PCs, the same
  versions of the game and of Mario Tennis Fever Together). The start screen offers to allow the game in Windows'
  firewall.
- **Jeu en local over the internet**: the same between PCs anywhere. In F1 > Multiplayer > Jeu en local over the
  internet, the host types a player name and a password (or none) and clicks **Create a game**; the others click **Find
  a game**, then **Join**, with the password when the game asks one. Then everyone opens Jeu en local, or **Jeu en
  ligne**, which leads to Jeu en local here ([internet/README.md](internet/README.md)).

Match classé is not supported: a ranking would need a server, and this project runs none.

## The repository

| File or folder | What it is |
|---|---|
| `recomp/` | The recompiler: the game's AArch64 code to C, run on the player's PC |
| `runtime/` | The host runtime that replaces the console under the lifted code |
| `profiles/` | What is specific to Mario Tennis Fever 1.1.1 |
| `installer/` | The setup's steps that build the game from the player's .nup (from MTF Recomp; the start screen runs them) |
| `internet/` | Jeu en local over the internet: the helper that links the players' PCs and its public list |
| `tools/` | Tools for the setup, the release and diagnostics |
| `tests/` | Tests |
| `licenses/` | Licence texts of the third-party code and tools |
| `CMakeLists.txt` | The build of the runtime and the game (its list of runtime sources is also read by the setup) |
| `config.example.toml` | Example of `config.local.toml`, a developer's paths to their own game files (git-ignored) |
| `VERSION` | The version |
| `THIRD_PARTY_NOTICES.md` | Per-file notices of the code MTF Recomp took from other projects |
| `LICENSE` | The GPL-3.0 |
| `.githooks/` | Git hooks (`git config core.hooksPath .githooks`) |
| `.gitattributes`, `.gitignore` | Git settings: line endings; nothing of the game or of the build is committed |

## For AI assistants

Every AI reads [AGENTS.md](AGENTS.md) first, then the shared memory [docs/ai-memory.md](docs/ai-memory.md), and writes
what it establishes there. The files of each tool all point to those two.

| File | Read by |
|---|---|
| `AGENTS.md` | Kiro, ChatGPT/Codex, Cursor, Jules and the tools that follow the AGENTS.md convention: the common rules |
| `CLAUDE.md` | Claude Code |
| `GEMINI.md` | Gemini CLI |
| `.github/copilot-instructions.md` | GitHub Copilot |
| `.cursorrules` | Cursor (old format) |
| `.kiro/steering/shared-memory.md` | Kiro |
| `docs/` | The documentation, with the shared memory ([docs/README.md](docs/README.md)) |
