include_guard(GLOBAL)

function(bts_assert_no_dependencies layer)
    cmake_parse_arguments(ARG "" "" "ROOTS;FORBIDDEN" ${ARGN})
    set(files)
    foreach(root IN LISTS ARG_ROOTS)
        file(GLOB_RECURSE root_files CONFIGURE_DEPENDS
            "${root}/*.h"
            "${root}/*.cpp")
        list(APPEND files ${root_files})
    endforeach()

    foreach(source IN LISTS files)
        file(READ "${source}" contents)
        foreach(dependency IN LISTS ARG_FORBIDDEN)
            string(FIND "${contents}"
                "<BeyondTheStars/Navigation/${dependency}/" match)
            if(NOT match EQUAL -1)
                message(FATAL_ERROR
                    "Architecture violation: ${layer} depends on ${dependency} in ${source}")
            endif()
        endforeach()
    endforeach()
endfunction()

set(bts_navigation_include_root
    "${CMAKE_CURRENT_SOURCE_DIR}/include/BeyondTheStars/Navigation")
set(bts_navigation_internal_root
    "${CMAKE_CURRENT_SOURCE_DIR}/internal/BeyondTheStars/Navigation")
set(bts_navigation_source_root
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Navigation")

bts_assert_no_dependencies(foundation
    ROOTS
        "${bts_navigation_include_root}/Foundation"
        "${bts_navigation_source_root}/Foundation"
    FORBIDDEN
        Avoidance Events Geometry Ground Observability Pathfinding Planning
        Providers Raycasting Registry Runtime Semantic Spatial Streaming
        Surface Tactical Topology Volume)

bts_assert_no_dependencies(world
    ROOTS
        "${bts_navigation_include_root}/Geometry"
        "${bts_navigation_include_root}/Raycasting"
        "${bts_navigation_include_root}/Spatial"
        "${bts_navigation_include_root}/Streaming"
        "${bts_navigation_include_root}/Topology"
        "${bts_navigation_include_root}/Volume"
        "${bts_navigation_internal_root}/Clearance"
        "${bts_navigation_internal_root}/Geometry"
        "${bts_navigation_internal_root}/Hierarchy"
        "${bts_navigation_internal_root}/Persistence"
        "${bts_navigation_internal_root}/Query"
        "${bts_navigation_source_root}/Clearance"
        "${bts_navigation_source_root}/Geometry"
        "${bts_navigation_source_root}/Hierarchy"
        "${bts_navigation_source_root}/Persistence"
        "${bts_navigation_source_root}/Query"
        "${bts_navigation_source_root}/Raycasting"
        "${bts_navigation_source_root}/Spatial"
        "${bts_navigation_source_root}/Streaming"
        "${bts_navigation_source_root}/Topology"
        "${bts_navigation_source_root}/Volume"
    FORBIDDEN Avoidance Ground Pathfinding Planning Providers Registry Runtime
              Semantic Surface Tactical)

bts_assert_no_dependencies(planning
    ROOTS
        "${bts_navigation_include_root}/Pathfinding"
        "${bts_navigation_include_root}/Planning"
        "${bts_navigation_include_root}/Semantic"
        "${bts_navigation_include_root}/Tactical"
        "${bts_navigation_internal_root}/Pathfinding"
        "${bts_navigation_source_root}/Pathfinding"
        "${bts_navigation_source_root}/Planning"
        "${bts_navigation_source_root}/Semantic"
        "${bts_navigation_source_root}/Tactical"
    FORBIDDEN Avoidance Ground Providers Runtime Surface)

bts_assert_no_dependencies(providers
    ROOTS
        "${bts_navigation_include_root}/Providers"
        "${bts_navigation_include_root}/Surface"
        "${bts_navigation_internal_root}/Providers"
        "${bts_navigation_internal_root}/Surface"
        "${bts_navigation_source_root}/Providers"
        "${bts_navigation_source_root}/Surface"
    FORBIDDEN Avoidance Ground Registry Runtime)

bts_assert_no_dependencies(plugins
    ROOTS
        "${bts_navigation_include_root}/Plugins"
        "${bts_navigation_source_root}/Plugins"
    FORBIDDEN Avoidance Ground Semantic Surface Tactical)
