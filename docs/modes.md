# The game's modes and how friends join

Each mode of the main menu, how many players it takes, and how friends who are not in the room join it: by Steam
Remote Play Together ([remote-play.md](remote-play.md)) or from their browser ([browser-play.md](browser-play.md)).
Mode names are the French version's. ([Version française](modes.fr.md).) A first version, to be redrawn like MKW
Together's once everything works (the maintainer, 27/12/2026).

```mermaid
flowchart TD
  M[Main menu]
  M --> A[Aventure: 1 player]
  M --> T[Tournoi, Double: 2 players]
  M --> C[Tours des épreuves, En coop: 2 players]
  M --> L[Jeu libre: Simple 1-2, Double 2-4]
  M --> S[Jeux spéciaux: Simple 1-2, Double 2-4]
  M --> D[Mode dynamique: disabled]
  M --> P2[Jeu en local: phase 2]
  M --> P3[Match classé, Jeu en ligne, GameShare: phase 3]
  T --> Q[The question opens by itself: local players, Steam or a browser]
  C --> Q
  L --> RB[Character select: RB for more players, then Start]
  RB --> Q
  S --> RB
  P2 --> LAN[LAN between two PCs with the same game and launcher versions]
  P3 --> NET[The same over the internet: public games, with or without a password]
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
| Jeu en local | 2 PCs | Phase 2: a LAN between two PCs with the same game and launcher versions; the start screen offers to allow the game in Windows' firewall | Works (verified 27/12/2026, a match between two PCs) |
| Match classé, Jeu en ligne, GameShare | – | Phase 3: the LAN over the internet, public games with or without a password | Not built |

## Notes

- **Jeu libre and Jeux spéciaux**: the player count at the bottom of the character select (LB and RB) can go above
  the controllers connected. Start (Menu on an Xbox controller) then opens the console's controller screen, so the
  question (the maintainer, 27/12/2026). Inviting first from F1 > Multiplayer works too.
- **Order of the players**: player 1 is the host's first controller, then friends in the order they came (Steam,
  browser), then the host's other controllers ([README](../README.md#playing-with-friends)).
- **Phase 3**: Match classé and Jeu en ligne would go through our own play (the players' PCs, public games on Nostr),
  never Nintendo's servers ([AGENTS.md](../AGENTS.md)). A ranking would need a server of ours, which the rules rule out.
