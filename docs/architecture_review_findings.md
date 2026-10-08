# Revue transversale d'architecture — ARCH-001

**ARCH-001 reste ouvert.** Jobs, construction, rendu et admission Studio ont des
frontières séparées et testées. Contrôle de reconstruction : **21/21**, 144 rapports natifs
équivalents hors durées ; [preuves](../test/benchmarks/reports/studio-reconstruction-20260930/README.md).
Commandes depuis découplées d’Application via `ISelectionHost` : sept contrôles
ciblés supplémentaires passent. Suite : responsabilités de session et audit transversal. [Carte et portée des tranches](architecture_refactor.md).

État de travail du 3 octobre 2026, selon [CODE_REVIEW.md](../CODE_REVIEW.md).
Cette matrice décrit la couverture de revue, pas une conformité globale. Les sources
vendored, les sorties générées et les fixtures Foxglove sont exclues des corrections.
Le coordinateur conserve l'intégration Git et les validations partagées.

Les étapes privées d’action Engine sont séparées avec contexte emprunté et garde
cognitif à 25 ; `updateImpl` passe de 113 à 57, étapes ≤ 20. 30 contrats/Java puis
sept consommateurs passent. Le lot suivant sépare suivi/départs : complexité
finale 13, étapes mouvement ≤ 14, neuf comparaisons de corps, mêmes contrats
rejoués. [Preuves du suivi](../test/benchmarks/reports/session-movement-phases-20260930/README.md).
[Preuves](../test/benchmarks/reports/session-action-phases-20260930/README.md).

Publication corporelle Studio isolée : certification Runner 30 → 14, publication
41 → 5 ; helpers ≤ 16. Contrat autonome, cinq contrôles ciblés, six replays et
144 rapports équivalents hors chronométrages. [Preuves](../test/benchmarks/reports/studio-motion-publication-20260930/README.md).
Le couplage ORCA du Runner est depuis remplacé par `IAvoidanceRuntime` :
adaptateur borné/non borné, capacités natives conservées, 960 pas directs
équivalents et 144 rapports Studio conformes. [Preuves](../test/benchmarks/reports/studio-avoidance-runtime-20260930/README.md).
Les autres responsabilités Runner restent en revue ; les frontières de rendu sont traitées ci-dessus.

## Constats confirmés et corrections

Le 30 septembre, Java sépare les 36 conversions de `NativeMemory` en 12
propriétaires. `NativeStructures` ne dépend que du protocole ABI et de FFM ; les
codecs métier et tous leurs consommateurs sont migrés sans façade centrale.
Équivalence des corps, six contrats CTest, suite FFM/publication et garde négatif
des frontières passent. [Preuves](../test/benchmarks/reports/java-codec-boundaries-20260930/README.md).
Les 69 autres adaptateurs ont ensuite leurs packages propriétaires et un graphe
acyclique contrôlé. Le dispatch Java est séparé en 46 familles, bootstrap/statuts
partagés et mécanisme FFM indépendant. 541 corps et 548 signatures métier sont
préservés ; [preuves](../test/benchmarks/reports/java-call-families-20260930/README.md).
Studio : vues, acteurs, timeline, verdicts et transport de fichiers ont des
contrats séparés et des cibles isolées. Le codec d’acteurs possède sa composition
ordonnée. Après extraction des codecs d’acteurs puis de scène, `loadDocument`
passe de 127 à 70 puis 9 ; les étapes de scène plafonnent à 20. Édition et
persistance sont liées sans Runner/Jolt. Le seuil clang-tidy standard de 25 est
activé dans ces deux souspackages. Les autres responsabilités Studio restent
en revue. [Preuves](../test/benchmarks/reports/studio-scene-codec-20260930/README.md).

La compilation autonome d’un corps d’acteur révélait une dépendance de lien
cachée à `makeObject`/`objectGeometry`. La cible `rgn_editor_geometry` commune
la remplace : acteurs et scène dépendent de la géométrie, jamais l’inverse.
Les anciens contrats corporels sont exécutés seuls ; 17 comparaisons de corps
préservent les calculs, y compris la boîte du laboratoire.
[Preuves](../test/benchmarks/reports/studio-geometry-20260930/README.md).

Pinceaux Studio : trois comportements dans une fonction remplacés par le contrat
`brush_detail::Algorithm`, table immuable et trois implémentations. Complexité de
la façade 16 → 2 ; lissage 3. La préparation des voisins reste propre au lissage,
le parcours radial est partagé. Résultats bit à bit identiques sur 288 configurations,
anciens replays d’édition/navigation et six unités tidy passent.
[Preuves](../test/benchmarks/reports/studio-brush-strategies-20260930/README.md).

Le premier kernel natif possède aussi son module indépendant, avec équivalence
des 14 implémentations extraites, tests sans Engine et builds complet/minimal ;
[preuves](../test/benchmarks/reports/native-framework-20260930/README.md).

L'admission des intentions physiques sépare maintenant validation/orchestration,
réutilisation des caches, préparation et publication. `IntentStep` est une
transaction locale empruntant le port `IntentRuntime` existant ; aucun nouveau
backend ou état global. Complexité cognitive maximale 92 → 21, huit rapports
natifs équivalents, contrats d'exception et Java validés.
[Preuves](../test/benchmarks/reports/intent-phases-20260929/README.md).
L'ABI 1.120 et le consommateur Studio différé complètent ensuite cette extraction :
propriété du travail et publication de frame séparées dans le souspackage
`runner`, parité exacte et annulation testées. Le coût des calculs de fond reste
ouvert ; [preuves](../test/benchmarks/reports/studio-intent-step-20260929/README.md).

Le transport FFI est désormais réparti par responsabilité. Le header central de
handles est supprimé, les conversions sont déclarées par famille et la version
ABI ne dépend plus des détails métier. Les helpers de transport ont un test lié
sans Engine ; les frontières sont gardées par CMake avec fixtures négatives.
Le [lot FFI](../test/benchmarks/reports/ffi-handles-20260929/README.md) conserve
les validations et l'équivalence des corps. Les mesures AST historiques ci-dessous
gardent leurs chemins d'origine ; les déplacer ne réécrit pas leur observation.

