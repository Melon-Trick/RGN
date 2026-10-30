## ABI 1.141 — Reçu piloté séparé

Trois entrées transportent le fait du producteur natif dans
`RgnDrivenStepReceipt`, séparé des résultats V1 : `rgn_driven_step_with_receipt`,
`rgn_driven_reserved_step_with_receipt` et
`rgn_navigation_engine_driven_step_with_receipt`. Les trois slots terminaux
commencent à4640 ; la table fait4664 octets sur64 bits. Les anciens offsets,
structures imbriquées et champs réservés sont conservés.

Le reçu fait48 octets, avec présence, origine et certificat optionnel.
Le contrôleur fournit l'origine seule ; Engine fournit le certificat du segment
préparé si disponible. Ce reçu ne confère aucune autorité physique. Un stockage
de reçu valide est vidé avant validation/callbacks et reste vide sur erreur,
refus ou commande finale masquée ; un stockage invalide laisse les sorties
intactes. Aucun pointeur de sortie n'est retenu. Les entrées et callbacks gardent
leurs contrats existants ; sorties exclusives et sans chevauchement durant l'appel.
Le suffixe futur du reçu et le préfixe ancien du dispatch restent préservés.

Java lie désormais les trois ports après contrôle du minimum1.141.
`driveWithReceipt`/`reservedDriveWithReceipt` renvoient un `DrivenStepResult<T>`
avec les faits optionnels ; les anciens résultats, constructeurs et méthodes
restent conservés. Une JVM Linux avec la vraie bibliothèque1.140 vérifie son
refus avant liaison. Le [contrat Java et ses limites](../test/benchmarks/reports/java-driven-receipt-20261030/README.md) est qualifié
séparément du lot C/ABI. Le [transport Studio](../test/benchmarks/reports/studio-driven-receipt-20261031/README.md) possède son
payload C++ et le reçu avec la publication corporelle ; aucun layout C/Java
n'est modifié par ce raccord et aucune capacité physique n'est implicite. [Preuves et limites](../test/benchmarks/reports/driven-receipt-abi-20261030/README.md).

## ABI 1.140 — Remplacement Ground monolithique

`engine_replace_ground` est ajouté en fin de `RgnNativeApi`, après le préfixe
1.139 complet. Les offsets précédents restent inchangés. Le symbole C
`rgn_navigation_engine_replace_ground` délègue à `NavigationEngine::replaceGround` ;
il conserve handle et bornes logiques, publie atomiquement ou laisse l'ancien
provider et les octets de sortie intacts. Les tableaux de triangles sont empruntés
pendant l'appel synchrone ; le provider publié possède ensuite ses données.

Région périmée/non monolithique ou bornes différentes : `INVALID_ARGUMENT`.
Quota de construction atteint : `BUDGET_EXCEEDED`. Ground désactivé :
`NOT_SUPPORTED`. Les actions physiques suivent toujours leur contrat natif
d'observation/acquittement ; ce port ne les redémarre pas et ne publie pas la physique hôte.
Java requiert 1.140 avant de lier la nouvelle entrée. `NavigationEngine.replaceGround`
et la façade `NavigationGeometry.replaceGround` partagent le transport de construction ;
un objet de région appartenant à un autre Engine est refusé avant l'appel natif.

## ABI 1.137/1.138 — Préparation collective Ground possédée

Les huit entrées `stationary_cohort_*` introduites en 1.137 restent à partir de
l'offset **4 568**, table **4 632 octets** sur 64 bits. Aucun offset de dispatch
ne change en 1.138. `Member`, `Grant` et `Receipt` gardent 216, 48 et 152 octets.
`Info` garde son préfixe 1.137 de 192 octets et ajoute un reçu de conflit initial
en 1.138, pour 224 octets : présence, deux indices et leurs espaces membres/fixes.
L'émetteur compilé et la table Java contrôlent chaque taille et offset.

Le reader accepte l'ancien préfixe et écrit au plus la capacité déclarée ;
un suffixe partiel ne produit pas un témoin incomplet. La capacité est conservée
pour la réutilisation du buffer et les octets futurs restent intacts. Le
mécanisme partagé `ffi/framework/transport/structure_access.h` porte cette
écriture de préfixe ; le souspackage de cohorte garde la conversion métier.
Les canaris couvrent 192/200/224/232 octets. Java requiert 1.138 pour le nouveau
reçu ; son ancien constructeur de diagnostics reste disponible avec reçu vide.

Les plafonds collectifs restent explicitement accordés, distincts de la
permission individuelle ; aucun défaut n'est relevé. La capture précède les
callbacks et ne publie aucun mouvement. Le reçu d'un refus initial conserve
seulement le couple constaté, sans contrôleur ou snapshot source retenu.
[Contrat, ownership et limites](stationary_cohort_preparation.md).

## ABI 1.130 — Propositions de route Ground stationnaire

`stationary_ground_propose` est ajouté à l’offset **4 464**, table de **4 472 octets**
sur 64 bits. Les offsets précédents sont conservés. Les nouveaux records sont
`RgnStationaryGroundBody` (60 octets), `RgnStationaryGroundQuery` (56 octets),
`RgnStationaryGroundWork` et `RgnStationaryGroundInfo` (32 octets chacun).
L’émetteur natif et la table Java contrôlent chaque taille/offset ; qualification
courante en cours. Java requiert 1.130 pour cette entrée. Aucun défaut de réglage
n’est ajouté ou augmenté. Le proposant ne publie aucun mouvement ou contrôleur.
[Observations, autorité et admission](stationary_ground_guidance.md).

## ABI 1.129 — Propositions de fin de cohorte au repos

