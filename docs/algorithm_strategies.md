# Ajouter des algorithmes sans agrandir un dispatch monolithique

Le [mandat permanent de revue](../CODE_REVIEW.md) s'applique à chaque famille :
contrat d'interface explicite obligatoire, stratégies séparées, orchestration
et certification partagées, frontières de dépendances contrôlées.

Les familles de comportements doivent pouvoir accueillir de nombreux algorithmes.
Le contrat décrit leurs entrées/sorties ; le catalogue choisit l'implémentation ;
chaque implémentation possède son fichier. Validation, budgets, certification,
ownership et publication restent partagés. Ce découpage ne demande ni classe
virtuelle ni allocation pour chaque calcul.

## Catalogues natifs

`StaticAlgorithmTable` est une table interne construite à la compilation, avec des
clés d'enum explicites. Son accès est O(1), sans allocation ni ordre d'initialisation
global. Les doublons, trous internes et indices invalides sont rejetés à la
compilation. Le garde de parité détecte aussi un enum ajouté sans inscription.

| Famille | Dispatch | Implémentations et parties partagées |
| --- | --- | --- |
| Prévision ordinaire du contrôleur | `motion/control/prediction/algorithms.cpp` | Contrat emprunté `prediction_detail::Context` et certificat borné ; `tracking.cpp` et `braking_prefix.cpp` utilisent `prefix.h` et les mêmes ports du noyau de commandes. Validation/rollback dans `movement_prediction.cpp`, capacités pilotées déclarées au catalogue. Identités et choix C++/C/Java/Studio ; aucune sélection automatique entre politiques. [Contrat](movement_prediction.md). |
| Propositions d’arrivée | `planning/coordination/arrival/navigation_arrival_layout.cpp` | Grille pure, sans allocation ; géométrie de groupe et contenance partagées. Table immuable du framework ; contrat individuel C++/C/Java conservé. |
| Placement de groupes | `planning/coordination/arrival/navigation_arrival_placement.cpp` | `grid_arrival_placement.cpp` et `minimum_cost_perimeter.cpp` sous `ArrivalPlacementStrategy`. Le périmètre a sa proposition géométrique propre ; base/validation communes, matching primal-dual partagé, PMR/pic/contrôles et publication communs. [Contrats et limites](arrival_placement.md). |
| Steering | `motion/intent/steering_algorithms.cpp` | Huit fichiers dans `motion/intent/algorithms/`. Pursue/evade partagent la prédiction, puis délèguent à arrive/flee. Validation et refus numériques dans `steering_intent.cpp`. |
| Courbes | `motion/trajectory/smoothing_algorithms.cpp` | Polyligne, Hermite, Catmull–Rom et spline naturelle dans `curves/`. Les dérivées locales partagent la gestion des endpoints ; le solveur naturel conserve son système tridiagonal. |
| Optimiseurs | Même catalogue, contrat `KnotStep` | Recherche directionnelle et descente de gradient dans `optimizers/`. Objectif, oracle d'acceptation, limites de déplacement et certification restent communs. L'orchestrateur conserve compaction, ordre des balayages et budgets. |
| Dispositions de formation | `planning/coordination/formation/layout_algorithms.cpp` | Ligne, colonne, grille, chevron et cercle ont chacun leur fichier. Dimensions, adaptation à la largeur et transformation sont communes ; les places personnalisées viennent de l’hôte. Affectation hongroise et contrôles partagés par le service autonome et Engine. |
| Recherche Volume | `planning/search/search_strategy.cpp` | A*, Theta*, Lazy Theta*, A* cinématique et Dijkstra dans leurs unités. Dijkstra adapte la politique vers le moteur A* partagé, sans copier la recherche. |
| Recherche incrémentale | `planning/incremental/search_policies.cpp` | Politiques LPA* inverse, D* Lite et Bellman–Ford en lots dans `strategies/`. Contrat `SearchPolicy` : foyer de recherche et préparation du moteur. Réparation g/rhs, budgets, topologie et publication partagés ; sélection CPU/Vulkan dans le catalogue de backends. |
| Visibilité Ground stationnaire | `motion/control/guidance/stationary_ground.cpp` | Contrat statique [de préparation/sortie](../modules/rgn-engine/internal/rgn/motion/control/guidance/stationary_preparation.h) ; [matérialisée](../modules/rgn-engine/internal/rgn/motion/control/guidance/materialized_visibility.h) et [différée](../modules/rgn-engine/internal/rgn/motion/control/guidance/deferred_visibility.h) dans leurs fichiers. Géométrie, graines, crédits et publication communs ; la représentation différée utilise le même noyau LPA*/D*, sans copie de solveur. Inscriptions et identités C/Java sous le garde partagé. [Qualification ciblée et limites](../test/benchmarks/reports/ground-deferred-visibility-20261020/README.md). |

