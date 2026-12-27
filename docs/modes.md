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
  M --> D[Mode dynamique: to be disabled]
  M --> P2[Jeu en local: phase 2]
  M --> P3[Match classé, Jeu en ligne, GameShare: phase 3]
  T --> Q[The question opens by itself: local players, Steam or a browser]
  C --> Q
  L --> F1[Invite first, from F1 > Multiplayer, then enter the mode]
  S --> F1
  P2 --> LAN[LAN between two PCs with the same game and launcher versions]
  P3 --> NET[The same over the internet: public games, with or without a password]
```

| Mode | Players | How friends join | State |
|---|---|---|---|
| Aventure | 1 | No one joins | Works |
| Tournoi, Double | 2 | The question opens by itself when the game asks for players | Works |
| Tours des épreuves, En coop | 2 | The question opens by itself | Works |
| Jeu libre, Simple | 1 to 2 | Invite from F1 > Multiplayer before entering | Works |
| Jeu libre, Double | 2 to 4 | Invite from F1 > Multiplayer before entering | Works |
| Jeux spéciaux, Simple | 1 to 2 | Invite from F1 > Multiplayer before entering | Works |
| Jeux spéciaux, Double | 2 to 4 | Invite from F1 > Multiplayer before entering | Works |
| Mode dynamique | – | – | To be disabled: it needs the console's motion controllers, and an Xbox controller cannot leave it |
| Jeu en local | 2 PCs | Phase 2: a LAN between two PCs with the same game and launcher versions | Not built |
| Match classé, Jeu en ligne, GameShare | – | Phase 3: the LAN over the internet, public games with or without a password | Not built |

## Notes

- **Jeu libre and Jeux spéciaux** never open the console's controller screen: they take the controllers already
  there. The player count at the bottom of the character select (LB and RB) can go above the controllers connected:
  the extra players' panels then wait for a controller to join. An automatic invitation there is being studied.
- **Order of the players**: player 1 is the host's first controller, then friends in the order they came (Steam,
  browser), then the host's other controllers ([README](../README.md#playing-with-friends)).
- **Phase 3**: Match classé and Jeu en ligne would go through our own play (the players' PCs, public games on Nostr),
  never Nintendo's servers ([AGENTS.md](../AGENTS.md)). A ranking would need a server of ours, which the rules rule out.
