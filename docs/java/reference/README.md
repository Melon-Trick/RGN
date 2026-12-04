# Référence Java

Les paquets publics sont listés ci-dessous. Utilisez les types et fabriques exposés dans ces paquets. Les wrappers et les fichiers générés de rgn.internal sont des détails de liaison. Les records transportent les paramètres et les résultats. Les propriétaires natifs demandent souvent une fermeture explicite et un thread propriétaire.

Le cycle conseillé commence par le [DSL](../navigation/README.md), puis l'[exécution](../controle/README.md).

## Diagnostiquer un rapport

| Symptôme | Vérification |
| --- | --- |
| `NO_PATH` | Graphe déclaré épuisé. Vérifier les destinations, l'identité des états, les modèles, supports, variantes et durées réellement proposées. |
| `MISSING_DATA` | Consulter la couverture des sources, la géométrie régionale et la disponibilité des callbacks. |
| `WORK_LIMIT` | Lire le travail consommé et l'étape du refus. Contrôler le coût de la préparation, des expansions, de la copie et des callbacks. |
| `MEMORY_LIMIT` | Identifier la limite spécifique. La mémoire de la recherche, la sortie, le lissage, l'index et le corps du propriétaire sont comptés séparément. |
| `STALE` | Comparer les révisions d'entrée et de sortie, du monde, du modèle et du graphe. Réparer ou rouvrir selon la stabilité canonique. |
| `UNSUPPORTED` | Vérifier les capacités requises et les permissions, par exemple un Volume qui ne fournit pas les raccourcis any-angle. |
| Refus physique | Lire la raison de préparation. Vérifier le sweep, les contacts, les vitesses d'extrémité et la dynamique de votre modèle. |
| Autorité irrésolue | Rechercher la commande pending, comparer les identités de reçu et réconcilier l'effet hôte. |
| `WRONG_THREAD`, `REENTRANT` | Déplacer l'appel vers le thread propriétaire et retirer la réentrée dans le wrapper depuis son callback. |

## Travail, ressources et débogage

Les IDs sont représentés par des `long`. Les IDs documentés comme uint64 gardent les bits. Gardez les octets et crédits dans leurs plages non négatives respectives. Les throws d'argument ou de chargement Java sont distincts des refus de la requête native. Dans les résultats de callback, préservez la cause ou le statut plutôt que de retourner une valeur fictive.

Les plafonds de wire, scratch, sorties, ressources natives et nombre de handles ne comptent pas toute la mémoire JVM. L'hôte doit borner les listes, calculs et allocations qu'il retient. Fermez les handles dans l'ordre retournant les dépendances, en commençant par ce qui travaille encore sur un parent.

Pour analyser une route, journalisez révisions, état de sortie, quantité de phases, coût de recherche, durée, crédits et octets de chaque étape. Pour une route réelle, journalisez aussi commandes, reçus et observations. Comparez la même sélection et les mêmes entrées lors d'une variation de modèle, d'algorithme ou de plafonds. Le [guide de profilage](../../../tools/profiling/README.md) et les [scopes de tests](../../../tools/test/DEVELOPMENT.md) donnent les outils disponibles dans le dépôt.

## Types Java publics

### rgn.coordination

- [CoordinationReplay.java](../../../modules/rgn-java-bindings/src/main/java/rgn/coordination/CoordinationReplay.java)
- [CoordinationSchedule.java](../../../modules/rgn-java-bindings/src/main/java/rgn/coordination/CoordinationSchedule.java)
- [GroupStart.java](../../../modules/rgn-java-bindings/src/main/java/rgn/coordination/GroupStart.java)
- [GroupStop.java](../../../modules/rgn-java-bindings/src/main/java/rgn/coordination/GroupStop.java)
- [PermitProtection.java](../../../modules/rgn-java-bindings/src/main/java/rgn/coordination/PermitProtection.java)
- [PhaseCoordination.java](../../../modules/rgn-java-bindings/src/main/java/rgn/coordination/PhaseCoordination.java)

### rgn.dsl

- [GroundNavigation.java](../../../modules/rgn-java-bindings/src/main/java/rgn/dsl/GroundNavigation.java)
- [GroundProfile.java](../../../modules/rgn-java-bindings/src/main/java/rgn/dsl/GroundProfile.java)
- [MixedNavigation.java](../../../modules/rgn-java-bindings/src/main/java/rgn/dsl/MixedNavigation.java)
- [VolumeNavigation.java](../../../modules/rgn-java-bindings/src/main/java/rgn/dsl/VolumeNavigation.java)

### rgn.geometry

- [Bounds.java](../../../modules/rgn-java-bindings/src/main/java/rgn/geometry/Bounds.java)
- [GeometryException.java](../../../modules/rgn-java-bindings/src/main/java/rgn/geometry/GeometryException.java)
- [PlacementRotation.java](../../../modules/rgn-java-bindings/src/main/java/rgn/geometry/PlacementRotation.java)
- [Rotation.java](../../../modules/rgn-java-bindings/src/main/java/rgn/geometry/Rotation.java)
- [Triangle.java](../../../modules/rgn-java-bindings/src/main/java/rgn/geometry/Triangle.java)
- [Vec3.java](../../../modules/rgn-java-bindings/src/main/java/rgn/geometry/Vec3.java)

