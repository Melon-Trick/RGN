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
| A10 / PLAN-001 | `reservation_cbs_search.h`, `ReservationCbsRelativeDomain`, `ReservationCbsScheduler::preview` | Choix du conflit, bornes et normalisation des routes ne doivent pas grossir le moteur ni muter ses clés retenues. | Contrats statiques de sélection, domaine/préparation, support complet et normalisation ; implémentations dans leurs unités propriétaires, minimum unaire partagé et composition explicite. Le domaine réduit uniquement avant admission, sur preuves complètes noPath scalaires, puis recalcule le matching ; inconnus conservés. Géométrie, budgets, objectifs, plancher hérité et publication partagés. Slots PMR sous contrat56/64 octets, présence et bits indépendants, ownership stable ; chaque lecture demeure chargée. | Objectif canonique corrigé dans la composition CBS : admission temporelle sous contrat, preuve dyadique complète et famille exacte/conservatrice séparées, parcours unique et slots64 conservés. Six régressions rouge/verte, deux substitutions chacune6 720 cas/31 248 feuilles, 12 240 admissions rationnelles et helper847/3 388. 405 domaines temporels/11 664 préfixes, arrivée physique vérifiée, chacun1 722 préfixes matching/48 transitions/48 seuils PMR/576 refus numériques ; 1 728 traces historiques exactes. Clang22/Linux et GCC13/Windows, CBS11/Recast18/coordination35 et Java/publication passent ; strict3, admission17/preuve7/plancher3/somme6/dispatch1, fixtures nouvelles≤17 après verify27→15. Dix Studio exacts, deux12 arrivées et huit24 refusés au quota ; 19 benchmarks identiques, navigation-engine et catalogues passent les comparatifs contrôlés sans gain CPU revendiqué. Les enveloppes toutes routes restent qualifiées hors moteur : la preuve exacte + encadrement corrige le coût global sans repayer leur couverture. Streaming échec/inconclusif, autres domaines/plateformes et SRP globale restent ouverts ; aucune qualification globale. Cache CBS courant : représentation relative sans perte56→32 octets,4096 slots inchangés sur les cinq replays ; cache premier contact2048 distinct, historique147 et objectif dyadique conservés. Contrat de représentation explicite, Full/Packed dans leurs fichiers et composition centrale par capacités, hash complet et fallback facturé ; aucune identité opaque hôte tronquée. Sélection directe possédée const, stockage/enrichissement/kernel partagés, propriétaire PMR non copiable/mobile ; aucun mode public ni ABI changé. Cinq catégories :3125 frontières,25 pools,16 dispatchs et départs extrêmes ;165120 requêtes et324 mondes/125712 requêtes physiques par représentation avec stratégies directe/possédée, transformations/échelles/quanta/ordres et refus hit. Clang/GCC Linux-Windows/ASan/UBSan, NDEBUG actif ; deux unités réelles strictes, nouvelles fonctions≤15/seuil17. Fonctions historiques constrainedPairBounds22 et retainedCapacityOwnership23 restent sous ARCH-001. CBS11/Recast18/coordination35/Gradle check-nativeTest-publication passent sur sources intégrées ;21 anciens consommateurs et cinq Studio par identité SHA bibliothèque/headless. Seul champ modifié dans les cinq replays : pic PMR−98304 octets ; comparateur exact initial rouge conservé, autres champs non temporels égaux, deux12 arrivées et trois24 au quota. Studio Windows réel, CTest domaine et launcher3 passent, deux captures inspectées.19/20 benchmarks byte identiques ; moteur absolu et huit rondes contrôlées, huit catalogues2/16/64/128 aller/retour avec41 métriques et timings natif/processus passent, seuils inchangés. Deux slots compact privé refusé contre cette nouvelle référence :24 pics PMR+37008/+17704/+35504, états+45/+21/+54 au million ;12 travail−2726/−71. Harness privé initial de substitution supersédé conservé puis corrigé :247680 requêtes/Direct-OwnedOffset-TwoChoice, collision3→2 et refus ; Linux Clang/GCC/ASan passent, Windows/strict/timing privés non qualifiés. Essais canoniques/intervalles toujours privés refusés ; seulement deux partitions couvertes sous historique optimiste, aucune garantie externe transférée. Focal privé mesuré le7 octobre :contrats Open/priorités et kernel/admission/rétention partagés ;256 traces/12288 pops,384 recherches/49152 combinaisons et56745 estimations héritées, refus numériques/PMR/ownership. 4096 plafonds rationnels, rouge1626 corrigé, Clang/GCC Linux-Windows/ASan pour coût1,25 ; strict contrôleur≤11/fixture≤7, seuil17 et recherche historique22 conservés. Coût1,25 :4/5 arrivées,24 aller920890 et transformé853290 contrôles/sécurité, retour24 au quota ;12 retour+109714 contrôles/+7072 PMR. Écart1,25 améliore les12 mais les trois24 restent au quota ;1,5 égale1,25 dans tous les champs non temporels de ces cinq scènes. Anciens consommateurs bornés18/21 :trois minimums exacts refusés, aucune substitution activée ;facteur1 reprend21/21 et les contrats exacts. Premier replay supersédé pour reconstruction chevauchée conservé ;mesures retenues sur binaires figés avec snapshots/SHA. Archive focal333 entrées/11604330 octets CRC/SHA Linux-Windows ; aucun CPU contrôlé, solver externe, mode public ou parité C/Java focal qualifiés ;main natif inchangé, les huit refus24 exacts restent ouverts. Open exact intégré le7 octobre :contrats Queue/Order/Factory séparés, heap PMR possédé non copiable/mobile, CbsFrontier conserve admission/quota/rebind/rétention ;CBS physique et MAPF consomment le même port, aucune variante focale ni ABI activée. Cinq catégories :48 traces/33952 opérations, ties/pointeurs/allocations/pics identiques au heap original ;état de factory move-only détruit avant utilisation, refus/canonical quota/clear/reprise et ownership ;Clang/GCC Linux-Windows/ASan/UBSan NDEBUG et anciens56/60 cas/128 recherches/16384 combinaisons/six bornes. Fixture stricte≤8 et nouveaux headers intégrés≤17 ;trois diagnostics initiaux conservés puis corrigés. Revue ciblée de deux unités intégrées, portée headers privée explicite ;inventaire élargi propriétaires inchangés searchReservationCbs22, MAPF path29/conflicts21/run67 reste ARCH-001/PLAN-001. Sources intégrées CBS11/Recast18/coordination35/Gradle check-nativeTest-publication et Studio Windows/CTest domaine/launcher3 passent, deux captures inspectées.23 anciens consommateurs C++/C CBS-Recast-MAPF et cinq Studio transférés par identité SHA bibliothèque/headless ;tous champs non temporels exacts, deux12 arrivées et trois24 au quota. 19/20 benchmarks byte identiques ;moteur absolu/huit rondes et huit catalogues2/16/64/128 aller-retour/41 métriques natif-processus passent sous contrôles stables/seuils inchangés ;moteur33.975→35.151ms, processus524.117→521.666ms, natif425.260→426.246ms, aucun gain CPU annoncé. Archive Open311 entrées/4526740 octets CRC/SHA Linux-Windows ;1486/1488 entrées natives source-like de référence inchangées, pas de qualification globale. Études ordinales privées et matrice complète le7 octobre :noyau focal sous Open possédé courant, borne/plancher/préférences séparés dans leurs fichiers ;512 traces/24576 pops coût/ties,768/36864 serial principal,16 ties forcés,4096 plafonds rationnels par compilation,384 recherches/49152 combinaisons et refus/ownership. Clang/GCC Linux-Windows/ASan/UBSan NDEBUG, deux unités strictes par variante, max11/17/11 et seuil17 inchangé. Inversion des ties égale le coût précédent dans tous les champs non temporels des cinq scènes ;serial principal3/5, perd24 aller, retour24 quota, transformé833189/coût132,683340. Coût guidé sur huit24 historiques :5/8 arrivées privées, travail920890/544321/870307/853290 aller-simple/mixte/ordre/repère et556050 retour mixte ;trois retours standard/ordre/repère au million. Deux12 arrivent, soit7/10 contre2/10 exact ;objectifs modifiés, oracle corps balayés sûr et quotas inchangés. Cinq références exactes complémentaires fraîchement rejouées, cinq héritées par identité SHA Open ;sources et binaires figés/vérifiés. Anciens21 consommateurs par variante18/21, trois minimums exacts toujours refusés et retenus. Topologies Studio :12/12 exact et12/12 coût privé sur entrepôt/corniche/anneaux/puits, aller-retour, LPA*/D* Lite Ground et Volume ordinaire explicite ;consommateurs/configuration/finalité/sécurité vérifiés sans relaxer les graphes fins. Archive ordinal472 entrées/19219734 octets CRC/SHA Linux-Windows ; aucun CPU contrôlé, mode public ou parité focale C/Java/Studio ;production native a147327f inchangée, ses huit refus24 exacts restent ouverts. Recherche CBS bornée publique intégrée le7 octobre :familles exact/boundedArrival sous CbsSearchStrategy, implémentations séparées et table immuable centrale ;kernel/admission/partitions/budgets/certificats/rétention communs, recherche11. Factory et plafond possèdent le facteur ;PMR non copiable/mobile, plancher/préférence/plafond sous contrats distincts, helper numérique technique partagé. Schéma commun exact/facteur1, ABI1.122 append64 avec préfixes40/48 et groupe64 conservés, queues partielles/reserved refusés ;contrat prouvant les vieux defaults indépendamment de la valeur produit. Java constructeurs4/5 préservés, configuration/transport uniquement ;Studio catalogue de capacités, sélecteur/facteur/scènes/snapshots/rapports et anciens documents exact/un. Cinq catégories :384 traces/18432 pops,2304 graphes/294912 combinaisons,16414 plafonds rationnels et ancien56/60 ;Clang/GCC Linux-Windows/ASan/UBSan NDEBUG. Trois facteurs physiques1/1,25/2 sur trois largeurs256 catalogues, optimum indépendant et corps balayés. Revue stricte unités/headers modifiés≤17, C main24→15 ;MAPF29/21/67 et anciennes fixtures22/23 restent ouverts. CBS15/Recast18/coordination36/Gradle check-nativeTest-Javadoc-publication et outillage passent. 49 Studio :dix exacts/dix bornés1,25/cinq facteur1, puis12 cartes par mode sur quatre topologies/deux sens ;oracles physiques tous passants, cinq exacts/facteur1 égaux hors temps et dix bornés identiques au privé retenu. Deux12 arrivent et cinq des huit24 bornés arrivent ;trois retours refusés, tous huit24 exacts refusés. Les six essais retours aux facteurs1,5/2 restent refusés sans hausse de quotas. Windows desktop/domaine/Studio borné et launcher3, deux captures inspectées. 19/20 benchmarks byte identiques sur références complètes compatibles avec leur ABI ;moteur absolu/huit rondes contrôlées et huit catalogues2/16/64/128 aller-retour/41 métriques et timings passent sous gardes originaux ;aucun gain CPU du focal qualifié. Admission bornée vérifiant IEEE binary64/arrondi au plus proche/subnormales graduelles via le service mathématique partagé ;trois autres modes d'arrondi refusés sans mutation de l'appelant sur quatre builds. Le changement final de binaire est requalifié par49 replays et six variantes de retours fraîchement exécutés, garde source stable passant ;scopes/Java/publication, Studio Windows, strict2 et benchmarks/catalogues contrôlés rejoués. Anciens refus de garde source et du gardien de test non déplaçable conservés. Contrats publics Doxygen et stratégie enregistrée ;garde global rouge sur12 en-têtes déjà non documentés dans HEAD, suivi LINT-002. Archive publique1004 entrées/24312814 octets CRC/SHA Linux-Windows ;1481/1496 entrées natives de référence inchangées. Aucun ticket clos ni qualification globale. Guidages privés de conflits refusés le7 octobre :préférences basse/haute/milieu sous contrat de score et ordre immuable, complétion séparée facturant les lectures manquantes au port original ;moteur/domaines/planchers/budgets/publication partagés. Par préférence/build :129 dimensions,46656 triples/politique,768 graphes appariés/1536 recherches/393216 combinaisons, Clang/GCC Linux-Windows/ASan/UBSan/NDEBUG ;six frontières quota/interruption/normalisation/unsupported/port nul pour la complétion. Quatre unités réelles strictes, maximum12/seuil17.20 replays physiques facteur1,25 :deux12 arrivées par préférence, trois24 retour/ordre/repère toujours au quota ;six retours1,5/2 complets encore refusés, sécurité/caps/configuration consommée conservées. Complet :travail12 aller220537→150488 et retour273689→170438, aucun gain CPU ;bas observé+840 PMR ordre/repère, milieu+78048 standard. Métadonnées privées ajoutent8 octets/nœud y compris exact :Option88→96/relatif104→112, architecture de stockage impropre à intégrer telle quelle. Aucun guidage activé ;source64/bibliothèque/headless de production78fc4abe inchangés, preuves publiques conservées par SHA. Archive419 entrées/3664546 octets CRC/SHA Linux-Windows, image native inspectée. Transitions privées qualifiées sous port de valeurs copiées :quatre builds/NDEBUG,768 graphes appariés par build égaux en résultat/travail/admission/PMR, revue réelle13/seuil17 et cinq replays identiques hors temps au relevé complet. Retours24 :107/142/142 parents sélectionnés au million,132/164/164 enfants préparés ;conflits réduits30,3%/26,8%/26,8%, routes encore ouvertes. Buffer privé2752512 octets hors PMR, aucune activation ni CPU/mémoire totale qualifiés. Archive102 entrées CRC/SHA Linux-Windows, figure inspectée. Travail CBS livré qualifié sous ports readonly/copiés :préparations691603/645078/645469 unités, partitions162789/209309/208950 sur les trois retours au million. Absence/interruption et unités déjà admises conservées, union des scopes sans double compte ;aucune nouvelle lecture physique, taille de Node inchangée. Quatre builds/NDEBUG et768 graphes appariés par build égaux en résultat/travail/admission/PMR ;revue réelle13/seuil17, cinq replays exacts hors temps. Premier refus de cycle de vie des ports corrigé, bibliothèque/headless privés byte identiques et replays transférés par SHA ;buffer327680 octets hors PMR, aucune activation/qualification CPU. Archive160 entrées CRC/SHA et image inspectée. Priorités ordinales privées plancher/axes/choix qualifiées sous contrats, Node88/104 inchangés :quatre builds/NDEBUG,768 graphes appariés par priorité/build,384 paires exact/facteur1 identiques en résultat/travail/admission/PMR ;ordres stricts32768 triples par score, revue réelle11/seuil17. Quinze Studio facteur1,25 sûrs/caps conservés :deux12 arrivent par priorité, trois24 retours toujours au million avec PMR augmenté. Axes réduit travail12 à141909/169695 ;choix égale axes hors temps sur cinq scènes, sans équivalence générale ni gain CPU. Sources/binaires livrés inchangés, aucune priorité activée ;archive163 entrées CRC/SHA et figure inspectée. Bornes unaire/retenue privées refusées :deux12 arrivées par politique, trois24 retours toujours au million avec PMR augmenté ;Node88/104 conservés, aucune activation/CPU/optimum fini élargi qualifiés. Quatre builds/NDEBUG,129 dimensions/trois échelles, refus numériques/cycle de vie/cache inconnu-noPath/interruption ;revue réelle12/13,seuil17. Copies de composition et producteur isolé corrigés, sources/binaires finaux identiques aux dix replays par SHA ;archive232 entrées CRC/SHA, image inspectée. Prochaine action :qualifier puis intégrer la sélection du conflit aux arrivées cumulées maximales, derrière le port existant, sur tous les catalogues/anciens consommateurs/Recast/Java et timings ;un rang ordinal ne remplace pas une preuve de collision ou de coût. ARCH-001/PLAN-001 restent ouverts. Les autres chantiers restent ouverts. [Bornes affaiblies refusées, quatre catégories](../test/benchmarks/reports/cbs-bound-effort-refused-20261007/README.md), [Priorités ordinales refusées, cinq catégories](../test/benchmarks/reports/cbs-progress-preferences-20261007/README.md), [Travail par phase, cinq catégories](../test/benchmarks/reports/cbs-work-scopes-20261007/README.md), [Transitions privées, cinq catégories](../test/benchmarks/reports/cbs-search-transitions-20261007/README.md), [Guidages privés refusés, cinq catégories](../test/benchmarks/reports/cbs-paid-guidance-20261007/README.md), [Observations courantes payées, cinq catégories](../test/benchmarks/reports/cbs-paid-current-observation-20261007/README.md), [CBS borné public, cinq catégories](../test/benchmarks/reports/cbs-bounded-public-20261007/README.md), [Composition du moteur et admission, cinq catégories](../test/benchmarks/reports/cbs-search-composition-20261007/README.md), [Guidage privé, huit grands cas et quatre cartes](../test/benchmarks/reports/cbs-focal-ordinal-20261007/README.md), [File exacte possédée, cinq catégories](../test/benchmarks/reports/cbs-open-contract-20261007/README.md), [Focal privé, cinq catégories et refus exacts](../test/benchmarks/reports/cbs-focal-probes-20261007/README.md), [Clés relatives compactes, cinq catégories](../test/benchmarks/reports/cbs-relative-key-layout-20261006/README.md), [Sélection relative, cinq catégories](../test/benchmarks/reports/cbs-relative-slot-contract-20261006/README.md), [Cache canonique refusé et intervalles, cinq catégories](../test/benchmarks/reports/cbs-canonical-reuse-20261006/README.md), [Filtre refusé et diagnostic courant, cinq catégories](../test/benchmarks/reports/cbs-cover-diagnosis-20261006/README.md), [Historique PMR16 refusé, cinq catégories](../test/benchmarks/reports/cbs-inherited-history-refused-20261006/README.md), [Noyau partagé CBS, cinq catégories](../test/benchmarks/reports/cbs-shared-graph-kernel-20261006/README.md), [Publication et inclusion, quatre catégories](../test/benchmarks/reports/cbs-minimum-publication-20261006/README.md), [Pli payé observé, quatre catégories](../test/benchmarks/reports/cbs-paid-fold-observation-20261006/README.md), [Composition du minimum, cinq catégories](../test/benchmarks/reports/cbs-minimum-composition-20261006/README.md), [Résultat payé typé, cinq catégories](../test/benchmarks/reports/cbs-paid-estimate-contract-20261006/README.md), [Forêts payées, refus et cinq catégories](../test/benchmarks/reports/cbs-forest-opportunity-refused-20261006/README.md), [Opportunité cyclique, cinq catégories](../test/benchmarks/reports/cbs-triangle-free-cycle-20261006/README.md), [Éligibilité retenue, quatre catégories](../test/benchmarks/reports/cbs-retained-eligibility-20261006/README.md), [Graphes retenus certifiés, quatre catégories](../test/benchmarks/reports/cbs-retained-graph-certificate-20261006/README.md), [Raffinement retenu CBS, cinq catégories](../test/benchmarks/reports/cbs-retained-assignment-20261006/README.md), [Plancher entier partagé, quatre catégories](../test/benchmarks/reports/integral-cycle-floor-20261006/README.md), [Matcher partagé, cinq catégories](../test/benchmarks/reports/shared-assignment-20261006/README.md), [Raffinement refusé, quatre catégories](../test/benchmarks/reports/cbs-refinement-refusals-20261006/README.md), [Sélection du travail et bornes natives, cinq catégories](../test/benchmarks/reports/cbs-pair-work-20261006/README.md), [Perte gloutonne et diagnostic, quatre catégories](../test/benchmarks/reports/cbs-greedy-group-loss-20261006/README.md), [Provenance positive et refus, cinq catégories](../test/benchmarks/reports/cbs-positive-observation-20261006/README.md), [Présence du cache refusée, quatre catégories](../test/benchmarks/reports/cbs-cached-identity-refused-20261006/README.md), [Graphe partagé et rétention, cinq catégories](../test/benchmarks/reports/cbs-cycle-retention-20261006/README.md), [Présence du cache et diagnostic, quatre catégories](../test/benchmarks/reports/cbs-retained-identity-20261006/README.md), [Contrat d’étendue, quatre catégories](../test/benchmarks/reports/cbs-history-extent-contract-20261006/README.md), [Historique admis et groupes bornés, cinq catégories](../test/benchmarks/reports/cbs-admitted-clique-20261006/README.md), [Groupe après rétention, refus conservé](../test/benchmarks/reports/cbs-word-history-retention-rejected-20261006/README.md), [Rétention des clés, cinq catégories](../test/benchmarks/reports/cbs-node-retention-20261006/README.md), [Ordre portable et Studio, cinq catégories](../test/benchmarks/reports/cbs-integral-order-20261006/README.md), [Historique et refus, quatre catégories](../test/benchmarks/reports/cbs-word-history-rejected-20261005/README.md), [Métadonnées, cinq catégories](../test/benchmarks/reports/cbs-pair-metadata-20261005/README.md), [Priming, quatre catégories](../test/benchmarks/reports/cbs-mask-fixture-srp-20261005/README.md), [Slots, quatre catégories](../test/benchmarks/reports/cbs-slot-fixture-srp-20261005/README.md), [Cache compact, cinq catégories](../test/benchmarks/reports/cbs-cache-keys-20261005/README.md), [Groupes entiers, refus conservés](../test/benchmarks/reports/cbs-integral-groups-rejected-20261005/README.md), [Objectif certifié, cinq catégories](../test/benchmarks/reports/cbs-certified-objective-20261005/README.md), [Toutes routes, cinq catégories](../test/benchmarks/reports/cbs-route-envelope-20261005/README.md), [Routes fixes, cinq catégories](../test/benchmarks/reports/cbs-fixed-route-envelope-20261005/README.md), [Certificat radial, cinq catégories](../test/benchmarks/reports/cbs-radial-escape-envelope-20261005/README.md), [défaut numérique retenu](../test/benchmarks/reports/cbs-canonical-objective-probes-20261005/README.md). |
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