Les chemins de ce tableau sont relatifs à `modules/rgn-engine/src/`. Les contrats de stratégie
et la table générique sont dans `modules/rgn-engine/internal/rgn/`.
Les IDs publics, ABI, scènes sauvegardées et réglages chaînés restent inchangés.
Les mappings de `SmoothingMode` décrivent les compositions ; ils ne contiennent
pas les algorithmes de lissage.

## Ajouter un mode intégré

1. Écrire son implémentation dans la famille concernée, en réutilisant ses primitives.
2. Ajouter un ID public stable, son inscription avec clé explicite et sa source CMake.
3. Transporter cet ID/configuration par C et Java, et actualiser les consommateurs
   concernés : capacités, validation, UI, persistance, rapports. Une entrée d'enum
   seule ne rend pas une implémentation disponible.
4. Rejouer les contrats communs et ajouter les cas propres à l'algorithme, y compris
   refus, quotas, terrain modifié et directions inverses lorsque pertinents.

Exemple d'inscription interne :

```cpp
std::pair{SteeringMode::pursue, &pursue}
```

`pursue` reçoit le même `steering_detail::Context` que les autres intentions.
Sa sortie reste soumise à la validation commune. Le SDK Java sélectionne le mode
dans `SteeringSetup` ; il ne réimplémente pas sa prédiction ou son mouvement.

```sh
python tools/test/check_java_api_parity.py
python -m unittest discover -s tools/test -p test_java_api_parity.py
```

Ce catalogue concerne les algorithmes **compilés dans le SDK**. Les extensions
chargées par l'hôte gardent leurs contrats existants : `SmoothingStrategy`,
providers/planners et modèles physiques retenus. Le steering n'acquiert pas de
callback hôte arbitraire dans ce refactoring.

## Audit transversal du 23 septembre 2026

Mise à jour du 30 septembre : les programmes Studio possèdent depuis le 29 leurs
six générateurs séparés. Les huit types d’objets passent par le contrat
`geometry/primitives/generator.h`, maintenant dans une bibliothèque indépendante.
Les pinceaux de terrain ont également un contrat `brush_detail::Algorithm` et
trois stratégies ; validation et déformation radiale sont communes. Ces acquis
remplacent les deux constats Studio historiques du tableau ci-dessous.

Pour ajouter un pinceau : étendre `BrushOperation` avant `count`, écrire son
implémentation sous `scene/terrain/brush`, l’inscrire dans `registry.cpp` et CMake,
puis fournir les contrôles UI et les tests du contrat. La table exige une clé
unique pour chaque mode ; aucun changement du parcours commun n’est nécessaire.
Une préparation spécifique peut être capturée par le calcul de déplacement sans
ajouter son stockage aux autres stratégies. Il s’agit de l’édition Studio, pas
d’un nouvel algorithme de lissage des chemins du SDK C++/C/Java.
[Preuves](../test/benchmarks/reports/studio-brush-strategies-20260930/README.md).

L'inspection porte sur les dispatchs `switch`, les sélections `if/else` et les
familles déclarées dans les sources C++/Java propriétaires, y compris Studio.
Les sources tierces, sorties générées et fixtures restent distinctes. Ce relevé
ne prétend pas déduire toute la sémantique du projet d'une recherche textuelle.

