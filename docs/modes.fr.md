# Les modes du jeu et comment les amis les rejoignent

Chaque mode du menu principal, son nombre de joueurs, et comment des amis qui ne sont pas dans la pièce le rejoignent :
par Steam Remote Play Together ([remote-play.fr.md](remote-play.fr.md)) ou depuis leur navigateur
([browser-play.fr.md](browser-play.fr.md)). ([English version](modes.md).) Chaque mode ci-dessous a été vérifié en jeu
par le mainteneur (27-28/12/2026).

```mermaid
flowchart TD
  M[Menu principal]
  M --> A[Aventure : 1 joueur]
  M --> T[Tournoi, Double : 2 joueurs]
  M --> C[Tours des épreuves, En coop : 2 joueurs]
  M --> L[Jeu libre : Simple 1-2, Double 2-4]
  M --> S[Jeux spéciaux : Simple 1-2, Double 2-4]
  M --> D[Mode dynamique : désactivé]
  M --> P2[Jeu en local : 2 à 4 PC]
  M --> O[Jeu en ligne : ouvre le Jeu en local]
  M --> G[GameShare : en local ou via GameChat]
  M --> R[Match classé : non pris en charge]
  T --> Q[La question s'ouvre seule : joueurs locaux, Steam ou navigateur]
  C --> Q
  L --> RB[Écran des personnages : RB pour plus de joueurs, puis Start]
  RB --> Q
  S --> RB
  O --> P2
  P2 --> LAN[Même réseau, ou par Internet : F1, Créer une partie ou Trouver une partie, mot de passe ou aucun]
  G --> BR[Le partage navigateur démarre : 1 à 3 amis par son lien, chacun avec sa vue]
```

| Mode | Joueurs | Comment les amis rejoignent | État |
|---|---|---|---|
| Aventure | 1 | Personne ne rejoint | Marche |
| Tournoi, Double | 2 | La question s'ouvre seule quand le jeu demande des joueurs | Marche |
| Tours des épreuves, En coop | 2 | La question s'ouvre seule | Marche |
| Jeu libre, Simple | 1 à 2 | RB pour plus de joueurs, puis Start : la question | Marche (vérifié en Jeu libre) |
| Jeu libre, Double | 2 à 4 | RB pour plus de joueurs, puis Start : la question | Marche (vérifié en Jeu libre) |
| Jeux spéciaux, Simple | 1 à 2 | RB pour plus de joueurs, puis Start : la question | Marche (vérifié en Jeu libre) |
| Jeux spéciaux, Double | 2 à 4 | RB pour plus de joueurs, puis Start : la question | Marche (vérifié en Jeu libre) |
| Mode dynamique | – | – | Désactivé, vérifié : il demande les manettes à détection de mouvement de la console (avec une manette PC seule la croix y répond) ; un message le dit |
| Jeu en local | 2 à 4 PC | Chaque PC fait tourner son jeu, avec les mêmes versions du jeu et de Mario Tennis Fever Together. Même réseau : le lanceur propose d'autoriser le jeu dans le pare-feu de Windows. Par Internet : F1 > Multiplayer > Jeu en local par Internet, Créer une partie (mot de passe ou aucun) ou Trouver une partie | Marche (vérifié sur le même réseau et par Internet, avec et sans mot de passe) |
| Jeu en ligne | 2 à 4 PC | Ouvre le Jeu en local, avec un message : le jeu en ligne du jeu passe par les serveurs de Nintendo, jamais contactés ici | Marche (vérifié entre deux PC par Internet) |
| GameShare, en local ou via GameChat | 2 à 4 | Le partage navigateur démarre et son lien est copié ; 1 à 3 amis l'ouvrent, chacun avec sa vue et une manette. Seuls la première manette de l'hôte et les navigateurs jouent ; les commandes dynamiques sont désactivées | Marche (vérifié avec deux amis du navigateur, Simple et Double) |
| Match classé | – | – | Non pris en charge : un classement demande un serveur, que les règles excluent |

## Remarques

- **Jeu libre et Jeux spéciaux** : le nombre de joueurs en bas de l'écran des personnages (LB et RB) peut dépasser
  les manettes branchées. Start (Menu sur une manette Xbox) ouvre alors l'écran des manettes de la console, donc la
  question (le mainteneur, 27/12/2026). Inviter d'abord par F1 > Multiplayer marche aussi.
- **Ordre des joueurs** : joueur 1 = la première manette de l'hôte, puis les amis dans l'ordre d'arrivée (Steam,
  navigateur), puis les autres manettes de l'hôte ([README](../README.md#playing-with-friends)).
- **Modes en ligne** : rien ne passe par les serveurs de Nintendo ([AGENTS.md](../AGENTS.md)). Les PC des joueurs se
  trouvent dans une liste publique sur les relais publics de Nostr, puis se parlent directement
  ([internet/README.md](../internet/README.md)).
- **GameShare** : le PC de l'hôte fait tourner le jeu pour tous, car le jeu n'a pas de côté invité. Quitter GameShare
  arrête le partage navigateur qu'il avait démarré ; un partage lancé depuis F1 reste.
