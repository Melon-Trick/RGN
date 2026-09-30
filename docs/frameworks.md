# Carte des frameworks et helpers du projet

Point d'entrée pour trouver un contrat, un service partagé ou son adaptateur.
Cette carte décrit les emplacements réels, pas une certification de conformité.
Les règles permanentes sont dans [CODE_REVIEW.md](../CODE_REVIEW.md).

## Fondations et services natifs

Les contrats publics sont sous `native/include/beyond_the_stars`, les helpers
privés sous `native/internal/beyond_the_stars`, les implémentations sous
`native/src`. Ces trois arbres suivent les mêmes propriétaires de fonctionnalités.

| Besoin | Emplacement actuel | Point d'entrée |
| --- | --- | --- |
| Identifiants, générations, unités et valeurs communes | [navigation/foundation](../native/include/beyond_the_stars/navigation/foundation) | `navigation_identifier.h`, `navigation_types.h`, `generational_handle.h` |
| Budgets mémoire et ownership des allocations | [foundation/memory](../native/include/beyond_the_stars/navigation/foundation/memory), [helpers privés](../native/internal/beyond_the_stars/navigation/foundation/memory) | `RetainedMemoryBudget`, `OwnedBudgetMemoryResource` |
| Catalogue immuable de stratégies | [static_algorithm_table.h](../native/internal/beyond_the_stars/navigation/foundation/static_algorithm_table.h) | `StaticAlgorithmTable` ; partagé par les stratégies natives et Studio |
| Workers, ordonnancement et retrait des tâches | [engine/scheduling](../native/internal/beyond_the_stars/engine/scheduling), [contrat public](../native/include/beyond_the_stars/engine/scheduling) | `PriorityWorkQueue`, `NavigationQueryScheduler` |
| Registres typés et handles à génération | [engine/registry](../native/include/beyond_the_stars/engine/registry), [mécanismes privés](../native/internal/beyond_the_stars/engine/registry) | `SlotRegistry`, registres de providers/politiques/modèles |
| Configuration chaînée | [engine/configuration](../native/include/beyond_the_stars/engine/configuration) | Setups typés ; valeurs par défaut dans [config](../config/navigation.schema.json) |
| Contrats de requête et contrôle d'exécution | [planning/core](../native/include/beyond_the_stars/planning/core) | Providers, planners, budgets et interruption |
| Réservations et coordination | [planning/coordination](../native/include/beyond_the_stars/planning/coordination), [motion/control](../native/include/beyond_the_stars/motion/control) | Planification, certification puis exécution physiques |
| Admission physique synchrone ou différée | [avoidance/intents](../native/internal/beyond_the_stars/motion/avoidance/intents), [contrat public](../native/include/beyond_the_stars/motion/avoidance/prepared_avoidance_intents.h) | `IntentStep`, `IntentRuntime`, `IPhysicalAvoidanceStep` ; même prévision et certificat final |
| Publication de frame Studio | [runner](../tools/editor/include/bts_editor/runner) | `FramePublication` conserve les métadonnées visibles ; `RunnerIntentStep` possède, annule et joint le travail natif avant libération. Aucun algorithme de prévision recopié ni pool supplémentaire |
| Monde, terrain et algorithmes de navigation | [world](../native/include/beyond_the_stars/world), [navigation](../native/include/beyond_the_stars/navigation), [planning](../native/include/beyond_the_stars/planning) | Contrats et implémentations restent dans leur domaine propriétaire |

## Adaptateurs et consommateurs

| Besoin | Emplacement |
| --- | --- |
| Binding C et helpers de transport | [Carte FFI](../native/src/ffi/readme.md) : souspackages métier et `ffi/framework/{ownership,transport,execution}` |
| Java : cycle de vie, emprunts, contrôles d'exécution | [runtime](../bindings/java/src/main/java/fr/vriege/beyondthestar/runtime) ; notamment `NativeResource` et `ExecutionControl` |
| Java : allocation et en-têtes ABI | [framework/memory](../bindings/java/src/main/java/fr/vriege/beyondthestar/internal/framework/memory) : `NativeStructures`, sans dépendance aux politiques métier ; garde `java-transport-boundaries` |
| Java : conversions des valeurs métier | Codecs dans `internal/{query,world,ground,surface,engine,motion/{profile,trajectory,control,steering}}` ; géométrie partagée dans `NativeGeometry`. L'ancienne façade `NativeMemory` est supprimée |
| Java : chargement, layouts et ownership des callbacks | [framework](../bindings/java/src/main/java/fr/vriege/beyondthestar/internal/framework) : `loading`, `abi`, `ownership`, `memory`, sans dépendance métier |
| Java : appels FFM | [Carte des 46 familles](../bindings/java/src/main/java/fr/vriege/beyondthestar/internal/calls/README.md) ; bootstrap/statuts/handles partagés dans `calls/runtime/NativeCallContext`, composition typée dans `NativeFunctions` |
| Java : mécanisme d'invocation FFM | [framework/invocation](../bindings/java/src/main/java/fr/vriege/beyondthestar/internal/framework/invocation) : `NativeDowncalls`, signatures et invocation sans dépendance SDK ; erreurs hôtes conservées |
| Java : adaptateurs par fonctionnalité | [internal](../bindings/java/src/main/java/fr/vriege/beyondthestar/internal) : `query`, `planning`, `coordination`, `motion`, `world`, `ground`, `surface`, `engine`, `inspection`, `archive` ; [dépendances autorisées](../bindings/java/internal-packages.json) |
| Studio : jobs de scène et runner GUI/headless | [scene_job.cpp](../tools/editor/src/scene_job.cpp), [sources Studio](../tools/editor/src) |
| Studio : stratégies de comportement et géométrie | [behavior](../tools/editor/src/behavior), [scene_geometry](../tools/editor/src/scene_geometry) |
| Tests et régressions partagés | [development](../tools/test/DEVELOPMENT.md), [framework de régression](../tools/test/NATIVE_REGRESSION.md) |
| Règles de packages et dépendances CMake | [modules](../native/cmake/modules.cmake), [validation](../native/cmake/validate_architecture.cmake) |

## Rangement et travail restant

Le framework FFI de transport expose `error_boundary.h` et `structure_access.h`.
Les helpers d'ownership et de copie ne dépendent plus de handles métier. Son test
`ffi-transport` lie l'implémentation d'erreur sans Engine ni bibliothèque native
agrégée ; CMake refuse les dépendances métier dans ses headers. La traduction des
exceptions propres aux backends reste dans l'adaptateur `.cpp`, hors des templates.

Un helper de géométrie reste avec la géométrie ; un helper FFI reste avec le
transport. Les services partagés exposent un contrat et possèdent une responsabilité
nommée. Aucun répertoire `helpers` ou `framework` universel ne remplace ces propriétaires.

Le futur regroupement des primitives techniques natives sous `framework` doit
séparer mémoire, dispatch, concurrence et registres, avec dépendances vérifiées.
Il faut auparavant distinguer les primitives génériques des types de navigation
encore mêlés à `navigation/foundation`, et traiter la compatibilité des headers publics.
Cette extraction n'est pas livrée par le rangement FFI.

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

ARCH-001 reste ouvert pour les fichiers Studio encore
à plat, l'extraction du kernel technique
et l'audit des dépendances/complexités. Un fichier déplacé ne compte pas comme une
responsabilité découplée ni comme une interface testée.