| Famille inspectée | État et décision |
| --- | --- |
| Steering, courbes, optimiseurs, recherche Volume | Découpage décrit ci-dessus. |
| Raccourcissement et ancien lissage Volume | `PathOptimizationStrategy`, catalogue immuable `path_optimization_strategies.cpp`, `strategies/shortcut.cpp` et `strategies/uniform_catmull_rom.cpp`. `path_optimization_stages.cpp` ne possède que l’ordre de composition ; `PathSegmentEvaluator` reste partagé. Mention périmée corrigée après inspection des sources actuelles ; pas de nouvelle qualification fonctionnelle de cette famille dans ce lot. |
| ORCA et ContextSteering | Solveurs séparés, contrat `ISteeringAgents` partagé ; pas de duplication à créer pour chaque intention. |
| Ground/Surface/Volume, requêtes et inspection | Providers et adaptateurs séparés. Garder leurs sémantiques de domaine derrière les contrats communs. |
| Modèles physiques | `INavigationMotionModel` et registre retenu conservés ; véhicule et six degrés de liberté sous `motion/models/built_in/`, validation de données commune et kernel partagé, sans copie d’algorithme. [Extraction, parité et limites](../test/benchmarks/reports/motion-model-owners-20261022/README.md). |
| LPA* inverse / D* Lite | Corrigé le 1er octobre : politiques dans leurs fichiers, derrière `SearchPolicy` et un catalogue immuable. Le moteur de réparation commun reste partagé. Bellman–Ford en lots suit le même contrat de préparation. |
| CBS | Préparation avant admission sous `ReservationCbsDomain`, collecteur/normalisation sous concepts explicites dans `cbs/routes/complete_route_support.h` et `route_support_normalization.h` ; sélection unaire commune `route_mask_departure.h`, réduction sur preuves complètes uniquement, clés figées à l’admission. Coût scalaire composé sous `CbsPairCostBoundStrategy`, kernel radial distinct sous contrat d’exclusion, cache substituable `CbsMemoizedPairCostBound` ; choix canonique par composition, complexités 4/14/4. Sélection d’adresse agrégée sous `CbsPairSlotSelection` : politiques premier scalaire/masque complet dans leurs propres unités, composition choisissant le masque complet et hash du framework partagé ; 5 120 cas communs et quatre régressions rouge/vert. Minima ordinaire/primé, noyau, identité et slots PMR séparés sous contrats ; slots 64 octets, charges conservées. Phases de premier contact sous contrat oracle/stratégie et composition indexée, kernel géométrique partagé. Réduction des plages sous `ReservationContactRangeReduction`, policies plage entière/fenêtre commune dans `contact_ranges/`, composition canonique et kernel exact partagé ; aucune identité publique ajoutée. Descente et nouvelle paire payées ; 66 000 plages et corpus non uniformes communs. Capacité de memoization privée bornée à 2 048 slots, port de stockage/identités inchangés. Départs sous `ReservationDepartureTickSeed`/`ReservationRouteDepartureSearch`, graine et lazy route dans leurs unités `departure/`, composition canonique et parcours de catalogue distincts ; couverture des égalités flottantes, seed rapide seulement à granularité fiable, sinon scan payé depuis zéro. Aucun mode public nouveau ni moteur copié. Familles de recherche exact/boundedArrival dans leurs propres fichiers ; estimatedArrival/identité2 retirée et refusée, sans réutilisation. Les deux familles restent sous CbsSearchStrategy et table immuable centrale ;Open/factory/facteur possédés, géométrie/partitions/objectif/budgets communs. ABI1.123, C++/C/Java/Studio et schéma commun exposent mode/facteur ;consommateurs utilisent le catalogue de capacités. [Qualification publique](../test/benchmarks/reports/cbs-bounded-public-20261007/README.md). Moteur 11, préparation de routes 9, composition matching sans branche, premier groupe16/orchestration12, normalisation 10 ; audit global ouvert. [Coûts séparés, cinq catégories](../test/benchmarks/reports/cbs-pair-bound-contracts-20261004/README.md), [supports](../test/benchmarks/reports/cbs-route-support-20261004/README.md), [composition mémoire](../test/benchmarks/reports/cbs-memory-composition-20261003/README.md), [phases](../test/benchmarks/reports/cbs-chronological-contact-20261004/README.md), [lecture partagée](../test/benchmarks/reports/cbs-shared-probe-20261004/README.md). |
| Formations | Dispositions extraites dans le catalogue ci-dessus ; dimensions, quotas, corps et affectation restent partagés. L'énumération de Murty est isolée dans `formation/alternatives.cpp` et réutilise le matcher hongrois ; Engine et Studio conservent l'admission physique. |
| Construction Ground | `RegionPartitionInput` emprunté, table immuable `ground/partition/strategies.cpp` et trois adaptateurs watershed/monotone/layers séparés ; mêmes algorithmes backend Recast, paramètres et ordre. Validation et exécution utilisent le catalogue au même point de lecture. [Producteurs, corpus et limite temporelle Windows](../test/benchmarks/reports/ground-partition-owner-20261022/README.md). |
| Objets Studio | Contrat `scene_geometry::Generator` sous `geometry/primitives/generator.h`, registre immuable et six implémentations séparées. Boîte, dalle et mur réutilisent le même kernel ; façade `scene_object.cpp` pour validation, activation et transformation. Mention périmée réconciliée par inspection ; pas de nouvelle qualification comportementale dans ce lot. |
| Programmes Studio | Contrat `behavior_detail::Generator`, registre immuable et implémentations once/ping-pong/patrol/loop/circle/idle sous `actors/behavior/`. Génération pure de cibles distincte de la progression du runner ; waypoint kernel partagé. Mention périmée réconciliée par inspection ; pas de nouvelle qualification comportementale dans ce lot. |
| Formes corporelles | `navigation_shape.cpp` sélectionne des primitives géométriques. Conserver les invariants des bounds ; toute nouvelle famille de collision doit avoir son adaptateur propre. |
| FFI, noms/statuts/enums, événements, affichage de debug | Conversions ou adaptation de données, pas de moteurs d'algorithmes embarqués. Les couvrir par parité/layouts et contrats consommateurs ; un fichier par valeur ne remplace pas ces contrôles. |
| Actions, cycle de vie Engine et runner | Machines à états et orchestration. Les exécuteurs d'action sont déjà extensibles ; ne pas dissocier les transitions transactionnelles pour imiter un catalogue d'algorithmes. |