| Référence | Source / symbole | Risque et preuve | Correction / contrat cible | Validation et état |
| --- | --- | --- | --- | --- |
| A1 | `native/src/planning/incremental/batch_field.cpp`, `BatchField::solve` | Le chemin CPU lisait `scores[edge.to]` sans admission des indices/coûts, tandis que Vulkan refusait ces mêmes entrées. La façade contenait aussi l'algorithme CPU et le choix du concret Vulkan. | Admission unique avant scratch/publication ; `compute/IBatchBackend`, valeurs partagées, CPU/Vulkan séparés, composition immuable. Un appel virtuel par solve, aucun dans la relaxation. | Intégré. Contrats CPU/GPU, quatre corpus externes, voisins Ground et avoidance : checkpoint `build/plan-team/kernel-backends/20260929-093006-4e088204`, 10/10. Minimal sans Ground/avoidance/Vulkan : `build/plan-team/minimal-architecture/20260929-103148-a69b61cd`, 20/20. Comparaison temporelle de cette extraction encore à retenir. |
| A2 | `native/cmake/validate_architecture.cmake`, extraction des includes | Le contrôle ne lisait que les includes qualifiés `rgn/…`. Un chemin relatif ou un basename privé contournait les dépendances ; un header public pouvait inclure un privé par chemin relatif. | Résolution canonique dans `include_resolution.cmake`, puis même propriétaire et même graphe déclarés. Racines réelles du target ; système/vendor séparés ; include owned introuvable refusé. | Intégré. `tools/test/test_native_include_architecture.py` : six tests, dix fixtures CMake, tous passent. Configurations réelles complète et minimale validées par le coordinateur. |
| A3 | `motion/avoidance/reciprocal/physical_modes.cpp`, `motionPlaneFunction` | Tableau manuel et recherche linéaire sans détection à compilation des clés dupliquées/manquantes. | `StaticAlgorithmTable` existant ; même contrat de fonction pure `ReciprocalPlaneFunction`, implémentations ORCA/freinage séparées. | Intégré, checkpoint A1. Aucun enum/ABI supplémentaire. |
| A4 | `motion/avoidance/local_avoidance.h`, méthodes physiques ; `ffi/motion/avoidance/native_api_avoidance.cpp` | Observation/état/certification physiques accessibles uniquement via le concret `LocalAvoidanceSystem`. Le transport utilise `specific<LocalAvoidanceSystem>` et `get_if<LocalAvoidanceSystem>`. Une nouvelle implémentation physique exigerait de modifier les consommateurs. | Petit port de capacité `IPhysicalAvoidance`, acquisition optionnelle depuis le contrat commun, refus explicite pour steering seul. Conserver les appels source, la table C et tous ses layouts. | Intégré : port indépendant acquis par interface, consommateurs C et Studio migrés. Test de substitution isolé positif (absence, hôte inconnu, état complet). C++ recompilation nécessaire ; aucune structure C modifiée. Contrats de substitution et physiques natifs communs validés ; C/Java restent à rejouer après migration du consommateur. |
| A5 | `tools/editor/src/behavior.cpp`, `behaviorTargets` | Génération de six comportements dans une chaîne de branches de la façade. Chaque nouveau comportement modifie validation/composition et calcul ensemble. | Contrat statique de génération de destinations, implémentations séparées et table ; garder validation commune, enum et JSON existants. | Livré par `8fa2b28c` : six stratégies, caractérisation avant/après et CTest dédié, neuf unités clang-tidy. [Preuves](../test/benchmarks/reports/behavior-strategies-20260929/README.md). Le contrat pur ne remplace pas les replays de navigation/JSON. |
| A6 | `tools/editor/src/scene_object.cpp`, génération géométrique | Générateurs ramp/stairs/ladder/column/bridge et choix de mode réunis ; fallback default dessine une boîte, ce qui masque un mode non inscrit. | Contrat de générateur local, table exhaustive ; transformation et validation partagées, refus explicite d'identité inconnue. | Livré par `5d5948f6` : huit identités, six générateurs, 32 variantes avant/après à empreinte identique, CTest dédié et neuf unités clang-tidy. [Preuves](../test/benchmarks/reports/scene-geometry-strategies-20260929/README.md). Format JSON inchangé. |
| A7 / PLAN-001 / EDIT-001 | `.clang-tidy`, `native/cmake/check_source_size.cmake` | La limite de lignes ne mesure ni complexité cognitive ni imbrication. Les checks de complexité ne sont pas activés. Une extraction sous 600 lignes ne prouve pas SRP. | Rapport AST initial, seuils justifiés par famille puis garde différentielle des nouvelles violations. Ne pas accepter automatiquement tous les dépassements comme baseline verte. | Inventaire AST produit sur dix unités ciblées ; aucun seuil annoncé comme validé. Inventaire actuel du correctif GCC : formation42, récupération49, pas Volume36, build de graphe60 ; identité9. Accès sous contrats, ownership unique et clés canoniques conservés ; extraction cohésive encore ouverte, neuf unités natives strictes ne prouvent pas SRP globale. [Sources et mesures](../test/benchmarks/reports/studio-gcc-launch-20261005/README.md). Voir mesures ci-dessous. |
| A8 / KIN-001 | `motion/control/movement_prediction.cpp`, `motion/following/trajectory_projection.h`, `MovementController::update` | La courbure optimisée désactivait la prévision physique ; le rayon d'arrivée sélectionnait aussi une projection grossière, perturbant courbure et freinage. | Prévision du contrôleur réel et projection continue communes ; oracle retenu, curseurs transactionnels, progression monotone et budget public inchangés ; aucune branche de scène ni algorithme Java. | Régression rouge avant correction ; cinq contrats ciblés, escalier 4/4, extension 9/9, deux corpus Recast et 375/375 fonctionnels Linux validés avec Java FFM/publication ; 21/21 benchmarks séparés. Contacts, mutations et coût comparé restent ouverts. [Preuves et diagnostics](../test/benchmarks/reports/motion-continuous-projection-20261002/README.md). |
| A9 / PLAN-001 / EDIT-001 | `runner_reservation_catalog.cpp`, `Runner::admitGroup` / `nextFormation` | Le catalogue natif retourne un témoin de conflit, perdu par Studio : la boucle commune n'essaie plus les autres affectations autorisées. Warehouse aller LPA*/D* Lite : zéro arrivée avant. | Transporter le témoin sur `noPath`, laisser capacité/annulation/invalidité distinctes ; réutiliser le matcher et l'admission existants. `prepareReservations` réinitialise les holds et résultats à chaque tentative. Aucun algorithme, branche de fixture, identité ou ABI ajouté. | Régression C++ rouge avant, quatre cas catalogue Ground/Volume aller/retour après ; scènes Ground identiques 6/8 → 8/8, 12 scènes / 36 arrivées, huit refus de capacité, Studio élargi 10/10, C++/C/Java 35/35 et benchmarks séparés 21/21. Revue étendue aux consommateurs existants 5/5 et corpus Recast ; conformité globale toujours ouverte. [Preuves](../test/benchmarks/reports/studio-coordination-maps-20261003/README.md). |
| A10 / PLAN-001 | `reservation_cbs_search.h`, `ReservationCbsRelativeDomain`, `ReservationCbsScheduler::preview` | Choix du conflit, bornes et normalisation des routes ne doivent pas grossir le moteur ni muter ses clés retenues. | Contrats statiques de sélection, domaine/préparation, support complet et normalisation ; implémentations dans leurs unités propriétaires, minimum unaire partagé et composition explicite. Le domaine réduit uniquement avant admission, sur preuves complètes noPath scalaires, puis recalcule le matching ; inconnus conservés. Géométrie, budgets, objectifs, plancher hérité et publication partagés. Slots PMR sous contrat56/64 octets, présence et bits indépendants, ownership stable ; chaque lecture demeure chargée. | CBS physique borné1,25 :les huit grands catalogues24 arrivent sous les caps originaux1000000 contrôles/4096 nœuds/64MiB ;deux12,24 cartes et six retours1,5/2 passent aussi. Contrat de rang pur/scan certifié payé/composition possédée séparés, exact/facteur1 historiques, Node88/104 et ABI1.122 conservés. Qualification du produit a6128165 datée :cinq catégories, quatre builds/optima indépendants, revue stricte max11/seuil17,55 replays, CBS16/Recast19/coordination36/Java-publication et Studio Windows/launcher3 ;trois gardes Studio permanents rejoués après inscription sous cbs-arrivals. Benchmarks exacts historiques et huit catalogues contrôlés passent, aucun gain CPU du borné revendiqué. Exact large :huit refus historiques toujours ouverts. Rang ordinal,partitions préparées,cache/partitions uniques,préparation différée et déplacement du raffinement refusés ;aucun choix privé activé. Matrices payées qualifiées en cinq catégories :port readonly/noexcept,snapshots possédés,I/O après verrous et capacité complète distincte de la provenance positive ;quatre builds,768 graphes historiques généraux,288 optima du raffinement,9216 cas entiers et288 identités port présent/nul par build ;native/fixture stricts seuil17. Douze replays de diagnostic conservent tous les champs historiques hors temps :deux12 arrivent,quatre24 au quota,quatre autres grands cas non rejoués. Sur132 matrices sélectionnées,borne native égale à la couverture entière réalisable vérifiée et fold livré dominant :aucune marge d’agrégation avec ces seules contraintes. Certificats hors ligne exacts,128 graphes énumérés/neuf cliques de frontière ;solveur flottant seulement proposant,aucun optimum global ou CPU revendiqué. Observations24252,certificats payés1457,complètes non marquées226,absentes/incomplètes22569 ;ces dernières ne prouvent pas un conflit ou un gain manquant. Buffer6375424 octets hors PMR/cap128,sans perte dans ce scope ;figures inspectées,aucune activation,Node88/104 et ABI conservés. Sélection physique de groupe mesurée en cinq catégories :deux politiques/quatre builds chacune,18432 optima indépendants par build et anciens graphes/identités conservés ;64 graphes physiques/sept frontières,douze cas de diagnostic,strict des deux fixtures/headers-cognitive≤17 et natif propres. Dispatch immuable,lecteur injecté seulement à la politique de certificats,parcours commun et ownership séparés. Dix-huit replays :six contrôles identiques hors temps,six certificats reproduisant l’essai précédent,six sondes physiques sûres aux caps originaux. Les deux12 arrivent sans triangle ;scan1397,surcoût total328/689,mêmes admissions/pic PMR. Sur les quatre24,un groupe physique est choisi,mais le solve fini consomme803072–810908 contrôles de tentative et31/35/37/37 admissions avant interruption au million ;aucune borne conjointe calculée,aucun NoPath certifié. Composition refusée et exclue de main ;les petites projections ne garantissent pas un coût faible. Sources/ledgers et figure via le framework vérifiés,sans perte de records ;Node/entrées/ABI produit inchangés,verrous externes/mémoire totale/CPU-global non qualifiés. Oracle privé maintenant injecté via son contrat en quatre catégories :deux politiques/quatre builds chacune,neuf frontières et anciens lots,strict des deux fixtures/natif,couverture étrangère refusée avec mutant rouge/verte,ownership et provenance. Oracle relatif privé qualifié en cinq catégories :deux configurations/quatre builds chacune,18432 projections relatives contre énumération indépendante en plus des18432 ordinaires et anciens lots,seize frontières relatives,route63,cinq configurations et deux factories ;strict des fixtures/headers≤17 et natif propres. Contexte/remapping/classification communs,moteur relatif partagé,validation d’arrivée et preuve temporelle du même snapshot séparées de la preuve d’objectif,composition centrale sous contrats. Douze replays :six contrôles identiques hors temps,deux12 arrivés sans groupe,quatre24 avec borne complète en71721–105208 contrôles de tentative/sept admissions chacun ;les quatre restent au million. Composition avec seules unaires extérieures dominée par la borne livrée,zéro gain ;aucune activation ni gain CPU. Sources/ledgers/figure inspectés,refus initiaux retenus. Composition extérieure privée qualifiée en cinq catégories :deux configurations/quatre builds,86016 compositions contre optima indépendants,21 frontières et anciens lots,six configurations/trois factories,strict fixtures/headers≤17 et natif,mutant de double comptage rouge/vert. Contrat de borne injecté séparé du solve/selection,appartenance et lecteur readonly séparés,parcours/accumulateur communs ;aucun matching copié ni certificat absent inventé. Dix-huit replays :six contrôles et six relatifs identiques hors temps,six compositions extérieures sûres aux caps originaux. Deux12 arrivés sans groupe,quatre24 avec borne complète/sept admissions privées ;ajout201 contrôles par tentative,bornes117,66667280346155/118,76667286083102 encore dominées par117,73333947360516/119,00000620633364/119,13333954662085 (repère),aucune arrivée24 ni activation. Sources34/ledgers/delta/figure inspectés et refus retenus,sans CPU/global. Prochaine action :quantifier les trois certificats payés du groupe choisi et sa marge conjointe au-delà de leur borne commune ;distinguer manque de certificat,sélection peu informative et perte de composition extérieure avant tout nouveau choix. Aucun solve gratuit,Node agrandi,crédit ou quota augmenté. Limites :970613 contrôles sur l’aller24 borné laisse peu de marge,coût/PMR parfois augmentés ;borne du catalogue fini préparé,pas toutes routes/durée continue/progrès universel. Ground/capacités mixtes hors corpus,mémoire transversale,GPU,architecture globale et autres chantiers restent ouverts. Aucun ticket clos ni qualification globale.  [Composition extérieure, cinq catégories](../test/benchmarks/reports/cbs-relative-outside-groups-20261008/README.md), [Projection relative, cinq catégories](../test/benchmarks/reports/cbs-relative-projected-group-20261008/README.md), [Oracle injecté, quatre catégories](../test/benchmarks/reports/cbs-projected-oracle-injection-20261008/README.md), [Groupe physique, cinq catégories et refus](../test/benchmarks/reports/cbs-current-physical-group-20261008/README.md), [Sélection à la racine refusée, quatre catégories](../test/benchmarks/reports/cbs-root-group-selection-refused-20261008/README.md), [Projection privée, cinq catégories](../test/benchmarks/reports/cbs-projected-group-contract-20261008/README.md), [Publications payées, quatre catégories](../test/benchmarks/reports/cbs-paid-publications-20261008/README.md), [NoPath retenus, quatre catégories](../test/benchmarks/reports/cbs-no-path-metadata-20261008/README.md), [Matrices payées, cinq catégories](../test/benchmarks/reports/cbs-paid-weight-graphs-20261008/README.md), [Couverture du raffinement, quatre catégories](../test/benchmarks/reports/cbs-refinement-timing-refused-20261008/README.md), [Préparation différée refusée, quatre catégories](../test/benchmarks/reports/cbs-deferred-preparation-refused-20261008/README.md), [Réutilisation refusée, quatre catégories](../test/benchmarks/reports/cbs-preparation-reuse-refused-20261007/README.md), [Partitions préparées refusées, quatre catégories](../test/benchmarks/reports/cbs-prepared-floor-refused-20261007/README.md), [Plateaux exacts, quatre catégories](../test/benchmarks/reports/cbs-exact-floor-plateaus-20261007/README.md), [Rang exact refusé, quatre catégories](../test/benchmarks/reports/cbs-exact-arrival-refused-20261007/README.md), [Trois gardes Studio, quatre catégories](../test/benchmarks/reports/cbs-arrival-regressions-20261007/README.md), [Conflits par arrivée, cinq catégories](../test/benchmarks/reports/cbs-arrival-conflicts-20261007/README.md), [Bornes affaiblies refusées, quatre catégories](../test/benchmarks/reports/cbs-bound-effort-refused-20261007/README.md), [Priorités ordinales refusées, cinq catégories](../test/benchmarks/reports/cbs-progress-preferences-20261007/README.md), [Travail par phase, cinq catégories](../test/benchmarks/reports/cbs-work-scopes-20261007/README.md), [Transitions privées, cinq catégories](../test/benchmarks/reports/cbs-search-transitions-20261007/README.md), [Guidages privés refusés, cinq catégories](../test/benchmarks/reports/cbs-paid-guidance-20261007/README.md), [Observations courantes payées, cinq catégories](../test/benchmarks/reports/cbs-paid-current-observation-20261007/README.md), [CBS borné public, cinq catégories](../test/benchmarks/reports/cbs-bounded-public-20261007/README.md), [Composition du moteur et admission, cinq catégories](../test/benchmarks/reports/cbs-search-composition-20261007/README.md), [Guidage privé, huit grands cas et quatre cartes](../test/benchmarks/reports/cbs-focal-ordinal-20261007/README.md), [File exacte possédée, cinq catégories](../test/benchmarks/reports/cbs-open-contract-20261007/README.md), [Focal privé, cinq catégories et refus exacts](../test/benchmarks/reports/cbs-focal-probes-20261007/README.md), [Clés relatives compactes, cinq catégories](../test/benchmarks/reports/cbs-relative-key-layout-20261006/README.md), [Sélection relative, cinq catégories](../test/benchmarks/reports/cbs-relative-slot-contract-20261006/README.md), [Cache canonique refusé et intervalles, cinq catégories](../test/benchmarks/reports/cbs-canonical-reuse-20261006/README.md), [Filtre refusé et diagnostic courant, cinq catégories](../test/benchmarks/reports/cbs-cover-diagnosis-20261006/README.md), [Historique PMR16 refusé, cinq catégories](../test/benchmarks/reports/cbs-inherited-history-refused-20261006/README.md), [Noyau partagé CBS, cinq catégories](../test/benchmarks/reports/cbs-shared-graph-kernel-20261006/README.md), [Publication et inclusion, quatre catégories](../test/benchmarks/reports/cbs-minimum-publication-20261006/README.md), [Pli payé observé, quatre catégories](../test/benchmarks/reports/cbs-paid-fold-observation-20261006/README.md), [Composition du minimum, cinq catégories](../test/benchmarks/reports/cbs-minimum-composition-20261006/README.md), [Résultat payé typé, cinq catégories](../test/benchmarks/reports/cbs-paid-estimate-contract-20261006/README.md), [Forêts payées, refus et cinq catégories](../test/benchmarks/reports/cbs-forest-opportunity-refused-20261006/README.md), [Opportunité cyclique, cinq catégories](../test/benchmarks/reports/cbs-triangle-free-cycle-20261006/README.md), [Éligibilité retenue, quatre catégories](../test/benchmarks/reports/cbs-retained-eligibility-20261006/README.md), [Graphes retenus certifiés, quatre catégories](../test/benchmarks/reports/cbs-retained-graph-certificate-20261006/README.md), [Raffinement retenu CBS, cinq catégories](../test/benchmarks/reports/cbs-retained-assignment-20261006/README.md), [Plancher entier partagé, quatre catégories](../test/benchmarks/reports/integral-cycle-floor-20261006/README.md), [Matcher partagé, cinq catégories](../test/benchmarks/reports/shared-assignment-20261006/README.md), [Raffinement refusé, quatre catégories](../test/benchmarks/reports/cbs-refinement-refusals-20261006/README.md), [Sélection du travail et bornes natives, cinq catégories](../test/benchmarks/reports/cbs-pair-work-20261006/README.md), [Perte gloutonne et diagnostic, quatre catégories](../test/benchmarks/reports/cbs-greedy-group-loss-20261006/README.md), [Provenance positive et refus, cinq catégories](../test/benchmarks/reports/cbs-positive-observation-20261006/README.md), [Présence du cache refusée, quatre catégories](../test/benchmarks/reports/cbs-cached-identity-refused-20261006/README.md), [Graphe partagé et rétention, cinq catégories](../test/benchmarks/reports/cbs-cycle-retention-20261006/README.md), [Présence du cache et diagnostic, quatre catégories](../test/benchmarks/reports/cbs-retained-identity-20261006/README.md), [Contrat d’étendue, quatre catégories](../test/benchmarks/reports/cbs-history-extent-contract-20261006/README.md), [Historique admis et groupes bornés, cinq catégories](../test/benchmarks/reports/cbs-admitted-clique-20261006/README.md), [Groupe après rétention, refus conservé](../test/benchmarks/reports/cbs-word-history-retention-rejected-20261006/README.md), [Rétention des clés, cinq catégories](../test/benchmarks/reports/cbs-node-retention-20261006/README.md), [Ordre portable et Studio, cinq catégories](../test/benchmarks/reports/cbs-integral-order-20261006/README.md), [Historique et refus, quatre catégories](../test/benchmarks/reports/cbs-word-history-rejected-20261005/README.md), [Métadonnées, cinq catégories](../test/benchmarks/reports/cbs-pair-metadata-20261005/README.md), [Priming, quatre catégories](../test/benchmarks/reports/cbs-mask-fixture-srp-20261005/README.md), [Slots, quatre catégories](../test/benchmarks/reports/cbs-slot-fixture-srp-20261005/README.md), [Cache compact, cinq catégories](../test/benchmarks/reports/cbs-cache-keys-20261005/README.md), [Groupes entiers, refus conservés](../test/benchmarks/reports/cbs-integral-groups-rejected-20261005/README.md), [Objectif certifié, cinq catégories](../test/benchmarks/reports/cbs-certified-objective-20261005/README.md), [Toutes routes, cinq catégories](../test/benchmarks/reports/cbs-route-envelope-20261005/README.md), [Routes fixes, cinq catégories](../test/benchmarks/reports/cbs-fixed-route-envelope-20261005/README.md), [Certificat radial, cinq catégories](../test/benchmarks/reports/cbs-radial-escape-envelope-20261005/README.md), [défaut numérique retenu](../test/benchmarks/reports/cbs-canonical-objective-probes-20261005/README.md). |
| A11 / PLAN-001 | `navigation_cbs_reservations.cpp`, `ReservationCbsScheduler::preview` | Préparation initiale mêlant admission, géométrie, recherche, mémoire et sortie. | Phases isolées sous contrats : départs, travail, objectif, nœuds, paires et occupation ; kernels partagés. Composition mémoire RAII stable et pic PMR dans le framework, ordre de destruction/contrôle final conservé. Orchestration choisit les services ; consommateurs partagés, sans copie de recherche ni service locator. | **Intégré dans ce périmètre**, ARCH-001/PLAN-001 restent ouverts. Préparation 125 → 11, composition 3, moteur 22. Cinq catégories : framework 1/1, CBS 10/17, coordination 35 et Java, quatre catalogues archivés exactement conservés, 41 métriques et garde contrôlé conformes. Revue des consommateurs et ownership étendue ; aucune conformité globale. [Preuves](../test/benchmarks/reports/cbs-memory-composition-20261003/README.md). |
| A12 / EDIT-001 | `jobs/scene_preparation.cpp`, `IScenePreparer` / `PreparedScene` | Le préparateur confond refus d’acteur du rapport et erreur globale ; une capture d’import valide quitte avec le message informatif « Navigation reconstruite ». | Erreur globale distincte du rapport courant, prévision seulement sur succès, continuation entièrement admise ; I/O, tâche, stratégie et publication dans leurs propriétaires, sans branche de domaine ou de fixture. | Régression finale rouge avec le préparateur précédent, verte après ; huit admissions build/import Ground/Volume et ordre inverse, reprises historiques, Windows6/Linux7 et launcher3/3, deux captures inspectées ; préparation13/fixture17/main14, deux unités strictes. Ancienne fixture de continuation32 encore à séparer sous ARCH-001/EDIT-001, aucun audit SRP global. [Contrat et preuves](../test/benchmarks/reports/studio-actor-import-20261005/README.md). |
| A13 / PLAN-001 | `navigation_formation.cpp`, `Placement` | Kernel Hungarian lié au domaine physique ; validation35 préexistante mêle plusieurs admissions. | Kernel rectangulaire au framework sous contrats/politique et allocator, composition injectée ; coût/géométrie/publication chez le propriétaire. | Extraction qualifiée dans cinq catégories, assign7/kernel≤9/fixtures≤15. Réviser validation35 et admission géométrique après le chantier CBS ; ARCH-001 reste ouvert, aucun préalable ajouté à PLAN-001. [Preuves](../test/benchmarks/reports/shared-assignment-20261006/README.md) |

