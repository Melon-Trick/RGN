# Stockage local — nettoyage vérifié

Le dossier du dépôt passe de **173,913 Go à 37,431 Go**, dont `build/` de
**163,116 Go à 26,634 Go** : environ **136,5 Go** récupérés. Tailles logiques
des fichiers, Go décimaux ; liens/jonctions non suivis, zéro erreur de relevé.
Ce relevé porte sur ce checkout Windows, pas sur tout le disque ni le VHD WSL.

## Retraits et conservation

- 3 129 anciens produits compilés retirés : 32 895 468 451 octets. Sélection
  bornée aux anciens scratchs, signature de binaire/archive contrôlée ; arbres
  SDK courants, toolchains et références actives exclus.
- 765 répertoires terminés retirés après archivage : 234 357 fichiers,
  121 437 492 444 octets sources conservés dans 17 844 304 233 octets de ZIP.
  Le propriétaire existant `tools/editor/campaign/evidence.py` relit et compare
  les SHA-256 des originaux et des entrées avant publication. Aucun diagnostic
  d'échec n'est supprimé pour transformer une validation en réussite.
- Un retrait a rencontré un fichier de diagnostic en lecture seule. L'archive
  publiée a été entièrement relue par CRC, puis les 339 fichiers restants
  comparés par SHA-256 avant retrait forcé du seul répertoire borné. Aucun
  échec de nettoyage non résolu.
- Les deux worktrees Git enregistrés sont conservés. Studio et les SDK Windows/
  Linux courants restent présents ; les 15 fichiers producteurs du correctif
  Ground en cours et les 193 headers publics gardent leurs empreintes attendues.
  Aucune nouvelle compilation ni campagne de performance pour ce nettoyage.

## Portée de validation

Les sept contrats existants de l'archivage passent : conservation des octets,
refus d'écrasement/récursion, changement de source, échec de campagne, timeout et
échec d'archivage/disque plein. L'invocation initiale ne pouvait pas créer ses
fixtures dans le répertoire temporaire du sandbox ; le rejeu utilise un scratch
explicite dans le workspace. Le message de conservation dans le log final est
attendu par le test négatif d'échec d'archivage.

La découverte ciblée des writers C++ natifs et Java de production ne trouve
pas de création de ces rapports. Studio écrit ses rapports/captures vers des
destinations explicites ; l'installation CMake énumère le SDK, headers et notices,
sans distribuer le dossier `build/`. Ce constat ne qualifie pas tous les callbacks,
plugins ou applications hôtes. Le raccordement des autres wrappers de rapports
à une rétention explicite reste suivi sous ARCH-001.

## Retrouver un historique

[L'inventaire](archive-manifest.json) associe chaque ancien répertoire à son ZIP
local sous `build/retained-validation-20261024/`. Extraire uniquement l'archive
nécessaire dans son ancien répertoire, puis retirer l'extraction après usage.
Les gros ZIP restent locaux : ils ne sont pas recopiés dans Git.
Les deux archives `support-forecast-generality` ont ensuite été remplacées,
fichier pour fichier, par les TAR.XZ locaux indiqués dans le
[complément du 25 octobre](../storage-retention-20261025/README.md).
L'inventaire de ce rapport reste le reçu historique du nettoyage initial.

[Mesures et empreintes](summary.json) · [Contrats d'archivage](archive-contracts.log) ·
[Règles permanentes](../../../../docs/storage_lifecycle.md).