### rgn.geometry.ground

- [GroundFrame.java](../../../modules/rgn-java-bindings/src/main/java/rgn/geometry/ground/GroundFrame.java)
- [GroundMesh.java](../../../modules/rgn-java-bindings/src/main/java/rgn/geometry/ground/GroundMesh.java)

### rgn.geometry.volume

- [VolumeGeometry.java](../../../modules/rgn-java-bindings/src/main/java/rgn/geometry/volume/VolumeGeometry.java)
- [VolumeProvider.java](../../../modules/rgn-java-bindings/src/main/java/rgn/geometry/volume/VolumeProvider.java)

### rgn.mission

- [MissionAction.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/MissionAction.java)
- [MissionActionPlan.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/MissionActionPlan.java)
- [MissionActionRun.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/MissionActionRun.java)
- [MissionCondition.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/MissionCondition.java)
- [MissionDecision.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/MissionDecision.java)
- [MissionEvent.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/MissionEvent.java)
- [MissionFact.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/MissionFact.java)
- [MissionInstance.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/MissionInstance.java)
- [MissionStatistics.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/MissionStatistics.java)
- [MissionStatus.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/MissionStatus.java)
- [MissionSubmachine.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/MissionSubmachine.java)
- [MissionValue.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/MissionValue.java)
- [Robot.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/Robot.java)
- [RobotHost.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/RobotHost.java)
- [StateMachine.java](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/StateMachine.java)

### rgn.motion.avoidance

- [AvoidanceSnapshot.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/avoidance/AvoidanceSnapshot.java)
- [AvoidanceTrace.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/avoidance/AvoidanceTrace.java)
- [Contingency.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/avoidance/Contingency.java)
- [NeighborIndex.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/avoidance/NeighborIndex.java)
- [NeighborSnapshot.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/avoidance/NeighborSnapshot.java)
- [SeparationProof.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/avoidance/SeparationProof.java)

### rgn.motion.controls

- [PlanarControls.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/controls/PlanarControls.java)

### rgn.motion.following

- [OrientedFollowing.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/following/OrientedFollowing.java)
- [PathFollowing.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/following/PathFollowing.java)
- [ProfileFollowing.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/following/ProfileFollowing.java)

### rgn.motion.smoothing

- [PlanSmoothing.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/smoothing/PlanSmoothing.java)
- [ProfileSmoothing.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/smoothing/ProfileSmoothing.java)
- [SmoothingMode.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/smoothing/SmoothingMode.java)
- [SmoothingPass.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/smoothing/SmoothingPass.java)
- [SmoothingRegistry.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/smoothing/SmoothingRegistry.java)

### rgn.motion.steering

- [ProfileSteering.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/ProfileSteering.java)
- [Steering.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/Steering.java)
- [SteeringAlgorithm.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/SteeringAlgorithm.java)
- [SteeringChoice.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/SteeringChoice.java)
- [SteeringGuard.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/SteeringGuard.java)
- [SteeringPhase.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/SteeringPhase.java)
- [SteeringProgram.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/SteeringProgram.java)
- [SteeringRecipe.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/SteeringRecipe.java)
- [SteeringRegistry.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/SteeringRegistry.java)
- [SteeringTargets.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/SteeringTargets.java)

### rgn.motion.steering.modes

- [FieldSteering.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/modes/FieldSteering.java)
- [Flock.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/modes/Flock.java)
- [QueueSteering.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/modes/QueueSteering.java)
- [SectionSteering.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/modes/SectionSteering.java)
- [SideSteering.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/modes/SideSteering.java)
- [TrafficSteering.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/modes/TrafficSteering.java)
- [YieldSteering.java](../../../modules/rgn-java-bindings/src/main/java/rgn/motion/steering/modes/YieldSteering.java)

### rgn.movement

- [AnchorValidator.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/AnchorValidator.java)
- [Contact.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/Contact.java)
- [CorridorClearance.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/CorridorClearance.java)
- [CubicMovement.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/CubicMovement.java)
- [EndpointSupport.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/EndpointSupport.java)
- [GravityTransfer.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/GravityTransfer.java)
- [HostMovementModel.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/HostMovementModel.java)
- [MovementCoverage.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/MovementCoverage.java)
- [MovementDescription.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/MovementDescription.java)
- [MovementEngagement.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/MovementEngagement.java)
- [MovementMetric.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/MovementMetric.java)
- [MovementModel.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/MovementModel.java)
- [MovementPhase.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/MovementPhase.java)
- [MovementPoseSampler.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/MovementPoseSampler.java)
- [MovementRefusal.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/MovementRefusal.java)
- [MovementStatus.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/MovementStatus.java)
- [MovementTrajectory.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/MovementTrajectory.java)
- [MovementValidator.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/MovementValidator.java)
- [MovementWorld.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/MovementWorld.java)
- [Observation.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/Observation.java)
- [SampledMovement.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/SampledMovement.java)
- [SampledMovementStep.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/SampledMovementStep.java)
- [State.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/State.java)