## Réentrance des extensions hôtes — priorité haute

- **Modèles (corrigé, contrats communs validés)** :
  `navigation_motion_model_registry.cpp::unregisterModel/clear` libéraient la dernière
  référence sous `shared_mutex`. Le deleter hôte pouvait réentrer et bloquer.
  Les nœuds/cartes sont désormais retirés sous verrou, puis détruits après déverrouillage.
  `registerModel` conserve un propriétaire hors verrou même si l'insertion/allocation échoue.
  Preuve `build/plan-team/architecture-review/registry-proof/results.json` : anciens
  unregister/clear bloquent chacun cinq secondes ; les trois cas corrigés passent.
  Le doublon est une caractérisation positive sur cette STL, pas un échec ancien inventé.
- **Actions (corrigé, neuf contrats communs validés)** :
  `navigation_action_system.cpp` retirait factories/handlers sous mutex et copiait le
  callable de factory sous mutex dans `begin`. Les nœuds sont préparés hors verrou,
  transférés sans copie/allocation, puis retirés avant destruction hors verrou.
  La capacité réservée épingle la registration pendant la copie de factory déverrouillée.
  Preuve `build/plan-team/architecture-review/action-registry-proof/results.json` : six
  blocages anciens bornés à deux secondes ; neuf cas corrigés passent, avec lecture
  et écriture réentrantes. Les trois doublons restent caractérisés sur cette STL.
