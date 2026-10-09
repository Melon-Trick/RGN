# Fondation CBS commune — 9 octobre 2026

PLAN-001 / ARCH-001. Premier lot de reprise : un contrat natif de recherche
dans `cbs/search/contract.h` remplace cinq headers dispersés. Les adaptateurs
de domaines et le service de départ importent ce contrat sans importer le
moteur. Les définitions transférées et le corps de recherche restent identiques
à `9b1e26f5` : [preuve des transferts](definition-transfers.json).

Le service Java `NativeCbsQuery` possède l'emprunt du contrôle partagé sans
dépendre de la récupération. Neuf appels de huit consommateurs sont migrés.
Le test Java vérifie les réglages indépendants, le résultat du callback,
l'exception et la réutilisation après refus. API et ABI publiques inchangées.

Quatre catégories de validation sont conservées :

1. Contrat et adaptateurs compilés isolément sous GCC13 et Clang22 ; les fichiers
   de dépendances excluent le moteur et ses algorithmes. Revue clang-tidy22 au
   seuil17 sur le contrat et son consommateur de production :
   [contrat](contract-review-final.log), [moteur](runtime-review.log).
   Ce filtre ciblé ne qualifie pas tous les headers transitifs.
2. [CBS fini, bornes et optimalité : 16/16](development/20261009-090007-3094dd15/regression.json).
3. [Corpus étendu et Recast : 19/19](development/20261009-092946-ce6b1937/regression.json),
   comprenant les consommateurs historiques, mondes édités et deux directions.
4. [Consommateurs natifs : 36/36](development/20261009-092626-23565a0b/regression.json).
   Le premier passage Java de cette exécution échoue sur un appel FFM restreint
   inutile dans le nouveau test ; cet appel est retiré. Le même graphe Gradle
   `spotlessApply check nativeTest build verifyPublication` passe ensuite,
   avec FFM, contrats Java, Javadoc et publication Maven locale :
   [fin du rejeu Gradle réussi](java-repaired-tail.log).

Les essais négatifs de compilation sont conservés sous `development/` ; leurs
rapports ne sont pas réécrits en succès. Les défauts GCC indépendants ont leurs
commits et preuves dans `../ffi-gcc-portability-20261009/`.

Build réutilisé : `build/Windows/editor`, GCC13 Release strict, Ground et
Avoidance activés, Vulkan désactivé ; JDK25. Commandes natives :
`tools/test/development.py --scope cbs-bounds|cbs-scale|coordination --build
build/Windows/editor --jobs 2` ; `--publication` pour coordination.

Aucun gain mémoire/temps ni succès exact à24 n'est annoncé. Les huit grands
exacts historiquement refusés restent ouverts. Le prochain lot regroupe les
packages propriétaires, puis sépare la composition du scheduler et caractérise
une référence minimale avant de changer le guidage. Les prototypes privés ne
sont pas activés. Aucun ticket clos ni qualification globale.
