# Carte des frameworks et helpers du projet

Point d'entrée pour trouver un contrat, un service partagé ou son adaptateur.
Cette carte décrit les emplacements réels, pas une certification de conformité.
Les règles permanentes sont dans [CODE_REVIEW.md](../CODE_REVIEW.md).

## Fondations et services natifs

Les alternatives CBS d'Engine et Studio utilisent le contrat privé
[`reservation_route_occupancy.h`](../native/internal/rgn/engine/session/reservation_route_occupancy.h).
Sa politique immutable `NavigationQueryPolicy` ajoute un coût aux régions de
départ/but des autres corps ; elle ne remplace pas la certification temporelle.
Le noyau [`spatial_pressure.h`](../native/internal/rgn/planning/coordination/spatial_pressure.h)
calcule l'intégrale de pression partagée avec la congestion. Les captures sont
facturées aux budgets de préparation et partagés ; les repères mobiles ne
reçoivent pas de pression exprimée dans le monde fixe.

Les contrats publics sont sous `native/include/rgn`, les helpers
privés sous `native/internal/rgn`, les implémentations sous
`native/src`. Ces trois arbres suivent les mêmes propriétaires de fonctionnalités.

| Besoin | Emplacement actuel | Point d'entrée |
| --- | --- | --- |
| Kernel technique sans dépendance métier | [framework](../native/include/rgn/framework/readme.md) | Module `rgn_framework`, lié et testé sans navigation ni Engine |
| Identifiants typés génériques | [framework/identity](../native/include/rgn/framework/identity) | `typed_identifier.h` ; identités C++ existantes conservées |
| Unités et valeurs de navigation | [navigation/foundation](../native/include/rgn/navigation/foundation) | `navigation_types.h` et `navigation_identity_values.h` ; IDs persistés intégrés partagés C++/C et contrôlés avec Java, significations métier hors kernel |
| Budgets mémoire et ownership des allocations | [framework/memory](../native/include/rgn/framework/memory), [helpers privés](../native/internal/rgn/framework/memory) | `RetainedMemoryBudget`, `OwnedBudgetMemoryResource` |
| Catalogue immuable de stratégies | [static_algorithm_table.h](../native/internal/rgn/framework/dispatch/static_algorithm_table.h) | `StaticAlgorithmTable` ; partagé par les stratégies natives et Studio |
| File prioritaire stable et retrait des tâches | [framework/scheduling](../native/internal/rgn/framework/scheduling) | `PriorityWorkQueue`, indépendante de la navigation |
| Annulation composée et échéance | [framework/execution](../native/include/rgn/framework/execution) | Vue empruntée et polling sans allocation ; `QueryControl` conserve ownership/observateur, planning traduit les statuts |
| Ordonnancement des requêtes | [engine/scheduling](../native/internal/rgn/engine/scheduling), [contrat public](../native/include/rgn/engine/scheduling) | `NavigationQueryScheduler`, admission et cycle de vie métier |
| Registres typés et handles à génération | [engine/registry](../native/include/rgn/engine/registry), [mécanismes génériques](../native/internal/rgn/framework/registry) | `SlotRegistry` technique ; registres de providers/politiques/modèles dans leur domaine |
| Configuration chaînée | [engine/configuration](../native/include/rgn/engine/configuration) | Setups typés ; valeurs par défaut dans [config](../config/navigation.schema.json) |
| Contrats de requête et contrôle d'exécution | [planning/core](../native/include/rgn/planning/core) | Providers, planners, budgets et interruption |
| Réservations et coordination | [planning/coordination](../native/include/rgn/planning/coordination), [motion/control](../native/include/rgn/motion/control) | Planification, certification puis exécution physiques |
| Choix de conflit CBS physique | [contrat](../native/internal/rgn/motion/control/reservation_cbs_conflict_selection.h), [premier conflit](../native/internal/rgn/motion/control/cbs/first_conflict.h) | Politique statique empruntant les certificats et budgets du contexte ; composée par `ReservationCbsScheduler`, moteur best-first partagé entre domaines relatif/général ; aucun callback alloué ni mode ABI supplémentaire |
| Admission temporelle CBS | [time_domain.h](../native/internal/rgn/motion/control/cbs/time_domain.h) | Contrats de valeur fenêtre/horizon ; appelés après validation du groupe, aucune allocation/rétention de callback ; mêmes timestamps, contrôles et plafonds pour routes fixes/catalogues |
| Admission de sortie CBS | [output_admission.h](../native/internal/rgn/motion/control/cbs/output_admission.h) | Étendue vérifiée du payload standard et leases locale/partagée ; `ReservationCbsScheduler` conserve leur scope jusqu'au dernier contrôle ; aucune éviction/rétention de callback, refus et rollback explicites |
| Matérialisation de sortie CBS | [output_payload.h](../native/internal/rgn/motion/control/cbs/output_payload.h) | Valeur scratch PMR possédée, resource empruntée ; conversion hold/horizon et copie standard sous lease, métadonnées/identités conservées ; scheduler garde contrôle final et publication |
| Certificat des extrémités CBS fixes | [fixed_endpoints.h](../native/internal/rgn/motion/control/cbs/fixed_endpoints.h) | Calcul pur sur vues validées, paire chargée dans l'ordre ; initial commun ou buts exacts sans région de destination, aucune allocation/callback retenu ; absence distincte d'un certificat de trajectoire mobile |
| Occupation physique CBS | [contrat](../native/internal/rgn/motion/control/reservation_cbs_occupancy.h), [implémentation](../native/internal/rgn/motion/control/cbs/physical_occupancy.h), [diagnostics](../native/internal/rgn/motion/control/cbs/occupancy_admission.h) | Concept statique, vues/cache/contrôles empruntés sous verrou ; tiers avant participants fixés, propre restriction ignorée ; diagnostic distinct de l'oracle, aucun callback alloué ou retenu |
| Capacité retenue CBS | [retained_capacity.h](../native/internal/rgn/motion/control/cbs/retained_capacity.h) | Valeur PMR non copiable possédant les identités remplacées ; tiers/points/capacité calculés sur snapshot emprunté sous verrou ; croissance, ordre des refus et caps conservés, aucun indice/trajectoire copié |
| Rejet spatial des indices CBS | [reservation_spatial_bounds.h](../native/internal/rgn/planning/coordination/reservation_spatial_bounds.h) | Contrat de calcul pur : segment/jointure conservateurs, rejet uniquement si séparation certaine ; projections positives de norme 2, négatives de norme √3, arrondis vers l’extérieur ; 72 octets, aucune allocation ni mode sélectionnable. Le consommateur indexé conserve les feuilles de premier contact/témoin exactes et ses charges |
| Phases de premier contact CBS | [contrats](../native/internal/rgn/planning/coordination/reservation_contact_phase_contract.h), [stratégie](../native/internal/rgn/planning/coordination/contact_phases/chronological_first.h), [adaptateur indexé](../native/internal/rgn/planning/coordination/reservation_trajectory_index.h) | Oracle exact par phase et stratégie statique substituable ; attente/attente, phases mixtes puis mouvements, arrêt après un premier contact certifié. Géométrie, feuilles, stockage et charges restent dans l’index ; callbacks synchrones empruntés, aucune translation de racine, allocation ni mode ABI ajouté |
| Capture des indices CBS | [trajectory_capture.h](../native/internal/rgn/motion/control/cbs/trajectory_capture.h), [occupant indexé](../native/internal/rgn/motion/control/cbs/indexed_occupant.h) | Valeur non copiable : conteneurs/bornes PMR possédés, points empruntés sous verrou ; ordre/identités/charges partagés, annulation et refus libèrent le scratch, aucune recherche/publication |
| Contacts des paires CBS | [contrats](../native/internal/rgn/motion/control/reservation_cbs_pair_contact.h), [géométrie](../native/internal/rgn/motion/control/cbs/pair_geometry.h), [premier contact](../native/internal/rgn/motion/control/cbs/cached_first_contact.h), [témoin](../native/internal/rgn/motion/control/cbs/pair_witness.h), [diagnostic](../native/internal/rgn/motion/control/cbs/pair_contact_diagnostic.h), [enrichissement](../native/internal/rgn/motion/control/cbs/pair_contact_enrichment.h) | Contrats statiques existence/premier contact distincts ; services synchrones empruntés sous verrou, kernels continus/bande partagés, diagnostic chez le consommateur, certificats positifs uniquement |
| Graine et recherche de départ par route | [contrats](../native/internal/rgn/motion/control/reservation_departure_search_contract.h), [graine](../native/internal/rgn/motion/control/departure/conservative_tick_seed.h), [recherche](../native/internal/rgn/motion/control/departure/lazy_route.h), [composition](../native/internal/rgn/motion/control/departure/default_search.h), [catalogue](../native/internal/rgn/motion/control/reservation_departure_search.h) | Contrats statiques consommés : graines par valeur, route/callbacks empruntés synchrones, ordre arrivée/route/tick et ceiling chargés avant acceptation. Précision du quantum certifiée avant raccourci, sinon zéro et scan entièrement facturé ; aucun callback/allocation/identité retenus. Ce kernel est consommé par CBS ; la priorité partage le prédicat physique de repos, sans changer sa règle collective |
| Admission des départs CBS | [contrats](../native/internal/rgn/motion/control/reservation_cbs_departure.h), [service](../native/internal/rgn/motion/control/cbs/earliest_departure.h), [kernel](../native/internal/rgn/motion/control/reservation_departure_search.h), [capacité physique/ordre](../native/internal/rgn/motion/control/reservation_departure_options.h) | Acceptation injectée, minimum inclusif et exclusion stricte, énumération paresseuse partagée ; capacité de route imposée distincte, callbacks empruntés, repos commun à la priorité sans changer sa règle collective |
| Certification des bandes relatives CBS | [contrat](../native/internal/rgn/motion/control/reservation_relative_band_contract.h), [scan exact](../native/internal/rgn/motion/control/relative_bands/exact_contiguous.h), [composition](../native/internal/rgn/motion/control/cbs/band_certification.h), [orchestrateur](../native/internal/rgn/motion/control/reservation_delay_bands.h) | Cache et oracle empruntés synchrones sur domaine relatif admis, indices/routes complets, composante entière contiguë maximale sans combler un départ sûr ; chaque lookup et query physique conserve sa charge. Décision valeur sans PMR/référence retenue ; l’orchestrateur possède le cache et insère uniquement le certificat complet, contrôle/refus sans publication partielle |
| Matrices de différences CBS | [contrats](../native/internal/rgn/motion/control/reservation_difference_bounds_contract.h), [dense](../native/internal/rgn/motion/control/difference_bounds/dense.h), [diagonale implicite](../native/internal/rgn/motion/control/difference_bounds/zero_diagonal.h), [int16 certifié](../native/internal/rgn/motion/control/difference_bounds/bounded_int16.h), [indexation commune](../native/internal/rgn/motion/control/difference_bounds/zero_diagonal_view.h), [composition](../native/internal/rgn/motion/control/cbs/difference_bounds_layout.h), [admission](../native/internal/rgn/motion/control/reservation_difference_constraint_contract.h), [stratégie fermée](../native/internal/rgn/motion/control/difference_bounds/closed_edge_admission.h), [composition admission](../native/internal/rgn/motion/control/cbs/difference_constraint_admission.h), [kernel](../native/internal/rgn/motion/control/reservation_delay_bands.h) | Vues synchrones empruntées, étendue admise avant PMR ; diagonale canonique zéro, stockage signé int16 certifié sur la plage complète ou int64, arithmétique int64 et ordre logique/physique préservés. Lecture immuable et mutation partagent l’indexation ; admission pure chargée avant clone, décision valeur consommée sur parent inchangé/copie exacte, sans callback ni vue retenue. Fermeture et propagation partagées, mêmes contrôles ; sélection une fois par le maximum admis, snapshots immuables possédés par le domaine relatif paramétré, aucun callback/allocation/identité ABI dans les dispositions |
| Composition mémoire CBS | [propriétaire](../native/internal/rgn/motion/control/cbs/search_memory.h), [pic PMR](../native/internal/rgn/framework/memory/peak_budget_memory_resource.h) | Propriétaire RAII stable non copiable/non mobile ; ledgers local/partagé et ressources dans leur ordre de durée de vie, aucun reclaim sous verrou ; mesure du pic générique via `std::pmr::memory_resource`, avant libération du stockage ancien |
| Plancher admissible CBS hérité | [inherited_lower_bound.h](../native/internal/rgn/motion/control/cbs/inherited_lower_bound.h), consommé par [moteur commun](../native/internal/rgn/motion/control/reservation_cbs_search.h) | Contrat de calcul pur sur estimations absolues finies : maximum admissible sur une partition qui raffine le parent ; appliqué avant insertion, clés retenues immuables, objectifs des feuilles exacts. Identité canonique par contraintes/options ; aucun stockage, oracle ou mode ABI ajouté, restartGeneral ne transporte pas le plancher entre domaines |
| Réduction des plages de contact | [contrats](../native/internal/rgn/planning/coordination/reservation_contact_range_contract.h), [plage entière](../native/internal/rgn/planning/coordination/contact_ranges/full_range.h), [fenêtre commune](../native/internal/rgn/planning/coordination/contact_ranges/overlap_window.h), [composition](../native/internal/rgn/planning/coordination/contact_ranges/default_range.h), [index](../native/internal/rgn/planning/coordination/reservation_trajectory_index.h) | Réduction statique synchrone sur fenêtres chronologiques admises ; seuls des enfants existants temporellement disjoints sont écartés, identités conservées, waits/feuilles inchangés. Endpoint/contrôle empruntés, aucun stockage/callback retenu ; chaque descente et paire réduite passent par l’admission partagée. Oracle continu et choix par nombre de segments communs, aucune identité ABI ajoutée |
| Minima de paires CBS | [contrats](../native/internal/rgn/motion/control/reservation_pair_estimate_contract.h), [noyau](../native/internal/rgn/motion/control/cbs/route_pair_minimum.h), [composition](../native/internal/rgn/motion/control/cbs/shared_probe_route_pair_minimum.h), [stockage](../native/internal/rgn/motion/control/cbs/pair_estimate_slots.h), [identité](../native/internal/rgn/motion/control/cbs/pair_query_identity.h), [encodage](../native/internal/rgn/motion/control/cbs/pair_slot_encoding.h) | Oracle ordinaire/primé et stockage sous concepts, consommateur exigeant le contrat de stratégie ; une lecture physique partagée, premier scalaire conservé, complétudes indépendantes. Pool PMR non copiable/non mobile de min(2 048, maximumNodes) slots 64 octets sur Linux x86_64 ; présence séparée des bits du coût, sans sentinelle, accounting par `entryBytes`, snapshot immuable, copies synchrones, masques/ticks complets ; aucun callback retenu ni mode ABI ajouté |
| Sélection des adresses CBS | [contrat](../native/internal/rgn/motion/control/reservation_pair_slot_selection_contract.h), [premier scalaire](../native/internal/rgn/motion/control/cbs/first_scalar_pair_slot.h), [masque complet](../native/internal/rgn/motion/control/cbs/full_mask_pair_slot.h), [composition](../native/internal/rgn/motion/control/cbs/shared_probe_route_pair_minimum.h) | Politique pure statique par valeur, aucun contexte retenu ni allocation ; kernel de hash du framework partagé. Une seule lecture payée/primée, identités/complétudes vérifiées indépendamment des collisions ; choix de stockage privé, aucune identité ABI ajoutée. Deux politiques dans leurs unités, minimum commun ; 5 120 cas et quatre régressions rouge/vert |
| Coûts scalaires de paires CBS | [contrat](../native/internal/rgn/motion/control/reservation_pair_cost_bound_contract.h), [composition](../native/internal/rgn/motion/control/cbs/fixed_route_pair_cost_bound.h), [kernel radial](../native/internal/rgn/motion/control/cbs/radial_pair_exclusion_bound.h), [mémorisation](../native/internal/rgn/motion/control/cbs/memoized_pair_cost_bound.h), [choix canonique](../native/internal/rgn/motion/control/reservation_pair_cost_bounds.h) | Coût d’arrivée avec quantum positif commun, relaxation des trous/exclusions supplémentaires ; complétude distincte de faisabilité globale. Stratégie possédée par valeur, contexte emprunté synchrone ; cache query-local dépendant du concept, première lecture/priming/plafond/annulation communs. Aucun mode public, stockage ou géométrie ajouté ; 64 substitutions/refus et replays exacts |
| Matching de borne CBS | [contrats](../native/internal/rgn/motion/control/reservation_pair_matching_contract.h), [premier positif disjoint](../native/internal/rgn/motion/control/pair_matching/first_positive_disjoint.h), [composition](../native/internal/rgn/motion/control/cbs/pair_matching.h), [consommateur](../native/internal/rgn/motion/control/reservation_cbs_relative_domain.h) | Stratégie injectée, traversée des paires et agrégation disjointe ; candidats/conflicts par contexte partagé, certificats physiques et mutations par oracle emprunté. Résultats normalisés obligent la reprise avant gel des clés ; scratch query-local PMR libéré au retour/refus, aucun callback/état retenu, pas de géométrie recopiée ni mode ABI ajouté |
| Préparation/support des routes CBS | [contrats](../native/internal/rgn/motion/control/reservation_cbs_route_support_contract.h), [collecteur](../native/internal/rgn/motion/control/cbs/complete_route_support.h), [normalisation](../native/internal/rgn/motion/control/cbs/route_support_normalization.h), [minimum unaire](../native/internal/rgn/motion/control/cbs/route_mask_departure.h), [domaine relatif](../native/internal/rgn/motion/control/reservation_cbs_relative_domain.h) | `ReservationCbsDomain::prepare` normalise uniquement les nœuds non admis, clés ensuite immuables ; preuves complètes noPath sur snapshot/fenêtre et départ nul, inconnus conservés. Collecteur fixe 1 024 octets stack, aucun callback/indice/allocator retenu ; réduction stricte puis matching/objectifs communs, refus sans publication, aucun mode ABI ajouté |
| Admissions de recherche CBS | [contrats](../native/internal/rgn/motion/control/reservation_cbs_search_admission.h), [travail](../native/internal/rgn/motion/control/cbs/execution_admission.h), [arrivée](../native/internal/rgn/motion/control/cbs/arrival_objective.h), [points](../native/internal/rgn/motion/control/cbs/point_admission.h) | Concepts exigés par le contexte commun ; contrôles/callback/compteur empruntés, objectif final repos partagé, aucune allocation ni publication ; existence bool/contact optionnel sous le même port sans consommer le temps |
| Projection du suivi de courbe | [trajectory_projection.h](../native/internal/rgn/motion/following/trajectory_projection.h), consommé par `movement_controller.cpp` | Projection continue dans la fenêtre ordonnée, sans allocation ni oracle ; indépendante du rayon d'arrivée, progression monotone portée par le contrôleur |
| Admission physique synchrone ou différée | [avoidance/intents](../native/internal/rgn/motion/avoidance/intents), [contrat public](../native/include/rgn/motion/avoidance/prepared_avoidance_intents.h) | `IntentStep`, `IntentRuntime`, `IPhysicalAvoidanceStep` ; même prévision et certificat final |
| Publication de frame Studio | [runner](../tools/editor/include/rgn_editor/runner) | `FramePublication` conserve les métadonnées visibles ; `RunnerIntentStep` possède, annule et joint le travail natif avant libération. Aucun algorithme de prévision recopié ni pool supplémentaire |
| Monde, terrain et algorithmes de navigation | [world](../native/include/rgn/world), [navigation](../native/include/rgn/navigation), [planning](../native/include/rgn/planning) | Contrats et implémentations restent dans leur domaine propriétaire |