- **SlotRegistry (corrigé par le coordinateur, commit c54a1475)** : `eraseLocked`, `replace`,
  `clear` et destruction de `InsertionBatch::pending_` libéraient des propriétaires sous
  les verrous de lecture/écriture. Affecte providers, filtres/coûts/heuristiques et
  planners. Préserver générations et nettoyage sans allocation exige un scratch de
  retrait admis lors de l'insertion, pas un tableau temporaire alloué au moment du clear.
  Le batch actif garde un contrat de réentrance **en lecture seulement**, y compris
  pour les temporaires refusés ; mutable reentrance n'est garantie qu'après sa fin.
  Une transaction optimiste serait nécessaire pour une garantie plus forte.

- **VolumeRegistry (corrigé, cinq contrats communs validés)** : `unregisterVolumes`,
  `clear` et `publishWorld` libéraient l'ancien snapshot avant le writer lock.
  Le dernier propriétaire d'un Volume pouvait appeler un deleter hôte sous verrou.
  Le snapshot retiré survit maintenant au verrou ; publication et générations inchangées.
  [Preuve avant/après](../test/benchmarks/reports/volume-registry-reentrance-20260929/README.md) :
  quatre blocages anciens, cinq cas corrigés passent, y compris refus atomique et
  propriétaire externe retardant la libération.

