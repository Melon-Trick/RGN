include_guard(GLOBAL)

include(CMakeParseArguments)

# Every implementation module is a real object target, including optional
# modules that are not linked into the selected product configuration. This
# gives IDEs a compilation context for every translation unit without changing
# which capabilities are shipped by a minimal build.
function(bts_add_native_module target)
    cmake_parse_arguments(PARSE_ARGV 1 module
        "THIRD_PARTY" "" "SOURCES;SYSTEM_INCLUDES")

    if(NOT module_SOURCES)
        message(FATAL_ERROR "Native module ${target} has no sources")
    endif()

    add_library(${target} OBJECT EXCLUDE_FROM_ALL ${module_SOURCES})
    bts_configure_object_target(${target})
    if(NOT module_THIRD_PARTY)
        bts_enable_owned_warnings(${target})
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
bts_add_native_module(bts_c_api
    SOURCES ${BEYONDTHESTARS_NATIVE_C_API_SOURCES})
bts_add_native_module(bts_plugins
    SOURCES ${BEYONDTHESTARS_NATIVE_PLUGIN_SOURCES})

set(avoidance_generated
    "${CMAKE_CURRENT_BINARY_DIR}/generated/avoidance")
file(MAKE_DIRECTORY "${avoidance_generated}")

bts_add_native_module(bts_avoidance
    SOURCES ${BEYONDTHESTARS_NATIVE_AVOIDANCE_SOURCES}
    SYSTEM_INCLUDES
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/avoidance/reciprocal"
        "${avoidance_generated}")
bts_add_native_module(bts_avoidance_reciprocal THIRD_PARTY
    SOURCES ${BEYONDTHESTARS_NATIVE_RECIPROCAL_AVOIDANCE_SOURCES}
    SYSTEM_INCLUDES
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/avoidance/reciprocal"
        "${avoidance_generated}")

include(GenerateExportHeader)
generate_export_header(bts_avoidance_reciprocal BASE_NAME BTS_AVOIDANCE
    EXPORT_FILE_NAME "${avoidance_generated}/Export.h")

bts_add_native_module(bts_ground
    SOURCES ${BEYONDTHESTARS_NATIVE_GROUND_SOURCES}
    SYSTEM_INCLUDES
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/ground/build"
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/ground/query")
bts_add_native_module(bts_ground_detail THIRD_PARTY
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
    bts_c_api
    bts_plugins)

if(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
    list(APPEND bts_product_modules
        bts_avoidance
        bts_avoidance_reciprocal)
endif()

if(BEYONDTHESTARS_NATIVE_ENABLE_GROUND)
    list(APPEND bts_product_modules
        bts_ground
        bts_ground_detail)
endif()

set(bts_product_objects)
foreach(module_target IN LISTS bts_product_modules)
    list(APPEND bts_product_objects $<TARGET_OBJECTS:${module_target}>)
endforeach()
