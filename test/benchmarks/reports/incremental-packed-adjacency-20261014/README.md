# PLAN-001 — adjacences entrantes compactes du routage

Lot du **14 octobre 2026**, référence native `acff07ff` (production `48159a31`
inchangée par le précédent lot de gardes). **2 282 906 allocations supprimées**
sur la préparation originale du grand mixte, soit **−42.81 %**.
L’amélioration établie porte sur les allocations et la mémoire ; aucun gain
CPU global robuste n’est revendiqué face au contrôle de référence.

| Catégorie | Validation conservée | Périmètre |
| --- | --- | --- |
| Contrat de stockage et ownership | Oracle indépendant des listes, GCC13/Clang22 UBSan, trois mutations rouges par compilateur | 40 combinaisons de tailles, ordres et directions ; nœuds isolés, doublons, self edges, ordre original, ledger saturé, refus/overflow, déplacements entre ledgers, self move et données après disparition de l’objet budget. Noyau lié au framework seul. |
| Allocation, mémoire et temps | Heaptrack, PMU sur trois cartes, huit triplets contrôlés | 5 332 799 → 3 049 893 allocations ; mémoire de routage réduite, tous les autres champs hors temps identiques. Préparation et recherche CBS séparées. |
| Consommateurs et frontières | Windows GCC13 Release **184/184**, dont **102/102 Studio** et les 24 scènes du catalogue | Routage LPA*/D*, champs, mémoire/snapshots, Recast externe édité dans les deux sens, coordination/CBS, C++/C, Java FFM/Javadoc/publication. 522 observations publiques identiques à la référence sous chaque compilateur UBSan. Aucun full native-all revendiqué. |
| Anciens benchmarks | **21/21 contrats et 21/21 comparaisons à contrôles** | Charges, baselines et seuils historiques conservés ; résultats/routes et ressources vérifiés par le framework de régression. |
| Grands catalogues | Huit exacts originaux et huit bornés rejoués | Exact : huit refus identiques au quota 1M/4096/64 Mio, hors baisse de mémoire de routage. Borné : facteur 1,25, budget CBS utilisateur 1 s/64 Mio, **192 arrivées**, oracle de corps balayés et configuration consommée vérifiés. |

## Changement et revue d’architecture

[`IndexedAdjacency`](../../../../native/internal/rgn/world/topology/indexed_adjacency.h)
est un contrat de données propriétaire : un buffer comptabilisé contient
les `n+1` offsets de lignes et les indices d’arêtes. Le constructeur partage
les mécanismes du ledger existant ; le concept `IndexedEndpoint` exige une
projection pure, stable et sans exception depuis une arête immuable vers son
nœud. Les consommateurs lisent des vues `span` constantes dans l’ordre original.
Les offsets sont rétablis après remplissage sans tableau temporaire de curseurs.

Le moteur partagé LPA*/D* compose cette construction avec `Edge::to`. Les coûts,
la validation géométrique, les bornes heuristiques, la génération, les clés et
la comptabilisation des expansions restent chez leurs propriétaires existants.
Aucun registre de modes, réglage, callback hôte, ABI ou algorithme Java ajouté.
L’ancien stockage entrant imbriqué et ses croissances ont été retirés.
Les vues empruntent le stockage ; le propriétaire ne se copie pas, les données
publiées restent partagées via la topologie immuable. Les mouvements gardent
une source valide vide, et les différences de ledger respectent l’admission
du destinataire. Le test isolé ne lie aucun provider ni agrégat Native.

Revue des consommateurs : seules les listes entrantes du moteur incrémental
changent de représentation. `GraphStorage::outgoing` conserve encore ses listes
imbriquées ; leur migration est la prochaine piste mesurée sous PLAN-001/ARCH-001.
Le framework mémoire et les interfaces de recherche restent communs. Les
autres audits architecturaux et le GPU matériel ne sont pas clos par ces tests.

## Mesures et limites

| Catalogue original | Retenu avant (octets) | Retenu après (octets) | Retiré |
| --- | ---: | ---: | ---: |
| catalog-12-volume-False-bounded_arrival | 18 892 432 | 18 329 664 | 562 768 |
| catalog-24-volume-False-mixed-exact | 65 285 784 | 63 597 480 | 1 688 304 |
| catalog-24-volume-True-order-bounded_arrival | 19 302 360 | 18 739 592 | 562 768 |

