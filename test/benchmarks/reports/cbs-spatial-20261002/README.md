# Filtrage spatial CBS — 2 octobre 2026

L’index conserve les collisions continues et ajoute un rejet euclidien des boîtes
ainsi que six projections diagonales conservatrices, dans un helper dédié.
Les intervalles sont arrondis vers l’extérieur. La fermeture temporelle incrémentale
est détaillée dans [son rapport](../cbs-closure-20261002/README.md).

- Trajectoires diagonales parallèles, 512 segments : **3 067 → 1 visite**.
  Le nouveau garde échoue sur le header précédent ; trace conservée.
- Oracle continu exhaustif : 3 456 comparaisons index/oracle, délais, buts retenus,
  ordres inversés et trois échelles ; contacts proches du rayon également vérifiés.
- Croisement Studio, huit variantes : **28 593 → 20 575 expansions**, même coût,
  mêmes routes et même trace physique (checksum `249954386549781`).
- Huit alternances avec contrôle de référence : médianes de récupération
  **1 078,23 → 1 078,30 ms**, non-régression validée ; aucun gain global revendiqué.
- Compromis mémoire explicite : index plus riche, pic de recherche **735 656 →
  957 224 octets** sur ce croisement, sous le budget original. Les autres budgets
  restent inchangés ; une admission insuffisante garde son refus.
- **16/16** contrats CBS/Recast, **34/34** coordination + Java/Spotless/Javadoc,
  **3/3** suites Studio (76/76 arrivées du nouveau corpus), **21/21** benchmarks
  historiques. Clang-tidy sans diagnostic propre au projet ; aucun nouveau groupe
  substantiel de duplication AST ou fichier en erreur de parse.

## Contre-exemples conservés

Catalogues Volume 12/24 : 293/11 admissions (26/4 avant ce lot), mais toujours
`budgetExceeded` à **1 000 000 expansions**. Les 48/96 routes sont préparées.
Les essais de pré-estimation et d’agrandissement du cache sont rejetés : aucun
succès annoncé à partir de ces prototypes. Les neuf blocages Ground restent ouverts.

## Rejeu

`python tools/test/development.py --scope cbs-bounds --build build/Windows/native-dev`

Compléter avec `cbs-scale`, `coordination` et `formation-routing`. L’archive contient
les commandes et rapports de comparaison, scènes, traces, CSV Recast et essais
négatifs. Le manifeste donne les empreintes SHA-256. La preuve PNG provient du
runner natif, Release Windows ARM64 ; elle n’est pas une simulation reconstruite.
