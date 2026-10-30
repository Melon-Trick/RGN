include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/package_ownership.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/include_resolution.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/source_inventory.cmake")

# Owned sources are already materialized when the architecture audit starts.
# Pass this configure-local inventory explicitly; independent/additional roots
# still use their own watched glob through the collection contract.
rgn_capture_source_inventory(rgn_architecture_sources
    "${CMAKE_CURRENT_SOURCE_DIR}/include/rgn"
    "${CMAKE_CURRENT_SOURCE_DIR}/internal/rgn"
    "${CMAKE_CURRENT_SOURCE_DIR}/src")
# This pass already borrows materialized, immutable owned trees. Share only their
# directory metadata; discovery, file existence and leaf symlinks remain observed.
rgn_capture_include_directory_context(rgn_architecture_includes
    "${CMAKE_CURRENT_SOURCE_DIR}" rgn_architecture_sources)

function(rgn_assert_declared_module_dependencies)
    get_property(boundaries GLOBAL PROPERTY RGN_NATIVE_BOUNDARIES)
    if(NOT boundaries)
        message(FATAL_ERROR "Native module registry is empty")
    endif()

    # Source registration and namespace ownership are the same boundary. A file cannot be compiled
    # in one module while physically living in another module's package.
    get_property(module_targets GLOBAL PROPERTY RGN_NATIVE_MODULE_TARGETS)
    foreach(target IN LISTS module_targets)
        get_target_property(boundary ${target} RGN_NATIVE_MODULE_BOUNDARY)
        get_target_property(sources ${target} SOURCES)
        foreach(source IN LISTS sources)
            string(REPLACE "\\" "/" normalized_source "${source}")
            if(NOT normalized_source MATCHES "/src/(.+)/[^/]+$")
                continue()
            endif()
            set(namespace "${CMAKE_MATCH_1}")
            rgn_native_package_owner(owner "${namespace}")
            if(NOT owner STREQUAL boundary)
                message(FATAL_ERROR
                    "Native source ${source} is compiled by ${boundary} but belongs to ${owner}")
            endif()
        endforeach()
    endforeach()

    # Every nested physical package must have an owner, including newly migrated pipelines.
    # Inspect files, not empty directories left by source moves.
    foreach(root IN ITEMS
            "${CMAKE_CURRENT_SOURCE_DIR}/include/rgn"
            "${CMAKE_CURRENT_SOURCE_DIR}/internal/rgn"
            "${CMAKE_CURRENT_SOURCE_DIR}/src")
        rgn_sources_from_inventory(package_files "${root}" rgn_architecture_sources)
        foreach(source IN LISTS package_files)
            file(RELATIVE_PATH relative "${root}" "${source}")
            if(relative STREQUAL "ffi/abi/native_api_internal.h")
                message(FATAL_ERROR "Retired central FFI header; include the owning handles and conversion contracts directly")
            endif()
            if(relative MATCHES "^ffi/[^/]+[.](h|cpp)$")
                message(FATAL_ERROR "Flat FFI package ${relative}; use its transport framework or feature subpackage")
            endif()
            if(relative MATCHES "^navigation/(clearance|hierarchy|occupancy|persistence|query|raycasting|streaming|topology|volume)/")
                message(FATAL_ERROR "Retired World package path ${relative}; use world/ in every source and header tree")
            endif()
            if(relative MATCHES "^navigation/(engine|pathfinding|planning|semantic|tactical)/")
                message(FATAL_ERROR "Retired planning/engine path ${relative}; use its owning pipeline")
            endif()
            if(relative MATCHES "^navigation/providers/(multi_domain/|multi_domain_planner[.]|navigation_transition_generator[.]|navigation_kinematic_link_generator[.]|i_navigation_provider[.])")
                message(FATAL_ERROR "Retired provider planning path ${relative}; use its owning Planning or Engine package")
            endif()
            if(relative MATCHES "^navigation/ground/ground_navigation_stream([._])")
                message(FATAL_ERROR "Retired Ground orchestration path ${relative}; use Engine streaming or Ground topology")
            endif()
            # The movement pipeline has a physical owner, not compatibility headers in planning
            # or runtime. Check files so harmless empty directories left by Git moves are ignored.
            if(relative MATCHES "^navigation/(trajectory/|avoidance/|pathfinding/following/|runtime/(motion/|agent_profile[.]|movement_controller[.]|navigation_action_system[.]))")
                message(FATAL_ERROR "Retired motion path ${relative}; use the motion pipeline")
            endif()
            if(relative MATCHES "^navigation/(runtime|events|registry|plugins|observability)/"
                    OR relative STREQUAL "planning/queries/compiled_query_pipeline.h")
                message(FATAL_ERROR "Retired orchestration path ${relative}; use its owning Engine package")
            endif()
            get_filename_component(package "${relative}" DIRECTORY)
            # These are product umbrella headers, not implementation packages. Keep exemptions
            # exact so a new file directly under navigation cannot evade ownership checks.
            if(root STREQUAL "${CMAKE_CURRENT_SOURCE_DIR}/include/rgn"
                    AND relative MATCHES "^navigation/(core|navigation)\\.h$")
                continue()
            endif()
            if(package STREQUAL "")
                continue()
            endif()
            rgn_native_package_owner(owner "${package}")
            if(NOT owner)
                message(FATAL_ERROR
                    "Native package ${package} has no owner in the native module registry")
            endif()
        endforeach()
    endforeach()

    foreach(boundary IN LISTS boundaries)
        get_property(target GLOBAL PROPERTY "RGN_NATIVE_BOUNDARY_${boundary}")
        get_target_property(owned_namespaces ${target} RGN_NATIVE_MODULE_OWNS)
        get_target_property(dependencies ${target} RGN_NATIVE_MODULE_DEPENDS)
        get_target_property(optional_dependencies ${target}
            RGN_NATIVE_MODULE_OPTIONAL_DEPENDS)
        get_target_property(additional_roots ${target} RGN_NATIVE_MODULE_ROOTS)
        get_target_property(include_roots ${target} INCLUDE_DIRECTORIES)
        set(allowed_dependencies
            ${boundary} ${dependencies} ${optional_dependencies})

        set(roots ${additional_roots})
        foreach(namespace IN LISTS owned_namespaces)
            list(APPEND roots
                "${CMAKE_CURRENT_SOURCE_DIR}/include/rgn/${namespace}"
                "${CMAKE_CURRENT_SOURCE_DIR}/internal/rgn/${namespace}"
                "${CMAKE_CURRENT_SOURCE_DIR}/src/${namespace}")
        endforeach()

        set(files)
        foreach(root IN LISTS roots)
            if(NOT EXISTS "${root}")
                continue()
            endif()
            rgn_sources_from_inventory(root_files "${root}" rgn_architecture_sources)
            list(APPEND files ${root_files})
        endforeach()

        foreach(source IN LISTS files)
            # Parent package roots include nested submodules. Check each file under its nearest
            # declared owner, not again under a facade that happens to contain its directory.
            string(REPLACE "\\" "/" normalized_source "${source}")
            if(normalized_source MATCHES "/(include/rgn|internal/rgn|src)/(.+)/[^/]+$")
                rgn_native_package_owner(source_owner "${CMAKE_MATCH_2}")
                if(NOT source_owner STREQUAL boundary)
                    continue()
                endif()
            endif()
            file(READ "${source}" contents)
            string(REGEX MATCHALL
                "#[ \\t]*include[ \\t]*[<\"][^>\"]+[>\"]"
                includes "${contents}")
            foreach(include_directive IN LISTS includes)
                string(REGEX REPLACE ".*[<\"]([^>\"]+)[>\"].*" "\\1"
                    spelling "${include_directive}")
                rgn_native_include_namespace_from_context(namespace access rgn_architecture_includes
                    "${source}" "${spelling}" ${include_roots})
                if(boundary STREQUAL "framework"
                        AND NOT namespace STREQUAL ""
                        AND NOT namespace MATCHES "^framework(/|$)")
                    message(FATAL_ERROR "Technical framework depends on feature details: ${source} includes ${spelling}")
                endif()
                if(normalized_source MATCHES "/src/ffi/abi/"
                        AND NOT namespace STREQUAL ""
                        AND NOT namespace MATCHES "^ffi/(abi|framework)(/|$)")
                    message(FATAL_ERROR "ABI transport depends on feature details: ${source} includes ${spelling}")
                endif()
                if(normalized_source MATCHES "/internal/rgn/ffi/framework/(ownership|transport)/"
                        AND NOT namespace STREQUAL ""
                        AND NOT namespace MATCHES "^ffi/framework/(ownership|transport)(/|$)")
                    message(FATAL_ERROR "FFI transport framework depends on feature details: ${source} includes ${spelling}")
                endif()
                if((boundary STREQUAL "ground" OR boundary STREQUAL "providers")
                        AND namespace MATCHES "^planning/multi_domain(/|$)")
                    message(FATAL_ERROR "Navigation data backends must not mutate or search the multi-domain graph: ${source}")
                endif()
                if(namespace STREQUAL "")
                    continue()
                endif()
                rgn_native_package_owner(dependency "${namespace}")
                if(NOT dependency)
                    message(FATAL_ERROR
                        "Native include namespace ${namespace} in ${source} has no module owner")
                endif()
                if(NOT dependency IN_LIST allowed_dependencies)
                    message(FATAL_ERROR
                        "Architecture violation: ${boundary} depends on ${dependency} through "
                        "${source}. Declared dependencies: ${dependencies};${optional_dependencies}")
                endif()
            endforeach()
        endforeach()
    endforeach()

    # The declared graph must be acyclic. A cycle makes implementation details contagious and
    # prevents modules from being tested, replaced or packaged independently.
    foreach(boundary IN LISTS boundaries)
        set(reachable ${boundary})
        set(frontier ${boundary})
        while(frontier)
            set(next_frontier)
            foreach(current IN LISTS frontier)
                get_property(current_target GLOBAL PROPERTY
                    "RGN_NATIVE_BOUNDARY_${current}")
                get_target_property(current_dependencies ${current_target}
                    RGN_NATIVE_MODULE_DEPENDS)
                get_target_property(current_optional_dependencies ${current_target}
                    RGN_NATIVE_MODULE_OPTIONAL_DEPENDS)
                foreach(dependency IN LISTS
                        current_dependencies current_optional_dependencies)
                    if(dependency STREQUAL boundary AND NOT current STREQUAL boundary)
                        message(FATAL_ERROR
                            "Native module dependency cycle reaches ${boundary} through ${current}")
                    endif()
                    if(NOT dependency IN_LIST reachable)
                        list(APPEND reachable ${dependency})
                        list(APPEND next_frontier ${dependency})
                    endif()
                endforeach()
            endforeach()
            set(frontier ${next_frontier})
        endwhile()
    endforeach()

    # Produce a machine-readable visualization from the same declarations used by the build.
    set(graph "digraph rgn_native {\n  rankdir=BT;\n")
    foreach(boundary IN LISTS boundaries)
        get_property(target GLOBAL PROPERTY "RGN_NATIVE_BOUNDARY_${boundary}")
        get_target_property(dependencies ${target} RGN_NATIVE_MODULE_DEPENDS)
        get_target_property(optional_dependencies ${target}
            RGN_NATIVE_MODULE_OPTIONAL_DEPENDS)
        string(APPEND graph "  \"${boundary}\";\n")
        foreach(dependency IN LISTS dependencies)
            string(APPEND graph
                "  \"${boundary}\" -> \"${dependency}\";\n")
        endforeach()
        foreach(dependency IN LISTS optional_dependencies)
            string(APPEND graph
                "  \"${boundary}\" -> \"${dependency}\" [style=dashed];\n")
        endforeach()
    endforeach()
    string(APPEND graph "}\n")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/native_module_graph.dot" "${graph}")
