# Les modes du jeu et comment les amis les rejoignent

Chaque mode du menu principal, son nombre de joueurs, et comment des amis qui ne sont pas dans la pièce le rejoignent :
par Steam Remote Play Together ([remote-play.fr.md](remote-play.fr.md)) ou depuis leur navigateur
([browser-play.fr.md](browser-play.fr.md)). ([English version](modes.md).) Une première version, à refaire comme celle
de MKW Together quand tout marchera (le mainteneur, 27/12/2026).

```mermaid
flowchart TD
  M[Menu principal]
  M --> A[Aventure : 1 joueur]
  M --> T[Tournoi, Double : 2 joueurs]
  M --> C[Tours des épreuves, En coop : 2 joueurs]
  M --> L[Jeu libre : Simple 1-2, Double 2-4]
  M --> S[Jeux spéciaux : Simple 1-2, Double 2-4]
  M --> D[Mode dynamique : à désactiver]
  M --> P2[Jeu en local : phase 2]
  M --> P3[Match classé, Jeu en ligne, GameShare : phase 3]
  T --> Q[La question s'ouvre seule : joueurs locaux, Steam ou navigateur]
  C --> Q
  L --> F1[Inviter d'abord par F1 > Multiplayer, puis entrer dans le mode]
  S --> F1
  P2 --> LAN[LAN entre deux PC ayant les mêmes versions du jeu et du lanceur]
  P3 --> NET[La même chose par Internet : parties publiques, avec ou sans mot de passe]
```

| Mode | Joueurs | Comment les amis rejoignent | État |
|---|---|---|---|
| Aventure | 1 | Personne ne rejoint | Marche |
| Tournoi, Double | 2 | La question s'ouvre seule quand le jeu demande des joueurs | Marche |
| Tours des épreuves, En coop | 2 | La question s'ouvre seule | Marche |
| Jeu libre, Simple | 1 à 2 | Inviter par F1 > Multiplayer avant d'entrer | Marche |
| Jeu libre, Double | 2 à 4 | Inviter par F1 > Multiplayer avant d'entrer | Marche |
| Jeux spéciaux, Simple | 1 à 2 | Inviter par F1 > Multiplayer avant d'entrer | Marche |
| Jeux spéciaux, Double | 2 à 4 | Inviter par F1 > Multiplayer avant d'entrer | Marche |
| Mode dynamique | – | – | À désactiver : il demande les manettes à détection de mouvement de la console, et une manette Xbox ne peut plus en sortir |
| Jeu en local | 2 PC | Phase 2 : un LAN entre deux PC ayant les mêmes versions du jeu et du lanceur | Pas fait |
| Match classé, Jeu en ligne, GameShare | – | Phase 3 : le LAN par Internet, parties publiques avec ou sans mot de passe | Pas fait |

## Remarques

- **Jeu libre et Jeux spéciaux** n'ouvrent jamais l'écran des manettes de la console : ils prennent les manettes déjà
  là. Le nombre de joueurs en bas de l'écran des personnages (LB et RB) peut dépasser les manettes branchées : les
  joueurs en trop attendent alors qu'une manette les rejoigne. Une invitation automatique à cet endroit est à l'étude.
- **Ordre des joueurs** : joueur 1 = la première manette de l'hôte, puis les amis dans l'ordre d'arrivée (Steam,
  navigateur), puis les autres manettes de l'hôte ([README](../README.md#playing-with-friends)).
- **Phase 3** : Match classé et Jeu en ligne passeraient par notre système (les PC des joueurs, les parties publiques
  sur Nostr), jamais par les serveurs de Nintendo ([AGENTS.md](../AGENTS.md)). Un classement demanderait un serveur à
  nous, que les règles excluent.
