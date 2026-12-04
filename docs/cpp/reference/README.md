# Référence C++

Les en-têtes publics sont sous `include/rgn/`. La cible `RGN::Kernel` propage leurs dépendances CMake. Les en-têtes de `detail/` et les sources de chaque algorithme restent des détails internes. Les méthodes virtuelles décrivent les rôles hôte, tandis que les builders publient les propriétaires après validation.

Le cycle courant part du [DSL](../navigation/README.md) et termine dans l'[autorité d'exécution](../controle/README.md).

## Diagnostiquer un rapport

| Symptôme | Vérification |
| --- | --- |
| `noPath` | Graphe déclaré épuisé. Vérifier les destinations, l'identité des états, les modèles, supports, variantes et durées réellement proposées. |
| `missingData` | Consulter la couverture des sources, la géométrie régionale et la disponibilité des callbacks. |
| `workLimit` | Lire le travail consommé et l'étape du refus. Contrôler le coût de la préparation, des expansions, de la copie et des callbacks. |
| `memoryLimit` | Identifier la limite spécifique. La mémoire de la recherche, la sortie, le lissage, l'index et le corps du propriétaire sont comptés séparément. |
| `stale` | Comparer les révisions d'entrée et de sortie, du monde, du modèle et du graphe. Réparer ou rouvrir selon la stabilité canonique. |
| `unsupported` | Vérifier les capacités requises et les permissions, par exemple un Volume qui ne fournit pas les raccourcis any-angle. |
| Refus physique | Lire la raison de préparation. Vérifier le sweep, les contacts, les vitesses d'extrémité et la dynamique de votre modèle. |
| Autorité irrésolue | Rechercher la commande pending, comparer les identités de reçu et réconcilier l'effet hôte. |
| Croissance des octets retenus | Examiner ressources PMR, phases, taille des fenêtres et propriétaires vivants. Les plafonds de scratch et de résidence sont indépendants. |

## Travail, ressources et débogage

Un `WorkBudget` cumule les crédits d'une tentative. Une avance reçoit au plus une quantité d'itérations selon l'API, et n'installe pas de nouveau grant. Les plafonds portent sur des ressources distinctes. `QuotaResource` compte les allocations qui lui sont adressées. La pile, les ressources héritées et les allocations de callbacks externes nécessitent leurs propres mesures.

Le terme emprunt signifie que le propriétaire de la donnée doit rester actif et garantir une révision cohérente. Un `std::span` ne retient pas sa collection. Une ressource PMR doit vivre jusqu'à la libération de tous les résultats et snapshots dépendants. Les surcharges avec `shared_ptr` capturent les propriétaires documentés afin de partager les données sans dupliquer leurs octets.

Pour analyser une route, journalisez révisions, état de sortie, quantité de phases, coût de recherche, durée, crédits et octets de chaque étape. Pour une route réelle, journalisez aussi commandes, reçus et observations. Comparez la même sélection et les mêmes entrées lors d'une variation de modèle, d'algorithme ou de plafonds. Le [guide de profilage](../../../tools/profiling/README.md) et les [scopes de tests](../../../tools/test/DEVELOPMENT.md) donnent les outils disponibles dans le dépôt.

## En-têtes C++

### rgn/mission

- [action.h](../../../modules/rgn-kernel/include/rgn/mission/action.h)
- [condition.h](../../../modules/rgn-kernel/include/rgn/mission/condition.h)
- [decision.h](../../../modules/rgn-kernel/include/rgn/mission/decision.h)
- [robot.h](../../../modules/rgn-kernel/include/rgn/mission/robot.h)
- [state_machine.h](../../../modules/rgn-kernel/include/rgn/mission/state_machine.h)
- [submachine.h](../../../modules/rgn-kernel/include/rgn/mission/submachine.h)

### rgn/motion

