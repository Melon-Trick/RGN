include_guard(GLOBAL)

function(nav3d_add_internal_modules)
    set(modules "${CMAKE_CURRENT_SOURCE_DIR}/modules")

    if(NAV3D_ENABLE_AVOIDANCE)
        set(rvo "${modules}/avoidance/rvo3d")
        add_library(nav3d_avoidance_rvo3d STATIC
            "${rvo}/src/Agent.cc" "${rvo}/src/KdTree.cc" "${rvo}/src/Plane.cc"
            "${rvo}/src/RVOSimulator.cc" "${rvo}/src/Vector3.cc")
        include(GenerateExportHeader)
        set(rvo_generated "${CMAKE_CURRENT_BINARY_DIR}/generated/rvo3d")
        file(MAKE_DIRECTORY "${rvo_generated}")
        generate_export_header(nav3d_avoidance_rvo3d BASE_NAME RVO3D EXPORT_FILE_NAME "${rvo_generated}/Export.h")
        target_include_directories(nav3d_avoidance_rvo3d PRIVATE "${rvo}/src" "${rvo_generated}")
        target_compile_features(nav3d_avoidance_rvo3d PRIVATE cxx_std_20)
        if(WIN32)
            target_compile_definitions(nav3d_avoidance_rvo3d PRIVATE NOMINMAX)
        endif()
    endif()

    if(NAV3D_ENABLE_GROUND)
        set(recast "${modules}/ground/recast")
        add_library(nav3d_ground_detour STATIC
            "${recast}/Detour/Source/DetourAlloc.cpp" "${recast}/Detour/Source/DetourAssert.cpp"
            "${recast}/Detour/Source/DetourCommon.cpp" "${recast}/Detour/Source/DetourNavMesh.cpp"
            "${recast}/Detour/Source/DetourNavMeshBuilder.cpp" "${recast}/Detour/Source/DetourNavMeshQuery.cpp"
            "${recast}/Detour/Source/DetourNode.cpp")
        target_include_directories(nav3d_ground_detour PRIVATE "${recast}/Detour/Include")
        add_library(nav3d_ground_recast STATIC
            "${recast}/Recast/Source/Recast.cpp" "${recast}/Recast/Source/RecastAlloc.cpp"
            "${recast}/Recast/Source/RecastArea.cpp" "${recast}/Recast/Source/RecastAssert.cpp"
            "${recast}/Recast/Source/RecastContour.cpp" "${recast}/Recast/Source/RecastFilter.cpp"
            "${recast}/Recast/Source/RecastLayers.cpp" "${recast}/Recast/Source/RecastMesh.cpp"
            "${recast}/Recast/Source/RecastMeshDetail.cpp" "${recast}/Recast/Source/RecastRasterization.cpp"
            "${recast}/Recast/Source/RecastRegion.cpp")
        target_include_directories(nav3d_ground_recast PRIVATE "${recast}/Recast/Include")
    endif()
endfunction()
