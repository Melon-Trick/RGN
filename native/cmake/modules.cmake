include_guard(GLOBAL)

include(CMakeParseArguments)

# Every implementation module is a real object target, including optional
# modules that are not linked into the selected product configuration. This
# gives IDEs a compilation context for every translation unit without changing
# which capabilities are shipped by a minimal build.
function(bts_add_native_module target)
    cmake_parse_arguments(PARSE_ARGV 1 module
        "NUMERICAL_KERNEL" "" "SOURCES;SYSTEM_INCLUDES")

    if(NOT module_SOURCES)
        message(FATAL_ERROR "Native module ${target} has no sources")
    endif()

    add_library(${target} OBJECT EXCLUDE_FROM_ALL ${module_SOURCES})
    bts_configure_object_target(${target})
    bts_enable_owned_warnings(${target})
    if(module_NUMERICAL_KERNEL)
        # Integer widths in the owned ground kernel are part of its packed
        # mesh format. Keep conversion diagnostics visible, but require an
        # explicit semantic migration before making them fatal.
        if(NOT MSVC)
            target_compile_options(${target} PRIVATE
                -Wno-error=conversion
                -Wno-error=sign-conversion
                -Wno-error=old-style-cast)
        endif()
        bts_enable_advisory_clang_tidy(${target})
    else()
        bts_enable_clang_tidy(${target})
    endif()
    if(module_SYSTEM_INCLUDES)
        target_include_directories(${target} SYSTEM PRIVATE
            ${module_SYSTEM_INCLUDES})
    endif()

    source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}"
        FILES ${module_SOURCES})
    set_target_properties(${target} PROPERTIES
        FOLDER "native/modules")
endfunction()

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

bts_add_native_module(bts_foundation
    SOURCES ${BEYONDTHESTARS_NATIVE_FOUNDATION_SOURCES})
bts_add_native_module(bts_world
    SOURCES ${BEYONDTHESTARS_NATIVE_WORLD_SOURCES})
bts_add_native_module(bts_planning
    SOURCES
        ${BEYONDTHESTARS_NATIVE_PLANNING_SOURCES}
        ${BEYONDTHESTARS_NATIVE_PLANNING_PIPELINE_SOURCES})
bts_add_native_module(bts_registry
    SOURCES ${BEYONDTHESTARS_NATIVE_REGISTRY_SOURCES})
bts_add_native_module(bts_providers
    SOURCES ${BEYONDTHESTARS_NATIVE_PROVIDER_SOURCES})
bts_add_native_module(bts_observability
    SOURCES ${BEYONDTHESTARS_NATIVE_OBSERVABILITY_SOURCES})
bts_add_native_module(bts_runtime
    SOURCES ${BEYONDTHESTARS_NATIVE_RUNTIME_SOURCES})
bts_add_native_module(bts_engine
    SOURCES ${BEYONDTHESTARS_NATIVE_ENGINE_SOURCES})
bts_add_native_module(bts_c_api
    SOURCES ${BEYONDTHESTARS_NATIVE_C_API_SOURCES})
target_compile_definitions(bts_c_api PRIVATE
    BTS_NATIVE_BUILDING_LIBRARY=1
    BTS_NATIVE_SHARED=1)
bts_add_native_module(bts_plugins
    SOURCES ${BEYONDTHESTARS_NATIVE_PLUGIN_SOURCES})

bts_add_native_module(bts_avoidance
    SOURCES ${BEYONDTHESTARS_NATIVE_AVOIDANCE_SOURCES}
    SYSTEM_INCLUDES
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/avoidance/reciprocal")
bts_add_native_module(bts_avoidance_reciprocal
    SOURCES ${BEYONDTHESTARS_NATIVE_RECIPROCAL_AVOIDANCE_SOURCES}
    SYSTEM_INCLUDES
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/avoidance/reciprocal")

bts_add_native_module(bts_ground
    SOURCES ${BEYONDTHESTARS_NATIVE_GROUND_SOURCES}
    SYSTEM_INCLUDES
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/ground/build"
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/ground/query")
bts_add_native_module(bts_ground_detail NUMERICAL_KERNEL
    SOURCES ${BEYONDTHESTARS_NATIVE_GROUND_INTERNAL_SOURCES}
    SYSTEM_INCLUDES
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/ground/build"
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/ground/query")

set(bts_product_modules
    bts_foundation
    bts_world
    bts_planning
    bts_registry
    bts_providers
    bts_observability
    bts_runtime
    bts_engine
    bts_plugins)

if(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
    list(APPEND bts_product_modules
        bts_avoidance
        bts_avoidance_reciprocal)
endif()

if(BEYONDTHESTARS_NATIVE_ENABLE_GROUND)
    target_compile_definitions(bts_c_api PRIVATE BEYONDTHESTARS_HAS_GROUND=1)
    target_compile_definitions(bts_engine PRIVATE BEYONDTHESTARS_HAS_GROUND=1)
    list(APPEND bts_product_modules
        bts_ground
        bts_ground_detail)
endif()

set(bts_product_objects)
foreach(module_target IN LISTS bts_product_modules)
    list(APPEND bts_product_objects $<TARGET_OBJECTS:${module_target}>)
endforeach()