- [avoidance.h](../../../modules/rgn-kernel/include/rgn/motion/avoidance.h)
- [coordination.h](../../../modules/rgn-kernel/include/rgn/motion/coordination.h)
- [flock.h](../../../modules/rgn-kernel/include/rgn/motion/flock.h)
- [formation.h](../../../modules/rgn-kernel/include/rgn/motion/formation.h)
- [neighbor_validation.h](../../../modules/rgn-kernel/include/rgn/motion/neighbor_validation.h)
- [neighborhood.h](../../../modules/rgn-kernel/include/rgn/motion/neighborhood.h)
- [passing_side.h](../../../modules/rgn-kernel/include/rgn/motion/passing_side.h)
- [queue.h](../../../modules/rgn-kernel/include/rgn/motion/queue.h)
- [smoothing.h](../../../modules/rgn-kernel/include/rgn/motion/smoothing.h)
- [steering.h](../../../modules/rgn-kernel/include/rgn/motion/steering.h)
- [steering_field.h](../../../modules/rgn-kernel/include/rgn/motion/steering_field.h)
- [steering_guard.h](../../../modules/rgn-kernel/include/rgn/motion/steering_guard.h)
- [steering_program.h](../../../modules/rgn-kernel/include/rgn/motion/steering_program.h)
- [steering_recipe.h](../../../modules/rgn-kernel/include/rgn/motion/steering_recipe.h)
- [steering_section.h](../../../modules/rgn-kernel/include/rgn/motion/steering_section.h)
- [surface_steering.h](../../../modules/rgn-kernel/include/rgn/motion/surface_steering.h)
- [traffic_steering.h](../../../modules/rgn-kernel/include/rgn/motion/traffic_steering.h)
- [yield.h](../../../modules/rgn-kernel/include/rgn/motion/yield.h)

### rgn/movement

- [anchor_boundary.h](../../../modules/rgn-kernel/include/rgn/movement/anchor_boundary.h)
- [endpoint_trajectory.h](../../../modules/rgn-kernel/include/rgn/movement/endpoint_trajectory.h)
- [engagement.h](../../../modules/rgn-kernel/include/rgn/movement/engagement.h)
- [movement.h](../../../modules/rgn-kernel/include/rgn/movement/movement.h)
- [movement_builder.h](../../../modules/rgn-kernel/include/rgn/movement/movement_builder.h)
- [movement_catalogue.h](../../../modules/rgn-kernel/include/rgn/movement/movement_catalogue.h)
- [movement_sequence.h](../../../modules/rgn-kernel/include/rgn/movement/movement_sequence.h)
- [sampled_movement.h](../../../modules/rgn-kernel/include/rgn/movement/sampled_movement.h)

### rgn/navigation

- [configuration.h](../../../modules/rgn-kernel/include/rgn/navigation/configuration.h)
- [coordination.h](../../../modules/rgn-kernel/include/rgn/navigation/coordination.h)
- [coordination_permit.h](../../../modules/rgn-kernel/include/rgn/navigation/coordination_permit.h)
- [coordination_replay.h](../../../modules/rgn-kernel/include/rgn/navigation/coordination_replay.h)
- [domain.h](../../../modules/rgn-kernel/include/rgn/navigation/domain.h)
- [execution.h](../../../modules/rgn-kernel/include/rgn/navigation/execution.h)
- [execution_release.h](../../../modules/rgn-kernel/include/rgn/navigation/execution_release.h)
- [movement_selection.h](../../../modules/rgn-kernel/include/rgn/navigation/movement_selection.h)
- [navigation.h](../../../modules/rgn-kernel/include/rgn/navigation/navigation.h)
- [path_following.h](../../../modules/rgn-kernel/include/rgn/navigation/path_following.h)
- [profile.h](../../../modules/rgn-kernel/include/rgn/navigation/profile.h)
- [regional_route.h](../../../modules/rgn-kernel/include/rgn/navigation/regional_route.h)
- [source_composition.h](../../../modules/rgn-kernel/include/rgn/navigation/source_composition.h)
- [steering_configuration.h](../../../modules/rgn-kernel/include/rgn/navigation/steering_configuration.h)
- [steering_execution.h](../../../modules/rgn-kernel/include/rgn/navigation/steering_execution.h)
- [waypoint_cursor.h](../../../modules/rgn-kernel/include/rgn/navigation/waypoint_cursor.h)

### rgn/planning