La destruction du registre lui-même clôt sa durée de vie : les callbacks ne peuvent
pas réentrer un objet en cours de destruction. Cette limite ne justifie aucun verrou
pendant les opérations publiques ordinaires. Les événements de registre passent par
`registry_event_emitter` après les mutations ; leurs callbacks restent hors verrous.

## Retrait des travaux du runtime — priorité haute

- **QueryScheduler (corrigé, commit 113d1d40)** : le drainage ne retenait que les
  contrôles de requête ; les snapshots hôtes étaient détruits sous le mutex du scheduler.
  Le retrait transfère désormais les travaux entiers, publie tous les états terminaux,
  puis libère les captures hors verrou, avant la jointure des workers. La préparation
  d'une soumission conserve aussi son propriétaire hors verrou en cas d'échec mémoire.
  Quatre régressions ciblent arrêt réentrant, allocation indisponible, admission et
  capacité ; les six contrats communs passent.
  [Preuves](../test/benchmarks/reports/query-scheduler-reentrance-20260929/README.md).
- **EngineScheduler (corrigé, douze contrats communs validés)** : annulation sélective
  et destruction d'une soumission refusée libéraient également les captures sous verrou.
  La file commune transfère les propriétaires sélectionnés dans un buffer admis avant
  publication de chaque travail. Annuler ne nécessite aucune allocation ; les états et
  compteurs sont visibles avant les deleters, qui peuvent soumettre et annuler à nouveau.
  Les cinq cas anciens bloquent chacun trois secondes, les cinq cas corrigés passent.
  Le checkpoint cohérent `build/plan-team/scheduler-integrated/20260929-103906-6cc3aa3e`
  valide aussi les anciens contrats de mémoire et les consommateurs Engine : 12/12.
  [Preuves](../test/benchmarks/reports/engine-scheduler-reentrance-20260929/README.md).
