# Mario Tennis Fever Together

<a href="https://recomplauncher.com/game/mario-tennis-fever-together"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
<a href="https://recompstore.com/dev/sinedgiveaways"><img alt="Verified developer on RecompStore" src="https://recompstore.com/assets/press/verified-dark.svg" height="48"></a>

[English](README.md) · **Français**

**Mario Tennis Fever sur PC, avec vos amis : sur un seul PC, en GameShare, par Steam Remote Play Together, dans le
navigateur d'un ami, ou en Jeu en local entre PC, aussi par Internet.**

Mario Tennis Fever Together est une recompilation statique de Mario Tennis Fever (Nintendo Switch 2) pour Windows : le
code du jeu est recompilé pour PC à partir de **votre propre copie du jeu**, et il s'affiche par Vulkan. Il n'y a pas
d'émulateur, et aucun fichier du jeu dans ce dépôt.

- Version actuelle : **1.0.0** ([télécharger](https://github.com/sinedgiveaways/Mario-Tennis-Fever-Together/releases/latest))
- Jeu pris en charge : **Mario Tennis Fever avec la mise à jour 1.1.1**
- Système : Windows 10 ou 11, 64 bits

Ce dépôt contient tout le code source : chacun peut le forker pour l'améliorer ([voir la partie
11](#11-forker-et-améliorer-le-projet)). Le développement, les builds de test et les rapports de bug se font aussi
ici. La base vient de [MTF Recomp](https://github.com/rafael-fj/mtf-recompiled) (MIT) : seulement ce dont ce projet a
besoin, cité dans [docs/research.md](docs/research.md).

---

## Sommaire

1. [Ce qu'il vous faut](#1-ce-quil-vous-faut)
2. [Télécharger le build](#2-télécharger-le-build)
3. [Installer et préparer le jeu](#3-installer-et-préparer-le-jeu)
4. [Fonctionnalités](#4-fonctionnalités)
5. [Jeu en local, aussi par Internet](#5-jeu-en-local-aussi-par-internet)
6. [GameShare](#6-gameshare)
7. [Jeu local avec des amis à distance : Steam Remote Play Together](#7-jeu-local-avec-des-amis-à-distance--steam-remote-play-together)
8. [Partie en ligne dans un navigateur](#8-partie-en-ligne-dans-un-navigateur)
9. [Le menu F1](#9-le-menu-f1)
10. [En cas de problème](#10-en-cas-de-problème)
11. [Forker et améliorer le projet](#11-forker-et-améliorer-le-projet)
12. [Notes de version](#12-notes-de-version)
- [Together games](#together-games)

---

## 1. Ce qu'il vous faut

- Un PC sous **Windows 10 ou 11 (64 bits)** avec un processeur x86-64 qui a **AVX2**.
- Une **carte graphique Vulkan 1.3** (NVIDIA, AMD ou un Intel récent) avec ses derniers pilotes.
- **Votre propre copie de Mario Tennis Fever avec la mise à jour 1.1.1**, extraite de votre Switch 2 :
  - soit un fichier **`.nup`** ;
  - soit les dossiers **`exefs`** et **`romfs`**.

  Le jeu n'est pas fourni et ne le sera jamais : vous devez le posséder et l'extraire vous-même.
- Pour jouer avec des amis par Steam : **Steam** installé et connecté ([partie 7](#7-jeu-local-avec-des-amis-à-distance--steam-remote-play-together)).
  GameShare, la partie en ligne dans un navigateur et le Jeu en local par Internet ne demandent rien de plus (parties
  [5](#5-jeu-en-local-aussi-par-internet), [6](#6-gameshare) et [8](#8-partie-en-ligne-dans-un-navigateur)).

## 2. Télécharger le build

Téléchargez `mario-tennis-fever-together-1.0.0-windows-x64.zip` dans la [dernière version](https://github.com/sinedgiveaways/Mario-Tennis-Fever-Together/releases/latest) et
décompressez-le dans un dossier. Ou installez le jeu depuis [RecompLauncher](https://recomplauncher.com)
([partie 3](#3-installer-et-préparer-le-jeu)).

Un build est un dossier, par exemple `C:\Users\<vous>\Downloads\Mtf-together`. Évitez `C:\Program Files` : le programme
écrit ses fichiers dans son propre dossier.

| Fichier | Ce que c'est |
|---|---|
| `Mtf-together.exe` | l'écran de démarrage et le jeu |
| `steam_api64.dll` | la bibliothèque de Steam, **nécessaire à Remote Play Together** |
| `setup/` | les outils qui préparent le jeu sur votre machine |
| `internet/` | le Jeu en local par Internet : son assistant (Node.js et node-datachannel) |

## 3. Installer et préparer le jeu

La préparation se fait **une fois**, sur votre PC, depuis l'écran de démarrage.

1. Lancez **`Mtf-together.exe`**. L'écran de démarrage s'ouvre.
2. Ouvrez **Fichiers du jeu** et choisissez votre copie du jeu (**Choisir le .nup**, ou **Choisir le dossier** qui
   contient `exefs` et `romfs`).
3. Appuyez sur **Préparer**. L'écran de démarrage montre chaque étape : le code du jeu est recompilé pour votre PC et
   ses shaders traduits pour votre carte graphique. La première préparation prend du temps ; rien du jeu n'est envoyé
   nulle part.
4. Quand c'est fini, revenez à l'écran de démarrage et appuyez sur **Jouer**.

En jeu, **F1** ouvre le menu des réglages ([partie 9](#9-le-menu-f1)). Les nouveaux builds s'installent seuls :
l'écran de démarrage propose chacun, et la préparation ne refait ensuite que ce qui a changé. L'écran de démarrage
propose aussi d'autoriser le jeu dans le pare-feu de Windows, pour le Jeu en local.

**Avec [RecompLauncher](https://recomplauncher.com)** : ajoutez le jeu, choisissez votre `.nup` (ou le dossier) quand
il le demande, et il fait la même préparation tout seul ; cochez **NVIDIA DLSS** si vous le voulez. **Play** ouvre
ensuite directement le jeu, et RecompLauncher installe les nouvelles versions. Le jeu, ses réglages, sauvegardes et
logs sont dans le dossier `recompdata` du dossier du jeu, que RecompLauncher garde aux mises à jour et sauvegarde.

## 4. Fonctionnalités

### Jouer ensemble
- **Jusqu'à 4 joueurs sur un PC**, une manette chacun.
- **Jeu en local** entre PC, chacun avec son jeu : sur un même réseau, ou **par Internet** avec une liste publique de
  parties et un mot de passe ou aucun, jusqu'à 4 PC, sans VPN ni serveur. Le **Jeu en ligne** du jeu y mène ([partie
  5](#5-jeu-en-local-aussi-par-internet)).
- **GameShare**, en local ou via GameChat : jusqu'à 3 amis sans le jeu rejoignent par un lien, chacun avec **sa propre
  vue** ([partie 6](#6-gameshare)).
- **Steam Remote Play Together** : vos amis rejoignent la partie locale depuis Steam, sans posséder le jeu ([partie 7](#7-jeu-local-avec-des-amis-à-distance--steam-remote-play-together)).
- **Partie en ligne dans un navigateur** : jusqu'à 3 amis jouent depuis un simple lien, avec leur manette ou l'écran
  tactile de leur téléphone ([partie 8](#8-partie-en-ligne-dans-un-navigateur)).
- Rien ne passe par les serveurs de Nintendo. Match classé n'est pas pris en charge : un classement demanderait un
  serveur, et ce projet n'en fait tourner aucun.

### Manettes
- **Manettes Xbox, PlayStation et Switch**, la disposition des boutons selon les inscriptions ou selon leur place, la
  vibration, les mouvements, et les icônes de boutons du jeu selon la manette utilisée.
- Le clavier ne sert qu'au menu F1 ; chaque joueur a besoin d'une manette.

### Image
- **Sortie jusqu'à 8K**, la résolution 3D de 50 à 200 %, **NVIDIA DLAA et DLSS** (au choix, téléchargés par la
  préparation), AMD FSR 1, SMAA et FXAA.
- **Écrans larges** (21:9 et 32:9), le champ de vision, le **HDR**, des préréglages de couleurs.
- Une limite d'images par seconde de 30 à 120, ou celle de votre écran.

### Confort
- **Profils**, comme sur une console : **Profil** sur l'écran de démarrage donne à chaque joueur du PC son propre nom
  et sa propre sauvegarde ; le jeu affiche ce nom.
- Les 14 langues du jeu ; le menu F1 en anglais ou en français.
- **Mises à jour automatiques** : l'écran de démarrage propose le nouveau build et l'installe.
- Le Mode dynamique et les Commandes dynamiques de GameShare sont désactivés : ils demandent les manettes à détection
  de mouvement de la console.

## 5. Jeu en local, aussi par Internet

Chaque joueur joue sur son propre PC, avec son écran et sa manette. Mario Tennis Fever Together doit être installé et
préparé sur chaque PC ([partie 3](#3-installer-et-préparer-le-jeu)), avec la même version du programme et du jeu.

### Sur les PC d'un même réseau

1. Si Windows demande si le jeu peut utiliser le réseau, autorisez-le (l'écran de démarrage propose d'ajouter la
   règle).
2. Au menu principal, choisissez **Jeu en local** sur chaque PC. Un PC crée le salon, les autres le rejoignent,
   jusqu'à 4 PC.

### Par Internet

La même chose entre des PC sur des réseaux différents, jusqu'à 4 PC (l'hôte et 3 amis), sans VPN ni serveur.

1. L'hôte ouvre **F1 > Multiplayer > Jeu en local par Internet**, tape un **pseudo**, et un **mot de passe** s'il en
   veut un (vide : aucun), puis clique sur **Créer une partie**. Un message dit que la partie est dans la liste.
2. Chaque ami ouvre la même section et clique sur **Trouver une partie**. La partie de l'hôte apparaît avec son nom et
   ses places (« mot de passe » à côté quand elle en demande un). Il tape le mot de passe s'il y en a un et clique sur
   **Rejoindre**. Un message dit quand il est connecté.
3. Tout le monde choisit **Jeu en local** (ou **Jeu en ligne**, qui y mène) au menu principal, puis l'hôte crée le
   salon et les autres le rejoignent.

- La liste de l'hôte montre chaque joueur avec son ping, et **Exclure**.
- La liste passe par les relais publics de Nostr, sans inscription. Elle ne contient aucune adresse ; les joueurs qui
  se rejoignent voient l'adresse IP de l'autre PC. Un serveur STUN public donne seulement à chaque PC sa propre
  adresse, et aucune donnée du jeu n'y passe.
- Windows peut demander d'autoriser `node.exe` (l'assistant du dossier `internet`) à utiliser le réseau : autorisez-le.

## 6. GameShare

Le mode du jeu pour les amis qui ne l'ont pas : votre PC fait tourner le match pour tous, et chaque ami voit sa propre
vue. **Vos amis n'ont besoin que d'un navigateur** (Chrome, Edge ou Firefox, aussi sur un téléphone).

1. Au menu principal, choisissez **GameShare**. La partie en ligne dans le navigateur démarre seule : quelques
   secondes plus tard, un message donne le lien, déjà copié. **Envoyez-le à vos amis**, 3 au maximum.
2. Choisissez **Jouer en local** ou **Jouer via GameChat** (les deux marchent pareil ici), puis **Commandes par
   boutons**.
3. Le jeu attend qu'un ami ait ouvert le lien (**B** annule). Choisissez ensuite **Joueur individuel** ou **Joueurs en
   équipe**, **Simple** ou **Double**, et jouez.

- Chaque ami joue avec une manette (ou les commandes tactiles du téléphone) et voit son côté du terrain.
- En GameShare, seuls votre première manette et les amis du lien jouent : les invités Steam et vos autres manettes
  attendent que vous en sortiez.
- Quitter GameShare pour le menu principal arrête la partie dans le navigateur qu'il avait démarrée.

## 7. Jeu local avec des amis à distance : Steam Remote Play Together

Steam diffuse l'image et le son du jeu à vos amis, et leurs manettes deviennent les joueurs 2, 3 et 4. **Vos amis
n'ont pas besoin du jeu**, seulement de Steam, de l'application Steam Link, ou d'un navigateur avec un lien d'invité.

Le jeu se présente à Steam comme un jeu de votre bibliothèque qui accepte Remote Play Together : **RetroArch** par
défaut (App ID `1118310`, gratuit). Vos amis voient donc le nom de ce jeu dans Steam.

### Une fois : la mise en place

1. **Le jeu Steam qui sert d'identité** : installez RetroArch (ou un autre jeu dont la page Steam indique « Remote Play
   Together ») dans Steam, et choisissez son App ID dans **F1 > Multiplayer > Steam Remote Play Together > App ID
   Steam**. Il s'applique au prochain lancement.
2. **Lancez-le depuis Steam**, pour que les manettes de vos amis arrivent au jeu : dans votre bibliothèque, clic droit
   sur ce jeu > **Propriétés** > **Général** > **Options de lancement**, puis entrez le chemin de `Mtf-together.exe`
   entre guillemets, suivi de `%command%` :

   ```
   "C:\Users\<vous>\Downloads\Mtf-together\Mtf-together.exe" %command%
   ```

   Videz les options de lancement pour retrouver le vrai jeu. Un raccourci « jeu non-Steam » ne marche pas.

### À chaque partie

1. Appuyez sur **Jouer** sur ce jeu dans Steam.
2. Choisissez un mode à plusieurs : quand une manette manque, le jeu demande comment les autres joueurs rejoignent.
   Choisissez **Steam Remote Play Together** et invitez vos amis (ou **F1 > Multiplayer > Inviter des amis**, ou
   **Copier un lien d'invité** pour un ami qui n'est pas dans votre liste). En **Jeu libre** et **Jeux spéciaux**,
   augmentez le nombre de joueurs avec RB à l'écran des personnages, puis appuyez sur Start (Menu sur une manette
   Xbox).
3. Quand vos amis ont rejoint et appuyé sur un bouton de leur manette, choisissez à nouveau le mode.

Le joueur 1 est votre première manette, puis vos amis dans l'ordre d'arrivée, puis vos autres manettes. Le guide
détaillé : [docs/remote-play.fr.md](docs/remote-play.fr.md).

## 8. Partie en ligne dans un navigateur

Le jeu est diffusé dans le navigateur de vos amis par un lien Cloudflare. **Vos amis n'ont besoin que d'un
navigateur** (Chrome, Edge ou Firefox, aussi sur un téléphone) : ni Steam, ni le jeu. De votre côté, rien à configurer :
aucun port à ouvrir.

1. **F1 > Multiplayer > Partie en ligne dans un navigateur > Démarrer et copier le lien**, ou choisissez un mode à
   plusieurs, puis **Un ami dans un navigateur**. La première fois, `cloudflared.exe` (55 Mo, le programme officiel de
   Cloudflare, vérifié) est téléchargé à côté de `Mtf-together.exe`.
2. Quelques secondes plus tard, un message dit que le lien est copié. **Envoyez-le à vos amis**, jusqu'à 3 sur le même
   lien.
3. Chaque ami ouvre le lien et appuie sur un bouton de sa manette (ou utilise les commandes tactiles d'un téléphone) :
   il devient le prochain joueur libre.

- **Qualité** (F1 > Multiplayer, sous la diffusion) : 480p à 1080p, 2 à 12 Mb/s, 30 ou 60 images par seconde ; 720p,
  4,5 Mb/s et 30 images par seconde par défaut. Un ami dont la connexion est plus lente baisse seul.
- **Le lien est la clé** : quiconque l'a peut rejoindre tant que la diffusion tourne. **Arrêter** y met fin, comme
  quitter le jeu.
- Le guide détaillé : [docs/browser-play.fr.md](docs/browser-play.fr.md).

## 9. Le menu F1

Ouvrez le menu avec **F1**. Chaque réglage part de ce que fait la console ; les réglages plus légers sont pour les PC
moins puissants. La ligne sous chaque réglage dit ce qu'il fait et quand il s'applique.

| Onglet | Ce qu'il contient |
|---|---|
| **Écran** | mode et taille de la fenêtre, carte graphique, présentation, limite d'images par seconde, indicateur de performances |
| **Graphismes** | résolution de sortie, écrans larges, champ de vision, résolution 3D, préréglage de qualité, DLAA et DLSS, FSR 1, SMAA, couleurs, HDR |
| **Jeu** | la langue du jeu, le mode TV ou portable ; si cette sauvegarde gagne encore des succès |
| **Son** | volume, haut-parleurs (stéréo ou 5.1) |
| **Commandes** | disposition et icônes des boutons, vibration, mouvements, zone morte des sticks, réassignation |
| **Multiplayer** | **Steam Remote Play Together** ; **Partie en ligne dans un navigateur** ; **Jeu en local par Internet** |
| **Menu** | la langue du menu |
| **Avancé** | les réglages de dépannage du moteur |
| **Together** | nos trois jeux, MKW Together, Orbitals Together et Mario Tennis Fever Together, chacun avec le lien vers sa page GitHub |

## 10. En cas de problème

Ouvrez une [issue](https://github.com/sinedgiveaways/Mario-Tennis-Fever-Together/issues) et joignez les logs du dossier
`logs` du jeu :

- `mtf-together-<date>.log` (le jeu) et `mtf-together-launcher-<date>.log` (l'écran de démarrage) ;
- `setup-<date>.log` (la préparation) ;
- `inet.log` pour le Jeu en local par Internet.

Dites ce que vous faisiez, et ajoutez une capture d'écran ou une vidéo si vous pouvez.

## 11. Forker et améliorer le projet

Chacun peut **forker** ce dépôt (le bouton **Fork** en haut de la page), modifier le code et publier sa propre
version, sous la GPL-3.0-or-later : ce que vous publiez reste ouvert à tous.

- **Le code source** est dans ce dépôt ; le tableau de ses dossiers est dans la [version anglaise](README.md#11-fork-and-improve-the-project).
- **Avant de changer quoi que ce soit**, lisez [AGENTS.md](AGENTS.md) : pas d'émulation, **aucun fichier du jeu dans
  git**, uniquement des licences compatibles GPL-3.0, le comportement de la console par défaut, et un test pour chaque
  correction.
- **Proposez une amélioration ici** : ouvrez une pull request depuis votre fork. Les améliorations retenues sont
  d'abord essayées dans un build de test.
- **Les assistants IA** lisent d'abord [AGENTS.md](AGENTS.md), puis la mémoire partagée
  [docs/ai-memory.md](docs/ai-memory.md), et y écrivent ce qu'ils établissent.

---

## 12. Notes de version

- **1.0.0** (28/12/2026) : la première version publique. Tout ce qui suit, et : **RecompLauncher** (le jeu, ses
  réglages et ses sauvegardes dans `recompdata`), les **profils** avec leur propre nom et sauvegarde, la nouvelle image
  de l'écran de démarrage, l'onglet **Together** du menu F1 avec nos trois jeux.

Avant la 1.0.0, les builds de test, du plus récent au plus ancien :

- **28/12/2026** : **GameShare** par le lien du navigateur, chaque ami avec sa propre vue ; le **Jeu en ligne** mène au
  Jeu en local ; le mot de passe du Jeu en local par Internet corrigé ; les nouvelles couleurs du menu F1.
- **27/12/2026** : le **Jeu en local** entre PC d'un même réseau, puis **par Internet** avec une liste publique de
  parties ; la règle du pare-feu depuis l'écran de démarrage ; Steam Remote Play Together et la partie en ligne dans
  un navigateur.

---

## Together games

Nos trois jeux, pour jouer avec vos amis :

**MKW Together**\
https://github.com/sinedgiveaways/mkw-remote-together

**Orbitals Together**\
https://github.com/sinedgiveaways/Orbitals-Together

**Mario Tennis Fever Together**\
https://github.com/sinedgiveaways/Mario-Tennis-Fever-Together

---

## Licence et origine

Mario Tennis Fever Together est un logiciel libre sous **GPL-3.0-or-later** (voir [LICENSE](LICENSE)).

Il est développé par sinedgiveaways avec l'aide de l'assistant IA Kiro. Il est parti de
[MTF Recomp](https://github.com/rafael-fj/mtf-recompiled) de rafael-fj (MIT), dont seul ce dont ce projet a besoin est
repris, chaque morceau cité dans [docs/research.md](docs/research.md). Le code du multijoueur vient de MKW Together et
d'Orbitals Together, les autres projets du mainteneur.

Mario Tennis Fever est la propriété de Nintendo. Ce projet n'est ni affilié à Nintendo, Camelot, Valve ou Cloudflare,
ni approuvé par eux. Aucune donnée du jeu n'est distribuée : vous devez posséder le jeu.
