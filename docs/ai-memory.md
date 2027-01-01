# Mario Tennis Fever Together — mémoire partagée des IA

La mémoire commune de toutes les IA qui travaillent sur ce dépôt (Kiro, Claude, ChatGPT/Codex, Gemini, Copilot,
Cursor…). La lire avec [AGENTS.md](../AGENTS.md) au début de chaque session. Pour une IA qui ne lit pas ces fichiers
toute seule, lui donner cette consigne :

> Lis AGENTS.md et docs/ai-memory.md à la racine du dépôt. Vérifie la révision et les sources utiles.
> Résume en français ce qui est établi pour ma demande. Après vérification, consigne toute découverte durable.

## Où on en est

- **Projet** : Mario Tennis Fever Together, le troisième jeu de sinedgiveaways après MKW Together
  (`sinedgiveaways/mkw-remote-together`) et Orbitals Together (`sinedgiveaways/Orbitals-Together`). Dépôt privé
  `sinedgiveaways/Mario-Tennis-Fever-Together`, créé le 26/12/2026.
- **Version** : aucune. Base importée de MTF Recomp `abdf720` le 26/12/2026 (branche `feat/import-mtf-base`), pas
  encore construite ni lancée.
- **Jeu visé** : Mario Tennis Fever (Switch 2), mise à jour 1.1.1 (`v327680`), Title ID `0400D4201C6EA000`, la seule
  version que MTF Recomp sait compiler. **Confirmé (26/12/2026)** : le mainteneur a
  `Mario Tennis Fever [0400D4201C6EA000][v327680].nup` (jeu et mise à jour 1.1.1).
- **Travail ouvert** : étape 1 du plan ci-dessous : base importée, puis retrait de ce qu'on ne garde pas, CI, premier
  build de test (« Base importée » ci-dessous).

## Plan (choisi par le mainteneur le 26/12/2026)

1. **Les briques connues d'abord** (« 2a ») : le lanceur et les fichiers de `bibliotheque-commune`, le français,
   Steam Remote Play Together, à partir de ce qu'on reprend de MTF Recomp.