endfunction()

function(rgn_assert_snake_case_tree root)
    file(GLOB_RECURSE entries CONFIGURE_DEPENDS LIST_DIRECTORIES true
        "${root}/*")
    foreach(entry IN LISTS entries)
        get_filename_component(entry_name "${entry}" NAME)
        # Tool-mandated filenames are not C++ module identifiers.
        if((entry_name STREQUAL ".clang-format-ignore" OR entry_name STREQUAL ".clang-tidy")
                AND NOT IS_DIRECTORY "${entry}")
            continue()
        endif()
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

function(rgn_assert_no_legacy_kernel_identity layer)
    cmake_parse_arguments(ARG "" "" "ROOTS" ${ARGN})
    set(files)
    foreach(root IN LISTS ARG_ROOTS)
        rgn_sources_from_inventory(root_files "${root}" rgn_architecture_sources)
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

set(rgn_navigation_include_root
    "${CMAKE_CURRENT_SOURCE_DIR}/include/rgn/navigation")
set(rgn_navigation_internal_root
    "${CMAKE_CURRENT_SOURCE_DIR}/internal/rgn/navigation")
set(rgn_navigation_source_root
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation")

rgn_assert_snake_case_tree("${CMAKE_CURRENT_SOURCE_DIR}/include")
rgn_assert_snake_case_tree("${CMAKE_CURRENT_SOURCE_DIR}/internal")
rgn_assert_snake_case_tree("${CMAKE_CURRENT_SOURCE_DIR}/src")
rgn_assert_snake_case_tree("${CMAKE_CURRENT_SOURCE_DIR}/tests/include")
rgn_assert_snake_case_tree("${CMAKE_CURRENT_SOURCE_DIR}/tests/src")

rgn_assert_no_legacy_kernel_identity(ground
    ROOTS
        "${rgn_navigation_include_root}/ground"
        "${rgn_navigation_internal_root}/ground"
        "${rgn_navigation_source_root}/ground")
rgn_assert_no_legacy_kernel_identity(avoidance
    ROOTS
        "${CMAKE_CURRENT_SOURCE_DIR}/include/rgn/motion/avoidance"
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/rgn/motion/avoidance"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance")

rgn_assert_declared_module_dependencies()

# Public headers must never make consumers aware of private implementation paths.
file(GLOB_RECURSE rgn_public_navigation_headers CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/rgn/*.h")
foreach(header IN LISTS rgn_public_navigation_headers)
    file(READ "${header}" contents)
    string(FIND "${contents}" "rgn/navigation/internal/" internal_match)
    if(NOT internal_match EQUAL -1)
        message(FATAL_ERROR "Public API leaks an internal header in ${header}")
    endif()
    string(REGEX MATCHALL
        "#[ \t]*include[ \t]*[<\"][^>\"]+[>\"]"
        rgn_native_includes "${contents}")
    foreach(include_directive IN LISTS rgn_native_includes)
        string(REGEX REPLACE ".*[<\"]([^>\"]+)[>\"].*" "\\1"
            dependency_path "${include_directive}")
        rgn_native_include_namespace_from_context(namespace access rgn_architecture_includes
            "${header}" "${dependency_path}")
        if(access STREQUAL "internal" OR access STREQUAL "src")
            message(FATAL_ERROR
                "Public API ${header} includes private header ${dependency_path}")
        endif()
    endforeach()
endforeach()
