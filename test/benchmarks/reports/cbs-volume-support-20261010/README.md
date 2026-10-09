# CBS : retirer les recherches géométriques répétées de la préparation des routes

10 octobre 2026 ; référence `93e5384b08cf49115ef9996418e7f86a40ce04d8`.
Windows x86_64, GCC13 Release, Ground/avoidance activés, Vulkan désactivé,
ABI1.124. Le groupe historique Studio Volume termine en **149,45 s sous son
timeout original de 240 s**. Les quotas, scènes, modes, facteurs et contraintes
physiques restent inchangés. EES reste retiré.

## Cause et contrat

Le retour du puits avait un catalogue CBS à un seul nœud, mais sa préparation
effectuait 27 recherches fines et 2 471 831 expansions. L'instrumentation privée
attribue 82,64 s aux recherches, contre 0,13 ms à la projection et 2,70 ms au
corridor, sur 89,42 s de construction. Ce diagnostic instrumenté unique situe
le coût ; il ne mesure pas un gain de performance. [Attribution](attribution.json),
[sortie native](profile-report.json), [journal](profile.log).

Le noyau partagé A*/Theta*/Lazy Theta*/Dijkstra obtenait déjà les voisins libres,
puis redemandait la traversabilité des intermédiaires de chaque diagonale.
`GridNeighbourSupport` décrit ces voisins dans un mot de quatre octets, local
à l'expansion. Son contrat exige la même origine, connectivité, clearance et
révision. Il conserve uniquement une preuve géométrique ; les callbacks de
politique et leur ordre restent exécutés. La publication rejette toujours une
révision périmée. La capture retenue conserve son admission directe. Aucun
nouveau mode, API publique, cache retenu ou dispatch par terrain n'est ajouté.

## Cinq catégories contrôlées

1. **Contrat local** : 18 144 transitions équivalentes à l'admission directe,
   sur trois échelles/repères, seize occupations, connectivités 6/18/26,
   trois rayons, frontières/intérieur et politiques présentes/absentes.
   Ordre des callbacks et télémétrie de visibilité exacts ; insertion/retrait
   d'obstacle et mutation par callback vérifient le renouvellement/refus stale.
   Le garde local mesure 18→0 requêtes de clearance répétées, sans stockage
   retenu supplémentaire. Une injection privée restaurant les requêtes est
   refusée : [mutation](mutation.json), [journal](mutation.log). Clang22
   ASan/UBSan avec détection de fuite passe sur le test et six objets du noyau
   modifiés/dépendants ; le reste de l'archive Linux est non instrumenté.
   [Sanitaires](sanitizers/run.log). Le premier refus de la nouvelle fixture
   (capacité 125 pour un volume arrondi à 8³) reste conservé dans
   [feedback initial](feedback/20261009-220029-f176b8e7/regression.json).
2. **Temps et allocations Volume** : deux terrains authored, deux sens,
   graphe fin complet, rayon et budgets identiques ; huit triplets alternés,
   une chauffe et contrôles du même binaire de référence. La politique
   existante de 10 %/5 ms reste inchangée. Les quatre contrôles sont stables,
   les résultats et compteurs d'allocation identiques. Les médianes des temps
   internes baissent de 36 à 55 %. Il s'agit de durées de quatre requêtes
   ordinaires, pas d'une accélération universelle de CBS.
   [Comparatif contrôlé](controlled/regression.json).
3. **Consommateurs historiques C++/C/Java** : post-processing 11/11,
   CBS/Recast 22/22, routage incrémental édité 5/5. Dungeon/Undulating et
   captures Volume comparent les anciens consommateurs, les éditions et les
   deux directions. L'exécution Gradle check/nativeTest passe après reprise
   autorisée du même stage Java : l'accès sandbox au verrou du cache Gradle
   avait été refusé. Le [rapport initial](post-processing/regression.json)
   reste donc `passed=false` ; les onze CTest passent et la
   [reprise Java](java-recovery/regression.json) passe. Aucun runner Java
   standalone ne recompile les mêmes classes. [CBS/Recast](cbs-scale/regression.json),
   [routage édité](incremental-scale/regression.json).
