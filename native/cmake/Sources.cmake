include_guard(GLOBAL)

# Headers are registered as target sources so IDEs such as CLion can associate
# every file with the native target. CONFIGURE_DEPENDS keeps this IDE manifest
# current when a header is added without using a glob for compiled sources.
file(GLOB_RECURSE BEYONDTHESTARS_NATIVE_PUBLIC_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")
file(GLOB_RECURSE BEYONDTHESTARS_NATIVE_INTERNAL_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/internal/*.h")
set(BEYONDTHESTARS_NATIVE_CORE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/NativeApi.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Events/NavigationEventStream.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Geometry/TriangleSoup.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Clearance/DistancePropagation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Clearance/VolumeClearanceField.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Hierarchy/VolumeHierarchy.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Navigation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Volume/Volume.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Volume/VolumeBuilder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Volume/VolumeBuildRegion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Streaming/NavigationChunk.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/NavigationDynamicOcclusion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/NavigationSettings.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/NavigationTypes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/NavigationUtils.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/NavigationVolumeIDSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Volume/VolumeMutation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Persistence/VolumeArchiveCodec.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Query/VolumeReachability.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Query/VolumeTraversalQuery.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/TriBoxOverlap.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/VolumeRegionMatrix.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/AgentProfile.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationActionSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/MovementController.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationConnectivityGraph.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationDiagnostics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationModifierSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationNavigator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationQueryScheduler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationSnapshot.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationStreamingSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationWorldArchive.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/UnifiedNavigationSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/VolumeRegistry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/WorldManifest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Providers/INavigationProvider.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Providers/MultiDomainPlanner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/INavigationPathfinder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/NavigationPath.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/QueryOptions.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/PathQueryEngine.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/PathComposer.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/NavigationPathCoordinator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/NavigationPathLibrary.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/NavigationVolumePathfinder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Dynamic/NavigationDynamicReplanner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Following/NavigationPathFollower.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/PathQuery.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/HierarchyCorridor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/SearchCost.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/SearchContext.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/PathReconstruction.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/KinematicState.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/KinematicMotion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/KinematicSearchContext.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/KinematicPathReconstruction.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/SearchStrategy.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationAStar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationThetaStar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationLazyThetaStar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationKinematicAStar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationPathHeuristicCalculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationPathTraversalCostCalculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationQueryFilter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/PostProcessing/NavigationPathPostProcessor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/PostProcessing/PathAnnotationStages.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/PostProcessing/PathOptimizationStages.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/PostProcessing/PathSegmentEvaluator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Raycasting/NavigationRaycaster.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Raycasting/NavigationMultiChunkRaycaster.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Raycasting/NavigationMultiChunkConeCaster.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Semantic/NavigationSemantic.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Surface/SurfaceNavigationProvider.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Tactical/NavigationTacticalDataConverter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Tactical/NavigationTacticalReasoning.cpp")

set(BEYONDTHESTARS_NATIVE_REGISTRY_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Registry/NavigationPlannerRegistry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Registry/NavigationPolicyRegistries.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Registry/NavigationProviderRegistry.cpp")

set(BEYONDTHESTARS_NATIVE_PLANNING_PIPELINE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Planning/CompiledQueryPipeline.cpp")

set(BEYONDTHESTARS_NATIVE_AVOIDANCE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Avoidance/ContextSteering.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Avoidance/LocalAvoidance.cpp")

set(BEYONDTHESTARS_NATIVE_RECIPROCAL_AVOIDANCE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Avoidance/Reciprocal/Agent.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Avoidance/Reciprocal/KdTree.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Avoidance/Reciprocal/Plane.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Avoidance/Reciprocal/ReciprocalSimulator.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Avoidance/Reciprocal/Vector3.cc")

set(BEYONDTHESTARS_NATIVE_GROUND_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/GroundNavigationProvider.cpp")

set(BEYONDTHESTARS_NATIVE_GROUND_INTERNAL_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Query/GroundQueryAllocation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Query/GroundQueryAssertions.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Query/GroundQueryCommon.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Query/GroundQueryMesh.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Query/GroundQueryMeshBuilder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Query/GroundQuery.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Query/GroundQueryNode.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Build/GroundBuilder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Build/GroundBuilderAllocation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Build/GroundBuilderAreas.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Build/GroundBuilderAssertions.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Build/GroundBuilderContours.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Build/GroundBuilderFilters.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Build/GroundBuilderLayers.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Build/GroundBuilderMesh.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Build/GroundBuilderMeshDetail.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Build/GroundBuilderRasterization.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/Build/GroundBuilderRegions.cpp")
