include_guard(GLOBAL)

# Headers are registered as target sources so IDEs such as CLion can associate
# every file with the native target. CONFIGURE_DEPENDS keeps this IDE manifest
# current when a header is added without using a glob for compiled sources.
file(GLOB_RECURSE BEYONDTHESTARS_NATIVE_PUBLIC_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")
file(GLOB_RECURSE BEYONDTHESTARS_NATIVE_INTERNAL_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/internal/*.h")
file(GLOB_RECURSE BEYONDTHESTARS_NATIVE_SPATIAL_BACKEND_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/spatial/include/*.h")
file(GLOB_RECURSE BEYONDTHESTARS_NATIVE_DISTANCE_BACKEND_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/distance/include/*.h")
file(GLOB_RECURSE BEYONDTHESTARS_NATIVE_AVOIDANCE_BACKEND_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/avoidance/include/*.h")
file(GLOB_RECURSE BEYONDTHESTARS_NATIVE_GROUND_BACKEND_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/build/include/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/query/include/*.h")

set(BEYONDTHESTARS_NATIVE_CORE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/NativeApi.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Events/NavigationEventStream.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Geometry/TriangleSoup.cpp"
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
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/PathComposer.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/NavigationPathCoordinator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/NavigationPathLibrary.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Core/NavigationVolumePathfinder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Dynamic/NavigationDynamicReplanner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Following/NavigationPathFollower.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationSearchInternal.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationAStar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationThetaStar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationLazyThetaStar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationKinematicAStar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationPathHeuristicCalculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationPathTraversalCostCalculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Search/NavigationQueryFilter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Utils/NavigationPathSmoothing.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Pathfinding/Utils/NavigationPathPostProcessor.cpp"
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

set(BEYONDTHESTARS_NATIVE_DISTANCE_BACKEND_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/distance/src/DistancePropagation.cpp")

set(BEYONDTHESTARS_NATIVE_AVOIDANCE_BACKEND_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/avoidance/src/Agent.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/avoidance/src/KdTree.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/avoidance/src/Plane.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/avoidance/src/ReciprocalSimulator.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/avoidance/src/Vector3.cc")

set(BEYONDTHESTARS_NATIVE_GROUND_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation/Ground/GroundNavigationProvider.cpp")

set(BEYONDTHESTARS_NATIVE_GROUND_BACKEND_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/query/src/GroundQueryAllocation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/query/src/GroundQueryAssertions.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/query/src/GroundQueryCommon.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/query/src/GroundQueryMesh.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/query/src/GroundQueryMeshBuilder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/query/src/GroundQuery.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/query/src/GroundQueryNode.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/build/src/GroundBuilder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/build/src/GroundBuilderAllocation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/build/src/GroundBuilderAreas.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/build/src/GroundBuilderAssertions.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/build/src/GroundBuilderContours.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/build/src/GroundBuilderFilters.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/build/src/GroundBuilderLayers.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/build/src/GroundBuilderMesh.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/build/src/GroundBuilderMeshDetail.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/build/src/GroundBuilderRasterization.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/build/src/GroundBuilderRegions.cpp")
