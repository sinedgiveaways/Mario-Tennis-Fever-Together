# Partie en ligne dans un navigateur

Des amis jouent en multiplayer local depuis leur propre navigateur : l'image et le son du jeu leur arrivent par un lien
Cloudflare, et leur manette ou leurs commandes tactiles deviennent les joueurs 2, 3 et 4. Il ne leur faut ni le jeu ni
Steam : Chrome, Edge ou Firefox suffit, sur un PC, une tablette ou un téléphone. ([English version](browser-play.md).)

Le code vient de MKW Together, où des amis ont déjà joué ainsi (24 et 25/12/2026).

## Jouer

1. F1 > Multiplayer > Partie en ligne dans un navigateur > **Démarrer et copier le lien**. La première fois, le jeu
   télécharge `cloudflared` (55 Mo, le programme de Cloudflare pour le lien) à côté de `Mtf-together.exe`.
2. Quand le lien est prêt (quelques secondes), il est dans votre presse-papiers et affiché en haut de l'image.
   Envoyez-le à vos amis. Toute personne qui a le lien peut prendre un joueur libre : ne l'envoyez qu'à vos amis. Il
   n'est jamais écrit dans le journal.
3. Vos amis l'ouvrent et appuient sur un bouton de leur manette : chaque navigateur est le joueur libre suivant (un
   message le dit). Une deuxième ou une troisième manette sur le même navigateur reçoit son propre joueur à son premier
   bouton.
4. Choisissez le multiplayer local dans le jeu. Quand le jeu demande plus de joueurs qu'il n'y a de manettes, une
   question propose les joueurs locaux, Steam Remote Play Together ou **Un ami dans un navigateur**, qui démarre le lien
   comme l'étape 1.

**Arrêter** met fin au lien : vos amis sont déconnectés.

- **Jeu libre et Jeux spéciaux** : sur l'écran des personnages, montez le nombre de joueurs avec RB, puis appuyez
  sur Start (Menu sur une manette Xbox) pour la question ; ou démarrez le lien avant d'y entrer.
- **L'ordre des joueurs** : le joueur 1 est votre première manette ; puis vos amis, dans l'ordre où ils arrivent
  (Steam ou navigateur) ; puis vos autres manettes. Avec deux manettes à vous, un ami par Steam et un ami dans un
  navigateur : votre première manette, l'ami Steam, l'ami du navigateur, votre deuxième manette. Au-delà de quatre
  joueurs, vos autres manettes ne jouent personne jusqu'à ce qu'une place se libère.

Le clavier d'un ami ne joue personne (choix du mainteneur, 27/12/2026) : chaque ami a besoin d'une manette, ou des
commandes tactiles sur un téléphone ou une tablette.

## Qualité

F1 > Multiplayer, sous les boutons : **Résolution** (480p à 1080p, 720p par défaut), **Débit** (2 à 12 Mb/s, 4,5 par
défaut), **Images par seconde** (30 ou 60) et **Vidéo** (Automatique : le H.264 de la carte graphique quand le
navigateur de l'ami le décode, sinon VP8 par le processeur). Chaque ami reçoit au plus ceci : quand la connexion d'un
ami est plus lente, son image baisse d'elle-même (d'abord à 30 images par seconde, puis une résolution de moins), sans
toucher à celle des autres. Trois amis demandent trois fois votre envoi.

## Ce que dit le journal

Dans `logs/mtf-together-<date>.log` :

- `stream: link ready (the address is not logged: it is the room's secret)` ;
- `stream: a browser joined as player 2`, puis toutes les 10 s `stream: player 2: ...` (sa taille, sa vidéo, son débit,
  son aller-retour) ;
- quand ça ne peut pas marcher : `stream: ...` avec la raison, aussi affichée en haut de l'image.

## Pas encore connu

Pas encore essayé avec Mario Tennis Fever : le code est celui de MKW Together, qui y marche.