La comparaison admet uniquement la baisse explicite de
`/retained_routing_memory/used_bytes`. Chaque autre champ non temporel reste
exact, y compris les objectifs, routes, quotas et ressources CBS. La première
comparaison stricte s’arrêtait sur cette baisse attendue ; le JSON et les
différences sont conservés, puis le contrôle a été rendu explicitement conforme
au contrat de ressources du framework, sans suppression générale des compteurs.

Heaptrack mesure la préparation complète à zéro pas : son pic heap affiché
passe de **122,21 MB à 119,96 MB**. Les valeurs de pic sont arrondies par l’outil,
le RSS inclut ses propres frais ; ces grandeurs ne remplacent pas le ledger
de recherche CBS ou le compteur de mémoire de routage. La référence Heaptrack
est le binaire immuable exact du lot de diagnostic précédent.

`build_ms` complet : référence **19225.42 ms**, candidat
**18508.73 ms**, contrôle **18155.25 ms**.
Échauffement puis huit triplets, CPU0, aucune instrumentation durant les mesures.
La non-régression passe au seuil original ; l’écart au contrôle ne permet pas
d’affirmer un gain CPU global robuste. Les instructions et cache misses PMU
sont des diagnostics séparés. Aucun seuil ou workload n’a été assoupli.

![Allocations de préparation](allocations.png)
![Préparation contrôlée](timing.png)

Orange : référence ; bleu : stockage entrant compact ; violet : même référence
de contrôle. Les axes commencent à zéro. Le trait pointillé représente le
seuil de non-régression, pas une cible d’optimisation.

![CPU de référence](reference-flamegraph.png)
![CPU du candidat](candidate-flamegraph.png)

Largeur : poids CPU de chaque capture ; hauteur : profondeur ; couleurs :
symboles. Les parts des captures ne démontrent pas une amélioration temporelle.
DWARF32K/199 Hz, parents et feuilles inconnus **0 %** dans les deux profils.
Affichage abrégé à poids conservés ; SVG recherchables
[référence](reference-flamegraph.svg) et [candidat](candidate-flamegraph.svg).

| Benchmark historique | Référence ms | Candidat ms | Verdict |
| --- | ---: | ---: | --- |
| clearance | 35.094 | 35.079 | passed |
| registry-pipeline | 661.500 | 671.509 | passed |
| navigation-pipeline | 522.365 | 530.025 | passed |
| kinematic-pathfinding | 1326.746 | 1361.510 | passed |
| runtime-scalability | 1662.346 | 1660.347 | passed |
| world-state | 32.265 | 32.193 | passed |
| snapshot-cow | 103.685 | 102.756 | passed |
| production-runtime | 178.899 | 183.581 | passed |
| volume-query | 44.596 | 44.924 | passed |
| surface-navigation | 40.362 | 39.921 | passed |
| navigation-engine | 33.914 | 34.498 | passed |
| ground-navigation | 213.633 | 213.242 | passed |
| ground-streaming | 509.455 | 505.884 | passed |
| ground-scenarios | 17.634 | 17.661 | passed |
| avoidance | 67.021 | 67.508 | passed |
| multi-domain | 16.940 | 18.153 | passed |
| trajectory | 110.478 | 104.798 | passed |
| trajectory-retarget | 41.919 | 41.179 | passed |
| path-following | 119.867 | 112.597 | passed |
| advanced-runtime | 68.626 | 69.027 | passed |
| link-publication | 7.937 | 7.087 | passed |

Le premier build Windows a refusé la conversion signée d’un itérateur dans
le nouveau fixture ; conversion typée corrigée, warnings et `-Werror` conservés.
Le reçu refusé et le reçu final complet restent disponibles. Les mouvements
du fixture final ont aussi été renforcés et rejoués sous les deux compilateurs.
Les archives Release configurées sont réutilisées avec un seul TU remplacé,
sources et binaires SHA identifiés ; aucun nouveau worktree ou VCS root IDE.
Baseline numérique **164** inchangée. Aucun folder/package source devenu vide.

Les huit exacts restent des refus, pas des arrivées. La recherche exacte au
quota initial, le GPU matériel, la GUI interactive et la physique hôte externe
ne sont pas qualifiés par ce lot. Le compromis utilisateur permet de clôturer
l’objectif d’optimisation après épuisement des pistes utiles et validation du
palier réaliste, en conservant ces limites ; il reste ici l’adjacence sortante
à traiter et l’objectif demeure ouvert.

[Résumé](summary.json), [preuves complètes](evidence.zip),
[piles perf référence](perf-reference.zip), [piles perf candidat](perf-candidate.zip),
[manifeste CRC/SHA vérifié](manifest.json). Toutes les entrées sont vérifiées
intégralement ; ZIP distincts inférieurs à 50 Mio.
