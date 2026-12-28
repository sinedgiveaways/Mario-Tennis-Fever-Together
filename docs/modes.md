# The game's modes and how friends join

Each mode of the main menu, how many players it takes, and how friends who are not in the room join it: by Steam
Remote Play Together ([remote-play.md](remote-play.md)) or from their browser ([browser-play.md](browser-play.md)).
Mode names are the French version's. ([Version française](modes.fr.md).) Every mode below was verified in the game by
the maintainer (27-28/12/2026).

```mermaid
flowchart TD
  M[Main menu]
  M --> A[Aventure: 1 player]
  M --> T[Tournoi, Double: 2 players]
  M --> C[Tours des épreuves, En coop: 2 players]
  M --> L[Jeu libre: Simple 1-2, Double 2-4]
  M --> S[Jeux spéciaux: Simple 1-2, Double 2-4]
  M --> D[Mode dynamique: disabled]
  M --> P2[Jeu en local: 2 to 4 PCs]
  M --> O[Jeu en ligne: opens Jeu en local]
  M --> G[GameShare: local or via GameChat]
  M --> R[Match classé: not supported]
  T --> Q[The question opens by itself: local players, Steam or a browser]
  C --> Q
  L --> RB[Character select: RB for more players, then Start]
  RB --> Q
  S --> RB
  O --> P2
  P2 --> LAN[Same network, or over the internet: F1, Create a game or Find a game, password or none]
  G --> BR[The browser stream starts: 1 to 3 friends from its link, each with their own view]
```

| Mode | Players | How friends join | State |
|---|---|---|---|
| Aventure | 1 | No one joins | Works |
| Tournoi, Double | 2 | The question opens by itself when the game asks for players | Works |
| Tours des épreuves, En coop | 2 | The question opens by itself | Works |
| Jeu libre, Simple | 1 to 2 | RB for more players, then Start: the question | Works (Jeu libre verified) |
| Jeu libre, Double | 2 to 4 | RB for more players, then Start: the question | Works (Jeu libre verified) |
| Jeux spéciaux, Simple | 1 to 2 | RB for more players, then Start: the question | Works (Jeu libre verified) |
| Jeux spéciaux, Double | 2 to 4 | RB for more players, then Start: the question | Works (Jeu libre verified) |
| Mode dynamique | – | – | Disabled, verified: it needs the console's motion controllers (with a PC controller only the d-pad answers there); a notice says so |
| Jeu en local | 2 to 4 PCs | Each PC runs its own game, the same versions of the game and of Mario Tennis Fever Together. Same network: the start screen offers to allow the game in Windows' firewall. Over the internet: F1 > Multiplayer > Jeu en local over the internet, Create a game (password or none) or Find a game | Works (verified on the same network and over the internet, with and without a password) |
| Jeu en ligne | 2 to 4 PCs | Opens Jeu en local, with a notice: the game's online play goes through Nintendo's servers, never reached here | Works (verified between two PCs over the internet) |
| GameShare, local or via GameChat | 2 to 4 | The browser stream starts and its link is copied; 1 to 3 friends open it, each with their own view and one controller. Only the host's first controller and the browsers play; Commandes dynamiques are off | Works (verified with two browser friends, Simple and Double) |
| Match classé | – | – | Not supported: a ranking needs a server, which the rules rule out |

## Notes

- **Jeu libre and Jeux spéciaux**: the player count at the bottom of the character select (LB and RB) can go above
  the controllers connected. Start (Menu on an Xbox controller) then opens the console's controller screen, so the
  question (the maintainer, 27/12/2026). Inviting first from F1 > Multiplayer works too.
- **Order of the players**: player 1 is the host's first controller, then friends in the order they came (Steam,
  browser), then the host's other controllers ([README](../README.md#playing-with-friends)).
- **Online modes**: nothing reaches Nintendo's servers ([AGENTS.md](../AGENTS.md)). The players' PCs find each other
  in a public list on Nostr's public relays and then talk directly ([internet/README.md](../internet/README.md)).
- **GameShare**: the host's PC runs the game for everyone, since the game has no guest side. Leaving GameShare stops
  the browser stream it started; one started from F1 stays.
