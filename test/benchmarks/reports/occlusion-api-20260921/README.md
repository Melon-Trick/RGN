# Occlusion autonome — 21 septembre 2026

Base `e735d9ad`. ABI 1.56, 294 fonctions et 17 familles contrôlées.
[Contrat](../../../../docs/dynamic_occlusion.md). `evidence.zip` conserve les
journaux, XML, audit AST, clang-tidy et manifeste SHA-256.

- Windows ARM64 Release LLVM MinGW : **160/160** ; profil minimal **99/99**.
- Linux ARM64 Release GCC 13.3 : **136/136**, dont corpus Recast, cartes,
  deux directions, scènes modifiées, occlusions et contrats de benchmarks.
  Cette configuration construit l’éditeur headless, sans le GUI.
- Java 25 : suites complètes Windows, profil minimal ; Spotless/Javadoc passent.
  La suite Java Linux passe aussi ; son journal est conservé dans l’archive.
- Six unités clang-tidy propres ; les deux premiers diagnostics d’includes
  sont conservés. Parité de 294 entrées, géométries et transformations incluses.

Le nouveau contrat couvre chevauchement, refus de remplacement, anciennes
générations, sphère/capsule/boîte orientée, limite de rasterisation, ledger nul,
épuisement après une publication et fermeture des façades Volume/budget.
Les tests historiques de retrait différé et d’admission restent actifs.
Les premiers échecs de compilation (mauvais nom d’appel dans le nouveau test)
et de layout Java (outil non reconstruit après cet échec) sont conservés.

AST : 1131 fichiers, 6463 méthodes, 129 fichiers avec erreurs de parsing.
Aucun clone exact substantiel de production/support. Les rapprochements
normalisés (C++40, Java45) ajoutent des lecteurs de métadonnées et transports
FFM de contrats distincts. Les codecs de formes et transformations auparavant
locaux sont partagés ; aucune logique de rasterisation n’est copiée.
Cet audit n’est pas une garantie globale de zéro duplication ni la clôture LINT-002.

`obstacles.png` provient du rejeu natif historique du runner Ground, inspecté
visuellement ; il illustre la non-régression de ce consommateur, pas une vue du
nouveau propriétaire autonome. Aucun algorithme, défaut de recherche ou seuil
temporel changé. Le comparatif antérieur 20/21 reste ouvert sous REG-002.
ARCH-001 reste ouvert pour les ports identifiés dans son inventaire.