### rgn.movement.catalogue

- [MovementCatalogue.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/catalogue/MovementCatalogue.java)

### rgn.movement.preparation

- [MovementEndpointQueries.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/preparation/MovementEndpointQueries.java)
- [MovementPreparation.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/preparation/MovementPreparation.java)
- [MovementSequenceRequest.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/preparation/MovementSequenceRequest.java)
- [PreparationLimits.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/preparation/PreparationLimits.java)
- [PreparationSettings.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/preparation/PreparationSettings.java)
- [PreparedMovement.java](../../../modules/rgn-java-bindings/src/main/java/rgn/movement/preparation/PreparedMovement.java)

### rgn.navigation

- [NavigationOptions.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/NavigationOptions.java)
- [NavigationPlan.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/NavigationPlan.java)

### rgn.navigation.configuration

- [ConfigurationIssue.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/configuration/ConfigurationIssue.java)
- [MovementRequest.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/configuration/MovementRequest.java)
- [NavigationRequest.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/configuration/NavigationRequest.java)
- [NavigationSections.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/configuration/NavigationSections.java)
- [PartialRoutePolicy.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/configuration/PartialRoutePolicy.java)

### rgn.navigation.context

- [AgentPlanRequest.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/context/AgentPlanRequest.java)
- [DestinationRanking.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/context/DestinationRanking.java)
- [NavigationContext.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/context/NavigationContext.java)
- [NavigationSourceComposition.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/context/NavigationSourceComposition.java)

### rgn.navigation.execution

- [MovementExecution.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/execution/MovementExecution.java)
- [NavigationRecovery.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/execution/NavigationRecovery.java)
- [NavigationStop.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/execution/NavigationStop.java)
- [ProfileExecution.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/execution/ProfileExecution.java)

### rgn.navigation.field

- [DestinationField.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/field/DestinationField.java)
- [DestinationTable.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/field/DestinationTable.java)

### rgn.navigation.ground

- [GroundHost.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/ground/GroundHost.java)
- [GroundPlanner.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/ground/GroundPlanner.java)
- [GroundProfileHandle.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/ground/GroundProfileHandle.java)
- [GroundRequest.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/ground/GroundRequest.java)
- [GroundSampling.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/ground/GroundSampling.java)
- [GroundSamplingProvider.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/ground/GroundSamplingProvider.java)
- [GroundSession.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/ground/GroundSession.java)

### rgn.navigation.mixed

- [MixedPlanner.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/mixed/MixedPlanner.java)
- [MixedRequest.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/mixed/MixedRequest.java)
- [MixedSession.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/mixed/MixedSession.java)

### rgn.navigation.profile

- [NavigationProfile.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/profile/NavigationProfile.java)
- [ProfileComposition.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/profile/ProfileComposition.java)

### rgn.navigation.regional

- [RegionalGeometry.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/regional/RegionalGeometry.java)
- [RegionalMovementReference.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/regional/RegionalMovementReference.java)
- [RegionalRefinement.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/regional/RegionalRefinement.java)
- [RegionalRefinementInput.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/regional/RegionalRefinementInput.java)
- [RegionalRoute.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/regional/RegionalRoute.java)
- [RegionalStreaming.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/regional/RegionalStreaming.java)
- [RegionalWorld.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/regional/RegionalWorld.java)

### rgn.navigation.search

- [CorridorObjective.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/CorridorObjective.java)
- [CorridorPreference.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/CorridorPreference.java)
- [CorridorSelection.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/CorridorSelection.java)
- [IncrementalQuery.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/IncrementalQuery.java)
- [IncrementalRegistry.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/IncrementalRegistry.java)
- [IncrementalStrategy.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/IncrementalStrategy.java)
- [ProfileRouting.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/ProfileRouting.java)
- [RevisableSearchGraph.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/RevisableSearchGraph.java)
- [SampledSearchRequest.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/SampledSearchRequest.java)
- [SearchChanges.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/SearchChanges.java)
- [SearchQuery.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/SearchQuery.java)
- [SearchRegistry.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/SearchRegistry.java)
- [SearchSpace.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/SearchSpace.java)
- [SearchStrategy.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/search/SearchStrategy.java)

### rgn.navigation.session

- [NavigationSession.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/session/NavigationSession.java)

### rgn.navigation.source

- [MovementSource.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/source/MovementSource.java)

### rgn.navigation.volume

- [VolumeHost.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/volume/VolumeHost.java)
- [VolumePlanner.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/volume/VolumePlanner.java)
- [VolumeRequest.java](../../../modules/rgn-java-bindings/src/main/java/rgn/navigation/volume/VolumeRequest.java)

### rgn.runtime

- [RgnRuntime.java](../../../modules/rgn-java-bindings/src/main/java/rgn/runtime/RgnRuntime.java)

### rgn.support

- [QueryContext.java](../../../modules/rgn-java-bindings/src/main/java/rgn/support/QueryContext.java)
- [Revision.java](../../../modules/rgn-java-bindings/src/main/java/rgn/support/Revision.java)
- [Status.java](../../../modules/rgn-java-bindings/src/main/java/rgn/support/Status.java)