- **Copies des callables Engine (corrigé, commit f44c5797)** : un déplacement noexcept
  de `std::function` peut copier son petit callable sur cette STL. Une copie hôte
  réentrante bloquait donc encore l'insertion malgré le retrait corrigé ci-dessus.
  Les callables ont maintenant un propriétaire stable, alloué sur le ledger existant
  avant verrouillage ; la file ne déplace que ces propriétaires. Trois blocages anciens
  reproduits ; huit cas de réentrance et les contrats historiques mémoire/régions
  passent ensemble (10/10). Une allocation admise par callable est ajoutée ; aucun gain
  de performance globale n'est revendiqué.
  [Preuves](../test/benchmarks/reports/engine-callable-ownership-20260929/README.md).
- **Nettoyage Java (corrigé, contractTest validé)** : `NativeResource.close()` exécutait
  ses hooks extensibles sous le moniteur Java. Un hook attendant son callback worker
  empêchait ce callback de constater le handle fermé. Publication de fermeture et
  refus des emprunts actifs restent synchronisés ; destruction et nettoyage s'exécutent
  désormais hors moniteur. La preuve ne prétend pas rendre les opérations ordinaires
  concurrentes avec `close()` ; elle couvre le cycle de nettoyage et son idempotence.
  [Preuves](../test/benchmarks/reports/java-resource-lifecycle-20260929/README.md).