Les extractions encore identifiées sont suivies sous ARCH-001 dans `remaining.md`.
Elles ne sont pas déclarées terminées par le découpage steering/lissage/recherche.

[Preuves et limites de validation](../test/benchmarks/reports/algorithm-strategies-20260923/README.md) :
176 contrats natifs, Java, équivalence numérique exacte sur 6 144 cas et garde
des identités. La campagne temporelle globale reste inconclusive sur le contrôle
référence de `snapshot-cow` ; aucune garantie générale de performance n’en est déduite.

Prévisions physiques : `intent_forecast_strategy.h` définit le contrat de stratégie,
`intent_forecast_strategies.cpp` associe les IDs publics à leurs implémentations
`strategies/destination_forecast.cpp` et `strategies/stopping_forecast.cpp`.
Le rollout et le certificat de collision restent partagés. Ajouter un mode exige
également le registre, les identités C/Java, le cache, le codec Studio et leurs tests.

### Arrivée collective — 1er octobre

Le contrat de prévision possède aussi une politique de déclenchement, sélectionnée
par le même catalogue. `motion_intent_step.cpp` n'a donc pas de branche propre à
chaque mode. `strategies/stopping_forecast.cpp` organise la certification ;
`strategies/stopping_arrival.cpp` propose le dégagement des régions partagées.
Les unités partagent rollout, limites, mémoire et collision ; elles ne constituent
pas deux moteurs physiques. Les huit modes de steering, courbes/optimiseurs et
recherches Volume conservent leurs unités respectives décrites dans le tableau.

