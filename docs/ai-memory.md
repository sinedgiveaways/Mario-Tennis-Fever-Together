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
- **Version** : aucune. Pas encore de code.
- **Jeu visé** : Mario Tennis Fever (Switch 2), mise à jour 1.1.1 (`v327680`), Title ID `0400D4201C6EA000`, la seule
  version que MTF Recomp sait compiler. **Confirmé (26/12/2026)** : le mainteneur a
  `Mario Tennis Fever [0400D4201C6EA000][v327680].nup` (jeu et mise à jour 1.1.1).
- **Travail ouvert** : étape 1 du plan ci-dessous.

## Plan (choisi par le mainteneur le 26/12/2026)

1. **Les briques connues d'abord** (« 2a ») : le lanceur et les fichiers de `bibliotheque-commune`, le français,
   Steam Remote Play Together, à partir de ce qu'on reprend de MTF Recomp.
2. **Puis l'étude du jeu entre plusieurs PC** (« 2b ») : savoir ce que le jeu utilise pour jouer à plusieurs consoles
   (d'après MTF Recomp, le « Local Play » `nn::ldn`, sans mode LAN par le réseau comme dans MKW), si on peut le faire
   passer par la coop LAN par Internet de MKW et Orbitals, et en combien de temps. Étude avant tout code.

## Décisions du mainteneur

Chaque choix du mainteneur, avec sa date, pour qu'aucune IA ne le redemande ni ne le contredise.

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

## Échanger des données

Le mainteneur dépose ses fichiers (logs, captures, archives, tout ce qui sert à l'analyse) sur la release
`analysis-data` du dépôt d'analyse **privé**. Ce dépôt n'a aucune règle ni restriction sur ce qu'il reçoit (choix du
mainteneur, 26/12/2026). L'IA doit l'avoir dans les dépôts autorisés de sa connexion GitHub.

- **Dépôt** : `sinedgiveaways/mtf-analysis`, créé par le mainteneur le 26/12/2026 (la création de dépôt est refusée
  depuis l'environnement de Kiro, HTTP 403). Release `analysis-data` créée par Kiro le même jour :
  https://github.com/sinedgiveaways/mtf-analysis/releases/tag/analysis-data
- Lister : `gh api repos/sinedgiveaways/mtf-analysis/releases/tags/analysis-data --jq '.assets[]|"\(.id) \(.name)"'`
- Télécharger : `gh api -H "Accept: application/octet-stream" repos/sinedgiveaways/mtf-analysis/releases/assets/<id>`
  (`gh release download` échoue dans certains environnements).
- Supprimer : `gh api -X DELETE repos/sinedgiveaways/mtf-analysis/releases/assets/<id>`.
- Un fichier téléchargé reste hors de l'arbre de ce dépôt : il ne reçoit pas les données d'analyse.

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
