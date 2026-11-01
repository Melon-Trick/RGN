# Distinguer les libellés historiques du mode réellement exécuté

1er novembre 2026, ARCH-001/KIN-001 ; correction documentaire du corpus
physique individuel livré dans `5743554fb`.

| ID réellement enregistré | Mode du catalogue | Famille de courbe | Cas par OS |
| --- | --- | --- | ---: |
| 0 | `linear` | polyline | 24 |
| 7 | `coordinateSearchPolyline` | polyline | 12 |
| 8 | `gradientDescentPolyline` | polyline | 12 |

Les répertoires historiques `barrier-spline-*`/`barrier-natural-*` désignent
les IDs7/8. Ces libellés ne décrivent pas leur famille actuelle : il s’agit
de polylines avec optimisateurs distincts. Le test `lab-terminal-natural`
conserve aussi ce libellé historique et son entrée8, sans convertir le mode.
Les48/48 allers-retours sont réels ; ils ne constituent pas une campagne
physique de courbes cubiques ou de splines naturelles.

[audit.json](audit.json) confronte les96 résultats retenus, leurs tailles et
SHA-256 d’archive, aux identités et au dispatch du header natif. Ce header est
exactement identique à celui de `5743554fb`. Les entrées CLI, seuils, budgets,
commandes et résultats ne changent pas ; aucun test n’est relancé pour cette
lecture documentaire. Les noms restent des identifiants reproductibles de
fixtures, sans être présentés comme des identités d’algorithmes.
Le titre du graphe de piles est régénéré depuis les mêmes huit piles retenues,
sans modifier ses données. Rejeu de lecture seule :
`python -B -X utf8 test/benchmarks/reports/ground-mode-identities-20261101/verify.py`.

Le prochain corpus doit choisir les modes par leurs noms typés et enregistrer
les IDs réellement utilisés. La qualification physique des courbes cubiques
sur d’autres corps reste à faire ; aucune case globale ou ticket clos ici.