### Post-traitement Volume

`planning/post_processing/path_optimization_strategy.h` définit le contrat des
optimisations internes. Le catalogue `path_optimization_strategies.cpp` associe
une identité à une fonction sans état ; `path_optimization_stages.cpp` compose
raccourcissement puis Catmull–Rom uniforme. Chaque implémentation vit dans
`strategies/`, partage le certificat `PathSegmentEvaluator` et la règle
`acceptsOptimizationCost`. `NavigationPathPostProcessor` conserve validation,
rollback, annotations et publication. Ces identités internes ne remplacent pas
les réglages publics ni les optimiseurs de trajectoire, dont Catmull–Rom centripète.
La préférence de distance aux bords reste distincte de la certification dure.

Validation ciblée : `python tools/test/development.py --scope post-processing`.

### Prédicats de collision CBS

Le choix du conflit physique a son contrat privé `ReservationCbsConflictSelector`
dans `motion/control/cbs/search/contract.h`. La politique sans
état `cbs/first_conflict.h` conserve l'ordre historique des participants pour
exact et facteur1. `cbs/conflict_selection/ranked.h` parcourt les paires via
le prédicat payé/annulable original et satisfait le même port ;son rang pur
`CbsConflictRank` a l'implémentation `largest_arrival.h`, somme des arrivées
canoniques des deux participants. Une égalité garde l'ordre historique.
`conflict_selection/configured.h` possède le choix par valeur et compose ces
politiques par une table immuable typée :boundedArrival/facteur>1 prend le rang
maximal, exact/facteur1 le premier conflit. Aucun mode public ou ABI ajouté,
aucune allocation, rétention d'options, géométrie ou métadonnée de nœud ajoutée.
Un rang ordinal ne prouve ni cardinalité, ni borne, ni absence de conflit.
`ReservationCbsScheduler` compose le sélecteur configuré. `searchReservationCbs`
ne connaît ni cette implémentation ni son ordre : il partage admission, budgets,
objectif et partitions des domaines relatif/général. Les appels sont statiques,
les options empruntées, les certificats produits par le prédicat commun.
Le contrat exige une paire certifiée ou l'absence certifiée de tout conflit,
sans mutation des options. Toute future politique vit dans sa propre unité ;
un futur mode public exige encore identités/configurations C++/C/Java/Studio.
Les conflits topologiques MAPF gardent leur sémantique distincte de mouvements,
portails et holds ; partager la frontière CBS n'unifie pas ces deux domaines.

Le contrôle unaire d'occupation possède son concept `CbsOccupancyOracle` dans
`cbs/search/contract.h`. `cbs/physical_occupancy.h` emprunte indices,
cache et contrôle pour certifier tiers puis participants fixés.
`cbs/occupancy_admission.h` consomme le résultat et conserve la distinction des
diagnostics : un rejet tiers remplace le témoin, une restriction de participant
le conserve. Composition statique, sans allocation/rétention de callback ni
nouveau mode public. La capture et les services de conflits de paires restent A11.

Le contexte commun remplace son prédicat par `withConflict` sans dupliquer la
recherche. Le domaine général conserve les premiers contacts absolus ; le domaine
relatif certifié utilise un cache d’existence compact et peut chercher un témoin
sur de vrais segments avant le parcours complet. `LinearSeparation` centralise
le calcul partagé avec l’oracle continu ; une corde approximative ne constitue
jamais un certificat. Ces détails internes ne sont pas des modes publics.
La séparation permet de changer la proposition d’un témoin tout en conservant
rayons, oracle, annulation, budgets, C ABI, Java et consommateurs Studio.

### Certification privée des bandes relatives CBS

