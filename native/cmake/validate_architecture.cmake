include_guard(GLOBAL)

function(bts_assert_no_dependencies layer)
    cmake_parse_arguments(ARG "" "" "ROOTS;FORBIDDEN" ${ARGN})
    set(files)
    foreach(root IN LISTS ARG_ROOTS)
        file(GLOB_RECURSE root_files CONFIGURE_DEPENDS
            "${root}/*.h"
            "${root}/*.cc"
            "${root}/*.cpp")
        list(APPEND files ${root_files})
    endforeach()

    foreach(source IN LISTS files)
        file(READ "${source}" contents)
        foreach(dependency IN LISTS ARG_FORBIDDEN)
            string(FIND "${contents}"
                "<beyond_the_stars/navigation/${dependency}/" match)
            if(NOT match EQUAL -1)
                message(FATAL_ERROR
                    "Architecture violation: ${layer} depends on ${dependency} in ${source}")
            endif()
        endforeach()
    endforeach()
endfunction()

function(bts_assert_snake_case_tree root)
    file(GLOB_RECURSE entries CONFIGURE_DEPENDS LIST_DIRECTORIES true
        "${root}/*")
    foreach(entry IN LISTS entries)
        file(RELATIVE_PATH relative "${root}" "${entry}")
        string(REPLACE "/" ";" components "${relative}")
        foreach(component IN LISTS components)
            if(NOT component MATCHES
                    "^[a-z0-9]+(_[a-z0-9]+)*(\\.[a-z0-9]+)?$")
                message(FATAL_ERROR
                    "Naming violation: ${entry} must use lower_snake_case")
            endif()
        endforeach()
    endforeach()
endfunction()

set(bts_navigation_include_root
    "${CMAKE_CURRENT_SOURCE_DIR}/include/beyond_the_stars/navigation")
set(bts_navigation_internal_root
    "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation")
set(bts_navigation_source_root
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation")

bts_assert_snake_case_tree("${CMAKE_CURRENT_SOURCE_DIR}/include")
bts_assert_snake_case_tree("${CMAKE_CURRENT_SOURCE_DIR}/internal")
bts_assert_snake_case_tree("${CMAKE_CURRENT_SOURCE_DIR}/src")
bts_assert_snake_case_tree("${CMAKE_CURRENT_SOURCE_DIR}/tests/include")
bts_assert_snake_case_tree("${CMAKE_CURRENT_SOURCE_DIR}/tests/src")

bts_assert_no_dependencies(foundation
    ROOTS
        "${bts_navigation_include_root}/foundation"
        "${bts_navigation_source_root}/foundation"
    FORBIDDEN
        avoidance events geometry ground observability pathfinding planning
        providers raycasting registry runtime semantic spatial streaming
        surface tactical topology volume)

bts_assert_no_dependencies(world
    ROOTS
        "${bts_navigation_include_root}/geometry"
        "${bts_navigation_include_root}/raycasting"
        "${bts_navigation_include_root}/spatial"
        "${bts_navigation_include_root}/streaming"
        "${bts_navigation_include_root}/topology"
        "${bts_navigation_include_root}/volume"
        "${bts_navigation_internal_root}/clearance"
        "${bts_navigation_internal_root}/geometry"
        "${bts_navigation_internal_root}/hierarchy"
        "${bts_navigation_internal_root}/persistence"
        "${bts_navigation_internal_root}/query"
        "${bts_navigation_source_root}/clearance"
        "${bts_navigation_source_root}/geometry"
        "${bts_navigation_source_root}/hierarchy"
        "${bts_navigation_source_root}/persistence"
        "${bts_navigation_source_root}/query"
        "${bts_navigation_source_root}/raycasting"
        "${bts_navigation_source_root}/spatial"
        "${bts_navigation_source_root}/streaming"
        "${bts_navigation_source_root}/topology"
        "${bts_navigation_source_root}/volume"
    FORBIDDEN avoidance ground pathfinding planning providers registry runtime
              semantic surface tactical)

bts_assert_no_dependencies(planning
    ROOTS
        "${bts_navigation_include_root}/pathfinding"
        "${bts_navigation_include_root}/planning"
        "${bts_navigation_include_root}/semantic"
        "${bts_navigation_include_root}/tactical"
        "${bts_navigation_internal_root}/pathfinding"
        "${bts_navigation_source_root}/pathfinding"
        "${bts_navigation_source_root}/planning"
        "${bts_navigation_source_root}/semantic"
        "${bts_navigation_source_root}/tactical"
    FORBIDDEN avoidance ground providers runtime surface)

bts_assert_no_dependencies(providers
    ROOTS
        "${bts_navigation_include_root}/providers"
        "${bts_navigation_include_root}/surface"
        "${bts_navigation_internal_root}/providers"
        "${bts_navigation_internal_root}/surface"
        "${bts_navigation_source_root}/providers"
        "${bts_navigation_source_root}/surface"
    FORBIDDEN avoidance ground registry runtime)

bts_assert_no_dependencies(plugins
    ROOTS
        "${bts_navigation_include_root}/plugins"
        "${bts_navigation_source_root}/plugins"
    FORBIDDEN avoidance ground semantic surface tactical)