Le contrat partagé appartient à `framework/scheduling/PriorityWorkQueue` : `push` emprunte
le travail jusqu'à admission, `takeAll` transfère toute la file sans allocation et
`extractIf` conserve l'ordre des survivants, sans mutation si le stockage de retrait
est insuffisant. L'ancien `eraseIf` a été retiré après migration de ses deux usages.
L'état métier, la publication des résultats et les politiques d'annulation restent
dans leurs schedulers respectifs ; aucune file universelle avec callbacks cachés.

## Plugins et rétention des résultats

- **Chargement de plugins (corrigé, commit f2211dfc)** :
  `navigation_plugin_host.cpp` publiait une extension avant d'admettre son suivi,
  puis copiait les métadonnées sans garde de rollback. Les injections révèlent
  17 cas orphelins sur la fixture complète et sept sur la fixture legacy.
  Une pénurie persistante après publication du fournisseur laisse aussi cinq
  registres occupés dans l'ancien code. Admission préalable, nœud préparé et
  rollback RAII corrigent ces cas ; l'affectation par déplacement retire désormais
  l'ancien host. Quatre preuves avant/après, ancien contrat et deux unités tidy
  passent isolément ; checkpoint commun des quatre régressions et de plugin-host validé. [Preuves](../test/benchmarks/reports/plugin-lifecycle-20260929/README.md).
  **Limite ARCH-001 ouverte** : le chargement n'isole pas les registres entre eux.
  Ne pas activer les actions avant succès ni remplacer/détruire le host avec des
  actions encore actives. Une publication atomique multi-registres serait un autre
  contrat, pas une propriété acquise par le rollback.
- **Rétention du fournisseur managé (correctif intégré, 12 contrats communs validés)** :
  `ManagedNavigationProvider::clearCache` et `evictOldest` détruisaient les snapshots
  de `Path.topology` sous `NavigationRetentionState::mutex`. Le deleter hôte pouvait
  appeler `cacheStats()` et se bloquer sur ce même verrou. Onze reproductions anciennes
  expirent à trois secondes. Le retrait transfère désormais les nœuds sans allocation,
  publie les compteurs sous verrou, puis libère les propriétaires hors verrou.
  Les leases sont réellement libérées avant réadmission ; epochs, doublons et limites
  sont revérifiés après les callbacks. L'éviction est bornée même si un callback
  repeuple le cache. La destruction refuse toute nouvelle publication dans le cache
  en cours de retrait. Contrat historique et onze régressions : checkpoint commun
  `build/plan-team/managed-retirement/20260929-113647-0c937897`, 12/12.
  [Preuves](../test/benchmarks/reports/managed-cache-retirement-20260929/README.md).
  Une sonde supplémentaire confirme que la récupération globale peut détruire le
  fournisseur évincé : le helper ne touche plus `this` après le retrait, et le verrou
  est prêté par l'état de rétention encore vivant. Détruire le propriétaire d'une
  requête active ou l'état de rétention appelé reste hors contrat.

## Observation des formations et copies hôtes

`NavigationEngine::observationsFor` refusait les prédicteurs d'action trop tard :
leur copie sous `operationMutex` pouvait réentrer un accès Engine et bloquer avant
le refus du Service. Les capacités non supportées sont maintenant refusées avant
copie. Deux blocages anciens bornés, deux régressions permanentes, tidy des deux
unités et checkpoint commun 9/9 valident ce périmètre ; aucune réentrance générale
Engine n'est revendiquée. [Preuves](../test/benchmarks/reports/formation-observation-copy-20260929/README.md).

## Lots actifs revus avant intégration

- **CBS** : revue du découpage proposé `IReservationCbsDomain` et contexte de recherche.
  Domaine général et domaine de différences temporelles séparés ; frontière, coûts,
  budgets, oracle continu et publication communs. Les matrices/bandes appartiennent
  au domaine optimisé, pas au contexte commun. Repli vers le domaine général conserve
  les charges déjà consommées. Pas de nouveau mode public pour une optimisation
  dont l'équivalence est prouvée. Extraction finale relue : concept typé `ReservationCbsDomain`, états propres aux domaines et boucle best-first commune. Assertions sur les deux enfants et préconditions des horaires conservées ; preuves retenues dans `test/benchmarks/reports/physical-cbs-relative-domains-20260929`.
- **Formations** : contrat statique `Executor` et table `moving_execution_modes`,
  implémentations `moving_stopped` / `moving_continuous` distinctes. `Work::leg` est
  réellement partagé par les deux ; `progress` / `append` portent prévision et
  certification communes. Compléter la documentation de durée de vie, réentrance,
  annulation et publication du contrat, sans fabriquer une interface par helper.
- **Physique/actions** : garde cinématique et quantification du stockage séparées.
  Le helper numérique `visitMetricFloatLattice` proposé réutilise le prédicat strict,
  dans le package contraintes ; il ne relâche pas l'enveloppe. Garde des entrées et
  borne d'itérations demandées avant intégration. Les transitions d'action ne sont
  pas artificiellement transformées en stratégies.
- **Intentions physiques d'avoidance** : port optionnel séparé de l'observation
  physique, cache natif par plan/état/profil/stamp/révision et quotas de prévision
  distincts de ceux du solveur réactif. Les refus conservés pour cadencer les retries
  ne servent jamais de certificat de collision. Publication refactorisée après revue :
  préparation/certification, contrôle d'annulation et terrain frais, puis commit sans
  allocation ni callback. La régression annule depuis le certificat final et vérifie
  zéro publication. La parité C/Java et les consommateurs exigent leurs validations distinctes.
  Un second P1 de publication sur exception a été détecté : le candidat forecast
  remplaçait le réactif avant fin de certification, alors que le droit de fallback
  restait actif. Ce droit est invalidé avant remplacement ; six variantes
  nouveau/retenu × exceptions vérifient absence de publication et état inchangé
  ([avant/après](../test/benchmarks/reports/intent-publication-exception-20260929/README.md)).
  Pour le prototype asynchrone non intégré, capacité d'affinité au niveau du
  contrat terrain, snapshots propriétaires et distinction atomique commencé/terminé
  sont requis ; l'admission reste sur le propriétaire avec certificat collectif frais.
- **CPU/GPU** : A1 corrige réellement contrat, responsabilité et consommation.
  Les implémentations restent natives. Détection de capacité utilise la même
  registration que construction, sans fallback CPU implicite.