2. **Puis l'étude du jeu entre plusieurs PC** (« 2b ») : savoir ce que le jeu utilise pour jouer à plusieurs consoles
   (d'après MTF Recomp, le « Local Play » `nn::ldn`, sans mode LAN par le réseau comme dans MKW), si on peut le faire
   passer par la coop LAN par Internet de MKW et Orbitals, et en combien de temps. Étude avant tout code.

## Décisions du mainteneur

Chaque choix du mainteneur, avec sa date, pour qu'aucune IA ne le redemande ni ne le contredise.

- 28/12/2026 : **onglet « Together » du menu F1**, ce nom dans toutes les langues : le titre de nos trois jeux et, sous
  chacun, le lien vers sa page GitHub (une ligne : A ou un clic l'ouvre dans le navigateur ; `menu.cpp tab_together`).
  **À refaire dans MKW Together et Orbitals Together** (le mainteneur : « on fera la même chose pour mario et
  orbitals ») : même onglet, mêmes trois liens, d'après `tab_together` (`b3e0085`).
- 28/12/2026 : **section « Together games » dans le README de nos trois jeux** (le mainteneur), comme l'onglet du F1 :
  le titre de chaque jeu et, dessous, son lien GitHub. Faite dans Tennis (README.md et README.fr.md, avant la
  licence) ; **à faire dans MKW Together et Orbitals Together**.
- 28/12/2026 : **quand le faire dans MKW et Orbitals** (le mainteneur) : seulement quand le dépôt de Mario Tennis Fever
  Together sera passé en public et sa première release publique faite ; alors la section « Together games » des README
  et l'onglet Together du F1 des deux autres jeux, en même temps. Pas avant.
- 28/12/2026 : **les profils comme MKW et Orbitals** (le mainteneur : « a1 et b1 »). A1 : l'onglet Sauvegardes du F1
  (les profils de sauvegarde de MTF Recomp, `profile/saves/<nom>`, `MTF_SAVE_PROFILE`) est retiré ; les dossiers
  restent sur le disque, le jeu joue la sauvegarde par défaut du joueur. B1 : le pseudo du jeu est le nom du profil ;
  un joueur jamais nommé dans Profils garde le nom du jeu par Internet (`inet_game_nickname`), pour que deux PC
  montrent toujours deux noms (décision du 27/12/2026).
- 28/12/2026 : **l'image de fond de l'écran de démarrage** est celle du mainteneur
  (`fond-lanceur-mario-tennis-fever-2542x1452.7z` de `mtf-analysis`), comme MKW et Orbitals ont la leur : dans le
  programme (`runtime/ui/launcher/images/background.jpg`, exception ajoutée à AGENTS.md). Ombre légère à gauche comme
  Orbitals ; l'image tenue par le bas pour garder entier son bandeau Remote Play Together, l'état et la
  version au-dessus.
- 28/12/2026 : **RecompLauncher comme MKW, tout dans `{data}`** (le mainteneur : « ok go pour le 2 ») : sous
  RecompLauncher le jeu construit, lit et écrit tout dans `recompdata` (`RECOMPLAUNCHER_DATA`), comme le demande le
  guide ; hors RecompLauncher rien ne change (tout à côté du programme). Écarté : tout dans `{install}` comme Orbitals
  (moins de code, mais contraire au guide et à refaire plus tard avec un déplacement des sauvegardes).
- 27/12/2026 : **« Jeu en ligne » du jeu = le Jeu en local par Internet de la PR #18** (le mainteneur : « sera
  utilisé quand le joueur choisira jeu en ligne en jeu ») : la liste avec ou sans mot de passe, chaque PC son jeu, le
  même build ; jamais les serveurs de Nintendo (AGENTS.md). Le Jeu en local du jeu reste le LAN de la phase 2. À
  étudier : ce que le jeu appelle pour Jeu en ligne (ses services en ligne, pas `nn::ldn`).
- 27/12/2026 : **GameShare (local et GameChat) = Steam Remote Play Together et le navigateur, rien d'autre** (le
  mainteneur : « inutile d'ajouter le LAN par Internet, ça n'apporte strictement rien ») : **remplace** les entrées
  ci-dessous qui parlaient de la liste par Internet et d'un mode invité pour GameShare (étapes 2 et 3 abandonnées).
  Restent : étape 1 (l'hôte accepte GameShare, les amis du navigateur et les invités Steam comme invités), puis leurs
  manettes, leur image et le son.
- 27/12/2026 : **« chacun son jeu » = le Jeu en local** ; **GameShare = l'hôte fait tourner le jeu pour tous** (le
  mainteneur : « c'est le gameshare qui nous oblige à host pour tous les autres ») : le jeu n'a aucun code d'invité
  GameShare (la console invitée n'a pas le jeu). Le LAN par Internet de F1 s'appelle **« Jeu en local par Internet »**
  (PR #18) ; GameShare local et GameChat : l'hôte, et les amis par la liste, Steam ou le navigateur.
- 27/12/2026 : **les modes à plusieurs PC** (le mainteneur) : **Jeu en local** = le LAN de la phase 2, « on ne touche
  plus à rien » ; **GameShare > Jouer en local** = la liste par Internet (avec ou sans mot de passe) ; **GameShare via
  GameChat** = tout : la liste par Internet, Steam Remote Play Together et le navigateur. L'invité GameShare a **Mario
  Tennis Fever Together sans le jeu** (choix a : un mode invité qui affiche l'image de l'hôte, son son, et envoie sa
  manette). Le « Jeu par Internet » de F1 (PR #18) reste le Jeu en local par Internet (entrée ci-dessus) ; ordre : étape 1
  (l'hôte accepte GameShare), 2 (le mode invité), 3 (le transport par la connexion directe), 4 (GameChat). « 1 go ».
- 27/12/2026 : **phase 3, le jeu par Internet** (« ok on fait ça ») : 1. **copier** le LAN par Internet de MKW Together
  (pas de partage par `bibliotheque-commune`) ; 2. les boutons dans **F1 > Multiplayer** ; 3. **pas de codes à se
  renvoyer** : une **liste de parties** (Nostr) où l'hôte crée sa partie **avec un mot de passe ou sans** (« partie
  sans mot de passe possible »), avec le **pseudo** de MKW (16 caractères).
- 27/12/2026 : **le lanceur ajoute la règle du pare-feu** (option 2 : « Laisser le lanceur ajouter la règle du
  pare-feu ») : `launcher_firewall.cpp`, bouton « Autoriser dans le pare-feu » tant qu'elle manque. **Vérifié par le mainteneur
  avec `test-e0a4aa9`** (« ok c'est bon »). Confirmé : un match
  joué entre deux PC, le pare-feu du PC 2 changé entre les deux tentatives.
- 28/12/2026 : **le Jeu en ligne du jeu = une redirection vers le Jeu en local** (choix 1 du mainteneur parmi :
  rediriger, un simple message, refaire NPLN et PIA) : choisir « Jeu en ligne » doit ouvrir le Jeu en local, et la
  liste des parties par Internet (PR #18) sert à se trouver. Le Jeu en ligne passe par NPLN (gRPC chiffré :
  `nn.npln.matchmaking.v1.GameSessionService/...`, amis, classements) puis PIA (la bibliothèque P2P intégrée), pas
  par `nn::ldn`. **Match classé : rien** (« on ne fera rien, c'est trop compliqué »). Piste : le menu principal
  (`nro+0xc192e0`, une grande fonction) écrit le mode (`nro+0x190edb8`, à `nro+0xc1c124`) et demande la séquence par
  son nom (chaîne à `nro+0x190ed90`).
- 27/12/2026 : **la PR #17 (« Vibe », `vibe/lan-loopback-451aea`) attend** : l'autre IA du mainteneur va y ajouter des
  choses ; ne pas la fermer ni en reprendre les parties avant.
  **Fermée le 28/12/2026** (le mainteneur : « elle nous sert à rien ») ; #18 puis #19 fusionnées dans `main` le même
  jour (Jeu en local par Internet, GameShare, Jeu en ligne vers le Jeu en local, le menu F1 « Fever »).
- 27/12/2026 : **le Jeu en local sur le port 7777** (« il faut utiliser 7777 comme les autres projets ») : le port
  de contrôle de `ldn.c` (11452 dans MTF Recomp, les mentions plus bas en parlent), comme la détection des parties LAN
  d'Orbitals Together. `MTF_LDN_PORT` en choisit un autre.
- 27/12/2026 : **désactiver le Mode dynamique** (« on peut le garder mais il faut des manettes spécifiques pour y
  jouer et si on va dans ce mode de jeu avec une manette Xbox on ne peut plus revenir en arrière donc il faut le
  désactiver, c'est beaucoup plus simple pour nous ») : une exception voulue par le mainteneur à « corriger, pas
  désactiver » d'AGENTS.md. Choix A : l'applet manettes refusé à l'entrée du mode (« Les modes du jeu » ci-dessous).
- 27/12/2026 : **le schéma des modes** ([modes.fr.md](modes.fr.md)) convient « pour l'instant » ; à refaire comme celui
  de MKW Together quand tout sera fini.
- 27/12/2026 : **la règle de la phase 3 changée** (« on peut la changer vu que c'est notre projet », puis « ok très
  bien » sur la formulation) : Match classé et Jeu en ligne peuvent passer par notre système (les PC des joueurs, les
  parties publiques sur Nostr) ; jamais les serveurs de Nintendo, ni compte, certificats ou clés d'une console ; pas de
  serveur du projet (donc pas de vrai classement). Écrit dans AGENTS.md (« Never Nintendo's servers »).
- 27/12/2026 : **Jeu libre et Jeux spéciaux : RB puis Start donne la question** (le mainteneur ; remplace l'entrée
  suivante pour ces deux modes, voir « Les modes du jeu »). Inviter d'abord par F1 reste possible.
- 27/12/2026 : **Jeu libre et Jeux spéciaux sans question** (option 1 du mainteneur, « mais il faudra le préciser
  dans le readme ») : ces modes ne passent pas par l'applet manettes ; on invite les amis avant d'y entrer (F1 >
  Multiplayer). Écrit dans `README.md` et les deux guides. Pas de raccourci ni de F1 sur l'onglet Multiplayer.
- 27/12/2026 : **les amis avant les autres manettes locales** (option 1 du mainteneur : « j'ai 2 manettes branchées en
  local, j'invite un joueur via Steam il devient joueur 2, un autre via navigateur il devient joueur 3, et ma 2e manette
  locale devient joueur 4 ») : joueur 1 = la première manette locale, puis les amis dans l'ordre d'arrivée (Steam,
  navigateur), puis les autres manettes locales. Au-delà de 4, les manettes locales en trop ne jouent plus jusqu'à ce
  qu'une place se libère ; un ami du navigateur garde son numéro tant qu'il est connecté.
- 27/12/2026 : **une question quand il manque des joueurs** (« oui fais ça », après « si j'ai 2 manettes branchées en
  local, est-ce que j'aurais le choix entre jouer en local, par navigateur ou par Steam Together ? ») : joueurs locaux,
  Steam Remote Play Together (si Steam est prêt) ou un ami dans un navigateur. **Aussi avec une manette pour chaque
  joueur** (« la question doit être la même si j'ai 2 manettes branchées en local ») : « jouer maintenant, ou inviter
  des amis ? », en premier Jouer avec les manettes branchées. Les manettes locales restent toujours les premiers
  joueurs ; les invités Steam et les navigateurs prennent les places suivantes, jusqu'à 4, et se mélangent.
- 27/12/2026 : **« Multiplayer » dans toutes les langues** (« multijoueur doit être traduit par multiplayer quelle que
  soit la langue choisie ») : l'onglet du menu F1, ses mentions et le mot dans les textes français.
- 27/12/2026 : **plan validé** (« 1 2 et 3 ») : 1. le partage navigateur (celui de MKW Together à la place de celui de
  MTF Recomp, l'onglet Multiplayer traduit) ; 2. l'étude du jeu entre plusieurs PC (`runtime/ldn.c`, un essai sur deux
  PC de la maison, puis un rapport) ; 3. le jeu par Internet si l'étude le permet. En parallèle : le suivi du plantage.
- 27/12/2026 : **le clavier ne joue plus du tout** (choix 1 du mainteneur, après « les touches du clavier
  apparaissent dans les menus du jeu ») : seules les manettes jouent, les icônes du jeu ne montrent jamais de touches
  (une touche ou un clic dans la fenêtre, F1 et Échap compris, les faisaient passer au clavier). F1 et Échap ouvrent
  toujours le menu, que le clavier parcourt encore. Plus de touche de secousse (Espace) ni de joueur « Clavier ».
  Le clavier d'un ami dans un navigateur ne joue pas non plus (le mainteneur, 27/12/2026).
- 27/12/2026 : **pas de clavier pour les invités Steam Remote Play Together** (« la fonctionnalité clavier on n'en veut
  pas ») : chaque invité joue avec une manette. Les touches et la souris des invités sont prises par l'entrée directe
  de Steam puis jetées, pour qu'ils ne puissent pas jouer le joueur 1 ni ouvrir le menu.

- 26/12/2026 : on **reprend uniquement ce qui nous intéresse** de MTF Recomp, sans fork complet (voir AGENTS.md).
- 26/12/2026 : ordre du travail : briques connues, puis étude du jeu entre plusieurs PC (plan ci-dessus).
- 26/12/2026 : dépôt privé ; une mémoire partagée pour toutes les IA, dans ce fichier.
- 26/12/2026 : un dépôt d'analyse privé, `sinedgiveaways/mtf-analysis`, **sans aucune règle ni restriction** sur ce
  qu'il reçoit (voir « Échanger des données »).
- 26/12/2026 : licence **GPL-3.0-or-later** (`LICENSE`), comme Orbitals Together. Raison du mainteneur : « que tout le
  monde puisse reprendre le projet pour faire mieux, à partir du moment où ça bénéficie à tout le monde ». MIT écarté
  (permet une reprise fermée). Le code écrit par le mainteneur, ou pour lui par une IA, peut aussi aller sous MIT dans
  MKW Together et `bibliotheque-commune` ; le code d'un contributeur extérieur reste ici. Le code repris de MTF Recomp
  et de `bibliotheque-commune` garde sa licence MIT et sa mention d'origine.

## Préférences du mainteneur

Reprises de MKW Together et d'Orbitals Together.

- Réponses en français, simples et directes.
- Commits en anglais (Conventional Commits) ; les pull requests disent qu'elles sont assistées par IA.
- Pas de build de test quand il regroupe plusieurs changements : attendre son « top ».
- Notes de version : pas de nom de build, pas de mention de l'onglet Developer de RecompLauncher.
- Sur GitHub, le README anglais en premier (`README.md`), le français à côté (`README.fr.md`) (26/12/2026, sur MKW).
- Ses logs et captures passent par le dépôt d'analyse privé (« Échanger des données »).

## Ce qu'on sait de MTF Recomp (26/12/2026, Kiro)

- [rafael-fj/mtf-recompiled](https://github.com/rafael-fj/mtf-recompiled), licence MIT (« Copyright (c) 2026 Kayo
  Chiaradia and the MTF Recomp contributors »), v1.0.2 du 29/11/2026, dernier commit `abdf720` (29/11), inactif
  depuis. Il part lui-même de [kayochiaradia/mtf-recomp](https://github.com/kayochiaradia/mtf-recomp) et cite TotK
  Recomp, LAS Recomp, MacNativeGames, nxnative, SavageWindRecomp (licences dans son dossier `licenses/`).
- Contenu : tout le jeu, 60 fps et plus, résolution jusqu'à 8K, FSR 1, DLSS/DLAA, HDR10, SDL3, menu F1 (anglais et
  portugais du Brésil), triches, jusqu'à 4 manettes sur un PC, partage navigateur jusqu'à 4 amis (WebRTC, Cloudflare,
  local ; AV1/H.264/VP8 et Opus), RecompLauncher (`recomplauncher.json`), installateur Windows.
- Manque : pas de jeu entre plusieurs PC (`nn::ldn` et services en ligne remplacés par des stubs, d'après son
  `docs/status-details.md` et `docs/multiplayer-roadmap.md`, phase 4 non commencée), pas de français, pas de Steam
  Remote Play Together.
- Issues ouvertes chez eux : plantages « code 71 » (#47, #50), étirement des personnages sur Intel Arc B580 (#49),
  RecompLauncher Linux (#45).
- Le partage navigateur de MKW Together et d'Orbitals Together vient déjà de MTF Recomp `b5ff778` (voir leurs
  `research.md`).

## Base importée de MTF Recomp (26/12/2026, Kiro)

Ce qu'on reprend, validé par le mainteneur le 26/12/2026 (« parfait fait comme ça ») :

- **Repris** : recompilateur, runtime et rendu Vulkan, audio et cinématiques, manettes SDL3 et jeu à 4 sur un PC,
  menu F1 (on y ajoute le français et on retire le portugais du Brésil), partage navigateur (garder la version la plus
  solide entre celle de MTF et celles de MKW/Orbitals), réglages d'image (résolution, FSR 1, DLSS/DLAA, HDR).
- **Remplacé par ceux du mainteneur** : installateur, mise à jour et fichier RecompLauncher (par le lanceur, la mise à
  jour et le fichier RecompLauncher de la bibliothèque commune et de MKW/Orbitals) ; README et documentation.
- **Laissé de côté** : génération d'images (`vk_framegen.c`, `fg_*_spv.h`), triches (`cheats.c`,
  `cheats_profile.h`), Linux et Steam Deck.

État :

- **Importé tel quel** (commit `feat: import the base of MTF Recomp abdf720`) : tout sauf docs, README, cmake/
  (modules CMake embarqués), workflows, `recomplauncher.json`, bundle Linux et scripts de développement (liste dans
  `docs/research.md`). Le retrait de la génération d'images, des triches, du portugais, de la mise à jour et des
  fichiers Linux du runtime viendra dans une PR à part, vérifiée par la compilation.
- **Vérifié (Kiro, 26/12)** : les 96 sources du runtime (sauf `loader.c` et `memory.c`, qui lisent `layout.h` généré
  depuis le jeu) compilent avec llvm-mingw 20261104 (hôte Linux, cible `x86_64-w64-windows-gnu`) et les en-têtes de
  `deps/` du zip v1.0.2 : 0 erreur. `tools/check_content.py --staged` : rien du jeu.
- **Traducteur de shaders, provenance** : le zip de MTF contient `bin/xlate/dmsh_xlate.exe` (.NET, Ryujinx.Graphics.Shader
  modifié + le front-end `dmsh_xlate` de nxnative `dm/gfx/tools/dmsh_xlate`, MIT). Ses sources (et leurs
  modifications « (MTF Recomp) ») ne sont **pas publiées** : `tools/build_xlate.py` de MTF pointe vers
  `tools/vendor/ryujinx` et `tools/xlate/`, absents du dépôt et du zip source. Pistes pour le reconstruire nous-mêmes :
  nxnative (`seedds/nxnative`, MIT), TotK Recomp (`valentderah/totk-pc-recomp`, MIT, `tools/vendor/ryujinx` +
  `tools/xlate/patches` 0001-0018), dkb-pc-recomp (`Lucas-blip-png/dkb-pc-recomp`, GPL-3.0, a le patch 0014 que MTF
  cite). En attendant, on prend le binaire de MTF (voir `docs/research.md`).
- **Bibliothèques et compilateur** : MTF construit chaque release avec les binaires de la précédente (`bin`, `deps`,
  `llvm`, `python` du zip précédent ; `deps` venant de paquets MSYS2 UCRT64). Même solution chez nous au début :
  `MTF-Recomp-v1.0.2-Windows-x64.zip`, SHA-256 `c3c10c75dd7070350c744bbf4ab2fdc08d6926d04e6a926cdf0147afd3040e5f`.
  À remplacer par des binaires construits ou téléchargés à version et SHA-256 fixés.
- **Retiré ensuite (Kiro, 26/12, branche `feat/drop-unused`)** : génération d'images, triches et leur onglet F1,
  vérification de mise à jour et `mtf-updater` (ils pointaient vers les releases de MTF Recomp), bouton de mise à jour
  de l'installateur, fichiers Linux du runtime. `cheats_profile.h` reste : `achievements.c` y lit les déblocages.
  Le menu F1 a le **français à la place du portugais du Brésil** (453 textes, choisi sur un Windows en français ou
  `MTF_MENU_LANG=fr`). L'onglet Multijoueur (partage navigateur) a encore des textes anglais écrits en dur dans
  `menu.cpp` : à traiter avec le choix du partage navigateur. L'installateur garde ses textes anglais et portugais
  jusqu'à son remplacement par le lanceur.
- **Build de test** : `.github/workflows/test-build.yml`, lancé **à la main seulement** (« top » du mainteneur). Il
  construit la fenêtre d'installation, reconstruit `libmtfrt.a` et `mtf-recomp.exe` depuis nos sources avec les
  binaires du zip v1.0.2 (SHA-256 vérifié), et publie le zip en pré-release `test-<commit>` **de ce dépôt privé**
  (pas de jeton à créer ; `mtf-analysis` reste pour les fichiers du mainteneur). Version `0.1.0`, zip
  `mario-tennis-fever-together-<version>-windows-x64.zip`. Les noms internes (`mtf-recomp.exe`, `mtf.ini`,
  `MTF-Recomp-Setup.exe`, variables `MTF_*`) restent ceux de MTF Recomp pour l'instant.
- **Pour l'étape 2b** : MTF a déjà un `nn::ldn` (Local Play) expérimental, `runtime/ldn.c` (838 lignes, « clean-room
  … UDP HLE over Winsock2 »), branché dans `runtime/ov_net.c` quand `MTF_NET=ldn` (hors ligne sinon). Sa doc dit
  pourtant « pas de `nn::ldn` ». À étudier en premier en 2b : jusqu'où il marche.

## Premier build de test (26/12/2026, Kiro)

- Lancé sur le « go » du mainteneur après la fusion de #2 et #3. Premier essai (run 52002589595) en échec : le
  `llvm/` du zip de MTF n'a pas les en-têtes C++ (`vk_vma.cpp` : `'cstdint' file not found`). Corrigé dans #4 :
  llvm-mingw 20261104 complet téléchargé dans `toolchain/` (SHA-256 fixé), comme dans la release de MTF.
- **`test-b946445`** (run 52002906039, 3 min 30) : https://github.com/sinedgiveaways/Mario-Tennis-Fever-Together/releases/tag/test-b946445,
  `mario-tennis-fever-together-0.1.0-test.b946445-windows-x64.zip`, 209 Mo, SHA-256
  `b597b8cfa92d506287076ae2a49c52c4077c1cc80204b31b17cb44a286df4b3c`. Vérifié dans le zip : `MTF-Recomp-Setup.exe`,
  `bin/xlate/dmsh_xlate.exe`, `deps/bin/mtf-recomp.exe` et `deps/lib/libmtfrt.a` reconstruits à 20:20 (le texte
  « Réglages de Mario Tennis Fever Together » est dedans), pas de `mtf-updater.exe`.
- **À essayer par le mainteneur** : l'installation depuis son `.nup`, le démarrage, le menu F1 en français, un match.

## Essai de `test-b946445` par le mainteneur (26/12/2026)

- **Marche** (logs `logs.7z` sur `mtf-analysis`, deux lancements, RTX 4080, pilote 616.92) : installation depuis le
  `.nup`, démarrage, menus, cinématiques VP9, environ 60 fps une fois les pipelines construits, sortie normale par
  la fenêtre. Un arrêt de 8 s (« worst 8054.9 ms ») pendant un chargement, au milieu de créations de pipelines et de
  textures, à revoir. Des lignes `[RED] nvn: sampler pool ... shares ids with the first pool` viennent du runtime
  de MTF, inchangé.
- **Signalé** : le menu F1 et le jeu sont **en anglais** sur le Windows en français du mainteneur. Causes :
  (1) l'installateur de MTF écrit `MENU_LANG = en` dans `mtf.ini` (la langue de sa fenêtre, anglais sauf pt-BR), ce
  qui force le menu ; (2) `cfg.c` mettait `LANG = en-US` par défaut pour le jeu. **Corrigé (branche
  `fix/follow-windows-language`)** : l'installateur n'écrit plus `MENU_LANG`, le jeu est en `auto` par défaut, et la
  langue de Windows est d'abord la **langue d'affichage** (`GetUserDefaultUILanguage`), puis le format régional
  (`plat_user_locale`, pour le jeu et le menu). Un `mtf.ini` déjà écrit garde `MENU_LANG = en` : le supprimer, ou
  choisir dans F1 > Menu et F1 > Jeu.

## Pause (26/12/2026, le mainteneur : « on fait une pause et on repasse sur Mario Kart World »)

- Dernier build de test : `test-1c73459` (lanceur, `Mtf-together.exe`, logo, mise à jour des builds de test,
  préparation qui ne refait que ce qui a changé). PR #9 fusionnée.
- À reprendre, dans l'ordre du plan : vérifier `test-1c73459` chez le mainteneur (icône, nom, mise à jour depuis la
  page Fichiers du jeu au build suivant) ; DLSS au lanceur ; messages d'erreur de l'installateur en français ; Steam
  Remote Play Together ; choix du partage navigateur (et les textes anglais de l'onglet Multijoueur) ; l'arrêt de 8 s
  du premier essai ; puis l'étape 2b (`runtime/ldn.c`, jeu entre plusieurs PC).

## Version 1.0.0, première release publique (28/12/2026, Kiro, branche `release/1.0.0`)

- Le mainteneur a passé le dépôt en **public** le 28/12/2026 et demandé la release en **1.0.0** (« plutôt en version
  1.0.0 », pas 0.1.0). Avant : historique vérifié (aucun fichier du jeu, aucun secret, aucun blob de plus de 1 Mo).
- `VERSION` = `1.0.0` ; README « Version actuelle » et « Télécharger » pointent vers `releases/latest`.
- Notes : `docs/releases/1.0.0.md` (anglais, sans nom de build ni onglet Developer, comme MKW et Orbitals).
- Publication : `test-build.yml` avec l'entrée `release` cochée publie `v<VERSION>` (`--latest`, zip
  `mario-tennis-fever-together-<VERSION>-windows-x64.zip`, notes du fichier) au lieu de `test-<commit>` ; il refuse une
  version déjà publiée. Les builds de test `0.1.0-test.*` se voient proposer la 1.0.0 (`update.py version_key`).
- Ensuite (décision du mainteneur) : l'onglet Together et la section « Together games » dans MKW et Orbitals.

## Profils (28/12/2026, Kiro, branche `feat/recomplauncher`)

- Statut : **vérifié** par le mainteneur (`test-70d939c`, 28/12/2026 : « les profils sont là », profil « denis » sur
  l'écran de démarrage ; le menu F1 et l'onglet Together bons).
- `runtime/players.c`/`players.h` repris d'Orbitals (`7b26e5c`, clé `MTF_PLAYER`) ; la page partagée
  `launcher_players.cpp` est maintenant compilée ; ligne « Profil : nom » sur l'écran de démarrage (`PAGE_PLAYERS`).
  Le premier joueur est `profile/` (la sauvegarde d'avant reste la sienne), les autres `profile/players/<n>/`, un
  joueur retiré va dans `players/deleted/`. `main.c` : la partie joue `player_active_dir` ; l'écran de démarrage prend
  `MTF_PROFILE_DIR` ou `<dossier du jeu>/profile` (sous RecompLauncher dans `{data}/profile`, déjà dans `saves`).
- `ov_nickname` : `nickname.txt` du joueur, sinon `inet_game_nickname`. Onglet Jeu du F1 : plus de sous-onglets, la
  ligne des succès (ranked/casual) reste en tête.
- Test : `tests/players/run.py`. À vérifier : créer un profil, jouer avec, voir son nom en jeu et sa sauvegarde à part.

## RecompLauncher (28/12/2026, Kiro, branche `feat/recomplauncher`)

- Statut : **vérifié** par le mainteneur (`test-70d939c`, 28/12/2026 : « tout est bon dans recomplauncher », onglet
  Developer vert, `inet` compris ; l'image de fond de l'écran de démarrage « parfaite »). Guide suivi :
  recomplauncher.com/sdk-files/guide.md (« Where your game writes », « prepare », « opens »).
- **Dossier du jeu** : `cfg_game_dir()` (`runtime/cfg.c`) = `RECOMPLAUNCHER_DATA` (lu en UTF-8 par `plat_getenv`,
  créé, sans séparateur final) sinon le dossier du programme. Y vont : `mtf-game.dll` (`game_host.c`, `LoadLibraryW` ;
  ses DLL importées restent à côté du programme, que Windows cherche en premier), `game/`, `profile/` (chemins
  relatifs de la glue, `main.c in_game_dir`), `shaders/`, `shared-fonts/`, `mtf.ini`, `logs/`, `inet/`,
  `nvngx_dlss.dll` (NGX reçoit les deux dossiers par `NVSDK_NGX_FeatureCommonInfo.PathListInfo`, la structure de MKW
  `vk_temporal.c`). Les caches (`pipeline-cache.bin`, `mesa-cache`, `cloudflared.exe`) passent par `cfg_cache_path` :
  `{data}/cache/` sous RecompLauncher, que ses sauvegardes ignorent ; hors RecompLauncher à leur place d'avant.
  `cache/steam-appid` suit le dossier du jeu. Restent à côté du programme : `internet/`, `steam_api64.dll`, `setup/`,
  `test-builds.key` (canal de test, coupé sous RecompLauncher).
- **Préparation** : `tools/prepare/prepare.py --recomplauncher` (`RecompLauncherReporter`) écrit
  `progress <0..1> <texte>`, `wrong-input game <raison>` (dossier sans le jeu, fichier absent, `.nup` refusé par
  `nup_audit` : sa dernière ligne), `progress 1 Already built` quand aucune étape hors check/finish n'a tourné, la
  raison d'un échec en dernier. `--game {data} --runtime {install}` ; `--accept-nvidia-license` = DLSS.
  `recomplauncher-ready` est retiré au début et écrit à la fin. L'installateur ne copie que `mtf-game.dll` dans un
  dossier du jeu distinct du programme (`separate_game_folder`) et retire les variables `RECOMPLAUNCHER*` de
  l'environnement de ses outils (sinon le premier build de l'étape capture lirait le `mtf.ini` du joueur et écrirait
  dans `{data}`).
- **Manifeste** : `tools/recomplauncher.json`, mis en haut du zip par `make_release.py` avec `"--port", VERSION` à la
  fin des arguments (lu par `launcher_setup.cpp tools_match`). `start` = `Mtf-together.exe --play`, `opens: game` ;
  copie vérifiée par `nup_build_id` `104bce6874603701` (le `main` de 1.1.1, `profiles/…/profile.json`) ; `done` sous
  `{data}` ; `keeps_copy` avec `folders.game` = `{data}/game` ; `saves` `{data}/profile` et `{data}/inet` ; option
  NVIDIA DLSS avec licence ; réglages : mode fenêtre, résolution, V-Sync, format, upscaling, HDR (clés en majuscules
  comme les écrit le menu F1). Validé contre le schéma de recomplauncher.com (0 erreur, comme ceux de MKW et Orbitals).
- Tests : `tests/recomplauncher/run.py` (dossier du jeu, lignes de la préparation, côté installateur, manifeste dont
  les réglages vérifiés contre `cfg_meta`), `tests/steam` (le cache de l'App ID dans le dossier du jeu, plus à côté du
  programme). Pas de déplacement depuis l'ancien emplacement : le jeu n'était pas encore installable par RecompLauncher.
- À vérifier par le mainteneur : installation depuis RecompLauncher (préparation, Play direct en jeu, onglet Developer),
  puis un lancement hors RecompLauncher qui doit rester comme avant.
- Essai du mainteneur (`test-ea448fd`, 28/12/2026) : l'onglet Developer tout vert sauf `recompdata\inet` « isn't there
  yet » après une partie (créé seulement au premier jeu par Internet, comme MKW au début). Corrigé : `cfg_game_dir` crée
  `{data}/profile` et `{data}/inet` au démarrage sous RecompLauncher (test dans `tests/recomplauncher`).

## Steam Remote Play Together (27/12/2026, Kiro, branche `feat/steam-remote-play`)

- **Statut : vérifié** avec un vrai Steam le 27/12/2026 (voir « Essai de `test-4c435c8` »). Point 4 de la reprise, demandé par le
  mainteneur (« c'est bon », puis la suite du plan). Guide : [remote-play.fr.md](remote-play.fr.md).
- **Repris de MKW Together** (`6d11f17`, MIT, code du mainteneur ; le même qu'Orbitals Together, où un ami a joué ainsi
  le 27/11/2026) : `runtime/steam_flat.h` (inchangé), `steam_rpt.c/.h` (adaptés : réglages `MTF_STEAM_APPID` et
  `MTF_STEAM_INVITE`, pas de liste d'App ID tapés, pas de question quand des manettes manquent : la liste d'invitation
  s'ouvre directement), les manettes et claviers des invités dans `input.c`, `steam_command_arg` dans `main.c`.
- **Branché** : `steam_rpt_start()` avant `rt_boot()` (processus du jeu seulement, pas l'écran d'accueil) ; l'écran
  d'accueil et le jeu ignorent l'argument que Steam ajoute avec `%command%` ; `ov_hid.c` (applet manettes) ouvre la
  liste d'invitation quand il manque des joueurs ; F1 > Multijoueur : App ID (Désactivé, Automatique, RetroArch
  1118310), Inviter des amis, Copier un lien d'invité ; `menu_notice` (une ligne en haut de l'image) ; textes en
  anglais et en français.
- **Joueurs** : la manette d'un invité (manette virtuelle Steam 28DE:11FF) prend le joueur libre suivant à partir du 2 ;
  une manette virtuelle vue sans invité pendant 2 s est celle de l'hôte (laissée de côté à côté d'une manette directe) ;
  le clavier d'un invité sans manette devenait un joueur à sa première touche après 5 s : **retiré le 27/12/2026**
  (décision du mainteneur, voir « Décisions du mainteneur »).
- **Zip** : `tools/steamlib.py` récupère `steam_api64.dll` (Steamworks SDK 1.65, SHA-256 fixés, comme MKW et Orbitals),
  `make_release.py` le met à côté de `Mtf-together.exe`, `test-build.yml` le lance.
- **Vérifié ici** : le runtime compile (llvm-mingw, 0 erreur, 0 avertissement `-Wall`) et se lie (seuls manquent les
  symboles de `loader.c`, `memory.c` et du code généré, attendu sans le jeu) ; les 20 symboles liés sont exportés par la
  DLL de Valve ; `tests/steam/run.py` (nouveau, lancé par Checks) : 9 cas contre une imitation de Steam, tous passent,
  et le test échoue bien si l'attente de 5 s du clavier est retirée.
- **Pas connu** : si Mario Tennis Fever appelle `nn::hid::ShowControllerSupport` (aucune ligne `hid: controller applet`
  dans les journaux de `mtf-analysis`, aucun multijoueur local essayé) ; si l'overlay de Steam suit la relance du jeu
  par l'écran d'accueil (oui dans MKW Together). **Prochain essai** : RetroArch dans Steam avec
  `"<dossier>\Mtf-together.exe" %command%`, App ID RetroArch dans F1 > Multijoueur, relancer depuis Steam, inviter un
  ami (ou son propre compte sur un autre PC), puis le journal : `steam: running as App ID 1118310`, `steam: ... joined`,
  `input: gamepad 2 ... (a Remote Play guest's)`.
- **Build de test `test-f57b63b`** (« top » du mainteneur, run 52040690216) : zip de 202 Mo, SHA-256
  `2e8f372c891b7f002cbcd569bb7faa386482bff1ae5c1c26a51b4e833865337a` ; vérifié dedans : `Mtf-together/steam_api64.dll`
  (SHA-256 de Valve) et `Mtf-together.exe` avec le code Steam.

## L'App ID Steam pas retenu (27/12/2026, mainteneur, `test-f57b63b`)

- **Signalé** : « le jeu ne se souvient pas que j'ai activé le Steam Remote Play Together » (`log3s.7z` sur
  `mtf-analysis`, 4 lancements de `test-f57b63b`). Aucune ligne `steam:` (App ID vide, donc désactivé sans rien dire)
  et aucune ligne `cfg: settings saved` dans les journaux du jeu.
- **Cause** : les choix de l'onglet Multijoueur (`stream_selector` de `menu.cpp`, venu de MTF Recomp : App ID Steam,
  qualité et codec du partage navigateur) faisaient `cfg_set` puis `opt_save_tick(1)`, qui n'écrit que ce que
  `opt_save_soon` a demandé : rien n'allait dans `mtf.ini`. **Corrigé** : `opt_save_soon()` avant. À vérifier : la
  ligne `cfg: settings saved` après le choix, puis `steam: ...` au lancement suivant.
- Build de test **`test-c72beb6`** (« top », run 52043532777, SHA-256 du zip
  `7071270ed3352f6e82f2e26d31f989939c15f73a0db6df089c8b8cfa6530c2a5`) avec cette correction.
- Aucune ligne `boot: started by Steam's %command%` non plus : ces lancements ne venaient pas de Steam (les options de
  lancement de RetroArch).

## Partie en ligne dans un navigateur (27/12/2026, Kiro, branche `feat/browser-stream`, phase 1 du plan)

- **Statut : corrigé à vérifier** (pas encore essayé avec le jeu). Guide : [browser-play.fr.md](browser-play.fr.md).
- **Repris de MKW Together** (`6d11f17`, `runtime/stream/`, MIT, code du mainteneur ; essayé par le mainteneur les 24 et
  25/12/2026 dans MKW) à la place du partage de MTF Recomp (`stream_host.c`, `stream_webrtc.cpp`, `stream_hwenc.cpp`,
  supprimés ; jamais essayé ici). Cloudflare seul, un encodeur par navigateur (H.264 de la carte graphique ou VP8), débit
  qui suit la connexion de chaque navigateur, jusqu'à trois navigateurs (joueurs 2 à 4), plusieurs manettes par
  navigateur, commandes tactiles.
- **Adapté** : réglages `MTF_STREAM_RES`, `MTF_STREAM_KBPS`, `MTF_STREAM_FPS`, `MTF_STREAM_CODEC` (F1 > Multiplayer) ;
  **pas de clavier dans la page** (confirmé par le mainteneur : « le clavier par navigateur disparaît aussi ») ; pas de vibration pour les navigateurs (la vibration de ce runtime ne va qu'au joueur 1) ; le son pris au
  rappel de SDL, 5.1 replié en stéréo. Joueurs distants dans `input.c` (`input_remote_attach`, `input_remote_pad`).
  Onglet Multiplayer en français et en anglais ; `plat_clipboard_set` écrit en Unicode.
- **La question** (`steam_rpt_multiplayer`, `menu_choice` repris de MKW) : quand l'applet manettes manque de joueurs,
  « comment les autres joueurs rejoignent-ils ? » avec Joueurs locaux, Steam Remote Play Together (si Steam est prêt)
  et Un ami dans un navigateur. Après une réponse (ou B), pas de nouvelle question pendant 15 s : le jeu redemande à
  chaque image. Amis déjà connectés mais sans joueur : un message seulement. `STEAM_INVITE` : `ask` (défaut), `auto`
  (l'ancien comportement : la liste Steam tout de suite), `off`. `tests/steam` vérifie les trois réponses, l'annulation,
  `auto`, `off` et la question sans Steam ; il échoue si les 15 s sont retirées. **Avec une manette pour chaque
  joueur** : la même question (Jouer, Steam, navigateur), l'applet fermé comme annulé (le jeu revient en arrière) ;
  une réponse (pas B) fait démarrer la demande suivante dans les 10 minutes, puis le match suivant redemande, comme
  dans MKW. Une fois des amis connectés, plus de question avec toutes les manettes : le jeu démarre.
- **Vérifié ici** : le runtime compile sans avertissement et se lie (avec `dnsapi` en plus) ; `tests/stream/run.py`
  (nouveau, dans Checks) : 19 contrôles, les valeurs de MKW passent, et le contrôle « pas de clavier » échoue sur la
  page de MKW.
- **À vérifier** : un match avec un ami dans un navigateur ; le journal (`stream: a browser joined as player 2`, puis
  `stream: player 2: ...` toutes les 10 s).
- **Essai de `test-b3dd5ca`** (27/12/2026, mainteneur, `lo3gs.7z`) : **le navigateur marche** (« le jeu s'est bien
  ouvert dans le navigateur ») : lien prêt en 5 s, ami joueur 3, H.264 de la carte graphique (NVENC) 1280x720 à 30
  images/s, 4,5 Mb/s, aller-retour 10-13 ms, aucune image perdue. La question avec 2 manettes est venue, réponse
  « Un ami dans un navigateur ».
- **Signalé** : « il a donné la priorité à ma 2e manette branchée en local » : avec 2 manettes locales, l'ami est le
  joueur 3, et le mode à 2 joueurs prend les joueurs 1 et 2 (les manettes locales d'abord, comme prévu). Décision à
  prendre par le mainteneur sur l'ordre des joueurs. **Décidé** (option 1, voir « Décisions du mainteneur ») et fait :
  `runtime/input_order.c` (la règle, testée par `tests/input`, 11 cas dont celui du mainteneur ; 7 échouent avec
  l'ancien ordre) ; `input.c` garde une table des manettes ouvertes et refait les joueurs à chaque arrivée et départ
  (`arrange`, une ligne `input: players: ...` dans le journal).
- **Essai de `test-314f8f3`** (27/12/2026, mainteneur, `logs.7z`) : **vérifié**. 2 manettes locales, question avec 2
  manettes, réponse navigateur : l'ami est le joueur 2, la Manette Xbox One passe joueur 3 ; puis un invité Steam : sa
  DualSense joueur 3, la Manette Xbox One joueur 4 (`input: players: 1 Xbox Series X Controller, 2 a browser, 3
  DualSense Wireless Controller, 4 Manette Xbox One`). Le lien est écrit `<link>` dans le journal. Navigateur par
  Internet : aller-retour 60-100 ms avec des pointes à 300 ms, débit qui baisse puis remonte de lui-même (2,4 à 4,5
  Mb/s), 30 images/s, aucune image perdue. Pas de plantage en 5 minutes 30.
- **Corrigé ensuite** : la question avec toutes les manettes, fermée (le menu fermé par F1 ou Moins+Plus), revenait
  aussitôt, le jeu redemandant tout de suite. Fermée, elle vaut maintenant « Jouer » : la demande suivante lance le
  match (`tests/steam`).
- **Signalé ensuite** (le mainteneur) : « ça a fonctionné sur un mode de jeu, mais sur un autre la manette du joueur 2
  est détectée automatiquement » : dans un autre mode, la 2e manette locale a joué le joueur 2 malgré l'ami du
  navigateur. Dans ce lancement, l'applet manettes n'a été appelé qu'une fois (`2 to 2`, avant l'ami) : ce mode choisit
  ses joueurs sans lui. **Erreur de Kiro** : `logs.7z` (ce lancement) a été supprimé après la première analyse, avant ce
  signalement ; il faut un nouveau journal. **Diagnostic ajouté** (`ov_hid.c` `note_npad`) : `hid: the game finds the
  controllers of players ... connected` à chaque changement, puis `hid: player N's controller pressed a button` pour le
  premier bouton de chaque manette après ce changement. À trancher : le mode lit-il d'autres npads, garde-t-il ses
  propres joueurs, ou prend-il celui qui appuie le premier ?
- **Journal renvoyé** (`logsre.7z`, même lancement, à garder jusqu'à la fin de cette question) : 0:00-1:00 menus avec
  les 2 manettes locales ; 1:00 la question, navigateur choisi ; 2:00 l'ami joueur 2, Manette Xbox One joueur 3 ;
  2:50 l'invité Steam ; 3:00 DualSense joueur 3, Manette Xbox One joueur 4 ; 3:00-5:20 **un match, sans aucun appel à
  l'applet manettes**, avec les 4 manettes connectées ; `prepo` à la fin. Ce mode choisit donc ses joueurs lui-même
  parmi les 4 connectées (sans doute celui qui appuie le premier) : l'ordre des npads n'y décide rien. À confirmer avec
  le diagnostic `note_npad` et le nom des modes.
- **Les deux modes** (le mainteneur, `lo6654gs.7z`, `test-314f8f3`, 2 manettes locales, aucun ami) : **Jeu libre** et
  **Jeux spéciaux** ; « la manette du joueur 2 est détectée automatiquement ». Le journal n'a **aucun appel à
  l'applet manettes** : ces modes prennent les manettes connectées sans passer par l'écran de manettes de la console,
  donc la question (accrochée à l'applet) ne peut pas y venir. Les amis invités avant (F1 > Multiplayer) y passent bien
  avant la 2e manette locale, d'après l'ordre des npads. À chercher : un autre appel du jeu à l'entrée de ces modes
  pour y accrocher la question. Diagnostic ajouté pour cela (`ov_hid.c`) : les styles et npads que le jeu déclare
  (`hid: the game supports ...`), son type de prise des Joy-Con, et les joueurs dont il lit l'état (`hid: the game
  reads the controllers of players ...`, à chaque changement sur 2 s). Build de test **`test-f368b1c`** (« top », run 52130714791, SHA-256 du zip
  `e7c704647eb128857866868ea58ebd44e85890867ca6500cecdf3fe0c1cb44be`).
- **Résultat du diagnostic** (`logs54.7z`, `test-f368b1c`, 2 manettes, menu puis Jeu libre et Jeux spéciaux) : le jeu
  déclare ses styles (`0x1f`) et ses npads (`0x20 0 0x1 0x2 0x3`) une seule fois au démarrage, règle la prise des Joy-Con
  une fois, et lit les manettes des joueurs 1 et 2 **dès l'écran titre**. Rien ne change à l'entrée des deux modes ;
  seules des lignes `amiibo: stop detection` passent alors, trop irrégulières d'un lancement à l'autre pour servir
  de signal. **Écarté** : accrocher la question à un appel nn::hid pour ces modes. Ils prennent les manettes branchées
  dans l'ordre des npads, donc les amis invités avant (F1 > Multiplayer) passent bien avant la 2e manette locale.
- Build de test **`test-314f8f3`** (« top », run 52127340152, SHA-256 du zip
  `7b29e96db5f2bf6a90d6badf96376902978e26946161d59c478f97b0f12a212a`) : l'ordre des joueurs et le lien hors du journal.
- **Corrigé** : le lien du navigateur était dans le journal, par `menu_notice`, qui écrivait le texte de chaque
  message (le lien s'y affiche). `log_redact.c` remplace un lien par `<link>` dans la ligne `notice:` ; testé par
  `tests/stream`. Le lien de ce journal ne marche plus (le tunnel s'arrête avec le jeu).
- Build de test **`test-b3dd5ca`** (« top », run 52122472142, SHA-256 du zip
  `e2c52c208650eb288fc35abe35ec2badd025083b557db69f54aad621eab74cb3`) : le navigateur, la question (aussi avec toutes
  les manettes) et « Multiplayer ».

## GameShare (27/12/2026, Kiro, branche `feat/gameshare`, partie de `feat/internet-play`)

- **Ce que fait le jeu** (log `TRACE = host` du mainteneur, `logsup.7z`, supprimé ; code du jeu) : `CreateIndividualDisplays`,
  `GetNativeWindowHandle` (une image par invité), `GetRequiredMemorySize`, `Initialize`, `SetSupportedHidFeatureSet`,
  `SetGuestNpadJoyHoldType`, `SetSupportedGuestNpadStyleSet`, puis `OpenSessionWithMatchmakeSupport` : 0 = ouverte,
  `0x3d1f` = annulée (retour sans erreur), autre = l'erreur **2162-0001** (`nro+0xd36618`). Le runtime répondait 0x2a2
  (« indisponible ») : c'était l'erreur. Ensuite (`nro+0xd36a6c`) : l'événement de connexion, puis `GetConnectionState`,
  un **masque** (bit n = l'invité n, 3 au plus), et `StartStreaming`. Les manettes des invités par `GetGuestPadStates`
  et `GetGuestPadStyleSet` (`nro+0xd35494` à `0xd35c68`), le son par `WriteGuestAudioStream` (`nro+0xd37258`).
- **Étape 1, premier build** : la session s'ouvre (0), chaque navigateur connecté au partage navigateur est un invité
  (masque), un fil signale l'événement quand ça change, `StartStreaming` -> 0 ; chaque appel GameShare est noté.
  Pas encore : les manettes des invités (rendues vides), leur image (`GetNativeWindowHandle` -> 0), le son.
- **Essai de `test-e197e1b`** (27/12/2026, mainteneur, un PC, `logs.7z` sur `mkw-analysis`, supprimé) : plus
  d'erreur 2162 ; `CreateIndividualDisplays(3)`, `GetNativeWindowHandle(guest 0 à 2)`, `Initialize(type 0, mode 1)`,
  la session s'ouvre, l'événement, `GetConnectionState -> 0`, puis `Finalize` aussitôt, 6 fois. Aucun navigateur
  connecté (le partage navigateur démarré, personne sur le lien) : sans invité, le jeu ferme la session. Sur la
  console, `OpenSessionWithMatchmakeSupport` montre l'attente d'un invité du système et ne revient qu'avec un invité
  ou une annulation. **Changé** : l'appel attend qu'un ami soit connecté au navigateur (0), ou B de l'hôte, ou 3 min
  (0x3d1f, annulé), avec un message qui rappelle d'envoyer le lien.
- **Essai 1 de `test-5ab81d5`** (28/12/2026, mainteneur, `try1.zip` sur `mkw-analysis`) : on arrive en match (Mario
  contre Luigi), mais l'écran de l'hôte alterne d'une image à l'autre entre sa vue et celle de l'invité (« Au service »).
  Le jeu crée une fenêtre NVN 1280x720 par invité sur le handle de `GetNativeWindowHandle` et y présente la vue de
  l'invité ; le handle nul envoyait ces images à l'écran de l'hôte. **Changé** : un handle par invité
  (`stpl_guest_window`, `ov_net.c`) ; `nvnQueuePresentTexture` garde ces images hors de l'écran de l'hôte, du rythme et
  du pas de temps. Pas encore : envoyer la vue de chaque invité à son navigateur (aujourd'hui une seule image, celle de
  l'hôte, pour tous les navigateurs ; il faut une capture et un encodeur par invité).
- **Vue propre à chaque invité** (28/12/2026, choix du mainteneur : « d'abord la vue propre à chaque invité dans son
  navigateur ») : le navigateur de la place n du partage est l'invité n (`webplay_guest_mask`, le masque de
  `GetConnectionState`). À chaque présentation sur la fenêtre de l'invité n, quand une image est due (cadence F1 >
  Multijoueur, `webplay_guest_take`), `vk_guest_cap.c` la réduit et la copie dans un tampon lisible (anneau de 3, sans
  attente) ; la plus récente finie part à `webplay_push_guest_video`. Chaque navigateur prend l'image de son invité
  tant qu'il en arrive une depuis moins d'1 s (`stream_source_pick`, testé dans `tests/stream/run.py`), sinon celle de
  l'hôte. Pas encore : les manettes des invités, le son, Steam.
- **Essai de `test-1277dc3`** (28/12/2026, mainteneur, un ami dans le navigateur, archive sur `mtf-analysis`,
  supprimée) : **vérifié**. L'écran de l'hôte ne montre que sa vue (plus d'alternance) ; l'ami voit sa propre vue
  (« 1 oui ») ; le flux à 30 images/s sans perte, l'hôte à 60. **La manette de l'ami joue son personnage** (« la
  manette fonctionné sans problème ») alors que `GetGuestPadStates` rend encore vide : le jeu lit aussi le joueur 2
  local, que pilote la manette du navigateur. Rien à changer pour les manettes tant que ça marche. **Le son aussi est
  bon** (« le son était ok ») : le navigateur reçoit le mélange de l'hôte, `WriteGuestAudioStream` reste ignoré.
  Reste : les invités Steam.
- **Steam dans GameShare** (28/12/2026, le mainteneur : « steam uniquement à la sélection des joueurs en local après
  avoir gameshare ») : un invité Steam n'est **pas** un invité GameShare (Steam ne diffuse que la fenêtre de l'hôte,
  une seule image pour tous). Il joue comme joueur local de l'hôte, choisi à la sélection des joueurs en local qui
  suit GameShare, et voit l'écran de l'hôte. Écartés : l'invité Steam comme invité GameShare avec l'image de l'hôte,
  l'écran partagé chez l'hôte. Le masque de `GetConnectionState` ne compte que les navigateurs (`webplay_guest_mask`).
- **La couleur du menu F1** (28/12/2026, le mainteneur : « la couleur du menu F1 est la même que dans le menu F1 de
  Mario Kart, il en faut une autre » ; Orbitals est bleu) : **choix B, « Fever (feu) »** parmi quatre maquettes (actuel
  vert et or, A balle de tennis, B feu, C court et balle) : fond brun-rouge sombre, titres et valeurs orange doré
  (#FFB12E), sélection rouge-orangé (#FF5A2A), boutons rouges (`menu.cpp` `style_init`, `option_rows.cpp`).
- **GameShare, la règle simple** (28/12/2026, le mainteneur : « quand on choisit le gameshare, quel que soit le choix
  après local/gamechat > individuel/joueurs en équipe > simple/double, ça fonctionnera que si 1, 2 ou 3 joueurs
  rejoignent le gameshare via l'invitation du online par navigateur ») : les invités GameShare sont **uniquement** les
  1 à 3 amis du lien du navigateur, pour toutes les variantes ; sans ami du lien, pas de GameShare. C'est ce que fait
  `stpl_open_session` (attente d'un navigateur, B ou 3 min : annulé).
- **En GameShare, ni Steam ni 2e manette locale** (28/12/2026, le mainteneur : « en gameshare on oublie steam et on
  désactive la 2e manette branchée en local ») : de son choix à 3 s après sa fin, `input_gameshare(1)` : seul le
  1er gamepad de l'hôte garde son joueur (`input_order_gameshare`, testé dans `tests/input/run.py`), les joueurs
  suivants sont seulement les navigateurs. Remplace l'entrée « Steam dans GameShare » ci-dessus.
- **Le parcours voulu de GameShare** (28/12/2026, le mainteneur) : choisir GameShare dans le jeu suffit, sans passer
  par F1 ; le partage navigateur démarre seul et un message donne le lien à envoyer ; puis « Commandes par boutons »
  (**les commandes dynamiques sont à désactiver**) ; Simple = l'hôte contre un ami du lien ; Double = en plus, au
  choix, une manette locale et/ou un invité Steam. **Fait** : `CreateIndividualDisplays` (le premier appel GameShare)
  démarre le partage (`webplay_start_as(UI_NOTICE_GAMESHARE_LINK)`), le lien est copié et redit toutes les 20 s
  pendant l'attente. **Commandes dynamiques désactivées** (« on désactive aussi totalement les commandes dynamiques ») :
  le jeu règle les invités avant la session (`nro+0xd36594` à `0xd365dc`) : « dynamiques » = `SetSupportedHidFeatureSet(1)`
  et styles 0x18/0x19 (Joy-Con seuls), « par boutons » = 0 et 0x1f. Avec 1, `OpenSessionWithMatchmakeSupport` rend
  0x3d1f (annulé) avec `UI_NOTICE_GAMESHARE_MOTION`. Le Mode dynamique l'était déjà (`ov_hid.c`).
  **Une manette par navigateur en GameShare** (option 1 du mainteneur) : pendant `input_gameshare`, la 2e et la 3e
  manette d'un navigateur ne jouent personne (une déjà là rend son joueur) ; hors GameShare, jusqu'à 3 comme MKW.
- **Essai de `test-6ad0edd`** (28/12/2026, log `logs.7z` sur `mtf-analysis`, supprimé) : le partage démarre seul, le
  lien en 5 s, sa notice part. Mais `OpenSessionWithMatchmakeSupport` bloque le jeu pendant l'attente (sur la console,
  c'est l'écran du système) : aucune image pendant 9 s (« HANG WATCHDOG », pire image 8964 ms), donc l'écran figé et
  les notices invisibles (elles sont dessinées à chaque présentation) ; annulé au bout de 9 s (B). **Changé** :
  pendant l'attente, `nvn_present_again` (`nvn_api_obj.c`) remontre la dernière image avec l'overlay toutes les
  33 ms quand le jeu n'a rien présenté depuis 100 ms.
- **Essai de `test-67a2358`** (28/12/2026, `logs.7z`, supprimé) : l'écran vit pendant l'attente, le lien en 4,5 s,
  l'ami rejoint au bout de 13 s, le match se joue. Deux défauts : (1) la **première** session finit aussitôt
  (`GetConnectionStateChangedEvent` puis `Finalize`, déjà dans `test-1277dc3`) : le jeu essaie l'événement une fois
  (`nro+0xd36a70`) et, non signalé, quitte GameShare ; l'hôte devait le choisir à nouveau. **Changé** : l'événement
  est signalé dès sa création si la session est ouverte avec un invité. (2) Le mainteneur : quitter GameShare doit
  couper le partage navigateur. **Changé** : `Finalize` demande l'arrêt, fait 3 s plus tard sauf si GameShare
  rouvre, et seulement si c'est GameShare qui l'avait démarré (pas un partage lancé depuis F1).
- **Démarrer le partage dès le choix de GameShare** (28/12/2026, le mainteneur : « 2, tu as tout, normalement tu devrais
  trouver facilement ») : le premier appel `nn::streamplay` ne vient qu'après « Commandes par boutons »
  (`test-5354616`, aucun appel à l'écran des commandes). Le code du jeu n'a ni RTTI ni noms de fichiers en clair. Le
  bloc des réglages de la partie est à `nro+0x190e0b8` (pointé par `nro+0x175edb0`), remis à zéro par chaque mode du
  menu principal (`nro+0xb5e360`, dix appelants), GameShare y range « boutons/dynamiques » (+0xd4, lu par
  `nro+0xc13210`) ; l'objet de session GameShare est pointé par `nro+0x3e17e80`. `MTF_WATCH` sur +0x20..0x3f (log
  `052511`) : les écritures sont dites « by host » (pas de pile du jeu) et les lignes de soumission ont pris les 4000
  lignes. **Ajouté** : `MTF_WATCH_GLOBALS=1` (`diag_watch.c`) note chaque mot de `nro+0x190df00..0x190f000` qui change,
  à chaque présentation, pour voir ce que l'entrée dans GameShare écrit.
- **Trouvé avec `test-90d4c4c`** (`WATCH_GLOBALS`, log `053358` et vidéo, supprimés) : le mode du menu principal est
  le mot `nro+0x190edb8` (0 menu principal, 3 Jeu libre, **9 GameShare** du choix jusqu'au retour au menu principal, à
  travers « en local / via GameChat », les commandes et le match) ; le nom de la séquence en cours est une chaîne à
  `nro+0x190ed90` (« shuriken » pour GameShare, « free » pour Jeu libre). **Changé** : `stpl_frame` (`ov_net.c`, à
  chaque présentation) démarre le partage quand le mode passe à 9 et demande l'arrêt 1 s après qu'il le quitte ;
  `Finalize` ne l'arrête plus (il vient aussi en revenant des commandes à « en local / via GameChat »).
- **Essai de `test-0bc15c6`** (28/12/2026, mainteneur, 2 amis du navigateur, logs `054107` et `054534` et vidéos,
  supprimés) : **vérifié**. Le partage démarre au choix de GameShare (« GameShare chosen in the main menu »), le lien en
  4 s, à l'écran « en local / via GameChat » ; deux navigateurs (joueurs 2 et 3), masque `0x3`, chacun voit la vue de
  son invité ; en local (`Initialize` type 0) et via GameChat (type 1) ; Double à 3 joueurs et un ORDI. Quitter vers
  le menu principal coupe le partage (« stream: stopped »), les manettes reviennent. « Commandes dynamiques » :
  l'avertissement du jeu, puis l'applet manettes refusé (`ov_hid.c`, comme le Mode dynamique) ramène au choix des
  commandes ; le refus de session de `63ac5a1` n'a pas servi. La notice disait « Mode dynamique » : **changée** pour
  nommer les deux.
- **Jeu en ligne → Jeu en local, fait** (28/12/2026, relevé `test-b69b6ac` `WATCH_GLOBALS`, log `123126` et vidéo,
  supprimés) : Jeu en local = mode 8, séquence « local » ; Jeu en ligne = mode 7, séquence « room » (puis
  `IsNetworkAvailable` et le retour au menu). Le menu principal choisit sa branche par une table de sauts sur la tuile
  choisie (`nro+0xc1b4dc` `ldr w19, [x25, #0xe0]`, 0 à 13), chaque branche écrit la chaîne et le mode. **Changé** :
  un patch (`patches.txt`, set `online_local`, index 2, `MTF_ONLINE_AS_LOCAL`, 1 par défaut) appelle
  `ov_online_as_local` (`ov_net.c`) à la place de ce chargement : 7 devient 8, avec une notice qui renvoie à F1 > Jeu
  en local par Internet. Le patch change le code généré : chaque joueur refait la préparation du jeu une fois.
- **Essai de `test-80f26df` sur deux PC par Internet** (28/12/2026, mainteneur, `pc1.7z` et `pc2.7z` sur
  `mtf-analysis`, supprimés) : **vérifié**. La préparation a refait le code généré sans erreur (218 s et 532 s). Les
  deux PC choisissent Jeu en ligne : la notice, puis l'écran du Jeu en local. Le PC 1 crée la partie publique (F1 >
  Jeu en local par Internet), le PC 2 la trouve et s'y connecte (10.77.0.2). Le salon montre les deux pseudos
  (« mco2vie », « sined »), puis un match se joue entre les deux PC à 60 images/s.
- **Mot de passe du Jeu en local par Internet : bug trouvé** (28/12/2026, `test-d83be70`, logs et vidéos des 2 PC,
  supprimés) : le mot de passe tapé n'arrivait jamais (« create a public game without a password », la partie sans
  cadenas chez le PC 2). Cause : `menu.cpp` vidait le champ de l'hôte **à chaque image** tant qu'aucune partie
  n'était créée ; ImGui montrait les points de son propre tampon pendant la frappe. **Corrigé** : les deux champs ne
  sont vidés qu'à la fin de leur session. `tests/internet/run.py` échoue sans la correction. Pas le réseau commun.
  **Vérifié** avec `test-e95d61a` (le mainteneur : « ok là c'est bon, tout fonctionne »).
- **Icônes des boutons du jeu** (28/12/2026, le mainteneur : « il nous manque les prompts des manettes en jeu en
  fonction des manettes ») : F1 > Commandes > Icônes des boutons ne change que les glyphes privés U+E0A0..E0F2 de la
  police système (`ov_font.c`, 2 glyphes seulement dans les logs) ; la plupart des invites (salon « ⊕ / ⊖ Commencer »,
  « Lancer » en match) restent celles de la Switch. Le RomFS est une seule archive Camelot (`romfs/42`, « CRA. »,
  8 Go, compressée), pas lisible telle quelle. Relevé F12 (`MTF_DUMP=key`, log `logs.7z`, supprimé) : tout le texte
  de l'interface passe par **un seul cache de glyphes r8 8192x2048** (tex 257, à `0x705f92000`, écrit par le CPU),
  donc par le moteur de police vectorielle. **Ajouté** : `MTF_FONT_TRACE=1` (polices chargées, points de code au-delà
  de U+2000 demandés) pour trouver ceux des invites.
- **Relevé `FONT_TRACE` de `test-486c128`** (28/12/2026, `logs.7z`, supprimé) : le jeu demande à la police
  vectorielle les glyphes privés U+E0A4/E0A5/E0B5/E0B6/E0E4/E0E5 (L, R), E0AB/E0AD/E0AE (croix), E0EF à E0F2 (+, -),
  tous dans la table de `ov_font.c` : le titre montre bien LB et RB redessinés (mais flous et mal formés dans le
  cache, un atlas en champ de distance). Les autres invites sont des **images** : « Servir » en match a le losange
  des quatre boutons de la Switch, pas un caractère. Probablement des petites textures BC4 (28x28, 86x86, 16x37...).
  **Ajouté** : `MTF_DUMP_TEX=small` (toutes les textures 2D jusqu'à 256x256) et les blocs bruts `.bin` des
  textures BC, pour les identifier.
- **Les images d'invites trouvées** (`test-c58774b`, `DUMP_TEX = small`, `logs.7z`, supprimé ; blocs BC4 décodés hors
  jeu) : six textures BC4 86x86, reconnues au hachage FNV-1a de leurs blocs : le losange avec le bouton allumé à droite
  (A), en bas (B), en haut (X), à gauche (Y), puis L et R. **Ajouté** : `pad_icons.c` les remplace à l'envoi
  (`vk_texture.c upload`) par nos icônes Xbox (A, B, X, Y, LB, RB) ou PlayStation (croix, rond, carré, triangle, L1,
  R1), et les renvoie quand la manette change ; Nintendo et le clavier gardent celles du jeu. Le bouton suit la
  disposition : par les inscriptions (défaut) le A de la manette est le A de la Switch, par position (`PAD_LAYOUT =
  positional`) c'est le bouton à droite. `ov_font.c` suit maintenant la même règle (il dessinait par position).
  Testé par `tests/padicons/run.py`. Reste : les glyphes LB/RB du titre sont flous (l'atlas des caractères est un champ
  de distance).
- **Essai de `test-ef7f69a`** (28/12/2026, 2 PC, `pc1.7z` et `logpc2.7z`, supprimés) : les six images reconnues et
  remplacées (« Lancer », « Servir », le Guide des commandes en Xbox sur le PC 1). PC 2 : DualSense joueur 1, Xbox
  joueur 2 en **écran partagé** : les deux moitiés avaient les icônes PlayStation (une seule image, la manette du
  joueur 1). **Changé** (le mainteneur : « oui » pour l'écran partagé et GameShare) : l'image du jeu garde ses
  icônes Nintendo ; `vk_pad_icons.c` fait une fois nos 12 images (6 icônes, Xbox et PlayStation) ; à chaque tirage qui
  échantillonne une image d'invite, `vk_exec_draw.c` prend celle de la manette du joueur de cet endroit : la moitié
  (ou le quart) de la passe d'après le ciseau (sinon la fenêtre d'affichage), et en GameShare la passe dans l'image de
  fenêtre d'un invité (`vk_guest_target_addr`) est le joueur de son navigateur (manette Xbox supposée). Les écrans
  communs (menus, pause) : le joueur 1. La ligne `vk: button prompt picture N for player P (pass, scissor)` (8 fois)
  dira si le découpage est le bon. Les glyphes de la police (`ov_font.c`) suivent encore le joueur 1.
  **Vérifié** avec `test-dd6ff6e` (le mainteneur : « ça fonctionne parfaitement »).
- Le lanceur dit « GitHub a refusé le jeton » quand la limite de 5000 requêtes/heure du compte est atteinte
  (`tools/prepare/update.py` prend 401/403/404 pour un refus) : la limite était à 0 le 28/12/2026 vers 04:00.
  **Laissé tel quel** (le mainteneur, 28/12/2026 : « oublie le message jeton refusé du lanceur »).
- **Essai 2 (Jeu en ligne)** (`try2.7z`) : `IsNetworkAvailable() -> 1`, puis
  `nn::account::EnsureNetworkServiceAccountAvailable` (`nro+0xca8780`) répond « indisponible » (`ov_offline.c`) :
  « Veuillez patienter... » puis retour au menu. Le passer à 0 mènerait au jeton du compte puis à la connexion aux
  serveurs du jeu : à étudier avant de le brancher sur le Jeu en local par Internet (jamais les serveurs de Nintendo).

## Phase 3 : le jeu par Internet (27/12/2026, Kiro, branche `feat/internet-play`)

- **Copié de MKW Together** (@ 6d11f17b, MIT, le code du mainteneur) : `internet/lan_peer.cjs`, `lan_route.cjs` (4 PC :
  l'hôte 10.77.0.1, les amis 10.77.0.2 à .4 ; l'app Nostr `mtf-lan`, à part de MKW et d'Orbitals), `runtime/inet.c`,
  `inet.h`, `inet_win.c` (depuis `ov_inet*` : sans mods, sans interrupteur LAN, le dossier du programme), Node.js et ses
  paquets épinglés (`tools/nodelib.py`, les mêmes sha256 que `tools/build/dist.py` de MKW), le test du public
  (`tests/internet/`).
- **Branché sur `ldn.c`** : pendant une session, les sockets du Jeu en local (contrôle et jeu) sont des sockets locaux
  qui parlent au programme d'aide (trames `MKI1` de `inet.h`) ; l'adresse « réelle » d'un PC est son adresse de session,
  un port son port virtuel (chaque socket enregistre le sien), une recherche part vers 10.77.0.255 et attend 600 ms au
  lieu de 200. Le reste de `ldn.c` ne change pas. `tests/ldn` (`internet`) : un faux programme d'aide sur la machine.
- **Le menu** (F1 > Multiplayer > Jeu par Internet, `inet_section` de `ui/menu.cpp`) : pseudo, mot de passe (vide :
  aucun), **Créer une partie** (`inet_host_public` : la partie va dans la liste dès que le programme d'aide est prêt,
  avec son mot de passe), **Trouver une partie** (la liste, Rejoindre, le mot de passe d'une partie qui en demande un),
  les joueurs connectés avec Exclure, Arrêter. Les codes restent dans le programme d'aide, sans bouton.
- **Vérifié ici** : `tests/internet` (liste, mot de passe jamais affiché, exclure, bloquer, partie pleine à 4 places),
  `tests/ldn` (dont `internet`), le runtime compile (108 sources). **Pas encore essayé dans le jeu.**
- **Premier essai, `test-0eef8e0`** (27/12/2026, mainteneur, ses deux PC ; logs supprimés après analyse) : **la
  session se fait** (l'hôte crée, la partie est dans la liste, le PC 2 la rejoint en 10.77.0.2, le pseudo arrive),
  mais personne n'entre dans le Jeu en local ensuite (aucune ligne `ldn`) : « les 2 joueurs sont reconnus comme joueur
  1 », normal hors du Jeu en local (chaque PC sa partie). Expliqué au mainteneur. **Bug trouvé** : taper un pseudo ou
  un mot de passe avec un E (ou un Q) changeait d'onglet (les touches d'onglet du menu). **Corrigé à vérifier** : Q et
  E ne changent plus d'onglet pendant la saisie (`WantTextInput`), les gâchettes LB/RB si.
- **Deuxième essai, `test-0eef8e0`** (27/12/2026, mainteneur, ses deux PC ; logs supprimés après analyse) : **Jeu en
  local par Internet vérifié jusqu'au salon** : le PC 2 trouve le salon par la session (`found=1`), le rejoint (2
  joueurs sur 4, « joined from 10.77.0.2:7777 »), paquets de jeu dans les deux sens par le programme d'aide ; ~1 min
  dans le salon, sans erreur. « Les 2 joueurs sont reconnus comme joueur 1 » : cause pas trouvée dans les logs ; les
  deux PC donnaient au jeu le même nom de compte, « Local » (`ov_system.c` GetNickname, écrit en dur).
- 27/12/2026 : **chaque PC donne au jeu son pseudo** (le mainteneur : « c'est une bonne idée ») : GetNickname rend
  `MTF_INET_NAME` (le pseudo de F1 > Multiplayer), 10 caractères au plus comme sur la console, « Local » sans pseudo
  (`inet_game_nickname`). À vérifier : que le jeu montre bien deux noms, et si « joueur 1 » venait de là.

## Phase 2 : Jeu en local entre deux PC (27/12/2026, Kiro, branche `feat/local-play`)

- **Étude de `runtime/ldn.c`** (MTF Recomp, « clean-room », 838 lignes) : **actif par défaut** (`MTF_NET` vide ;
  `MTF_NET=offline` le coupe ; les commentaires qui disent `MTF_NET=ldn` sont faux). Un port de contrôle UDP (11452,
  `MTF_LDN_PORT`) ; la recherche envoie à 255.255.255.255, à 127.0.0.1 et à `MTF_LDN_HOST`, et attend 200 ms ;
  rejoindre, synchronisation, table des ports ; adresses virtuelles 10.114.0.x (hôte 10.114.0.1). Sockets du jeu en
  **UDP seulement** (pas de Connect, Listen, Accept : un jeu qui en aurait besoin s'arrêterait sur une erreur nommée).
  Pas de contrôle du mot de passe du réseau. Écrit pour deux jeux sur un même PC.
- **Bug trouvé et corrigé** : l'hôte se décrit à 127.0.0.1 ; entre deux PC, la station envoyait les paquets de jeu
  pour l'hôte à elle-même et prenait ceux de l'hôte pour un inconnu. Elle garde maintenant l'adresse d'où viennent les
  paquets de l'hôte. `tests/ldn` (nouveau, dans Checks) échoue sans la correction.
- **Ajouté** : chaque réponse de recherche porte la version du build ; une partie d'une autre version n'est pas listée
  (ligne `ldn: a game of another version at ...` et un message), le mainteneur voulant « la même version du jeu et
  du lanceur ». Le journal donne aussi le code de l'erreur que le jeu affiche (`ErrorResultVariant ...`).
- **Inconnu** : si « Jeu en local » va jusqu'à `CreateNetwork` et `Scan`. Un log du 27/12/2026 (03:14) montre
  `ldn: Initialize() -> 0`, `ldn: Finalize()`, puis « the game asks to show an error » : le jeu a peut-être refusé
  quelque chose juste après. À voir avec le code d'erreur.
- **GameShare** passe par `nn::streamplay` (prêt, sans session ni invité, `ov_net.c`), pas par `nn::ldn` : sujet de
  la phase 3.
- **À essayer** : 1. un PC, « Jeu en local », créer une partie, envoyer le log ; 2. deux PC au même build, l'un crée,
  l'autre cherche ; le pare-feu de Windows doit autoriser le jeu sur les réseaux privés.
- **Essai de `test-d2caab0`** (27/12/2026, mainteneur, un PC, `loglas.7z`) : « il se passe rien ». À chaque entrée
  dans Jeu en local : `ldn: Initialize() -> 0`, aussitôt `ldn: Finalize()`, puis `err: ... (ErrorResultVariant 0x2
  0x90e 0x2)` (5 fois) ; aucun autre appel `ldn` journalisé (ni Scan, ni CreateNetwork). L'applet d'erreur ne fait que
  journaliser : rien ne s'affiche, d'où « rien ». **Hypothèse** : `SetProtocol` (Switch 2) était répondu par « rien »,
  `x0` gardant l'argument ; si le jeu y lit un Result, il voit un échec. Il rend maintenant 0, et le journal dit le
  premier `GetState` et `SetProtocol` après chaque Initialize, et d'où vient l'erreur (`from ...`). Le code d'erreur
  (0x90e = 2318, 2 ?) reste à comprendre.
- **Essai de `test-7946c87`** (27/12/2026, mainteneur, un PC, `log1s.7z`) : **le jeu va plus loin**. `GetState() ->
  0`, `Initialize() -> 0`, `SetProtocol(4)`, `GetState() -> 1`, `AttachStateChangeEvent(...)`, puis l'erreur
  `ErrorResultVariant 0x2 0x90e 0x8 0x7, from nro+0xca82dc` (le deuxième nombre passe de 2 à 8 : ce n'est plus la même
  étape qui échoue), puis `Finalize()`. Rien d'autre de `ldn` entre les deux : l'appel qui échoue est ailleurs.
  **Plantage à la deuxième entrée** dans Jeu en local : `access violation ... writing address 0x103d` dans
  `nn::os::CreateSystemEvent`, appelé par une fonction hôte (`kern_bind_system_event`) depuis un fil du jeu
  (`nro+0xca4618`, `nro+0xca5220`), avant tout `ldn: Initialize` ; l'événement passé (0x102a ?) n'est pas une adresse.
  **Prochain essai sans build** : `TRACE = host` dans `mtf.ini`, une seule entrée dans Jeu en local : le journal donne
  la première fois que le jeu appelle chaque fonction hôte, avec d'où (`host call ... from ...`).
- **Essai `TRACE = host`** (27/12/2026, mainteneur, `test-7946c87`, `leeeogs.7z` déposé sur `mkw-analysis`) : après
  `AttachStateChangeEvent`, le jeu appelle `GetDisconnectReason` puis `GetNetworkInfo`, et l'erreur suit. **Cause
  trouvée** : à `nro+0x80e45c` le jeu masque le Result de `GetNetworkInfo` (`& 0x3fffff & ~0x1e00`) et ne continue
  que pour `0x40cb` (module 203 de `nn::ldn`, description 32, état invalide : pas encore de réseau) ; `ldn.c` de MTF
  Recomp rendait `0x20a2` (module 162, description 16). **Corrigé à vérifier** : les Results de `ldn.h` passent au
  module 203, l'état invalide à `0x40cb` ; `tests/ldn` (cas `info_before_network`) échoue sans. Les descriptions de
  `UNAVAILABLE` (1) et `CONNECTION_FAILED` (22) restent celles de MTF, non vérifiées.
- **Essai de `test-cc18287`** (27/12/2026, mainteneur, `log23s.7z` sur `mkw-analysis`, supprimé après analyse) :
  plus d'erreur, le jeu va jusqu'à **`OpenStation`**, puis plante (`writing address 0x103e` dans
  `nn::os::CreateSystemEvent`), deux fois. **Cause trouvée** (pile de l'hôte nommée avec `Mtf-together.exe` du build) :
  `ldn_ov_attach` relisait `arg_x(c, 0)` **après** `kern_bind_system_event`, qui appelle le SDK sur ce `Cpu` et laisse
  dans `x0` le handle de l'événement ; `ldn.c` gardait donc le handle (0x102b) comme adresse de l'événement, et le
  premier changement d'état le liait à l'adresse 0x102b. Même cause pour le plantage à la deuxième entrée (0x102a,
  signalé par `Initialize`). **Corrigé à vérifier** : l'argument est lu une fois. Pas de test (il faudrait faire
  tourner le SDK du jeu) ; à retenir : **ne jamais relire `arg_x`/`arg_p` après un `rt_call` ou un
  `kern_bind_system_event` sur le même `Cpu`**.
- **Essai de `test-500cfd9`** (27/12/2026, mainteneur, un PC, `log200s.7z` sur `mkw-analysis`, supprimé après
  analyse) : **plus de plantage**. Le jeu cherche (`OpenStation`, `Scan`, `CloseStation`, deux fois), puis crée une
  partie (`OpenAccessPoint`, `SetAdvertiseData`, `CreateNetwork` -> 0, « max 4 nodes, user 'Local' »),
  `GetIpv4Address`, ouvre un socket UDP, `Bind`, `GetSecurityParameter`, `RecvFrom` : il attend des joueurs.
  **Bug trouvé** : `Scan(max=0)`. `ldn_ov_scan` (de MTF Recomp) prenait le 5e argument (le canal, 0) pour la taille
  de la liste, qui est le 3e (24 à `nro+0x80bbcc`) : aucune recherche ne pouvait lister une partie. **Corrigé à
  vérifier** sur deux PC. Les autres signatures (Connect, CreateNetworkPrivate, SetAdvertiseData) relues : bonnes.
- **Essai de `test-651814c`** (27/12/2026, mainteneur, `logs.7z` sur `mkw-analysis`, supprimé après analyse ; les
  deux journaux viennent du même PC, RTX 4080) : `Scan(max=24, channel 0)` corrigé ; le jeu crée la partie et attend.
  **Vérifié par le mainteneur** : avec 2 joueurs, la question propose manette locale, Steam ou navigateur.
  **Bug trouvé** : « network created on port 65132 » : le jeu cherche d'abord (`OpenStation` ouvre le socket de
  contrôle sur un port choisi par le système), puis crée sa partie sur ce même port ; les autres PC cherchent sur
  11452 et ne l'auraient jamais trouvée. **Corrigé à vérifier** : héberger déplace le socket sur le port de contrôle
  (`ctrl_move_to_host_port`), ou le laisse et le dit si ce port est pris (deux jeux sur un PC). `tests/ldn`
  (`host_after_scan`) échoue sans.
- **Essai de `test-44314e9`** (27/12/2026, mainteneur, un PC (RTX 4080), deux journaux et une vidéo,
  `logzzzzzs.7z` sur `mkw-analysis`, supprimé après analyse) : « control UDP socket moved to port 7777 to host »,
  « network created on port 7777 » : **vérifié**. Vidéo : Jeu en local > 2 joueurs > Créer un salon, puis « Veuillez
  patienter... » sans fin. Le journal finit sur `RecvFrom` du socket de jeu de l'hôte. **Cause trouvée** : le jeu
  l'appelle avec `MSG_DONTWAIT` (0x80, `nro+0x7e21fc`) à chaque image ; `ldn_sock_recvfrom` ignorait les drapeaux et
  attendait un paquet que personne n'envoie. **Corrigé à vérifier** : sans paquet, retour immédiat avec EAGAIN (35).
  `tests/ldn` (`recv_dontwait`) échoue sans.
- **Essai de `test-e0d4971`** (27/12/2026, mainteneur, un PC, journal et vidéo, `logs.7z` sur `mkw-analysis`,
  supprimé après analyse) : plus d'attente sans fin, mais après le premier `RecvFrom` vide le jeu lit
  `GetLastError`, ferme son socket, `Finalize`, puis l'erreur `0x2 0x90e 0x19eb 0x3`. **Cause trouvée** : les errno de
  `nn::socket` sont ceux de Linux ; le jeu traduit `GetLastError` par une table (`nro+0x7e2370`) où 4 et 11 veulent
  dire « réessayer », 110 ETIMEDOUT. `ldn.c` (MTF Recomp) rendait ceux de BSD (35 pour EAGAIN, 50 ENETDOWN...).
  **Corrigé à vérifier** : EAGAIN 11, ENETDOWN 100, EADDRINUSE 98, ECONNRESET 104, ENOTCONN 107.
  `tests/ldn` (`recv_dontwait`) échoue sans.
- **Essai de `test-ef98c5c`** (27/12/2026, mainteneur, un PC, `log3s.7z` sur `mkw-analysis`, supprimé après
  analyse) : le jeu ferme maintenant sa partie proprement (`Close`, `DestroyNetwork`, `CloseAccessPoint`,
  `Finalize`), avec une autre erreur, `0x2 0x90e 0x6 0x3`. Dans le code du jeu, un `RecvFrom` vide (0 ou -1 avec
  EAGAIN/EINTR) donne le Result `0x2c09`, celui de « rien reçu », utilisé à beaucoup d'endroits : le 11 est donc
  compris, l'échec est ailleurs. `TRACE = host` ne nomme que le premier appel : **ajouté** un journal des 12 premiers
  appels après chaque Initialize de `GetState`, `GetNetworkInfo`, `GetIpv4Address`, `GetSecurityParameter`,
  `RecvFrom`, `SendTo` et `GetLastError`, avec leurs résultats.
- **Essai de `test-11ed49b`** (27/12/2026, mainteneur, un PC, `logs.7z` sur `mtf-analysis`, supprimé après analyse)
  : après `CreateNetwork`, le jeu interroge son socket à chaque image (`RecvFrom` -> -1, errno 11, compris) et
  `GetIpv4Address` (10.114.0.1/16), sans jamais rien envoyer, puis ferme la partie avec `0x2 0x90e 0x6 0x3`. Les
  12 lignes de `GetState` et `GetNetworkInfo` étaient prises avant `CreateNetwork` : on ne sait pas ce qu'il lit
  après. **Ajouté** : `GetState` noté à chaque changement, `GetNetworkInfo` à chaque changement de Result ou de
  nombre de joueurs, et les compteurs repartent à zéro à `CreateNetwork`.
- **Essai de `test-63748cd`** (27/12/2026, mainteneur, un PC, `logs.7z` sur `mtf-analysis`, supprimé après analyse)
  : après `CreateNetwork`, `GetState` -> 3 et `GetNetworkInfo` -> 0 (1 joueur sur 4) à chaque image, puis la partie
  est fermée (`0x6 0x3`). **Cause trouvée** : la structure `NetworkInfo` de `ldn.h` (MTF Recomp) n'avait pas la
  disposition que le jeu lit : il lit le nombre de joueurs max à 0x66 (`nro+0x80cc04`, `nro+0x80d2f8`) et la taille
  des données d'annonce à 0x26a (`nro+0x812540`) ; MTF mettait les compteurs au début (0x50). De plus `CreateNetwork`
  effaçait les données d'annonce posées juste avant par `SetAdvertiseData`, et `GetSecurityParameter` copiait 32
  octets d'un champ de 16. **Corrigé à vérifier** : disposition réordonnée (vérifiée par `_Static_assert` sur ces
  deux offsets), données d'annonce gardées, paramètre de sécurité = 16 octets + id de session. `tests/ldn`
  (`info_as_the_game_reads_it`) échoue sans.
- **Premier essai sur deux PC, `test-4f94b9a`** (27/12/2026, mainteneur ; PC 1 RTX 4080 hôte, PC 2 RTX 2060 SUPER
  à 192.168.1.170 ; `logspc1.7z` sur `mkw-analysis`, `logspc2.7z` sur `mtf-analysis`, supprimés après analyse) :
  **le salon reste ouvert, le PC 2 le trouve (`found=1`) et le rejoint** (`Connect() -> 0`, « node 1 (Local) joined
  from 192.168.1.170:62966 », 2 joueurs sur 4 des deux côtés). Ensuite l'hôte envoie au PC 2 (`SendTo` de 109 octets,
  12 fois au moins) mais le PC 2 ne reçoit rien (`RecvFrom` -> EAGAIN sans fin), puis se déconnecte avec
  `0x2 0x90e 0x215 0x7`. **Hypothèse** : le pare-feu de Windows du PC 2 rejette les paquets de jeu de l'hôte (non
  sollicités : le PC 2 n'a rien envoyé à ce port avant), ou un port mal traduit. **Ajouté** : le journal note le
  port de chaque socket de jeu lié, et les 16 premiers paquets de jeu envoyés (nœud, adresse et port réels) et
  reçus (d'où).
- **Deuxième essai sur deux PC, `test-8d75042`** (27/12/2026, mainteneur ; PC 1 192.168.1.192 hôte, PC 2
  192.168.1.170 ; `pc1.7z` sur `mkw-analysis`, `pc2.7z` sur `mtf-analysis`, supprimés après analyse) : les deux
  sockets de jeu sur le port 12345 des deux côtés. **1re tentative** : l'hôte envoie à 192.168.1.170:12345, le PC 2
  ne reçoit rien et abandonne (`0x2 0x90e 0x215 0x7`). **2e tentative** (PC 2 relancé, après le réglage du pare-feu
  demandé) : **les paquets de jeu passent dans les deux sens** et la partie dure ~6 min sans erreur, jusqu'à ce que
  les joueurs quittent (`Disconnect`, `DestroyNetwork`, sans erreur) ; un ami par navigateur a rejoint le PC 2 en
  même temps (720p30, aucune image perdue). **Jeu en local entre deux PC : fonctionne (vérifié)**, une fois le
  pare-feu de Windows ouvert à `Mtf-together.exe`. Reste à dire aux joueurs d'autoriser le pare-feu (Privé et
  Public), ou à l'ajouter au lanceur.
- **Journal allégé avant la fusion** (27/12/2026, choix 1 du mainteneur : fusionner la PR #16 avant la #17) : restent
  les changements de `GetState`/`GetNetworkInfo`, les sockets liés, les arrivées et départs, et le premier paquet de
  jeu de chaque sens après chaque Initialize ; les lignes de chaque `RecvFrom`, `SendTo`, `GetLastError`,
  `GetIpv4Address` et `GetSecurityParameter` sont retirées. `TRACE = host` n'est plus utile pour ce mode.

## Les modes du jeu (27/12/2026, Kiro, branche `feat/modes`)

- **Schéma** : [modes.fr.md](modes.fr.md) (et `modes.md`), d'après la liste du mainteneur, ses vidéos
  (`Enregistrements.d.ecran.7z`, `Enregistrements.d.ecrane.7z`) et ses logs (`lossssgs.7z`, build `test-f368b1c`).
- **Vérifié** : Tournoi double et Tours des épreuves en coop ouvrent l'applet manettes, la question s'affiche seule
  (log `165043` : deux fois, annulées). Jeu libre et Jeux spéciaux : aucun appel à l'applet.
- **Jeu libre et Jeux spéciaux** (vidéo du 27/12/2026 17:20, log `171938`) : en bas de l'écran des personnages,
  « Nombre de joueurs » se règle avec LB et RB (1 à 2 en simple, jusqu'à 4 en double). Au-dessus des manettes
  branchées (2), les joueurs en trop affichent « Rejoindre » et « Synchroniser une manette ». **Aucun signal nn::hid**
  : le jeu ne lit que les joueurs 1 et 2, rien ne change dans les styles ni les npads. Le mainteneur pense à une
  invitation automatique à cet endroit. Ajouté : le journal note aussi les npads dont le jeu demande le style
  (`hid: the game asks the style of players ...`), peut-être le signal.
- **« Synchroniser une manette » ouvre l'applet manettes** (log `174741`, `test-f368b1c`, `logs.7z`) : un appel par
  appui, du nombre de joueurs choisi (`wants 3 to 3`, `wants 4 to 4 players, 2 connected`), donc la question. Le
  geste (le mainteneur) : RB monte le nombre de joueurs (le 2e apparaît avec sa manette locale), puis Start donne
  l'invitation Steam ou navigateur. Écrit dans `README.md`, les deux guides et `modes`. Le mainteneur : « ça
  fonctionne parfois ». **Cause trouvée** : après une question fermée, plus de question pendant 15 s
  (`ANSWER_HOLD_S`, prévu pour le Tournoi qui redemande à chaque image) ; un appui dans ces 15 s ne donnait rien (`wants
  3 to 3 players, 2 connected: too few, closed as canceled` juste après une question). **Corrigé à vérifier** : une
  demande qui arrive après 1 s sans demande est celle du joueur, posée tout de suite ; seules les répétitions du jeu
  (moins de 1 s d'écart) attendent les 15 s. `tests/steam` échoue sans la correction.
- **Mode dynamique** (même log, entré 4 fois) : à l'entrée le jeu passe en Joy-Con seuls (`styles 0x18`, prise
  verticale `hold type 0`) et demande l'applet pour 1 joueur (`wants 1 to 1`) ; à la sortie `styles 0x1f`, `hold type
  1`, `wants 0 to 4`. Avec une manette Xbox, seule la croix directionnelle agit dans ce mode (le mainteneur : « une fois
  dans ce mode-là c'est la croix directionnelle qui est prise en compte ») : c'est elle qui permet d'en sortir.
- **Mode dynamique désactivé** (choix A du mainteneur, 27/12/2026, plutôt que B : présenter la manette comme un
  Joy-Con) : quand le jeu n'accepte que des Joy-Con seuls (aucun des styles 0x7), l'applet manettes se ferme comme
  annulé, avec un message (`UI_NOTICE_MOTION_ONLY`) et la ligne `hid: controller applet with single Joy-Cons only`.
  **Vérifié** avec `test-3919965` (ci-dessous) : le jeu revient au menu principal.
- **Essai de `test-3919965`** (27/12/2026, mainteneur, vidéo et log `180939`) : **vérifié**. En Jeu libre, Start
  donne la question à chaque appui, même juste après une question fermée : 2 joueurs (« jouer maintenant, ou inviter
  des amis ? », Steam choisi, la liste d'invitation s'ouvre), puis 3 et 4 joueurs (« comment les autres joueurs
  rejoignent-ils ? »). **Mode dynamique** : le jeu affiche d'abord son propre avertissement (Joy-Con tenus
  verticalement, Continuer ? Non / Oui) ; sur Oui, l'applet est refusé, notre message s'affiche et le jeu revient au
  menu principal (`styles 0x1f`, `hold type 1`). La ligne `asks the style of players` reste `1 2 3 4` quel que soit le
  nombre de joueurs : pas un signal, mais inutile maintenant que Start suffit.
- **Vidéo et log `175516`** (`prie.7z`, encore `test-f368b1c`) : Start sur le panneau J2 vide (Simple, 2 manettes
  branchées) donne la question « jouer maintenant, ou inviter des amis ? » ; en Double à 3 joueurs, Start sur J3
  ne donnait rien (`wants 3 to 3 ... too few` dans les 15 s) : le cas que la correction ci-dessus règle.

## Essai de `test-73412df` (27/12/2026, mainteneur, `logs9.7z`)

- **Vérifié, clavier** : `input: gamepads only, the keyboard plays no one` ; les icônes du jeu restent celles de la
  manette (une seule ligne `font: icon device -1 -> 2`, aucun passage au clavier malgré six ouvertures du menu F1).
- **Vérifié, Steam** : invité rejoint, DualSense joueur 2, manette Xbox joueur 3. Le premier lancement, Steam pas
  encore démarré, l'a dit dans le journal et à l'écran (`Steam is not running or not signed in`).
- **Plantage pas encore jugé** : un match joué jusqu'au bout sans plantage (« j'ai joué un match », le mainteneur ;
  `prepo: play report kept local` à la fin, environ 1 minute après l'arrivée de l'invité), pas de ligne `storage ...
  not all mapped`. Mais l'applet n'a jamais demandé 3 joueurs (seulement `2 to 2` avant l'invité, puis `1 to 1`), alors
  que les trois plantages venaient chacun juste après `3 to 3` ou `2 to 2 players, 2 connected`. **Confirmé par le
  mainteneur : match à 3** (« les deux manettes invitées jouaient ») : le jeu ne redemande donc pas toujours l'applet.
- **Bilan du plantage** : avant la protection, 3 plantages en 5 lancements à plusieurs ; avec elle (`test-1548b10`,
  `test-73412df`), 2 lancements à 3 sans plantage. La ligne `storage ... not all mapped` n'est jamais venue : la
  protection n'a pas eu à agir, ces deux parties ne prouvent rien. Statut : hypothèse, à confirmer par la ligne ou à
  écarter par un nouveau plantage (le rapport complet dira alors où chercher).

## Essai de `test-1548b10` (27/12/2026, mainteneur, `logs8.7z`)

- Partie à 3 (hôte + un invité Steam avec deux manettes) d'environ 6 minutes : **pas de plantage**, mais pas non plus de
  ligne `storage ... not all mapped` : le cas ne s'est pas présenté, rien n'est encore prouvé.
- **Signalé** : des touches du clavier dans les menus du jeu. Cause : les icônes suivent le dernier appareil, et
  `input_window_msg` passait au clavier à chaque touche ou clic dans la fenêtre (le menu F1 ouvert à la ligne 626 du
  journal, `font: icon device 2 -> 0` juste après). Les touches de l'invité étaient bien jetées. Corrigé par la
  décision « le clavier ne joue plus du tout » (branche `feat/controllers-only`).
- Build de test **`test-73412df`** (« top », run 52057481583, SHA-256 du zip
  `502ec888232d1afe0335a3001525a709fef1d0e668c460cef71fffe3b9f31e4d`) : #11, #12 et le retrait du clavier (#13).

## Plantage dans `tex_bl_copy` (27/12/2026, Kiro, branche `fix/texture-copy-crash`)

- Demandé par le mainteneur (« attaque-toi au plantage »). **Statut : hypothèse, corrigé à vérifier.**
- **Où** : `upload` (`runtime/vk_texture.c`) copie le stockage d'une texture depuis la mémoire du jeu (`nvn_deswizzle`,
  puis `tex_bl_copy`), appelé quand une texture est liée pour un dessin (`make_fresh`). L'adresse lue est chaque fois un
  **début de page** (0x6c81a7000, 0x346840000, 0x6a7480000) : la copie sort d'une zone mappée vers une page qui ne l'est
  pas.
- **Hypothèse** : le jeu finalise un pool et rend sa mémoire alors qu'une texture de ce pool est encore liée ou nommée
  par un descripteur (le commentaire de `tex_t` dans `nvn_obj.h` le prévoit déjà pour l'objet pool). Sur la console, le
  GPU lit ce qu'il y a ; ici, la copie par le processeur plantait. Écartée par le code : le tas paresseux
  (`MTF_HEAP_LAZY`) se met en mémoire à la première lecture, donc une faute dans le tas voudrait dire un échec de mise
  en mémoire ; le rapport le dit maintenant.
- **Changements** : `storage_mapped` vérifie que le stockage est lisible avant la copie (`mem_guest_readable` : la
  disposition pour le tas et les modules, une requête au système sinon) ; sinon une ligne `vk: texture ... storage ...
  not all mapped (page ... <état>)`, pas de copie, l'image garde ce qu'elle avait, nouvel essai 1 s plus tard. Le
  **rapport de plantage** donne maintenant les fonctions de l'hôte qui ont mené à une faute dans notre code (`host
  frame N`), le nom de la fonction de l'hôte appelée par le jeu (`in host function ...`) et où se trouve l'adresse
  fautive (tas, alias, pile ; page réservée, non réservée...), avec l'échec éventuel du tas paresseux.
- **Vérifié ici** : compile sans avertissement. Pas de test : il faut le jeu et un GPU.
- **À vérifier** : une partie à plusieurs comme celles qui plantaient ; chercher `storage ... not all mapped` dans le
  journal (l'hypothèse se confirme, et la ligne dit quelle texture) ou, si ça plante encore, les nouvelles lignes du
  rapport.
- Build de test **`test-1548b10`** (« top », run 52054741594, SHA-256 du zip
  `9f84eed9769e1cc21f48e123b40de0d73cde4d8c39b2fbf0aef348822af4bbbe`), avec Steam Remote Play Together (#11).

## Essai de `test-4c435c8` : Steam Remote Play Together vérifié (27/12/2026, mainteneur, `logs7.7z`)

- **Vérifié** : partie à 3 (joueur 1 l'hôte, 2 et 3 un invité Steam avec deux manettes) : liste d'invitation ouverte
  une fois, invité rejoint, `054c:0ce6 XInput#1` (DualSense) joueur 2, `045e:02ea XInput#2` joueur 3, le jeu accepte
  `3 to 3 players, 3 connected` ; les touches de l'invité ne jouent personne (`sinedgiveaways's keys play no one`, une
  ligne). Les manettes des invités arrivent comme manettes XInput, pas comme 28DE:11FF.
- **Plantage** (3e fois) : même `tex_bl_copy` (`runtime/tex_deswizzle.c:76`), même appel du jeu (`pc 0x70200015b0`,
  emplacement 347 de la table des fonctions de l'hôte, `lr nro+0x25474`), juste après l'ouverture d'un décodeur VP9 (une
  vidéo) au début du match. Les trois plantages sont venus en multijoueur local ; aucun en solo dans les journaux.
  Prochaine étape proposée : faire écrire au rapport de plantage le nom de la fonction de l'hôte appelée (l'emplacement
  347), puis chercher pourquoi la texture lit hors de la mémoire.

## Essai de `test-2079c76` (27/12/2026, mainteneur, `logs6.7z`)

- **Vérifié** : l'applet manettes n'écrit plus qu'une ligne (`asked 0 more times since the last line`) ; partie à 2
  avec une manette : liste d'invitation ouverte, une seule fois ; l'invité (le compte du mainteneur) rejoint, sa
  DualSense devient le joueur 2 (`appeared while a Remote Play guest is connected`, notice « La manette d'un invité est
  le joueur 2 ») ; sortie normale par le menu, pas de plantage.
- **Vérifié, 3 joueurs** (réponse du mainteneur : « j'ai volontairement testé à 3 joueurs, joueur 1 PC hôte, joueurs
  2 et 3 via Steam ») : un seul invité (une session Steam) avec deux manettes sur son PC, une DualSense et une
  « Manette Xbox One », devenues les joueurs 2 et 3. Steam fait passer plusieurs manettes par une même session, et
  chacune prend un joueur. Le journal donne aussi l'identifiant USB et le chemin de chaque manette depuis `9861be0`.
- Build de test **`test-4c435c8`** (« top », run 52047902817, SHA-256 du zip
  `d4fc409e82850b51d672184547341ad2ff5b704521a1568c763bbefa174159b5`) : sans clavier pour les invités (vérifié dans
  `Mtf-together.exe` : « keys play no one », plus de « with the keyboard »), avec l'identifiant USB des manettes.

## Premier invité Steam, et le plantage de MTF Recomp (27/12/2026, mainteneur, `test-c72beb6`, `logs5.7z`)

- **Vérifié** : l'App ID choisi dans F1 est maintenant enregistré (`cfg: settings saved`), Steam démarre
  (`steam: running as App ID 1118310`), une partie locale à 2 avec une manette ouvre la liste d'invitation, le compte
  du mainteneur sur un autre PC rejoint (`steam: sinedgiveaways joined`), sa manette arrive (`input: gamepad 2
  "DualSense Wireless Controller"`) et le jeu accepte 2 joueurs (`hid: controller applet wants 2 to 2 players, 2
  connected`). Lancé depuis le dossier, pas depuis Steam : la manette de l'invité est quand même arrivée.
- **Constaté** : la manette d'un invité peut arriver sous son propre type (ici une DualSense) et non comme manette
  virtuelle Steam 28DE:11FF. Corrigé : toute manette qui apparaît pendant qu'un invité est connecté compte comme la
  sienne et commence au joueur 2.
- **Constaté** : le jeu redemande l'applet manettes à chaque image tant qu'il manque des joueurs (2 482 fois dans ce
  lancement : 2 482 lignes `hid:`, 2 481 `notice:`). Corrigé : une ligne par 10 s pour l'applet (avec le nombre de
  demandes entre deux), une ligne, une notice et une liste d'invitation par 3 s pour Steam ; `tests/steam` le vérifie
  (200 demandes d'affilée).
- **Le « jeu fermé sans raison »** : `FATAL: access violation ... mtf-recomp+0x7bf32` dans `tex_bl_copy`
  (`runtime/tex_deswizzle.c:76`), avec la même pile invitée que le 1er plantage (`pc 0x70200015b0`, `lr nro+0x25474`,
  `nro+0x11f9398`). **Bug de MTF Recomp, pas de Steam** : leurs issues #47 et #50 (« closed with code 71 ») ont le même
  `pc 0x70200015b0`, le même `lr nro+0x25474` et une adresse lue en début de page. À étudier à part.
- Build de test **`test-2079c76`** (« top », run 52046219832, SHA-256 du zip
  `463bbd695515886ff0f345595e756a02494d75773829017c0d0244db1dbf4293`) avec ces deux corrections.

## Deuxième essai de `test-f57b63b` (27/12/2026, mainteneur, `logs4.7z`)

- Avec `STEAM_APPID = 1118310` écrit à la main dans `mtf.ini` : **`steam: running as App ID 1118310; Remote Play
  Together ready`** aux deux lancements. Lancés depuis le dossier, pas depuis Steam (pas de ligne `boot: started by
  Steam's %command%`), aucun invité.
- **Réponse à une question ouverte** : le jeu appelle bien l'applet manettes en multijoueur local
  (`hid: controller applet wants 2 to 2 players, 2 connected`, deux manettes Xbox branchées) : la liste d'invitation
  s'ouvrira quand il manque une manette.
- Premier lancement : **plantage** après environ 5 000 images (`FATAL: access violation ... mtf-recomp+0x7bf32,
  reading address 0x6c81a7000`), dans `tex_bl_copy` (`runtime/tex_deswizzle.c:76`, copie de texture du runtime de MTF
  Recomp), pendant un chargement avec deux décodeurs VP9. Sans lien avec Steam (aucun code Steam sur ce chemin). Premier
  plantage relevé dans les journaux du mainteneur ; à étudier à part.
- L'écran d'accueil : `update: testkey refused` (HTTP 403) à 03:12 et 03:14, `testkey ok` à 03:09 et après : la clé
  est bonne (le mainteneur). « refused » est écrit pour tout 401/403/404 de GitHub ; ce 403 passager ne dit pas pourquoi.

## Essai de `test-04d39b3` par le mainteneur (27/12/2026)

- **Vérifié** (le mainteneur : « c'est bon ») : le build de la PR #10 marche chez lui (mise à jour sans souci de
  `.old`, plus de préparation à chaque démarrage, recherche de mise à jour au démarrage, DLSS et erreurs en
  français). Suite du plan : Steam Remote Play Together.

## DLSS et messages en français dans le lanceur (26/12/2026, Kiro, points 2 et 3 de la reprise)

- Page Fichiers du jeu : case **Télécharger NVIDIA DLSS (cartes RTX)** (`MTF_SETUP_DLSS` dans `mtf.ini`, décochée par
  défaut : cocher accepte la licence de NVIDIA) ; la préparation (`--dlss` de l'installateur, `nvngx_dlss.dll`
  310.9.1, SHA-256 fixé) ne le télécharge que sur une carte RTX. **Préparer à nouveau** marche sans rechoisir le
  `.nup` (la copie de la dernière préparation).
- Les lignes d'erreur de la préparation sont dans la langue du menu : `installer/text/fr.json` (22 messages),
  `MTF_SETUP_LANG` passé par le lanceur ; le journal reste en anglais.
- La clé de construction de `mtf-game.dll` ne contient plus `installer/steps.py` mais `BUILD_RULES` (à changer avec
  les règles de construction), le nom du programme et de sa bibliothèque d'import.

## Mise à jour pas proposée au démarrage (26/12/2026, mainteneur, `test-8b1e779` → `test-b7569e4`)

- Programme fermé et relancé après la publication : rien de proposé ; « Chercher une mise à jour maintenant » l'a
  trouvée, puis la mise à jour s'est faite sans problème. Le démarrage ne cherchait pas quand il relançait lui-même la
  préparation (`setup_from_other_version`). Corrigé (branche `fix/update-old-files`) : il cherche à chaque démarrage
  sauf juste après une mise à jour, et toutes les 10 minutes tant que l'écran d'accueil est ouvert. Cause exacte à
  confirmer avec le journal `mtf-together-launcher-*.log` de ce démarrage.

## Mise à jour bloquée par un `.old` (26/12/2026, mainteneur, `test-1c73459` vers `test-8b1e779`)

- « La mise à jour a échoué : remove …/libc++.dll.old first ». La préparation copie les DLL de `setup/deps/bin` et
  du compilateur à côté du programme ; celles que l'écran d'accueil tient sont renommées `.old` puis remplacées
  (`_safe_copy`), même identiques. `update_apply` (copié d'Orbitals) refusait un `.old` déjà là.
- Corrigé : la préparation ne copie plus un fichier identique (taille et SHA-256) ; `update_apply` met un `.old`
  existant de côté sous `<nom>.old.<n>` ; `update.py clean` les supprime aussi. Contournement : supprimer les
  `*.old` du dossier, puis Mettre à jour.

## Le lanceur du mainteneur à la place de l'installateur de MTF (26/12/2026, Kiro, branche `feat/launcher`)

- Demandé par le mainteneur (« pourquoi l'installateur n'est pas le même esprit que celui d'Orbitals ou MKW » puis
  « commence maintenant »). L'écran d'accueil fait partie de `mtf-recomp.exe` : un lancement sans argument l'affiche
  (`runtime/main.c` `want_launcher`), Jouer relance le processus avec `MTF_LAUNCHED=1`.
- **Première version** : page principale (titre, Jouer, Fichiers du jeu, Quitter, état des fichiers, version) et
  page Fichiers du jeu (choisir le `.nup` ou un dossier, Préparer, Annuler, étapes avec barres, erreur). Textes en
  anglais et en français (vouvoiement, comme Orbitals). Look et préparation **partagés** avec MKW et Orbitals par la
  bibliothèque commune (`launcher_look`, `launcher_setup`, copiés par `tools/common/sync.py`, bibliothèque à
  `e5c35f2`) ; `launcher_lastrun` et `launcher_players` copiés mais pas encore compilés.
- **La préparation** : `tools/prepare/prepare.py` fait tourner les étapes de l'installateur de MTF et traduit ses
  événements en lignes `step`/`skip`/`progress`/`error`/`done` du `launcher_setup.cpp` partagé (check → check,
  extract → exefs puis romfs, lift/capture/lift-nro → generate, build → compile, shaders, dlss → warm, finish →
  cleanup). Journal : `<jeu>/logs/setup-<date>.log`. Le jeu est préparé **dans le dossier du programme**.
- **Nouveau zip** : `mtf-recomp.exe` et ses DLL en haut, `setup/` (python, llvm, bin, deps) et `setup/src/`
  (installer, profiles, recomp, runtime, tools, CMakeLists.txt, VERSION). La fenêtre Python de MTF
  (`MTF-Recomp-Setup.exe`, `gui.py`, `guilogic.py`…) est supprimée, avec son catalogue pt-BR.
- **Vérifié ici** : tout compile (llvm-mingw, aucun avertissement `-Wall` dans les fichiers ajoutés) ; `prepare.py`
  avec une copie Linux des outils de MTF et le jeu extrait : lignes `step check`, `step exefs`, `step romfs`,
  `step generate`, `progress …`, puis `error tool …` à la capture (bibliothèques Linux absentes ici, attendu).
  **Pas testé sous Windows** : à essayer par le mainteneur.
- Le zip se décompresse **toujours dans `Mtf-together/`** (le mainteneur, 26/12/2026 : « le dossier devra être tout
  le temps Mtf-together »), sans version dans le nom ; le nom du zip garde la version.
- **Ne pas tout réinstaller** (le mainteneur, 26/12/2026 : « si on peut éviter de tout réinstaller, fais-le ») : les
  clés des étapes `lift`, `lift-nro` et `build` ne contiennent plus la version mais l'empreinte de ce dont leur
  sortie dépend (`installer/steps.py` `lifter_hash` : `recomp/`, `patches.txt`, `profile.json` ; `game_build_hash` :
  `cpu.h`, `simd.h`, `simd_fp.h`, `dispatch.h`, `host.h`, `game_abi.h`, `steps.py`). Un build qui ne change que le
  runtime garde `mtf-game.dll` et les shaders : la préparation ne fait que vérifier et finir.
- **Mise à jour des builds de test** (demandée le même jour) : `launcher_update` et `tools/prepare/update.py`, copiés
  d'Orbitals (pas partagés, choix du mainteneur) et adaptés : les builds de test sont les pré-releases `test-<commit>`
  de ce dépôt privé, lues avec un jeton GitHub (fine-grained, Contents en lecture seule) que le mainteneur colle une
  fois dans Fichiers du jeu > Builds de test ; gardé chiffré (DPAPI) dans `test-builds.key` à côté du programme.
  `own_commit` lit les versions `0.1.0-test.<commit>`. Pas de release finale encore : `releases/latest` donne 404,
  traité comme « aucune ». Après l'installation, le programme redémarre et relance la préparation sans `--source`.
- **Premier essai de l'écran d'accueil (`test-48c45d8`, 26/12/2026, mainteneur)** : la fenêtre marche (page Fichiers
  du jeu, choix du `.nup`), mais (1) une **console noire** s'ouvrait à côté : `mtf-recomp.exe` était lié en programme
  console ; corrigé par `-mwindows` (`tools/make_release.py`, `WIN32` dans `CMakeLists.txt`), le journal va dans
  `logs/` ; (2) la préparation s'arrêtait à `nup_audit` : « No module named 'tools' ». Le Python embarqué de MTF a un
  `python314._pth` (`python314.zip`, `.`, `..`, `Lib`, `import site`) qui ignore PYTHONPATH, et son `..` était la
  racine de la release de MTF ; chez nous les sources sont dans `setup/src`. Corrigé : `make_release.py` ajoute
  `../src` à ce fichier dans le zip (`python_pth`).
- **Mise à jour téléchargée mais pas installée** (mainteneur, `test-48c45d8` vers `test-6a891e1`, 26/12/2026) : le
  remplacement des fichiers (`update_apply`) n'était appelé que par la ligne de mise à jour de la page principale ;
  lancée depuis Fichiers du jeu d'un dossier pas encore préparé (pas de retour possible à la page principale), elle
  restait dans `update/`. Corrigé : la boucle de l'écran d'accueil l'installe quelle que soit la page.
- **Premier jeu lancé depuis l'écran d'accueil (`test-6a891e1`, 26/12/2026, mainteneur)** : préparation complète en
  8 min (extraction 21 s, recompilation 21 + 56 + 28 s, shaders 222 s, compilation 134 s), jeu à 60 fps, en
  français (`lang: Windows fr-FR; game fr; menu fr`), sortie normale. Deux erreurs `check.inputs_needed` avant :
  l'écran d'accueil relançait la préparation sans `--source` après l'échec de la toute première (pas d'extraction
  enregistrée) ; corrigé, il ne le fait plus que si `mtf-install.json` a une étape `extract`.
- **Nom et logo** (demandés le même jour) : le programme s'appelle **`Mtf-together.exe`** (comme son dossier ; sa
  bibliothèque d'import `libmtf-together.dll.a`, `mtf-game.dll` se lie à ce nom, d'où une reconstruction du jeu à la
  préparation suivante), et plus aucun « MTF Recomp » visible : titre de la fenêtre du jeu, application Vulkan, page
  du partage navigateur, `mtf.ini`, infos copiées. La préparation supprime `mtf-recomp.exe` et `.old`. Icône
  `runtime/mtf.ico` et logo de l'écran d'accueil (`runtime/ui/launcher/images/logo.png`, 256 px) tirés du logo du
  mainteneur (`logo.7z` sur `mtf-analysis`). C'est **un logo personnel du mainteneur**, pas une image tirée du jeu
  (le mainteneur, 26/12/2026) : exception écrite dans les règles d'AGENTS.md. Ne pas le remettre en question.
- Le passage de `test-6a891e1` au build suivant par la mise à jour ne marche pas : l'ancien programme relance le
  fichier qui tourne (`mtf-recomp.exe`, l'ancien) ; ce build-là se télécharge à la main.
- **Pas encore** : DLSS (le téléchargement de `nvngx_dlss.dll` sous licence NVIDIA), messages d'erreur de
  l'installateur en français (seul le début de la ligne l'est), Profils, dernier lancement, mise à jour, raccourci,
  noms (`mtf-recomp.exe`, `mtf.ini`).

## Journaux datés (26/12/2026, demandé par le mainteneur)

- « Les logs du jeu n'ont jamais le même nom, comme les diagnostics d'Orbitals » : chaque lancement écrit
  `logs/mtf-together-AAAAMMJJ-HHMMSS.log` (suffixe `-2`, `-3` pour deux lancements dans la même seconde), les 10 plus
  récents restent (`runtime/main.c` `log_open`, `LOG_KEEP`). Fini `mtf.log` / `mtf.1.log`… L'installateur datait
  déjà les siens (`logs/install-<date>.log`).

## Langue toujours en anglais avec `test-9a9674e` (26/12/2026)

- Le mainteneur a lancé le bon build (`logs2.7z`, 21:11 et 21:12, `mtf.ini` supprimé avant) : menu toujours en
  anglais. **Cause probable** : il a installé le nouveau zip dans le dossier du premier build ; l'installateur saute
  les étapes `lift`, `lift-nro` et `build` quand leur empreinte n'a pas changé, et cette empreinte contient la
  version lue dans `VERSION`, « 0.1.0 » dans les deux zips. L'ancien `mtf-recomp.exe` est donc resté. Corrigé par #6
  (le build de test écrit `0.1.0-test.<commit>` dans `VERSION` : chaque build de test refait ces étapes) et par une
  ligne `lang:` au début de `mtf.log` (langue de Windows, langue du jeu, langue du menu et d'où elles viennent).
- Le mainteneur veut que les **anciens builds de test soient supprimés** : `test-build.yml` ne garde plus que le
  dernier `test-<commit>`.

## Analyse avec le jeu du mainteneur (26/12/2026, Kiro)

- **Données** : le mainteneur a déposé son `.nup` 1.1.1 en 8 parties 7z (stockage, 15,8 Go en tout,
  `Mario.Tennis.Fever.0400D4201C6EA000.v327680.7z.001` à `.008`) sur la release `analysis-data` de
  **`sinedgiveaways/mkw-analysis`** (déposé là par erreur, au lieu de `mtf-analysis` ; assets 948187866 à 948234462).
  **Ne pas les supprimer** (le mainteneur, 26/12/2026) : son autre IA fait aussi une analyse. Rien du jeu ni de ce qui
  en sort ne va dans git.
- **Chaîne complète faite ici (Kiro, Linux, sans GPU)** :
  - `tools.nup_audit` + `tools.nup_extract` : `.nup` valide, base + mise à jour 327680, extraits et vérifiés (4 min).
  - `recomp/lift.py` : main 1 589 fonctions (3 s), sdk 47 907 (17 s), 0 instruction non gérée.
  - Capture du NRO : le runtime **Linux** de MTF Recomp v1.0.2 (`MTF-Recomp-v1.0.2-Linux-x64-Experimental.tar.gz`,
    son installateur `--only check extract lift capture`), lancé avec des bibliothèques vides à la place de SDL3,
    Vulkan, libvpx et curl (le glibc 2.34 de la machine est trop vieux pour les leurs, 2.38) : il démarre le jeu
    jusqu'à `nn::ro::LoadModule` et écrit le NRO décodé, 24 764 416 octets, SHA-256
    `1ec347bc9f4664b467fc5f9b3a9336fe91e22e119fc7fb60f8cf44f0d30ce975` (le même que la référence de MTF).
  - `recomp/nro_lift.py` (notre dépôt) : 60 968 fonctions, 339 Mo de C, 1 instruction non gérée (comme chez MTF).
  - **Build Windows complet de notre arbre** (branche `feat/drop-unused`, après le tri et le français) : glue
    `--portable`, `installer.steps._write_build_ninja` en mode Windows, llvm-mingw 20261104 (hôte Linux), `deps/` du zip
    v1.0.2 sans `libmtfrt.a` (le runtime compilé depuis nos sources) : **305 objets, 0 erreur, `mtf-recomp.exe`
    127 Mo, 3 min 20 s** sur 8 cœurs. Pas lancé (pas de Windows ni de GPU ici).
  - Shaders : `tools/shaders/extract.py` 35 045 shaders (78 cs, 2 ds, 104 gs, 2 hs, 27 944 ps, 6 915 vs), puis
    `translate.py` avec le `dmsh_xlate` **Linux** du bundle : **35 045 traduits, 0 échec**, 65 s.
- **Étape 2b, premier constat** : le NRO importe 26 fonctions `nn::ldn` (Initialize, Scan, ScanPrivate,
  CreateNetwork(Private), Connect(Private), OpenAccessPoint/Station, SetAdvertiseData, Reject, GetNetworkInfo,
  GetSecurityParameter, AttachStateChangeEvent…) et 40 de `nn::socket`/`nn::nifm`. `runtime/ov_net.c` + `ldn.c`
  en remplacent 25 ; la 26e, `MakeBroadcastAddress`, est un calcul du SDK, recompilé. Le jeu passe donc par
  `nn::ldn` puis des sockets UDP, ce que `ldn.c` fait sur le réseau local. Reste à voir s'il marche en vrai
  (`MTF_NET=ldn`) et comment le faire passer par Internet.
- Copies locales de Kiro (hors du dépôt) : `.tools/mtfgame/` (le `.nup`), `.tools/mtfwork/` (worktree : jeu extrait,
  C généré, build), `.tools/mtfcap/` (NRO), `.tools/mtfsh/` (shaders). Rien n'est publié.

## Badge RecompLauncher (30/12/2026, Kiro, branche `docs/recomplauncher-badge`)

- Le mainteneur : le jeu est approuvé par RecompLauncher (page https://recomplauncher.com/game/mario-tennis-fever-together,
  version 1.0.0). Les deux README ont en tête, comme MKW et Orbitals, le badge « Get it on RecompLauncher » (thème clair
  et sombre) et celui « Verified developer on RecompStore ».

## Les problèmes de MKW et d'Orbitals vérifiés dans Tennis (02/01/2027, Kiro, `main` 4ff4e8a)

- Statut : **hypothèse** (lecture du code, rien d'essayé). Décision du mainteneur : « tant que l'on nous signale pas
  de problème on fait rien ».
- Pas concerné : `GetThreadSelectedCpuSets` (MKW #73, Wine) n'est pas appelé ; le compilateur de l'installation est
  clang (llvm-mingw), pas zig (Orbitals #255) ; le `.nup` est extrait en Python et `fs_host.c` écrit par morceaux de
  1 Gio, donc pas de fichier de plus de 4 Gio coupé (Orbitals #255) ; sous RecompLauncher (`--play`, l'écran de
  démarrage sauté), sans `nickname.txt` le jeu prend déjà `MTF_INET_NAME` (`ov_nickname`), comme la correction A de
  MKW ; la ligne « Profile name » du F1 (B) manque.
- Risque : AMD GCN (RX 400/500, Vega), groupes de 64 seulement. Le traducteur (Ryujinx par `dmsh_xlate` de nxnative,
  livré par MTF Recomp) traduit pour 32 lanes (`QueryHostSubgroupSize` non redéfini : 32) ; `vk_caps.c` fixe 32 là où
  le pilote le permet (NVIDIA, RDNA, Intel), pas sur GCN : les shaders à opérations de warp y seraient faux, comme
  Orbitals #244. Pas de rapport d'un joueur de Tennis. Correction possible : construire `dmsh_xlate` ici avec une
  taille de 64 dans le job et traduire une variante pour ces cartes ; le correctif d'Orbitals (PR #254) est dans son
  propre traducteur et ne se reprend pas tel quel.
- Pas fait : la comparaison de tous les imports Windows du runtime avec les specs de Wine, faite pour MKW.

## Échanger des données

**Depuis le 28/12/2026 (décision du mainteneur), le dépôt d'analyse unique de nos trois jeux est
`sinedgiveaways/Together-analysis` (privé)**, une release par jeu : `tennis-data` pour Mario Tennis Fever Together
(`mkw-data`, `orbitals-data` pour les deux autres). Le mainteneur y dépose ses fichiers (logs, captures, archives, tout
ce qui sert à l'analyse) ; ce dépôt n'a aucune règle ni restriction sur ce qu'il reçoit (choix du mainteneur,
26/12/2026). L'IA doit l'avoir dans les dépôts autorisés de sa connexion GitHub.

- Lister : `gh api repos/sinedgiveaways/Together-analysis/releases/tags/tennis-data --jq '.assets[]|"\(.id) \(.name)"'`
- Télécharger : `gh api -H "Accept: application/octet-stream" repos/sinedgiveaways/Together-analysis/releases/assets/<id>`
  (`gh release download` échoue dans certains environnements).
- Supprimer : `gh api -X DELETE repos/sinedgiveaways/Together-analysis/releases/assets/<id>`.
- **Avant** : release `analysis-data` de `sinedgiveaways/mtf-analysis` (créé le 26/12/2026). **Supprimé par le
  mainteneur le 02/01/2027**, avec `mkw-analysis` et `orbitals-analysis` (« rien d'important dedans ») : les entrées
  ci-dessous qui citent `mtf-analysis` parlent de ce dépôt-là, qui n'existe plus.
- **Builds de test** (étape 2, 28/12/2026, secret `TEST_BUILDS_TOKEN` mis par le mainteneur : Contents lecture/écriture
  sur `Together-analysis` seul) : `test-build.yml` publie `tennis-test-<commit>` dans `Together-analysis` (repère
  `test-builds/tennis-latest.txt`, seul le plus récent de Tennis gardé) ; `update.py` `TEST_REPO`/`TEST_PREFIX` ne
  propose que ceux-là (`tests/update`). Les releases finales restent dans ce dépôt. La clé du lanceur : un jeton en
  lecture seule sur `Together-analysis`. Un lanceur d'avant cherche encore dans ce dépôt : le premier build du nouveau
  système s'installe à la main. Avant : `test-<commit>` de ce dépôt.
- **Ménage du 28/12/2026** (le mainteneur : « supprime tout ce qui est inutile ») : la release `test-70d939c` de ce
  dépôt et son tag, et dans `mtf-analysis` l'image de fond (dans le code depuis), `log1s.7z`, `loglas.7z`,
  `logs5.7z`, `logs9.7z` supprimés. Gardé : `logo.7z`. Le dépôt a été supprimé le 02/01/2027 (entrée « Avant » ci-dessus).
- Un fichier téléchargé reste hors de l'arbre de ce dépôt : il ne reçoit pas les données d'analyse.
- **Ménage** (demandé par le mainteneur le 27/12/2026 : « supprime les logs s'ils ne sont plus utiles ») : supprimer les
  archives de journaux dont plus rien n'est à étudier. Les journaux du jeu sont cumulatifs (les 10 derniers lancements),
  donc une archive récente contient souvent les précédentes. Gardés le 27/12/2026 : `logo.7z` (pas un journal),
  `logs5.7z` (les plantages de 03:12 et 03:36, absents des archives suivantes) et `logs9.7z` (le plantage de 04:48 et le
  dernier essai). Supprimés ensuite : `lo3gs.7z` et `logs.7z` (essais du navigateur, analysés ; ils
  contenaient le lien du navigateur, mort depuis). Puis `logsre.7z`, `lo6654gs.7z` et `logs54.7z` (l'ordre des joueurs et les modes
  sans applet, question réglée le 27/12/2026). Puis `Enregistrements.d.ecran.7z`, `Enregistrements.d.ecrane.7z`,
  `Enregistrements.d.ecranaaa.7z`, `lossssgs.7z`, `logs.7z` et `prie.7z` (les modes, Start en Jeu libre et le Mode
  dynamique, vérifiés le 27/12/2026). Les entrées ci-dessus citent encore les archives supprimées : leurs conclusions restent valables.

## Transmettre une découverte

Garder ici un résumé court et un lien vers la preuve ou la documentation détaillée. Ajouter une entrée par résultat
utile. Si deux sessions divergent, conserver les versions et les conditions des deux tests. Marquer une conclusion
dépassée avec un renvoi vers la nouvelle. Ne jamais déposer de secrets, de logs bruts, de liens de session ou
d'identifiants personnels.

### Modèle à copier

- Date, sujet, IA, branche et commit testé, environnement pertinent.
- Statut parmi signalé, hypothèse, reproduit, corrigé à vérifier, vérifié ou écarté.
- Scénario, résultat attendu, observation et fréquence.
- Changement ou essai infructueux, commande ou test effectué, résultat et référence.
- Incertitude restante et prochain test qui permettrait de trancher.
