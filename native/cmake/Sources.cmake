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
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Volume/Volume.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Volume/VolumeBuilder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Volume/VolumeBuildRegion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Streaming/NavigationChunk.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Streaming/NavigationChunkBuilder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Streaming/NavigationChunkIncrementalBuilder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationDynamicOcclusion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationReferenceFrameSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationResolutionSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/SurfaceNavigationRuntime.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Volume/VolumeBuildSettings.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Foundation/NavigationTypes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Foundation/NavigationShape.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Foundation/NavigationTransform.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Spatial/SpatialMath.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Volume/VolumeMutation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Persistence/VolumeArchiveCodec.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Query/VolumeReachability.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Query/NavigationSpatialQuery.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Query/VolumeTraversalQuery.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Geometry/TriangleBoxIntersection.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Topology/VolumeRegionMatrix.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Topology/NavigationConnectivityGraph.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/AgentProfile.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/AgentRoutePlanner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/AgentRouting/AgentRoutePolicyCompiler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationActionSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/MovementController.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/Motion/NavigationMotionModel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Observability/NavigationDiagnostics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationModifierSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationNavigator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/Navigator/NavigatorQueryPipeline.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/Navigator/NavigatorStateMachine.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationQueryScheduler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/QueryScheduler/NavigationQueryControlBlock.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/QueryScheduler/NavigationQueryExecutor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/QueryScheduler/NavigationQueryHandle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/QueryScheduler/NavigationQueryMetrics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/QueryScheduler/NavigationQueryQueue.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/Streaming/ChunkWorldAssembler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationSnapshot.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationStreamingSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/NavigationWorldArchive.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/VolumeRegistry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Runtime/WorldState.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Providers/INavigationProvider.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Providers/NavigationTransitionGenerator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Providers/NavigationKinematicLinkGenerator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Providers/MultiDomainPlanner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Providers/MultiDomain/MultiDomainGraph.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Providers/MultiDomain/MultiDomainPathAssembler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Providers/MultiDomain/MultiDomainRouteSearch.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Providers/MultiDomain/MultiDomainStore.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/NavigationPath.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/QueryOptions.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/PathQueryEngine.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/PathComposer.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/NavigationPlanner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Queries/NavigationReachabilityQuery.cpp"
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
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Surface/SurfaceGeometry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Surface/SurfaceGraphBuilder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Surface/SurfaceNavigationProvider.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Surface/SurfacePathfinder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Tactical/NavigationTacticalDataConverter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Tactical/NavigationTacticalReasoning.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Trajectory/NavigationTrajectory.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Trajectory/NavigationTrajectoryTracker.cpp")

# Keep one explicit manifest, then classify every owned source exactly once.
# An unclassified source is an architecture error rather than an implicit
# addition to the product facade.
set(BEYONDTHESTARS_NATIVE_FOUNDATION_SOURCES)
set(BEYONDTHESTARS_NATIVE_WORLD_SOURCES)
set(BEYONDTHESTARS_NATIVE_PLANNING_SOURCES)
set(BEYONDTHESTARS_NATIVE_PROVIDER_SOURCES)
set(BEYONDTHESTARS_NATIVE_RUNTIME_SOURCES)
set(BEYONDTHESTARS_NATIVE_OBSERVABILITY_SOURCES)
set(BEYONDTHESTARS_NATIVE_C_API_SOURCES)

foreach(source IN LISTS BEYONDTHESTARS_NATIVE_CORE_SOURCES)
    if(source MATCHES "/src/NativeApi\\.cpp$")
        list(APPEND BEYONDTHESTARS_NATIVE_C_API_SOURCES "${source}")
    elseif(source MATCHES "/src/Navigation/Foundation/")
        list(APPEND BEYONDTHESTARS_NATIVE_FOUNDATION_SOURCES "${source}")
    elseif(source MATCHES "/src/Navigation/(Clearance|Geometry|Hierarchy|Persistence|Query|Raycasting|Spatial|Streaming|Topology|Volume)/")
        list(APPEND BEYONDTHESTARS_NATIVE_WORLD_SOURCES "${source}")
    elseif(source MATCHES "/src/Navigation/(Pathfinding|Semantic|Tactical|Trajectory)/")
        list(APPEND BEYONDTHESTARS_NATIVE_PLANNING_SOURCES "${source}")
    elseif(source MATCHES "/src/Navigation/(Providers|Surface)/")
        list(APPEND BEYONDTHESTARS_NATIVE_PROVIDER_SOURCES "${source}")
    elseif(source MATCHES "/src/Navigation/(Events|Runtime)/")
        list(APPEND BEYONDTHESTARS_NATIVE_RUNTIME_SOURCES "${source}")
    elseif(source MATCHES "/src/Navigation/Observability/")
        list(APPEND BEYONDTHESTARS_NATIVE_OBSERVABILITY_SOURCES "${source}")
    else()
        message(FATAL_ERROR "Unclassified native source: ${source}")
    endif()
endforeach()

set(BEYONDTHESTARS_NATIVE_REGISTRY_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Registry/NavigationMotionModelRegistry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Registry/NavigationPlannerRegistry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Registry/NavigationPolicyRegistries.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Registry/NavigationProviderRegistry.cpp")

set(BEYONDTHESTARS_NATIVE_PLANNING_PIPELINE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Planning/CompiledQueryPipeline.cpp")

set(BEYONDTHESTARS_NATIVE_PLUGIN_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Plugins/NavigationPluginHost.cpp")

set(BEYONDTHESTARS_NATIVE_AVOIDANCE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Avoidance/ContextSteering.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Avoidance/LocalAvoidance.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Avoidance/Steering/SteeringNeighbourhoodBuilder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Avoidance/Steering/SteeringRecoveryIntegrator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Avoidance/Steering/SteeringVelocitySolver.cpp")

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