`rested_arrivals_propose` est ajouté à l'offset **4 456**, table de **4 464 octets**
sur 64 bits. Tous les offsets précédents sont conservés. Les nouveaux records
`RgnRestedArrivalParticipant` (72 octets) et `RgnRestedArrivalInfo` (32 octets)
sont contrôlés par l'émetteur natif et Java ; les sorties réutilisent
`RgnArrivalLayoutResult`. Java requiert 1.129. Les régions originales, la précision
et les quotas sont fournis explicitement ; aucun défaut n'est ajouté ou augmenté.
Le contrat commun propose des endpoints générés contenus, sous autorité explicite,
quand toute la cohorte est au repos dans ses régions originales. Il ne publie aucun
contrôleur et ne déclare aucune arrivée. [Contrat et responsabilités](arrival_placement.md#fin-de-cohorte-au-repos).

## ABI 1.125 — Budget CBS temps/mémoire

`RgnReservationCbsSettings` passe de 64 à 80 octets par ajout en fin de
structure : mode à l'offset64, réservé nul à68, durée à72. Aucune entrée de
dispatch ni aucun offset antérieur ne change. Les préfixes40/48/64 gardent
leurs quotas fixes ; un suffixe partiel ou un mode inconnu est refusé.
Java requiert1.125 pour transmettre le choix sans dégradation silencieuse.
Le mode automatique ignore les comptes nœuds/travail et croît sous limites
utilisateur de durée et mémoire. La durée coopérative démarre après préparation
des routes, avant capture ; elle ne préempte pas un verrou ou une opération
admise. Les contrôles d'exécution extérieurs restent actifs sur la préparation.
Les anciennes scènes Studio et anciens constructeurs Java restent fixes.

## Identités RGN — migration du 2 octobre 2026

Les includes, namespaces, symboles et packages utilisent les identités RGN.
Les valeurs sérialisées des domaines et actions intégrés sont figées dans
`navigation_identity_values.h`, consommées par C++ et l’ABI C et reproduites
dans les constantes Java. Utiliser ces constantes ; le hash des noms applicatifs
reste strictement inchangé. La migration requiert une recompilation des symboles,
avec layouts, offsets, modes et quotas conservés. [Périmètre](product_identity.md).

## ABI 1.101 — Propositions d’action Engine

`engine_update_action` est ajouté à l’offset **3 968** ; la table mesure
**3 976 octets**, avec **493 fonctions C**. Les layouts antérieurs restent
inchangés ; observation, proposition et résultat réutilisent les structures
existantes. Les appels natifs et Java vérifient l’identité de l’action avant
admission. [Contrat](action_trajectories.md#actions-réservées-dans-engine).

## ABI 1.80 — Prévision des horaires physiques

Ajout en fin de dispatch de `engine_reservation_trajectory` et de
`RgnMotionScheduleSettings` (56 octets). Les offsets précédents sont conservés.
La prévision copie le curseur du contrôleur installé, respecte son support et
inclut son freinage jusqu’à vitesse et accélération nulles. Elle ne modifie ni
l’agent ni les réservations. Le statut du chemin reste distinct du statut ABI ;
un quota atteint ne renvoie aucun préfixe utilisable. C++ et Java proposent les
mêmes réglages chaînés. Le runner Studio appelle le même contrôleur réservé.

## ABI 1.79 — Contrôle des réservations dans Engine

`engine_set_reservation_execution` et `engine_reservation_execution_status`
sont ajoutés aux offsets **3 632** et **3 640** ; la table mesure **3 648 octets**
sur 64 bits. Les layouts et offsets antérieurs restent inchangés. La source de
réservations est retenue par propriété partagée native, indépendamment du handle
C/Java. Le second appel réutilise `RgnReservationConflict` ; aucun nouveau layout
de données n’est nécessaire. Le SDK Java requiert cette version et expose le
réglage dans la configuration chaînée des agents.

[Périmètre du contrôle](navigation_coordination.md#contrôle-dexécution-engine--abi-179).

## ABI 1.78 — Collecte du trafic et réservations de groupe

`congestion_collect` et `engine_collect_congestion` sont ajoutés aux offsets
3 592 et 3 600 ; `reservations_reserve_all`, `reservations_sample` et
`reservations_check_step` suivent aux offsets 3 608, 3 616 et 3 624 : table de
**3 632 octets** sur 64 bits. Aucun layout ni offset
antérieur ne change. La première fonction publie un échantillon complet ; la seconde
le construit depuis les dernières positions observées des agents Engine.
La suite Java vérifie les layouts et les appels réels, notamment le refus atomique.
Les nouveaux layouts `RgnReservationRequest` (32 octets) et
`RgnReservationSample` (56 octets) sont contrôlés par l'émetteur natif.
Le contrôle continu du suivi ne remplace ni les collisions terrain ni la physique.

## ABI 1.75 — Congestion dans les requêtes Engine

`engine_set_congestion` est ajouté à l’offset 3 576 : **444 entrées**, table de
**3 584 octets** sur 64 bits. Les offsets et structures antérieurs sont conservés.
L’Engine retient le service après destruction du handle C/Java. Le détachement
utilise NULL ; le refus d’une source locale/non initialisée conserve l’ancienne.
[Contrat et durée de vie](navigation_coordination.md#raccordement-au-moteur).

## ABI 1.74 — Formations

Dix fonctions ajoutées aux offsets 3 496 à 3 568 : **443 entrées**, table de
**3 576 octets** sur 64 bits. Les cinq layouts de formation sont vérifiés par
l’émetteur natif et les tests Java. Le repère utilise le `RgnPluginTransform`
existant ; aucun offset antérieur n’est déplacé. Neuf réglages partagés et
38 familles de configuration contrôlées. [Contrat](formations.md).

ABI 1.71 adds 14 congestion/reservation functions (415 total), at offsets 3240–3344; dispatch size 3352 bytes. Existing offsets and structures are preserved. The new settings, timed points and result layouts are checked by the native/Java ABI test. See [coordination](navigation_coordination.md).

## ABI 1.73 — CBS multi-agents

Neuf fonctions ajoutées aux offsets 3 424 à 3 488 : 433 entrées et une table
de 3 496 octets sur 64 bits. Le job retient son graphe ; les résultats contiennent
les positions horodatées et les identifiants/horaires des transitions. Les layouts
antérieurs sont conservés. Configuration et agents sont chaînables en C++/Java ;
les 35 familles de configuration sont contrôlées. [Contrat](multi_agent_planning.md).

## ABI 1.72 — LPA* et flow fields

Neuf fonctions ajoutées : 424 entrées, table de 3 424 octets sur 64 bits,
offsets 3 352 à 3 416. Les structures et offsets antérieurs sont conservés.
Le service retient son graphe ; routes et champs sont des résultats indépendants.
Statuts de recherche existants, plafonds issus du schéma commun et APIs Java
chaînées ; [contrat et limites](incremental_routes.md).


ABI 1.70 adds named smoothing pipelines (IDs 3–11), preserving the 1.69 table size, 401 functions and structure layouts. IDs 0–2 retain their meaning; the old C/C++ names remain aliases. Java uses named curve/optimizer chaining and compatibility fields for the old names. See [smoothing algorithms](smoothing_algorithms.md).

ABI 1.69 appends six shared residency setters at offsets 3192–3232; dispatch size 3240 bytes. Existing structures and table prefixes are preserved. See [terrain residency](terrain_residency.md).

ABI 1.68 appends eight path-batch and retained Ground provider entries at offsets 3128–3184; dispatch size 3192 bytes. Existing offsets and layouts are preserved. See [path batches](path_batches.md). ABI 1.67 added the [standalone post-processing](path_post_processing.md) entries at offsets 3104–3120.

ABI 1.66 appends three host-service entries, dispatch size 3104 bytes. Optional provider/collision tails preserve their 40-byte legacy prefixes. See [host provider services](host_provider_services.md).

ABI 1.65 appends sixteen navigator entries at offsets 2952–3072; dispatch size 3080 bytes. Existing offsets and layouts are preserved. See [autonomous navigation](autonomous_navigation.md).

ABI 1.64 appends five tracker entries at offsets 2912–2944; dispatch size 2952 bytes. Existing offsets and layouts are preserved. See [trajectory tracking](trajectory_tracking.md).

ABI 1.63 appends seven tactical entries at offsets 2856–2904; dispatch size 2912 bytes. Existing offsets and layouts are preserved. See [tactical queries](tactical_queries.md).

ABI 1.62 appends seven reachability and owned path-sampling entries at offsets 2800–2848; dispatch size 2856 bytes. See [reachability queries](reachability_queries.md). Existing offsets and value layouts are unchanged.

## ABI 1.61 — raycasts et cônes

Dix fonctions ajoutées : 346 entrées, taille 2 800 octets sur 64 bits, offsets
2 720 à 2 792. Les structures existantes conservent leurs layouts. Résultats
possédés, sources spatiales partagées ; [contrat](raycast_queries.md).

## ABI 1.60 — requêtes spatiales

Huit fonctions ajoutées en fin de table : 336 entrées, taille 2 720 octets sur
64 bits, offsets 2 656 à 2 712. Aucun layout existant n'est déplacé.
`RgnSpatialQuerySettings` fait 48 octets, `RgnSpatialProjection` 40.
Java requiert 1.60. [Configuration et ownership](spatial_queries.md).

## ABI 1.54 — résolution régionale et padding Volume

Neuf fonctions ajoutées en fin de table (64 bits : taille 2176).
`RgnNavigationVolumeCreateInfo` passe de 64 à 72 octets, avec le nouveau champ
à 64 ; le padding historique à 60 reste ignoré pour les anciens clients.
[Configuration et durées de vie](regional_resolution.md).

## ABI 1.53 — provider Volume immuable

Deux fonctions ajoutées en fin de table (64 bits : 2088/2096, taille 2104).
La lecture réutilise `RgnPluginVolumeView` sans modifier le contrat plugin 1.4.
[Durées de vie et accès](immutable_volume_views.md).

# API stability and foreign-language bindings

RGN separates product releases from binary-interface releases.
Product `0.2.x` may continue to improve its C++ source API, while the exported
C ABI has its own append-only `1.x` contract. Java, JavaScript, Rust, C#, Python
and other bindings should target the C ABI, not the compiler-specific C++ ABI.

## ABI 1.52 — runtime Surface

Quinze fonctions ajoutées à la fin de table : 257 entrées, 2 088 octets sur
64 bits. Aucun layout existant n'est agrandi. Les politiques Surface et de
transitions ont leurs propres structures versionnées ; Java requiert 1.52.
[Contrat et durées de vie](surface_streaming.md).

## ABI 1.46 — événements runtime

Cinq fonctions terminales : 188 entrées, 1 536 octets. Le suffixe scheduler
optionnel conserve l'ancien préfixe. Java requiert 1.46.
[Contrat](runtime_events.md).

## ABI 1.45 — pipelines compilés

Trois fonctions ajoutées en fin de table : 183 entrées, 1 496 octets.
Java requiert 1.45. [Contrat](compiled_query_pipelines.md).

## ABI 1.44 — observateurs retenus

Deux fonctions sont ajoutées en fin de table : 180 entrées, 1 472 octets.
Le préfixe de requête de 200 octets et le layout plugin 1.4 restent inchangés.
Le suffixe autonome d'observation fait 208 octets ; la requête asynchrone reçoit
un champ terminal, portant sa taille à 240 octets. Les anciens buffers de 232
octets conservent leurs offsets. Java requiert désormais 1.44.
[Contrat](query_observers.md).

## ABI 1.43 — transfert des résultats complets

`path_write_result` est ajouté en fin de table : 178 entrées, 1 456 octets sur
64 bits. Aucun layout de requête ou de descripteur de plugin n'est agrandi.
Java requiert 1.43 ; les résultats natifs transmis conservent tous les champs de
Path et leurs captures immuables. [Contrat et limites](host_path_results.md).

## ABI 1.42 — services des requêtes hôtes

La table conserve 177 entrées et 1 448 octets sur 64 bits. L'API plugins 1.4
ajoute les services empruntés et une déclaration optionnelle en fin descripteur.
Les anciens préfixes et `RgnNavigationPathQuery` restent inchangés ; le SDK Java de ce lot requiert
1.42. Les déclarations absentes refusent les propriétaires attachés et tout échec
de service invalide la requête. [Contrat](query_services.md).

## ABI 1.41 — planners hôtes

Quatorze fonctions sont ajoutées en fin de table pour les planners Volume et leur
registre générationnel : 177 entrées, 1 448 octets sur les cibles 64 bits.
Les préfixes historiques restent inchangés ; le SDK Java de ce lot requiert 1.41. Les descripteurs
intégrés ou hôtes partagent leurs propriétaires, requêtes et résultats avec les
contrats existants. Les vues Volume de callbacks portent un snapshot immuable et
ne peuvent pas être utilisées après retour en Java.
[Contrat et limites](host_navigation_planners.md).

## ABI 1.40 — providers hôtes

Quatre entrées s'ajoutent à la fin du dispatch : création, destruction, recherche
et inscription Engine d'un provider retenu. Table 64 bits : 1 336 octets,
163 fonctions. Les préfixes précédents et les requêtes embarquées sont inchangés.
Le lot 1.40 imposait cette version au SDK Java. L'API plugins 1.3 conserve séparément sa
compatibilité de descripteurs et ajoute un callback de révision avec statut.
Les extensions C++ doivent être recompilées pour le nouveau virtual
`queryRevision()` ; la stabilité binaire garantie est celle du contrat C.
[Contrat et limites](host_navigation_providers.md).

## ABI 1.39 — modèles de mouvement

Treize entrées sont ajoutées à la table : 159 fonctions, 1 304 octets sur 64 bits.
Les modèles véhicule/6-DoF, callbacks hôtes, appels de simulation et registres
possédés partagent le contrat des plugins existants. Les anciens tags et layouts
`RgnPluginMotion*` restent disponibles via les alias `RgnMotion*` ; le préfixe 1.7
est inchangé. Le SDK Java de ce lot requiert 1.39. [Contrat et erreurs](motion_models.md).

## ABI 1.38 — stratégies de lissage

La table ajoute quatre fonctions (146 entrées, 1 200 octets sur 64 bits).
Les contextes/protocoles hôtes restent distincts des paramètres sérialisables :
`RgnSmoothingStrategySettings` fait 40 octets et `RgnSmoothingContext` 80.
`RgnMovementControllerSettings` ajoute un handle optionnel à l'offset 144,
soit 152 octets ; son préfixe de 144 reste compatible. Les structures imbriquées
ne changent pas. Un appendice tronqué est refusé. Le statut de fitting 6 désigne
une proposition hôte refusée ; les anciennes valeurs ne changent pas.

Les handles peuvent être détruits après soumission : trajectoires et agents
retiennent le callback. Le SDK Java de ce lot requérait 1.38 et partage la gestion de rétention
avec les politiques de recherche. [Contrat](smoothing_strategies.md),
[preuves](../test/benchmarks/reports/smoothing-strategy-20260917/README.md).

## C ABI 1.37: shared host query policies

Ground, Surface and Volume share spatial filter, edge-cost and heuristic callbacks.
The two appended create/destroy functions use retained callback ownership, including
queued requests. The dispatch table has 142 entries (1,168 bytes on 64-bit hosts).
Path queries append an optional handle at byte 192; async v3 preserves explicit
decoders for frozen v1/v2 layouts. This query-policy addition required ABI 1.37. See
[query policies](query_policies.md) for callbacks, errors, threads, cancellation,
backend adaptations and compatibility.

## C ABI 1.36: effective query capabilities

Two appended entries expose built-in domain profiles and actual Engine-region
provider declarations. `RgnQueryCapabilities` is 40 bytes; the 140-entry dispatch
table is 1,152 bytes on 64-bit platforms. Algorithm and feature masks distinguish
native, adapted, unavailable and unknown support. Existing entry offsets and
structure prefixes are unchanged. See [query capabilities](query_capabilities.md).

ABI 1.34 extended shared corridor provenance; ABI 1.35 added local inspection
work/scratch limits. The SDK released with that lot required ABI 1.36. Historical fixtures
remain checked independently of the SDK's minimum required version.

## C ABI 1.33: shared inspection

Six appended dispatch entries expose owned inspection snapshots for Volume,
Ground and Engine regions. Ground settings append `maximum_inspection_cells`;
older structure sizes retain the default of zero. Existing dispatch offsets
are unchanged. Java requires minor 33 and copies native snapshots before releasing
their handles. See [the shared contract](navigation_inspection.md).

## C++ occlusion voxel-set migration (0.2.0 unreleased)

`NavigationDynamicOcclusion::voxels()` now returns `const OcclusionVoxelSet&`.
Replace explicit references to `std::unordered_set<Int3, Int3Hash>` with
`const OcclusionVoxelSet&` or `const auto&`. Include
`rgn/world/occupancy/occlusion_voxel_set.h` when naming the alias.
Recompile C++ consumers; no compiler-specific C++ binary compatibility is promised.
The C ABI, its structure layouts and Java bindings remain unchanged.

The set uses the existing shared ledger allocator, now installed as a public header.
Copy construction retains the source allocator; assignment follows the destination
allocator, as with ordinary allocator-aware containers. An explicitly default-constructed
set remains unbudgeted. Native preparation always derives its allocator from the owner,
including empty replacements, so clear/update cannot silently lose admission.

The original one-argument occlusion constructor remains available. The additional
`(std::shared_ptr<Volume>, const RetainedMemoryBudget*)` overload admits the deferred
node/control block and voxel nodes/buckets before allocation. The pointer is borrowed
only during construction; retained atomic state follows the storage after owner or
Engine destruction. Volume-generation/publication scratch is not covered by this overload.

## Stability tiers

ABI 1.30 appends smoothing and route preferences to `RgnMotionPlanSettings` and
the containing `RgnMovementControllerSettings`. The former 104-byte controller
prefix remains accepted. Existing standalone trajectory functions retain their
defaults; configured overloads are appended to the dispatch table.

ABI 1.31 adds the stateless steering evaluator. ABI 1.32 appends 17 avoidance
entry points and the `AVOIDANCE` capability bit. ORCA and ContextSteering share an
owned opaque handle, while their configuration structures and creation functions
remain typed separately. Wrong-backend operations report `NOT_SUPPORTED`.
Disabled builds retain the exports and reject creation with `NOT_SUPPORTED`.
New table entries do not change the historical ABI 1.7 layout fixture.

The ABI 1.32 Java SDK checked its 1,088-byte dispatch table.
Agent IDs are scoped to one avoidance system; stale IDs are rejected. A system
must be accessed serially, and callers must destroy it through its originating
library. Shape/settings pointers and optional navigation volumes are borrowed
only for the duration of their synchronous call.

ABI 1.27 appends `engine_connect_guided_regions` to the function table. Its borrowed
`RgnTrajectoryConstraint` has three synchronous callbacks (stamp, contains, swept segment).
Callbacks write their output and return `RGN_NAVIGATION_SUCCESS`; a callback error or invalid
boolean output aborts with `RGN_NAVIGATION_INTERNAL_ERROR`. Geometry/revision rejection returns
`RGN_NAVIGATION_INVALID_ARGUMENT`. The output link ID remains zero on every failure.

The descriptor uses the usual size/version prefix. The 24-byte collision stamp is a fixed
three-identifier value, not an extensible structure. Callbacks receive borrowed stack pointers,
valid only for that callback; native retains neither the pointers nor the callback descriptor.
They must not throw across C or destroy the executing engine. Geometry changes during validation
must change the stamp; future changes still require explicit navigation invalidation.

The ABI 1.27 Java extension exposes `TrajectoryConstraint` with ordinary Java values. Callbacks
run on the caller thread, within a confined FFM arena. Exceptions (including `Error`) are caught
at the upcall boundary, abort native publication, and are rethrown after returning to Java.
`NativeResource` prevents close while a callback-enabled call borrows its handle, including
reentrant close from that callback. This guard does not make all resource operations thread-safe.
`NavigationEngine.connectGuided` and `engine.links().addGuided` invoke the same native validator;
they do not implement collision certification or graph mutation in Java.

| Tier | Surface | Promise |
| --- | --- | --- |
| Stable ABI | `native_api.h`, `RGN::CAPI` | Binary-compatible throughout ABI major 1 |
| Stable plugin ABI | `plugin_api.h`, `RGN::PluginSDK` | Older ABI-1 minor plugins remain loadable |
| Supported C++ API | `rgn.h`, `navigation/navigation.h`, `RGN::Native` | Source compatibility is preferred, but changes may occur before product 1.0 |
| Experimental C++ modules | Headers outside the two umbrella APIs | May evolve with release notes and migration guidance |
| Private implementation | `modules/rgn-engine/internal`, `modules/rgn-engine/src` | No compatibility promise and never installed |

Stable ABI means existing functions, enum values, structure prefixes and
handle semantics are not removed or reinterpreted during ABI major 1. New
functions, status values, capability bits and structure tail fields may be
added in a minor ABI release. Every extensible structure carries
`struct_size` and `struct_version`; the library reads only fields present in the
caller's size and writes only fields that fit.

ABI 1.x structures use fixed-width integer fields so their data layout is
predictable for Java FFM, JNI generators and Node-API adapters. The three legacy
ABI 1.1 path iteration functions retain `size_t` for binary compatibility;
new bindings use `rgn_navigation_path_get_count` and
`rgn_navigation_path_get_point`, which use `uint64_t` indices.

The function table returned by `rgn_native_get_api` is the preferred binding
entry point. It makes capability negotiation explicit and lets a binding bind
one bootstrap symbol before validating the full table. Direct `rgn_*`
functions remain supported for ordinary C consumers and existing ABI-1 code.

ABI 1.10 appends the complete built-in path policy to `RgnNavigationPathQuery`: heuristic,
connectivity, traversal cost, shortcut/corridor controls, trajectory limits, hierarchy budget and
goal-facing constraints. It also appends traversal-candidate and diagnostic budgets to
`RgnGroundNavigationSettings`. The ABI 1.9 prefixes remain byte-for-byte unchanged; native readers
apply generated defaults whenever an older `struct_size` stops before the new tail.

ABI 1.11 appends `engine_build_volume` to the versioned dispatch table. It provides the same
geometry-to-SVO-to-provider workflow as the C++ and Java Engine facades without requiring callers
to construct and retain an intermediate volume handle. Existing ABI 1.x tables remain prefix
compatible because the function pointer is appended at the tail.

ABI 1.12 appends `RgnNavigationConnection` and `engine_connect_regions`. The descriptor carries
generation-safe region handles, semantic action metadata and complete unconstrained, ballistic or
guided traversal constraints. Java exposes it through `engine.links()` while `engine.geometry()`
keeps the ordinary geometry-to-region workflow configuration-free. The extended
`RgnGroundNavigationInfo` also exposes per-stage build timings; writes remain bounded by the
caller's declared structure size.

ABI 1.13 appends native-owned Ground streaming settings, synchronization telemetry and engine
entry points. Hosts submit geometry snapshots and policy; the kernel owns tiling, dirty detection,
portal topology and progressive publication.

ABI 1.14 appends native-owned route-progress settings, `RgnMovementProgress` and
`movement_get_progress`. The movement controller now classifies generic progress and stalls from
observed host state; bindings transport the snapshot without duplicating that state machine. Older
movement-setting prefixes remain valid and receive generated progress defaults.

ABI 1.16 appends `maximum_cached_path_bytes` to Engine creation settings and
`cache_retained_bytes` to runtime statistics. Both tails are size-checked: older C prefixes
receive the generated default budget and are never written past their declared size.
Java requires 1.18, including the byte-budget policy added in 1.16.
The cache limit is **per managed provider**, in addition to its entry-count limit; it covers retained
entry/buffer capacities, not process RSS, allocator metadata or in-flight/caller-owned results.
Zero disables caching. A result too large to retain is still returned normally.

ABI 1.17 appends five MotionPlan functions to the dispatch table. An Engine capture owns an
immutable **active provider-segment** plan in 1.17 (expanded to the complete provider route in 1.20). `get_info`
distinguishes a certified Ground curve from an unchanged discrete fallback; `sample` returns
`NOT_READY` for a fallback. The original Path remains available independently. Plan handles survive
Engine cancellation/destruction but describe the world at planning time, not subsequently edited
geometry. `volume_revision` in the reused trajectory-info structure is the constraint policy stamp
for Ground, not a Volume registry revision. Existing shorter dispatch tables remain size-guarded.
ABI 1.18 appends `RgnMotionPlanSettings motion_plan` to movement-controller settings. It carries
the existing trajectory-fitting policy, steering-refinement budget, additional surface-height
allowance and corridor-triangle budget. Both nested structure headers are validated. An omitted
legacy tail receives generated native defaults; a present but truncated or invalid tail is rejected.
The 64-bit movement structure is now 104 bytes, with a 72-byte MotionPlan policy at offset 32.
The dispatch table is unchanged. Java `MotionPlanConfig` is passed through
`MovementControllerConfig.withMotionPlan(...)` to Engine agent creation; it is not Java-only state.
For Ground, fitting radius is additional clearance beyond the baked agent dimensions, and the
vertical allowance is additional to the recorded raster resolution. Exceeding a certification
budget preserves an explicit discrete fallback instead of discarding the route.

ABI 1.19 appends `motion_plan_get_diagnostics` at offset 752 (64-bit dispatch size 760).
Its 40-byte `RgnMotionPlanDiagnostics` distinguishes unattempted fitting from success,
invalid settings/path, collision-constraint rejection and sample-budget exhaustion. The optional
constraint identity carries domain/source/revision explicitly, including on a failed fit; its
presence does not certify a curve. Ground revision is a policy stamp, not a live-world revision.
No earlier function signature or output structure changes. The Java SDK at this revision requires 1.19 and
exposes `MotionPlan.diagnostics()` with immutable values that outlive their native capture.

ABI 1.20 expands Engine MotionPlan captures to all provider segments, prepared atomically before
route publication. `COMPOSITE` (7) has no aggregate curve/certificate: sample its independently
owned leaves, never interpolate an action as ordinary locomotion. A single-provider capture
retains its former leaf behavior. The four appended dispatch slots at 760/768/776/784 expose
segment count, segment capture/range, departure envelope and guide-point access (64-bit size 792).
`RgnMotionPlanSegmentInfo` is 48 bytes; `RgnMotionPlanActionInfo` is 152 bytes. Previous output
layouts and dispatch prefixes are unchanged. Java at that revision requires 1.20. Departure data include
identity, original route index, cost, motion constraints, takeoff, landing and copied guide points.
The exit connector index can precede the next provider's first point at the same position when
their volume metadata differ. A leaf owns its local path but its accompanying segment range
addresses the parent's original path. The last segment has no departure (`NOT_READY`/empty).
Provider-internal Ground off-mesh splitting remains an explicit `REQUIRES_ACTION_SPLIT` fallback;
this revision does not claim certification across those actions or a single curve across domains.

ABI 1.21 exposes query-selected corridors through seven appended dispatch entries at offsets
792 through 840 (64-bit table size 848). A path reports its topology-span count and captures
independently owned corridor handles. Captures retain shared immutable buffers, not full navmeshes
or mutable last-query debug data. Metadata is size/version guarded (`RgnNavigationCorridorInfo`,
88 bytes); bulk cells are 56 bytes and triangle index triples 24 bytes. Bulk readers copy a
caller-selected range with no native allocation, reject invalid/overflowing ranges before writing,
and permit null output for a zero-element range. Buffer capacity is the caller's responsibility.
Indices always address the complete captured snapshot, including when a partial page is read.
Cell transition flags and actual detail triangles are preserved. Source identity is process-local;
the capture does not promise current-world validity or a swept-body certificate. Java requires 1.21
and exposes these readers in `navigation.query.corridor`, with explicit closeable ownership.

Corridor captures also support bounded views over contiguous cells of a shared snapshot. Counts
and copied cell/triangle indices are local to the capture, including when its first backing vertex
is nonzero. `storage_bytes` remains the retained backing payload, not just the selected slice;
several handles may share that payload. This does not change the ABI 1.21 layouts or signatures.
Ground constraint revisions incorporate the selected cell references and support policy. They are
diagnostic provenance hashes, not collision-free IDs or evidence of current-world validity; the
certificate retains and checks the actual immutable geometry.

ABI 1.22 appends provider-local provenance to `RgnMotionPlanActionInfo` at offsets 152, 160 and
168 (domain, source build and cell reference; total size 176). The 152-byte ABI 1.20 prefix is still
accepted and the extension is written only when it fits. No dispatch offset or function signature
changes. Java now requires 1.22 and exposes this optional identity as `MotionPlanProviderLink`.
For local links `transition` is zero: cell references must never be used as global transition IDs.
The native Ground action capability is `RGN_NAVIGATION_ACTION_GROUND_LINK` (`NavigationActions.GROUND_LINK`
in Java); an empty action allow-list does not authorize it. The C++ Engine accepts a per-domain
physical handler. This revision exposes action data in C/Java, not yet a C/Java completion handshake.

## Ownership and lifetime

- Every non-null opaque handle returned by a create, capture, submit or build
  operation is owned by the caller and must be released by its matching
  `*_destroy` function from the same loaded library.
- Adding a volume to a world retains the underlying shared volume data.
  Destroying the original volume handle does not remove it from the world.
- A snapshot is immutable and independent of later world revisions. An async
  query retains the snapshot data it needs until completion.
- Paths and trajectories own their returned data. Values copied through getter
  functions remain valid independently of the handle.
- Arrays in `RgnNavigationAgentProfile` are borrowed only for the duration of
  `rgn_movement_controller_create` or `rgn_navigation_engine_agent_create`; the library copies
  their identifiers.
- Destroying a scheduler cancels or joins its outstanding work. Query handles
  may outlive the scheduler, but no handle may be destroyed concurrently with
  another call using that same handle.

ABI 1.28 appends host-observed physical contact to `RgnMovementState` (offset 68, size 72),
`require_landing_support` to `RgnNavigationActionPolicy` (offset 24, size 32), and the captured
requirement to `RgnNavigationActionInfo` (offset 40, size 48). Sizes are for the supported 64-bit
ABI. The previous 68/24/40-byte prefixes remain accepted; absent contact means unknown, absent
policy means no physical-contact requirement, and output tails are written only when present.
Support is a validated unknown/unsupported/supported value, not inferred from velocity or proximity.
When enabled per registration, the native action executor rejects success unless the consuming
update reports support; acknowledgement alone does not advance execution. Timeout takes precedence.
Contact does not replace destination-corridor validation or certify the host's physical model.
No dispatch entry changed in 1.28; that table was 920 bytes. Java transports the
same policy and observation. Hosts may enable it for Ground link executions.

ABI 1.29 appends `engine_build_ground_lod` at offset 920 (64-bit table size 928); Java now
requires this version. Existing dispatch offsets and ABI-1 entry points are unchanged.
`RgnGroundLodLevelRequest` and `RgnGroundLodResultInfo` are 40 bytes each on the supported
64-bit ABI. Levels are borrowed through a pointer array, so extensible structures do not
require an implicit future array stride. Each request points to complete existing Ground
and streaming/selection settings and initialized per-level region/update outputs.

The native kernel captures geometry once, prepares all requested levels, then publishes the
graph and region handles together. No Java compensation loop exists. A failed build or
publication leaves no new region; prior regions remain usable. The returned status and
thread-local message describe failure, while result info identifies validation, capture,
build, publication or completion, the zero-based failed level (UINT64_MAX for global failure),
captured input count and attempted update prefix. Updates from failed batches describe private
build work, never partially published streams. All output buffers must be valid and non-aliasing.
Allocation refusal in native batch work preserves these diagnostics without allocating an error
message; allocation failure in ABI conversion still returns a protected OUT_OF_MEMORY status.

`NavigationGeometry.groundLod` and `NavigationEngine.buildGroundLod` return all streams on
success and throw `GroundLodBuildException` on native failure. It preserves `NativeException`
status/message semantics plus phase, optional level and attempted updates. Optional background
refinement remains native-owned and is observed through each stream's live state.

The C++ source-level LOD contract now uses full `GroundBuildSettings` per level (an ergonomic
preset can still supply `.buildSettings()`) and returns `NavigationGroundLodResult` instead of
an ambiguous region vector. Its `.regions` is populated only on success. The C ABI preserves
all previous layouts; no deprecated forwarding API or duplicate LOD implementation is added.

## Threading, errors and exceptions

World mutation, navigation-engine mutation/update and movement-controller calls require external
serialization.
Immutable snapshots can be queried concurrently. Scheduler submission, query
polling, waiting and cancellation are thread-safe unless a function's future
documentation explicitly narrows that guarantee.

No exception crosses the C boundary. Failures return `RgnNavigationStatus`.
`rgn_native_get_last_error` copies a short diagnostic associated with the
calling thread; bindings must copy it immediately and must not treat it as a
machine-readable error category. Destruction functions accept null handles.

## Versioning and deprecation

Curve-following arrival requires ordered progress to the final arc as well as
endpoint proximity. A newly installed curve that loops back near its start no
longer completes immediately or dispatches its following action. Hosts must
feed successive movement observations; placing an initial observation at the
endpoint alone does not consume the curve. This corrects arrival behavior without
changing C++ signatures or the C/Java ABI. Discrete-path following is unchanged.

`RGN_PRODUCT_VERSION_*` identifies the product. `RGN_NATIVE_ABI_VERSION_*`
identifies the C binary contract. A binding must reject an unsupported ABI
major, negotiate optional behavior through capability flags, and ignore
unknown tail fields and enum values.

ABI-1 exports are checked against `modules/rgn-engine/abi/native_api_1.exports` in every
native test run. The complete ABI 1.7 layout/dispatch prefix and every current dispatch signature
are frozen by compile-time and runtime tests. A program compiled from the archived ABI 1.1 header and a
legacy ABI-1 plugin are also executed against the current library. A breaking
binary change requires ABI major 2 and a parallel migration period. Source
deprecations receive release-note guidance and at least two product minor
releases before removal; an ABI-1 symbol is never removed from ABI 1.

## Binding architecture

The Java 25+ SDK under `modules/rgn-java` uses FFM over `RGN::CAPI`,
negotiates the versioned function table through `rgn_native_get_api`, represents
handles with deterministic `AutoCloseable` owners and preserves numeric status
and capability values. JavaScript bindings should use the same C contract
through Node-API for native Node.js packages or through a WebAssembly adapter
for browsers. Neither binding exposes raw native pointers, C++ standard-library
types or ownership implicit in garbage collection.
## ABI 1.117 — Coordination physique et calcul partagé

Le contrat 64 bits expose **543 fonctions C**, avec une table de dispatch de
**4 376 octets**. Le garde de parité contrôle **51 familles de configuration**.
Les nouvelles entrées sont ajoutées à la fin de la table ; les offsets antérieurs
restent inchangés. Le SDK Java appelle ces noyaux natifs, sans recopier les solveurs.

Les ajouts couvrent le backend de calcul CPU/Vulkan, les catalogues physiques CBS,
l’exécution des formations retenues, l’observation physique de l’avoidance et la
comparaison de prévisions de trafic. `avoidance_step_intents`, ajouté à
l’offset 4 368, compose les prévisions retenues et l’avoidance réactive ; ses
réglages (56 octets) et son résultat (96 octets) exposent quotas, cadence de
reprise et causes de refus. Les actions exposent aussi l’interruption
physique et conservent l’état du modèle pendant la reprise.

`RgnExecutionControl` (32 octets) transporte annulation, budget et délai.
`RgnReservationCbsSettings` accepte son préfixe historique de 40 octets et le
nouveau layout de 48 octets ; un préfixe coupant le nouveau pointeur est refusé.
Les configurations incrémentales, de formation et du contrôleur gardent également
leurs préfixes historiques. Les nouveaux champs absents reçoivent leurs valeurs
de compatibilité ; ils ne sont pas lus au-delà de `struct_size`.

Les contrats de capacité, de durée de vie et de refus sont détaillés dans
[GPU](gpu_routing.md), [CBS physique](physical_cbs.md),
[formations mobiles](moving_formations.md) et [avoidance physique](physical_avoidance.md).
Les contrôles natifs de layout et les tests Java FFM vérifient les mêmes tailles,
offsets, identités et chemins d’erreur.

## ABI 1.118 — Diagnostic de restauration des formations

`RgnMovingFormationInfo` ajoute à son préfixe historique de 104 octets trois
champs de diagnostic et un champ réservé ; sa taille complète est de 120 octets.
`restoration_attempted`, `restoration_status` et `restoration_failure` décrivent
la tentative optionnelle de rétablissement de la forme finale, indépendamment
du résultat principal. Sans tentative, les valeurs sont `false / success / none`.
Les sorties de 104 octets restent acceptées, sans écriture dans leur suffixe ;
les tailles partielles de 105 à 119 octets sont refusées avant toute écriture.

Le SDK Java requiert désormais ABI 1.118 et expose le même diagnostic immuable
dans `MovingFormationResult.Restoration`. L'ancien constructeur Java reste
disponible. Les 543 entrées de fonctions, 51 familles de configuration et 4 376
octets de la table de dispatch sont inchangés. Cette extension transporte le
diagnostic ; les preuves de déformation et de restauration physique sont distinctes.

## ABI 1.119 — Préparation différée de l'avoidance

Six entrées sont ajoutées après `avoidance_step_intents` : capture, exécution,
diagnostic, destruction, rétention du candidat et admission d'un pas préparé.
La table comporte **549 fonctions / 4 424 octets**, sans déplacement des entrées
antérieures. Les structures existantes transportent paramètres et diagnostic ;
aucun nouveau layout de configuration n'est nécessaire.

`RgnPreparedAvoidanceIntents` appartient au thread de capture. Sa destruction
retourne un statut : une mauvaise affinité ou un calcul actif conserve le handle.
L'hôte doit retirer ou joindre tout emprunt mis en file avant destruction. Java
applique la même règle avec `PreparedAvoidanceIntents`, ses emprunts et son
propriétaire plateforme ; les oracles non concurrents sont refusés pour un worker.
Voir le [contrat de préparation](physical_avoidance.md#préparation-différée).

## ABI 1.120 — Suspension d'un pas physique

`avoidance_begin_intent_step` et `avoidance_finish_intent_step` sont ajoutés aux
offsets 4 424 et 4 432. La table comporte **551 fonctions / 4 440 octets** ; les
préfixes historiques et les 51 familles de configuration restent inchangés.
Le SDK Java requiert cette version pour appeler les deux nouvelles opérations.

La capacité C++ optionnelle `IPhysicalAvoidanceStep` distingue une préparation
spéculative d'un pas effectivement suspendu. Elle réutilise le même handle,
calcul, budgets et contrôle de publication. Un retour sans travail est final et
peut avoir déjà déplacé le groupe. Un travail retourné ne publie aucun corps ;
l'hôte l'exécute puis termine une seule fois sur son thread propriétaire.
Une mutation du solveur ou un nouveau pas invalide le travail suspendu, même si
les valeurs sont restaurées. Les changements d'intention doivent modifier la
révision fournie ; les contrôleurs ne doivent pas avancer pendant l'attente.