- [coordination_schedule.h](../../../modules/rgn-kernel/include/rgn/planning/coordination_schedule.h)
- [cubic_movement_source.h](../../../modules/rgn-kernel/include/rgn/planning/cubic_movement_source.h)
- [declared_movement_source.h](../../../modules/rgn-kernel/include/rgn/planning/declared_movement_source.h)
- [destination_field.h](../../../modules/rgn-kernel/include/rgn/planning/destination_field.h)
- [destination_ranking.h](../../../modules/rgn-kernel/include/rgn/planning/destination_ranking.h)
- [ground_movement.h](../../../modules/rgn-kernel/include/rgn/planning/ground_movement.h)
- [ground_search.h](../../../modules/rgn-kernel/include/rgn/planning/ground_search.h)
- [incremental_search.h](../../../modules/rgn-kernel/include/rgn/planning/incremental_search.h)
- [joined_movement.h](../../../modules/rgn-kernel/include/rgn/planning/joined_movement.h)
- [movement_graph.h](../../../modules/rgn-kernel/include/rgn/planning/movement_graph.h)
- [movement_route.h](../../../modules/rgn-kernel/include/rgn/planning/movement_route.h)
- [movement_search.h](../../../modules/rgn-kernel/include/rgn/planning/movement_search.h)
- [regional_geometry.h](../../../modules/rgn-kernel/include/rgn/planning/regional_geometry.h)
- [regional_geometry_cache.h](../../../modules/rgn-kernel/include/rgn/planning/regional_geometry_cache.h)
- [regional_geometry_provider.h](../../../modules/rgn-kernel/include/rgn/planning/regional_geometry_provider.h)
- [regional_geometry_streaming.h](../../../modules/rgn-kernel/include/rgn/planning/regional_geometry_streaming.h)
- [regional_movement.h](../../../modules/rgn-kernel/include/rgn/planning/regional_movement.h)
- [regional_route.h](../../../modules/rgn-kernel/include/rgn/planning/regional_route.h)
- [regional_route_search.h](../../../modules/rgn-kernel/include/rgn/planning/regional_route_search.h)
- [search.h](../../../modules/rgn-kernel/include/rgn/planning/search.h)
- [search_change_page.h](../../../modules/rgn-kernel/include/rgn/planning/search_change_page.h)
- [search_graph.h](../../../modules/rgn-kernel/include/rgn/planning/search_graph.h)
- [search_registry.h](../../../modules/rgn-kernel/include/rgn/planning/search_registry.h)
- [search_shortcut.h](../../../modules/rgn-kernel/include/rgn/planning/search_shortcut.h)
- [volume_movement.h](../../../modules/rgn-kernel/include/rgn/planning/volume_movement.h)
- [volume_search.h](../../../modules/rgn-kernel/include/rgn/planning/volume_search.h)

### rgn/support

- [interval_arithmetic.h](../../../modules/rgn-kernel/include/rgn/support/interval_arithmetic.h)
- [quota_resource.h](../../../modules/rgn-kernel/include/rgn/support/quota_resource.h)
- [shared_resource_allocator.h](../../../modules/rgn-kernel/include/rgn/support/shared_resource_allocator.h)
- [source_revision.h](../../../modules/rgn-kernel/include/rgn/support/source_revision.h)
- [work_budget.h](../../../modules/rgn-kernel/include/rgn/support/work_budget.h)
- [work_context.h](../../../modules/rgn-kernel/include/rgn/support/work_context.h)

### rgn

- [version.h.in](../../../modules/rgn-kernel/include/rgn/version.h.in)

### rgn/world

- [cardinal_rotation.h](../../../modules/rgn-kernel/include/rgn/world/cardinal_rotation.h)
- [geometry.h](../../../modules/rgn-kernel/include/rgn/world/geometry.h)
- [ground.h](../../../modules/rgn-kernel/include/rgn/world/ground.h)
- [planar_controls.h](../../../modules/rgn-kernel/include/rgn/world/planar_controls.h)
- [rigid_rotation.h](../../../modules/rgn-kernel/include/rgn/world/rigid_rotation.h)
- [volume.h](../../../modules/rgn-kernel/include/rgn/world/volume.h)