## Carte de couverture et prochaines inspections

| Couche | Contrats observés / propriétaire | Revue actuelle | Prochaine preuve requise |
| --- | --- | --- | --- |
| Fondation | `navigation/foundation`, budgets retenus, `StaticAlgorithmTable`, types/précision | Primitives utilisées par les corrections ; pas de service locator ajouté | Audit complet ownership/allocation et variantes de validation |
| Runtime | `engine/scheduling`, `engine/events`, contrôle d'exécution partagé | Retrait/admission et callbacks de QueryScheduler/EngineScheduler corrigés ; contrats de mémoire et réentrance validés | Échéances et couverture concurrente restent à étendre ; inventaire global incomplet |
| Monde / fournisseurs | `world/*`, Ground/Surface/Volume, providers | Graphe de modules et interdiction Ground→multi_domain examinés | Audit des contrats de projection/support/identités et duplication de certification |
| Planning | incremental/compute, CBS/coordon­nation | A1 ; domaines CBS revus sur proposition et oracles | Extraction CBS finale relue ; autres familles de recherche/lissage à inventorier |
| Mouvement | formations, avoidance, contraintes, modèles/actions | A3/A4 ; revue statique des familles actives | Ports physiques communs et contrôle des callbacks ; conservation des limites physiques |
| Engine | session/routing/transactions | Réutilisation des forecasts/publications existants observée | Inventaire des responsabilités de `NavigationService` et de son état ; ordre des verrous |
| C ABI | transports, dispatch, préfixes et layouts | Parité ABI117 existante ; A4 consommateurs | Revue systématique conversions/admission/ownership, sans migration aveugle de structs imbriqués |
| Java | FFM, configs, propriétaires natifs | Aucun algorithme CBS/GPU ajouté en Java | Ports substituables, durée de vie callbacks, contrats de fermeture et exceptions |
| Studio | GUI/headless, génération, runner, rapports | A5/A6 ; phases Runner et préparation des commandes extraites avec caractérisation | Persistance, jobs, construction, rendu et admission séparés/testés ; composition de reconstruction validée ; autres responsabilités de session à revoir |
| Tests/outils | development, régression, architecture | A2 et runners existants réutilisés | Mesures AST, garde imports Java et audit anti-duplication sémantique |

## Fondations internes à consolider

| Fondation | Propriétaire / contrat | Consommateurs concrets | Dépendances permises / tests |
| --- | --- | --- | --- |
| Catalogue statique | `framework/dispatch/StaticAlgorithmTable` | Formations, avoidance, batch backend, stratégies Studio | Types C++ ; clés invalides/dupliquées refusées en évaluation constante, parité publique séparée |
| Contrôle coopératif | `framework/execution/cooperative_control.h` | QueryControl et adaptateur d’interruption de planning | Aucun observateur métier ; ownership conservé, polling emprunté sans allocation, priorité de l’annulation testée |
| Admission batch | `planning/incremental/compute/IBatchBackend` et façade `BatchField` | Incremental batch CPU/Vulkan | Fondation et contrat de planning ; mêmes cas exacts/coûts/quotas/refus sur chaque backend |
| Résolution des includes | CMake `include_resolution` + propriétaire existant | Toutes frontières et headers publics | Filesystem/configuration CMake ; fixtures positives/négatives autonomes |
| Capacité physique locale | `IPhysicalAvoidance`, aucune logique de résolution dans le port | Runner, transport C, extensions hôtes | Contrats de mouvement/état ; absence explicite et substitution réelle |
| Retrait des travaux | `framework/scheduling/PriorityWorkQueue`, transfert des propriétaires admis | QueryScheduler et EngineScheduler | Runtime/mémoire uniquement ; ordre priorité/FIFO, refus de capacité atomique, annulation sans allocation et deleters réentrants |

Les frameworks de contrôle d'exécution, mémoire, validation et publication ont déjà
plusieurs consommateurs. Leur inventaire détaillé précède toute centralisation :
les réservations demeurent un service de domaine, pas un champ supplémentaire d'un
runtime universel. Aucun élément de cette revue ne clôture ARCH-001 ou PLAN-001.

## Mesures initiales de complexité

Inventaire ciblé avec clang-tidy 22, check AST
`readability-function-cognitive-complexity`, seuil de rapport zéro, dix unités
compilables et configuration native-dev. Ce seuil sert à inventorier ; aucun
nouveau seuil de lint n'a été accepté automatiquement. Sources, version, hashes
et logs : `build/plan-team/architecture-review/complexity/`.

| Fonction | Score cognitif | Conséquence de revue |
| --- | ---: | --- |
| `Runner::stepFrame` | 196→27 | Phases privées extraites ; certification 30, publication 41 ; [preuve](../test/benchmarks/reports/runner-phases-20260929/README.md) |
| `Runner::prepareActorCommands` | 100→27 | Sélection native 6, action 14, acceptation 32 ; 107 rapports exacts hors chronométrage et checkpoint commun 9/9 ; [preuve](../test/benchmarks/reports/runner-command-responsibilities-20260929/README.md) |
| `NavigationService::updateImpl` | 113 → 13 | Étapes action/suivi/départ, contexte de frame commun ; [preuves](../test/benchmarks/reports/session-movement-phases-20260930/README.md) |
| CBS `preview` avant extraction des domaines | 105 | Extraction des domaines relue ; mesure finale à actualiser |
| `Runner::reset` / `rebuildPrepared` | 51 → 9 / 32 → 5 | Admission et composition séparées ; 144 rapports équivalents et 21 contrats Studio ; [preuves](../test/benchmarks/reports/studio-reconstruction-20260930/README.md) |
| `MovementController::followIntent` / `followTrajectory` | 30 / 29 | Revoir invariants du kernel avant découpage ; ne pas dupliquer les gardes |
| `BatchField::solve` après extraction CPU | 7 | Admission/orchestration distinctes de la relaxation |

Des seuils de 15 pour l'orchestration et 25 pour les kernels cohérents sont des
candidats à discuter, pas une politique validée. Les dépassements actuels restent
visibles ; les scores seuls ne démontrent ni défaut ni conformité de responsabilité.
