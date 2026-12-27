# Steam Remote Play Together

Des amis qui ne sont pas dans la pièce jouent en multiplayer local (jusqu'à 4 joueurs) : Steam leur envoie l'image et
le son du jeu, et leur manette devient le joueur 2, 3 ou 4. Il leur faut seulement Steam, l'application
Steam Link, ou un navigateur avec un lien d'invité, pas le jeu. ([English version](remote-play.md).)

C'est désactivé par défaut et ne change rien tant que ce n'est pas réglé. Le code vient de MKW Together et d'Orbitals
Together, où des amis ont déjà joué ainsi (Orbitals Together, 27/11/2026).

## Ce qu'il faut

- Steam installé, lancé et connecté sur le PC qui fait tourner le jeu.
- Un jeu Steam de votre compte qui prend en charge Remote Play Together : Steam fait passer Mario Tennis Fever Together
  pour ce jeu, et vos amis voient son nom. RetroArch (App ID `1118310`) est gratuit et marche.
- `steam_api64.dll` à côté de `Mtf-together.exe` : il est dans le zip. Sans lui, F1 > Multiplayer indique
  `Steam's library is missing`.

## Réglage

1. **L'App ID.** Dans le jeu, F1 > Multiplayer > Steam Remote Play Together > **App ID Steam** : RetroArch (1118310).
   Ou dans `mtf.ini` : `STEAM_APPID = 1118310`. **Automatique** prend l'App ID du jeu Steam qui a lancé le programme
   (étape 2) et le retient pour un lancement depuis le dossier. L'App ID s'applique au prochain lancement du jeu.
2. **Lancer le jeu depuis Steam**, comme ce jeu-là (nécessaire pour la liste d'invitation et les manettes de vos amis :
   Steam ne les donne qu'à un jeu qu'il a lancé) :
   - installez RetroArch dans Steam ;
   - clic droit dessus > Propriétés > Général > Options de lancement, et entrez le chemin de `Mtf-together.exe` entre
     guillemets suivi de `%command%`, par exemple `"C:\Jeux\Mtf-together\Mtf-together.exe" %command%` ;
   - appuyez sur Jouer sur RetroArch. L'écran d'accueil s'ouvre ; appuyez sur Jouer. Videz les options de lancement
     pour retrouver RetroArch.

   Un raccourci « Jeu non-Steam » ne marche pas : Steam fait alors passer le programme pour ce raccourci, qui n'a pas
   Remote Play Together.

## Jouer

- F1 > Multiplayer > Steam Remote Play Together : **Inviter des amis** ouvre la liste d'invitation de Steam ; **Copier
  un lien d'invité** copie un lien que n'importe qui peut ouvrir (navigateur ou Steam Link, sans compte Steam). Toute
  personne qui a le lien peut rejoindre : ne l'envoyez qu'à vos amis. Le lien n'est jamais écrit dans le journal.
- Quand le jeu demande plus de joueurs qu'il n'y a de manettes, une question demande comment les autres rejoignent :
  **Joueurs locaux** (brancher d'autres manettes), **Steam Remote Play Together** (la liste d'invitation de Steam
  s'ouvre) ou **Un ami dans un navigateur** ([browser-play.fr.md](browser-play.fr.md)). Un message dit ensuite quoi
  faire : quand vos amis ont rejoint et appuyé sur un bouton, choisissez à nouveau le mode. Avec une manette pour chaque
  joueur, la même question vient, avec en premier **Jouer avec les manettes branchées** ; choisissez à nouveau le mode
  et le match commence (le match suivant redemande). Dans `mtf.ini`, `STEAM_INVITE = auto` ouvre directement la liste
  de Steam au lieu de demander (et ne demande jamais avec toutes les manettes), `off` ne demande ni n'ouvre rien.
- La manette d'un invité devient le joueur libre suivant à partir du 2 (un message dit lequel). Steam peut la donner
  comme manette virtuelle Steam ou sous son propre type (une DualSense, 27/12/2026) : toute manette qui apparaît pendant
  qu'un invité est connecté est prise pour la sienne.
- Le clavier et la souris d'un invité ne jouent personne et n'atteignent pas votre fenêtre (choix du mainteneur,
  27/12/2026) : chaque invité a besoin d'une manette.
- Votre propre manette passée par Steam Input reste le joueur 1.
- **Jeu libre et Jeux spéciaux** : sur l'écran des personnages, montez le nombre de joueurs avec RB, puis appuyez
  sur Start (Menu sur une manette Xbox) pour la question ; ou invitez vos amis avant d'y entrer (F1 > Multiplayer >
  Inviter des amis).
- **L'ordre des joueurs** : le joueur 1 est votre première manette ; puis vos amis, dans l'ordre où ils arrivent
  (Steam ou navigateur) ; puis vos autres manettes. Avec deux manettes à vous, un ami par Steam et un ami dans un
  navigateur : votre première manette, l'ami Steam, l'ami du navigateur, votre deuxième manette. Au-delà de quatre
  joueurs, vos autres manettes ne jouent personne jusqu'à ce qu'une place se libère.

## Ce que dit le journal

Dans `logs/mtf-together-<date>.log`, dans cet ordre :

- `boot: started by Steam's %command%: ... left out` : Steam a lancé le programme ;
- `steam: running as App ID 1118310; Remote Play Together ready` ;
- `steam: <nom> joined (session ...)` ;
- `input: gamepad 2 "..." (a Remote Play guest's)` ou `(appeared while a Remote Play guest is connected: a guest's)` ;
- quand ça ne peut pas marcher : `steam: Remote Play Together is off: <raison>`, aussi affiché en haut de l'image.

## Pas encore connu

Mario Tennis Fever demande bien des manettes par l'écran de manettes de la console en multiplayer local (la ligne
`hid: controller applet wants 2 to 2 players`, 27/12/2026) : la liste d'invitation s'ouvre donc quand il en manque une.

- Testé contre une imitation de Steam (`tests/steam/`), pas encore avec un vrai Steam et des amis.
- L'écran d'accueil relance le jeu dans un nouveau processus : l'overlay de Steam doit l'y suivre (c'était le cas dans
  MKW Together, qui fait pareil).
