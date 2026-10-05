# Studio : restauration du build Windows strict

LINT-002 / EDIT-001 / ARCH-001, **5 octobre 2026**, référence `370e2a43`.
`tools/editor/run.ps1` ne pouvait pas produire l'exécutable : GCC 13 refusait
une copie de structured binding, des dereferences non démontrées, deux masquages
et le chemin STL de tri d'un tableau de six sommets. Les six refus successifs
et les sources antérieures sont conservés. Aucun warning ou seuil désactivé.

## Cinq catégories

1. Build desktop Windows MinGW x86_64 Release complet puis vrai lancement/capture
   par `run.ps1`, sans contournement de compilation. Capture inspectée ci-dessous.
2. `development --scope coordination --publication` : **35/35**, C++/C et
   Java FFM, Spotless, Javadoc/publication locale ; aucun runner Java supplémentaire.
3. `development --scope incremental` : **22/22**, graphes et consommateurs
   LPA*/D* Lite/champs, mondes Recast, éditions et deux directions.
4. `development --scope cbs-scale` : **18/18**, contrats physiques et catalogues
   externes Dungeon/Undulating, éditions et deux directions.
5. Clang-tidy strict : **neuf unités natives** avec le header CBS modifié ;
   gardes Java, identité, VCS IDE et diff passent. Inventaire cognitif conservé.

## Revue et limites

Les services restent sous leurs contrats : accès empruntés vérifiés, propriétaire
unique, publication sans allocation après admission. Les contrôles impossibles
sous cet ownership ne constituent pas une garantie de mutations concurrentes.
Les callbacks, stratégies et identités publiques C++/C/Java restent inchangés.
`partial_sort(first,last,last)` conserve l'ordre lexicographique complet des
sommets ; graphes et clés restent consommés par les contrats incrémentaux.
Les modes d'évitement ne sont ni copiés ni dispatchés dans les consommateurs.

Complexités restantes mesurées : formation42, récupération49, pas Volume36,
construction de graphe60 ; extraction cohésive à poursuivre sous ARCH-001 et
PLAN-001. L'identité polygonale est à9. Ce lot n'est pas un audit global SRP,
une qualification MSVC/ARM64/macOS ou une mesure de vitesse. Les six bornes
canoniques CBS, catalogues Studio24, et échec/contrôles streaming restent ouverts.
Le défaut indépendant d'import avec un acteur refusé est conservé dans le
premier smoke et corrigé dans le [lot de préparation](../studio-actor-import-20261005/README.md).

![Studio lancé après le build strict, terrain procédural 2 048 triangles](desktop.png)

Les commandes exactes et sélections figurent dans les rapports archivés ;
rejouer les trois scopes avec `tools/test/development.py` et les arbres configurés.
La première commande de diagnostic avait un argument capture supplémentaire :
elle établit seulement le refus de compilation. Le lancement qualifié utilise
`--capture <chemin.ppm>`.

Archive : 84 entrées, 339,888 octets, SHA-256 `379d1d1d0d50d1596f8b52ecc9475236e92296116119dfe53fac24b037761207`.