## Adaptateurs et consommateurs

| Besoin | Emplacement |
| --- | --- |
| Binding C et helpers de transport | [Carte FFI](../native/src/ffi/readme.md) : souspackages métier et `ffi/framework/{ownership,transport,execution}` |
| Java : cycle de vie, emprunts, contrôles d'exécution | [runtime](../bindings/java/src/main/java/fr/vriege/rgn/runtime) ; notamment `NativeResource` et `ExecutionControl` |
| Java : allocation et en-têtes ABI | [framework/memory](../bindings/java/src/main/java/fr/vriege/rgn/internal/framework/memory) : `NativeStructures`, sans dépendance aux politiques métier ; garde `java-transport-boundaries` |
| Java : conversions des valeurs métier | Codecs dans `internal/{query,world,ground,surface,engine,motion/{profile,trajectory,control,steering}}` ; géométrie partagée dans `NativeGeometry`. L'ancienne façade `NativeMemory` est supprimée |
| Java : chargement, layouts et ownership des callbacks | [framework](../bindings/java/src/main/java/fr/vriege/rgn/internal/framework) : `loading`, `abi`, `ownership`, `memory`, sans dépendance métier |
| Java : appels FFM | [Carte des 46 familles](../bindings/java/src/main/java/fr/vriege/rgn/internal/calls/README.md) ; bootstrap/statuts/handles partagés dans `calls/runtime/NativeCallContext`, composition typée dans `NativeFunctions` |
| Java : mécanisme d'invocation FFM | [framework/invocation](../bindings/java/src/main/java/fr/vriege/rgn/internal/framework/invocation) : `NativeDowncalls`, signatures et invocation sans dépendance SDK ; erreurs hôtes conservées |
| Java : adaptateurs par fonctionnalité | [internal](../bindings/java/src/main/java/fr/vriege/rgn/internal) : `query`, `planning`, `coordination`, `motion`, `world`, `ground`, `surface`, `engine`, `inspection`, `archive` ; [dépendances autorisées](../bindings/java/internal-packages.json) |
| Studio : écriture atomique JSON | [framework/io](../tools/editor/include/rgn_editor/framework/io), cible `rgn_editor_io` sans modèle ni SDK natif |
| Studio : verdicts et export des rapports | [reporting](../tools/editor/include/rgn_editor/reporting) : valeurs liées sans scène/runner, export séparé comme adaptateur |
| Studio : édition et persistance des scènes | [scene](../tools/editor/include/rgn_editor/scene/README.md), `rgn_editor_scene`, sans Runner/Jolt ; document, édition, historique et codecs sous leur propriétaire |
| Studio : admission des agents | [préparation](../tools/editor/src/runner/preparation/README.md) : orchestration Runner ; observations et admission de modèles sous `actors/runtime`, registre natif partagé |
| Studio : propriétés et états des agents | [actors](../tools/editor/include/rgn_editor/actors) : configuration indépendante de Document ; état sous `runtime` indépendant du Runner |
| Studio : géométrie partagée des corps et objets | [geometry](../tools/editor/include/rgn_editor/geometry), `rgn_editor_geometry` ; primitives sans Document/Runner/acteurs, génération de boîte partagée avec le laboratoire |
| Studio : pinceaux de terrain | [scene/terrain](../tools/editor/include/rgn_editor/scene/terrain), `rgn_editor_terrain_brush` ; contrat de stratégie, table exhaustive, déformation partagée, aucun document retenu |
| Studio : codec et identité canonique des acteurs | [actors/serialization](../tools/editor/include/rgn_editor/actors/serialization) ; partagé entre scènes et continuation, sans dépendance Document/Runner/Jolt |
| Studio : capture de l’historique | [timeline](../tools/editor/include/rgn_editor/timeline) ; `rgn_editor_timeline` lié sans runner, Jolt ni GUI, ownership des snapshots testé |
| Studio : options de vue et catalogue visuel | [view](../tools/editor/include/rgn_editor/view) ; cible `rgn_editor_view` sans Engine/physique/backend graphique |
| Studio : composition du runtime avoidance | [avoidance](../tools/editor/include/rgn_editor/avoidance/README.md), contrat `IAvoidanceRuntime` ; seul l’adaptateur possède le solveur concret |
| Studio : construction de navigation | [navigation](../tools/editor/include/rgn_editor/navigation/README.md) : `INavigationBuilder`, cible sans Document/Runner/Jolt ; Ground, variantes et Volume séparés |
| Studio : caméra | [presentation/camera.h](../tools/editor/include/rgn_editor/presentation/camera.h) : valeurs orbitales et matrices Z-up, sans fenêtre/backend |
| Studio : commandes de sélection | [PointerInput](../tools/editor/include/rgn_editor/viewport/selection.h), `rgn_editor_selection` : `ISelectionHost`, contexte emprunté sans Application/Runner/GUI, commandes propriétaires, substitution et garde transitif |
| Studio : contrôles de viewport | [viewport](../tools/editor/src/viewport/README.md) : étapes UI, contrôles de caméra, gizmo, palette et gestes, sans backend Sokol |
| Studio : backend de viewport | [IViewportRenderer](../tools/editor/include/rgn_editor/rendering/viewport_renderer.h), implémentation [Sokol](../tools/editor/src/viewport/sokol) ; textures empruntées, ressources RAII possédées par Application |
| Studio : recettes de rendu | [rendering](../tools/editor/include/rgn_editor/rendering/README.md) : vues empruntées `ISceneView`, sortie `IRenderSink`, budget/primitives partagés ; sans orchestrateurs ni backend graphique |
| Studio : jobs de préparation | [jobs](../tools/editor/include/rgn_editor/jobs/README.md) : `IScenePreparer`, candidat propriétaire ; publication dans Application |
| Studio : durée de vie d’une tâche différée | [framework/tasks](../tools/editor/include/rgn_editor/framework/tasks) : admission unique, signal partagé, résultat consommé une fois et jointure RAII, sans domaine |
| Studio : stratégies de comportement et géométrie | [actors/behavior](../tools/editor/include/rgn_editor/actors/behavior/README.md), [geometry/primitives](../tools/editor/src/geometry/primitives) |
| Tests et régressions partagés | [development](../tools/test/DEVELOPMENT.md), [framework de régression](../tools/test/NATIVE_REGRESSION.md) |
| Règles de packages et dépendances CMake | [modules](../native/cmake/modules.cmake), [validation](../native/cmake/validate_architecture.cmake) |

