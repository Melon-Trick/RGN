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

function(bts_assert_no_legacy_kernel_identity layer)
    cmake_parse_arguments(ARG "" "" "ROOTS" ${ARGN})
    set(files)
    foreach(root IN LISTS ARG_ROOTS)
        file(GLOB_RECURSE root_files CONFIGURE_DEPENDS
            "${root}/*.h"
            "${root}/*.cpp")
        list(APPEND files ${root_files})
    endforeach()

    foreach(source IN LISTS files)
        file(READ "${source}" contents)
        string(REGEX MATCH
            "(^|[^A-Za-z0-9_])(dt[A-Z]|DT_|rc[A-Z]|RC_|DETOUR|RECAST|RVO)"
            legacy_identity "${contents}")
        if(legacy_identity)
            message(FATAL_ERROR
                "Legacy kernel identity '${legacy_identity}' remains in ${layer}: ${source}")
        endif()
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

bts_assert_no_legacy_kernel_identity(ground
    ROOTS
        "${bts_navigation_include_root}/ground"
        "${bts_navigation_internal_root}/ground"
        "${bts_navigation_source_root}/ground")
bts_assert_no_legacy_kernel_identity(avoidance
    ROOTS
        "${bts_navigation_include_root}/avoidance"
        "${bts_navigation_internal_root}/avoidance"
        "${bts_navigation_source_root}/avoidance")

bts_assert_no_dependencies(foundation
    ROOTS
        "${bts_navigation_include_root}/foundation"
        "${bts_navigation_source_root}/foundation"
    FORBIDDEN
        avoidance engine events geometry ground observability pathfinding planning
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
    FORBIDDEN avoidance engine ground pathfinding planning providers registry runtime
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
    FORBIDDEN avoidance engine ground providers runtime surface)

bts_assert_no_dependencies(providers
    ROOTS
        "${bts_navigation_include_root}/providers"
        "${bts_navigation_include_root}/surface"
        "${bts_navigation_internal_root}/providers"
        "${bts_navigation_internal_root}/surface"
        "${bts_navigation_source_root}/providers"
        "${bts_navigation_source_root}/surface"
    FORBIDDEN avoidance engine ground registry runtime)

bts_assert_no_dependencies(plugins
    ROOTS
        "${bts_navigation_include_root}/plugins"
        "${bts_navigation_source_root}/plugins"
    FORBIDDEN avoidance engine ground semantic surface tactical)

bts_assert_no_dependencies(runtime
    ROOTS
        "${bts_navigation_include_root}/runtime"
        "${bts_navigation_internal_root}/runtime"
        "${bts_navigation_source_root}/runtime"
    FORBIDDEN engine)

# Extension registries may reference the interfaces they register, but must not depend on concrete
# optional backends or on the application-facing composition root.
bts_assert_no_dependencies(registry
    ROOTS
        "${bts_navigation_include_root}/registry"
        "${bts_navigation_source_root}/registry"
    FORBIDDEN avoidance engine ground surface)

# Diagnostics are observation primitives. They may describe lower-level values but never control
# providers, runtimes or the engine that consumes them.
bts_assert_no_dependencies(observability
    ROOTS
        "${bts_navigation_include_root}/observability"
        "${bts_navigation_source_root}/observability"
    FORBIDDEN avoidance engine ground providers registry runtime surface)

# Optional algorithm backends sit below Runtime and Engine and cannot reach sideways into one
# another. Cross-domain composition belongs to Providers/Runtime.
bts_assert_no_dependencies(ground
    ROOTS
        "${bts_navigation_include_root}/ground"
        "${bts_navigation_internal_root}/ground"
        "${bts_navigation_source_root}/ground"
    FORBIDDEN avoidance engine registry runtime surface)

bts_assert_no_dependencies(avoidance
    ROOTS
        "${bts_navigation_include_root}/avoidance"
        "${bts_navigation_internal_root}/avoidance"
        "${bts_navigation_source_root}/avoidance"
    FORBIDDEN engine ground providers registry runtime surface)

# Public headers must never make consumers aware of private implementation paths.
file(GLOB_RECURSE bts_public_navigation_headers CONFIGURE_DEPENDS
    "${bts_navigation_include_root}/*.h")
foreach(header IN LISTS bts_public_navigation_headers)
    file(READ "${header}" contents)
    string(FIND "${contents}" "beyond_the_stars/navigation/internal/" internal_match)
    if(NOT internal_match EQUAL -1)
        message(FATAL_ERROR "Public API leaks an internal header in ${header}")
    endif()
    string(REGEX MATCHALL
        "#[ \t]*include[ \t]*<beyond_the_stars/[^>]+>"
        bts_native_includes "${contents}")
    foreach(include_directive IN LISTS bts_native_includes)
        string(REGEX REPLACE ".*<([^>]+)>.*" "\\1"
            dependency_path "${include_directive}")
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/internal/${dependency_path}"
                AND NOT EXISTS
                    "${CMAKE_CURRENT_SOURCE_DIR}/include/${dependency_path}")
            message(FATAL_ERROR
                "Public API ${header} includes private header ${dependency_path}")
        endif()
    endforeach()
endforeach()
