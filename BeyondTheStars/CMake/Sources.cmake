include_guard(GLOBAL)

set(BEYONDTHESTARS_CORE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Nav3D/Nav3DTypes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Nav3D/TriBoxOverlap.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Nav3D/VolumeRegionMatrix.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Nav3D/Nav3DData.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Nav3D/Nav3DDataChunk.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Nav3D/Nav3DDataGenerator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Nav3D/Nav3DDynamicOcclusion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Nav3D/Nav3DSettings.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Nav3D/Nav3DUtils.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Nav3D/Nav3DVolumeIDSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Nav3D/Nav3DVolumeNavigationData.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Raycasting/raycast.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Pathfinding/SearchInternal.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Pathfinding/Pathfinder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Pathfinding/AStar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Pathfinding/ThetaStar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Pathfinding/LazyThetaStar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Pathfinding/Path.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Tactical/tactical.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Navigation/navigation.cpp")

set(BEYONDTHESTARS_AVOIDANCE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/Avoidance/avoidance.cpp")

set(BEYONDTHESTARS_AVOIDANCE_BACKEND_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/Avoidance/RVO2/src/Agent.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/Avoidance/RVO2/src/KdTree.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/Avoidance/RVO2/src/Plane.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/Avoidance/RVO2/src/RVOSimulator.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/Avoidance/RVO2/src/Vector3.cc")

set(BEYONDTHESTARS_GROUND_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/ground.cpp")

set(BEYONDTHESTARS_GROUND_BACKEND_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Detour/Source/DetourAlloc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Detour/Source/DetourAssert.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Detour/Source/DetourCommon.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Detour/Source/DetourNavMesh.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Detour/Source/DetourNavMeshBuilder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Detour/Source/DetourNavMeshQuery.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Detour/Source/DetourNode.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Recast/Source/Recast.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Recast/Source/RecastAlloc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Recast/Source/RecastArea.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Recast/Source/RecastAssert.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Recast/Source/RecastContour.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Recast/Source/RecastFilter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Recast/Source/RecastLayers.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Recast/Source/RecastMesh.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Recast/Source/RecastMeshDetail.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Recast/Source/RecastRasterization.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ground/Recast/Recast/Source/RecastRegion.cpp")