Étapes privées de session : [execution](../native/src/engine/session/execution/readme.md).
Le contexte de frame partagé exprime admission/réception/suivi/départ ; actions, modèles,
contrôleurs et réservations restent les contrats de fonctionnalités existants.

Publication corporelle Studio : [contrat acteur](../tools/editor/include/rgn_editor/actors/runtime/motion_publication.h),
cible `rgn_editor_actor_motion` sans Runner/scène/Jolt. Les interfaces natives
portent observation et synchronisation ; la politique de réception reste au Studio.

## Rangement et travail restant

Le framework FFI de transport expose `error_boundary.h` et `structure_access.h`.
Les helpers d'ownership et de copie ne dépendent plus de handles métier. Son test
`ffi-transport` lie l'implémentation d'erreur sans Engine ni bibliothèque native
agrégée ; CMake refuse les dépendances métier dans ses headers. La traduction des
exceptions propres aux backends reste dans l'adaptateur `.cpp`, hors des templates.

Un helper de géométrie reste avec la géométrie ; un helper FFI reste avec le
transport. Les services partagés exposent un contrat et possèdent une responsabilité
nommée. Aucun répertoire `helpers` ou `framework` universel ne remplace ces propriétaires.

Le module technique sépare maintenant mémoire, dispatch, concurrence, hashing
et registres, ainsi que les identifiants et la file prioritaire. Ses dépendances
sont vérifiées et ses headers publics compatibles. Le contrôle coopératif partage
maintenant son mécanisme d’annulation/échéance ; observateurs et statuts restent
dans planning. Les autres responsabilités d’exécution d’Engine restent en revue.

Le header interne FFI central est supprimé : 24 handles répartis par famille,
conversions déclarées dans leurs contrats propres, version et dispatch isolés
des détails métier. Aucun header de remplacement ne réexporte toutes ces familles.

Les 69 anciennes classes à la racine de `internal` ont des propriétaires explicites.
La garde Java refuse les packages non déclarés, les nouvelles dépendances entre
propriétaires et les cycles du graphe autorisé. Ces packages restent non exportés
par JPMS. Les callbacks de requête dépendent du codec géométrique partagé, plus
d'une implémentation de vue de volume.

Les appels Java sont répartis dans 46 familles sans dépendances mutuelles. La
composition ne possède plus de downcalls ; les signatures et handles appartiennent
à leur fonctionnalité. Les gardes de parité parcourent toutes ces unités.

Les frontières extraites de Studio sont contrôlées par `check_studio_boundaries.py`,
y compris les includes locaux indirects. Ces gardes ciblés ne constituent pas
encore une politique de dépendances de tous les packages Studio.

ARCH-001 reste ouvert pour les fichiers Studio encore
à plat, les responsabilités d’Engine et la revue de couverture du kernel
et des dépendances/complexités. Un fichier déplacé ne compte pas comme une
responsabilité découplée ni comme une interface testée.