4. **Studio et conservation physique** : ancien scope 2/2, dont Volume
   149,45 s sous 240 ; nouveau scope 8/8, dont groupes Volume borné 116,86 s
   et exact 110,32 s. Les limites de 120 s par scène et 240 s par groupe,
   ainsi que RUN_SERIAL, restent inchangées. Les 36 scènes positives/108
   arrivées reproduisent exactement leurs rapports complets après retrait
   récursif des seules clés finissant par `_ms`/`_ns`, dont 360 champs de
   catalogue. Quatre formations infaisables sont correctement refusées
   avant CBS ; elles ne comptent pas comme arrivées. [Ancien scope](cbs-bounded-maps/regression.json),
   [nouveau scope](cbs-generalization/regression.json),
   [comparaison et SHA](map-comparison.json). Les 72 rapports bruts avant/après
   sont conservés dans [l'archive de données](native-reports.zip) : noms
   internes et empreintes sont dans la comparaison. Les deux anciens refus
   240,04/240,02 s restent dans le [rapport précédent](../cbs-generalization-20261009/README.md).
5. **Anciens benchmarks : qualification partielle**. Les vingt workloads
   natifs et link-publication sont recompilés avec les mêmes options Release,
   puis liés à l'archive de référence conservée ou à l'archive candidate.
   Les baselines et le protocole partagé restent inchangés ; huit triplets
   avec contrôles par entrée. Vingt entrées passent les comparatifs et leurs
   plafonds applicables. Ground streaming refuse le plafond absolu de 320 ms
   dans les deux rôles (431,075/514,78 ms), et le comparatif relatif (médianes
   processus 680,26→793,10 ms, contrôle 694,16 ms). Ce refus reste un refus,
   sans nouvelle tentative ni seuil assoupli. Les sections `.text` de ses
   deux exécutables sont **identiques**, SHA et taille vérifiés ; aucun symbole
   du noyau modifié n'y est lié. Résultats et ressources de cette entrée
   restent identiques. [Campagne refusée](historical-benchmarks/regression.json),
   [identité du code Ground](historical-benchmarks/ground-streaming-attribution.json).
   Les journaux de chaque triplet sont conservés dans
   [logs.zip](historical-benchmarks/logs.zip) ; les deux refus absolus restent
   aussi directement lisibles dans ce dossier.
   Cette comparaison d'archives ne remplace pas une campagne native complète.

| Recherche | Référence (ms) | Candidat (ms) |
| --- | ---: | ---: |
| Puits aller | 280,35 | 179,92 |
| Puits retour | 2 061,27 | 1 225,36 |
| Anneaux aller | 1 035,46 | 586,65 |
| Anneaux retour | 885,46 | 398,71 |

![Temps internes contrôlés](query-timing.png)

Orange : référence ; bleu : support réutilisé ; violet : même référence de
contrôle. Même axe en millisecondes pour les quatre requêtes. Figure produite
par `tools/visualization/render_grid_support_timing.py` et inspectée.

## Reproduction et limites

Les [producers](producers/controlled.py) sont les scripts exécutés sous
`build/cbs-volume-diagnostics-20261009` ; les y recopier pour retrouver leurs
chemins de travail. `controlled.py` et `historical_benchmarks.py` requièrent
l'archive native de référence conservée dans `reference/librgn_native.a`
et le build Windows/editor configuré. Compiler de nouveau la référence exige
le commit indiqué et les mêmes options. `profile.py` était exécuté sur cette
référence avant modification ; le lancer sur le candidat instrumenterait le
candidat. `compare_maps.py` utilise les dates des sorties locales pour choisir
les rapports antérieurs ; les rapports retenus et SHA permettent maintenant
une comparaison indépendante des dates. L'archive ZIP ne contient que les
données natives, aucun build ni bibliothèque.

Les scopes publics se rejouent avec `tools/test/development.py --build
build/Windows/editor --configuration Release --scope <scope>`, scopes
`post-processing`, `cbs-scale`, `incremental-scale`, `cbs-bounded-maps` et
`cbs-generalization`. Le [receipt](receipt.json) rattache sources, archives,
scopes et limites. Les 400 anciens tests gardent leurs propriétés ; 134
commandes précédemment résolues restent exactes. Les 266 entrées précédemment
non résolues et les 401 inscriptions actuelles ne constituent pas une campagne
globale réussie. [Discovery](catalog-preservation.json),
[catalogues complets avant/après](catalogs.zip).

Les quatre octets décrivent uniquement le certificat local. Les allocations
émises par le probe et les métriques PMR conservées ne mesurent pas toute la
mémoire du processus. Pas de nouvelle qualification GPU, ARM64, macOS ou GUI
interactive. La consultation du [dépôt officiel EECBS](https://github.com/Jiaoyang-Li/EECBS)
sert à contrôler la séparation des niveaux de recherche ; aucun code externe
ni bibliothèque n'est intégré.

Les misses/recalculs de minima et raffinements restent la prochaine action.
Huit grands catalogues exacts historiquement refusés au quota restent ouverts ;
les dix grands bornés gardent leur preuve datée, sans nouveau rejeu dans ce lot.
PLAN-001, REG-002 et ARCH-001 restent ouverts. Aucun progrès universel n'est déduit
de ces campagnes finies.