`ReservationRelativeBandCertification` emprunte le cache et l’oracle continu
sur un domaine relatif déjà admis. La politique exacte possède son fichier
`cbs/relative_bands/exact_contiguous.h`, la composition son alias
`cbs/band_certification.h`. `ReservationDelayBands` garde allocation/cache et
insertion après certification complète. Chaque lookup/physical query conserve
sa charge ; les refus ne publient pas de composante partielle.
Le résultat est une valeur, sans rétention de cache/oracle. Agents/routes et
orientations appartiennent à la clé. Plusieurs paires de segments peuvent
produire des composantes disjointes : ne jamais combler un départ sûr entre elles.
La campagne partage le vrai oracle continu, avec substitution et capture de
l’ancien parcours dans les seules preuves ; aucun nouveau mode public/ABI/Java.

### Dispositions privées des masques de routes CBS

`ReservationRouteMaskStorage` décrit une largeur choisie une fois à partir de
la cardinalité maximale du catalogue validé, capturée dans la boucle existante
de capacité retenue. `cbs/route_masks/certified_byte.h` couvre jusqu’à huit routes ;
`cbs/route_masks/full_word.h` conserve les64 identités. Les deux utilisent le kernel
`unsigned_word.h` et les mutations de valeur partagées par le domaine et la
normalisation. Aucun calcul de recherche n’est recopié : les masques sont élargis
en uint64 avant les algorithmes, les mutations sont des sous-ensembles admis.
Le vecteur PMR et les clés immuables appartiennent au domaine, l’ordre numérique
reste identique. Une disposition privée trop étroite refuse son catalogue ;
les capacités publiques inchangées gardent le fallback général.
Le choix dans `cbs/route_mask_storage.h` utilise une composition typée parce que
la largeur fait partie du type de State, comme celle des matrices ; il ne
disperse pas des branches de mode dans les algorithmes/consommateurs. Aucun
nouveau mode ABI/C/Java, registre runtime ou callback retenu n’est ajouté.

### Dispositions privées des matrices CBS

`ReservationDifferenceBoundsView` et `ReservationDifferenceBoundsLayout`
définissent lecture/écriture/stockage empruntés et admission d’étendue.
Dense, diagonale implicite int64 et adaptateurs int8/int16 certifiés ont chacun leur
fichier dans `motion/control/cbs/difference_bounds/` ;
`cbs/difference_bounds_layout.h` compose le choix privé.
La composition sélectionne une fois int8 jusqu’au cap127, int16 jusqu’à32 767,
puis int64, d’après la plage entière admise. Les adaptateurs partagent
`cbs/difference_bounds/bounded_word.h` ; pas de branche de largeur dans les consommateurs.
L’indexation empruntée est générique et partagée. Le domaine relatif paramétré
possède ses snapshots PMR immuables. La fermeture et la
propagation restent dans un seul kernel : chaque contrôle et l’arithmétique
int64 sont conservés, la diagonale vaut toujours zéro sur une matrice fermée.
Admission des arêtes séparée sous `ReservationDifferenceConstraintAdmission` :
stratégie pure `cbs/difference_bounds/closed_edge_admission.h`, composition
`cbs/difference_constraint_admission.h`, vue immuable `Layout.readView`.
La charge commune précède la classification ; le domaine rejette une
contradiction avant clone PMR. La décision ne retient que des valeurs, à
consommer sur la même matrice fermée ou sa copie exacte avant autre insertion.
La fermeture conserve son unique kernel et ses charges par cellule ; les
branches redondantes conservent propagation et ordre de travail.
Pas de mode public supplémentaire ni de copie Java. Les contrats communs
comparent valeurs/ordre/refus/admission réelle à l’oracle dense indépendant.

### Matching privé de borne CBS

