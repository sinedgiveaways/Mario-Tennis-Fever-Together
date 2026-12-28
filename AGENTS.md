# Guide for coding agents

Every AI that works on this repository (Kiro, Claude, ChatGPT/Codex, Gemini, Copilot, Cursor and others) reads this
file first, then [the shared memory](docs/ai-memory.md). The memory is what one session leaves for the next, whichever
assistant runs it: nothing an AI learns elsewhere (its own chat history, another tool's notes) counts unless it is
written there.

## Shared workflow for all assistants

1. **Start** by reading `docs/ai-memory.md`, then the README of each folder you touch. Check the actual branch, commit
   and working tree before relying on anything the memory says: it may describe an older state.
2. **Reply to the maintainer in French** unless asked otherwise. State important assumptions and what would prove
   success. Ask only when an unresolved choice changes the outcome.
3. **Record lasting findings** in `docs/ai-memory.md`, in the same change as the code: a decision of the maintainer, a
   cause found, a fix verified, an approach ruled out, a test the maintainer ran. Follow the template at the end of
   the memory. Skip routine chats and duplicates. Mark an outdated entry with a pointer to the new one instead of
   deleting it.
4. **Never put secrets in the repository or the memory**: no tokens, keys, passwords, personal data, session links or
   invitation codes. Logs and captures the maintainer shares go in the private analysis repository (the memory's
   « Échanger des données »), never in this repository.
5. **Preserve other people's edits.** If a file, a tool or Git access is missing, say which one and work from the
   evidence you have.

## Conventions

- Conventional Commits in English (`feat(scope): ...`, `fix(scope): ...`, `docs: ...`).
- Work on a branch and merge into `main` by pull request. Say in the pull request that the change was AI-assisted and
  what was tested.
- A fix or a feature brings the test that fails without it, or the commit says why not in a `No-test: <reason>` line.
- Every folder has a `README.md` that names each of its files; a change that adds, moves or removes a file updates it
  in the same commit. `python tools/docs/check.py` checks it, and the links of the .md files.
- `python tools/check_content.py` refuses anything that looks like game content; the hook runs it on each commit
  (`git config core.hooksPath .githooks`).
- No test build that bundles several changes before the maintainer's go (« top »).

## What this is

A static recompilation of Mario Tennis Fever (Nintendo Switch 2, update 1.1.1 / `v327680`) to Windows x86-64, built
on each player's PC from their own copy of the game, for playing with friends, as MKW Together and Orbitals Together
do for their games. The game's AArch64 code becomes C, a runtime replaces the console, and the renderer goes through
Vulkan.

## Hard rules

- **No emulation.** No CPU interpreter or JIT, no GPU emulation below NVN. If a fix seems to need one, it is the
  wrong fix.
- **Nothing of the game in git.** No game code, assets, keys or anything generated from them (C, SPIR-V, dumps,
  screenshots of the game). Generated output lives in `build/`. Exceptions: the project's logo
  (`runtime/ui/launcher/images/logo.png`, `runtime/mtf.ico`), the maintainer's own drawing, not taken from the game
  (the maintainer, 26/12/2026), and the start screen's picture (`runtime/ui/launcher/images/background.jpg`), which the
  maintainer gave for it as MKW Together and Orbitals Together have theirs (28/12/2026).
- **No keys, no decryption.** Setup reads only an already decrypted dump (folders, `.nup`). Formats that need console
  keys (NSP, XCI, NCA, NSZ, XCZ) are not accepted, nor code that asks for keys or a tool that decrypts with them.
  No instructions on how to dump or obtain the game.
- **Never Nintendo's servers.** Nothing talks to Nintendo's online services (NPLN, matchmaking, friends,
  leaderboards) or uses a console's account, certificates or keys. The game's online modes (Match classé, Jeu en
  ligne) may go through our own play instead: the players' PCs and public games on Nostr, as below (the maintainer,
  27/12/2026: « on peut la changer vu que c'est notre projet »). No game server or relay run by this project.
- **Playing with friends over the internet is ours**, as in MKW Together and Orbitals Together: the players' PCs reach
  each other directly, set up by codes they exchange or by public games listed on Nostr's public relays (the shared
  `internet/lan_lobby.cjs`), with a public STUN server only to learn each PC's address; also Steam Remote Play
  Together and the browser stream. Only the players' own games are reached.
- **Take only what we need from MTF Recomp.** [rafael-fj/mtf-recompiled](https://github.com/rafael-fj/mtf-recompiled)
  (MIT) is not forked: each piece we take is chosen, adapted, and cited with its source and commit in the code and in
  `docs/research.md` (the maintainer, 26/12/2026).
- **Licenses.** The project is GPL-3.0-or-later ([LICENSE](LICENSE)): anyone may take it and make it better, as long
  as what they publish stays open for everyone (the maintainer, 26/12/2026). Copy code only from GPL-3.0-compatible
  projects (MIT, BSD, Apache-2.0, LGPL, GPL-2.0-or-later, GPL-3.0), keeping their headers and citing source and
  commit in the code and in `docs/research.md`. From GPL-2.0-only and unlicensed projects, ideas only.
- **Sharing with MKW Together (MIT).** Code written by the maintainer, or for him by an AI, may also go to MKW Together
  and `bibliotheque-commune` under MIT, as for Orbitals Together; code from anyone else stays here.
- **The shared library is a synchronised copy.** Files shared with MKW Together and Orbitals Together come from the
  private `sinedgiveaways/bibliotheque-commune` through its `tools/sync.py`, never edited here alone; per-project
  settings live beside them (`common_config.h`).
- **Console defaults.** Settings for weaker hardware are options; the default is what the console does.
- **Fix, don't disable.** A feature that causes a bug is fixed where it breaks, not switched off.
- **Release notes** name no build and do not mention RecompLauncher's Developer tab (the maintainer).