`CbsMatchingPairOracle` fournit une borne de paire et un résultat explicite de
normalisation ; `CbsPairMatchingPolicy` consomme ce port, le contexte partagé
et le nœud non admis. Premier positif disjoint dans `pair_matching/`, choix
central `cbs/pairs/pair_matching.h`, politique injectée au domaine relatif. Les
stratégies agrègent des groupes disjoints et possèdent un scratch PMR
local ; le port de paire garde certification physique et mutation des routes.
Une normalisation arrête le matching et oblige la reprise avant admission.
Le parcours partagé `cbs/coupling_bounds/first_positive_disjoint_groups.h` consomme
`CbsDisjointGroupSelection` et `CbsDisjointGroupObjective` ; lui-même satisfait
`CbsDisjointGroupTraversal`. Sélection paire et somme native possèdent leurs
propres unités ; le wrapper conserve la stratégie d’origine. Scratch PMR et
admission des candidats sont communs ; membre supplémentaire invalide refusé
avant indexation. La composition complète d’objectif entier sélectionne
la famille retained : triangle et extension uniforme à quatre, algorithmes
distincts réutilisant le même parcours et les probes positives. Les contrats
de gain exigent la grille complète et toutes les paires ; inconnus déclinent,
normalisation/refus arrêtent les probes. Le graphe et son parcours commun dans `pair_cycle_hint.h` consomment
`CbsPairCycleIdentityRetention`. La stratégie en mots possède le ring complet
et injecte l’étendue fixe/admise ; la façade existante conserve les appels.
La conversion de deux mots appartient au framework et sert graphe/ring.
Les deux contrats exigent la construction par défaut nonthrowing dans les
opérations noexcept ; aucun pool, champ supplémentaire ou callback retenu.
[Refactor qualifié, cinq catégories](../test/benchmarks/reports/cbs-cycle-retention-20261006/README.md).
[Qualification bornée et refus conservés](../test/benchmarks/reports/cbs-admitted-clique-20261006/README.md).
Le port `CbsPairPositiveObservationStorage` sépare la provenance d’un
événement positif payé de la présence complète : bits route/minimum chez
le propriétaire, invalidés à toute publication, sans nouveau pool. Ce sont
des transitions de métadonnées, pas un certificat ni un nouvel algorithme.
La stratégie en mots reste composée ; les sélecteurs privés de présence et
de provenance refusent tous deux une variante à +2 000 octets.
[Contrat qualifié/refus, cinq catégories](../test/benchmarks/reports/cbs-positive-observation-20261006/README.md).

Le port `CbsPairRetainedIdentityStorage` expose maintenant une présence
complète actuelle const/noexcept, partagée par les deux dispositions de cache.
Il ne retourne ni coût ni certificat : toute utilisation mathématique reste
dans les probes payées. La sélection par identité du cache n’est pas encore
activée ; le diagnostic des quatre originaux ne trouve aucun quatrième hint.
[Contrats et diagnostic retenus](../test/benchmarks/reports/cbs-retained-identity-20261006/README.md).
Les gains des anciennes fixtures de groupes restent ceux de leur paire ;
les nouveaux cas partagent l’oracle entier indépendant et couvrent quatre membres.
[Référence historique, substitution, PMR, quatre Studio et scope CBS](../test/benchmarks/reports/cbs-disjoint-group-traversal-20261005/README.md).
Une borne globale issue d’une paire inclut ses agents en aval : les bornes
globales de paires différentes se combinent par maximum, même si les deux
paires sources sont disjointes. Leur somme peut doubler un agent partagé ;
la régression5 agents conserve3+3>5 face à l’optimum exhaustif. Cela ne change
pas la somme admissible des améliorations strictement locales du matching.
Les mêmes contrats testent les substitutions, refus, libérations et enveloppe
de matching disjoint indépendante ; les ordres spécifiques restent dans la
régression du premier positif. Aucun mode public ou algorithme Java ajouté.

Le guidage EES/`estimatedArrival` évalué historiquement est retiré depuis le
9 octobre à la demande de l’utilisateur. Son modèle d’erreurs et ses ports
exclusifs ne sont plus livrés ; l’identité2 reste réservée et refusée. Le
catalogue natif courant expose uniquement exact0 et boundedArrival1 derrière
le même `CbsSearchStrategy`, noyau, admission et domaines.
[Retrait et régressions conservées](../test/benchmarks/reports/cbs-ees-removal-20261009/README.md).
