include(GNUInstallDirs)

option(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE
    "Enable integrated local avoidance" ${BEYONDTHESTARS_NATIVE_STANDALONE})
option(BEYONDTHESTARS_NATIVE_ENABLE_GROUND
    "Enable integrated ground navigation" ${BEYONDTHESTARS_NATIVE_STANDALONE})
option(BEYONDTHESTARS_NATIVE_BUILD_TESTS
    "Build native package tests" ${BEYONDTHESTARS_NATIVE_STANDALONE})
option(BEYONDTHESTARS_NATIVE_BUILD_BENCHMARKS
    "Build native performance benchmarks" OFF)
option(BEYONDTHESTARS_NATIVE_BUILD_TOOLS
    "Build native simulator and diagnostic tools" ${BEYONDTHESTARS_NATIVE_STANDALONE})
option(BEYONDTHESTARS_NATIVE_INSTALL
    "Generate native package install rules" ${BEYONDTHESTARS_NATIVE_STANDALONE})

set(BEYONDTHESTARS_NATIVE_INSTALL_CMAKEDIR
    "${CMAKE_INSTALL_LIBDIR}/cmake/BeyondTheStars"
    CACHE STRING "Install location for BeyondTheStars CMake package files")

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/sources.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/validate_architecture.cmake")

# Private targets enforce module boundaries while consumers still install and
# link one BeyondTheStars::Native product.
add_library(bts_contracts INTERFACE)
target_compile_features(bts_contracts INTERFACE cxx_std_20)
target_include_directories(bts_contracts INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")

add_library(beyond_the_stars_plugin_sdk INTERFACE)
add_library(BeyondTheStars::PluginSDK ALIAS beyond_the_stars_plugin_sdk)
target_include_directories(beyond_the_stars_plugin_sdk INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
set_target_properties(beyond_the_stars_plugin_sdk PROPERTIES
    EXPORT_NAME PluginSDK)

function(bts_configure_object_target target)
    target_link_libraries(${target} PRIVATE bts_contracts)
    target_include_directories(${target} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/internal")
    target_compile_features(${target} PRIVATE cxx_std_20)
    set_target_properties(${target} PROPERTIES
        CXX_EXTENSIONS OFF
        POSITION_INDEPENDENT_CODE ON)
    if(WIN32)
        target_compile_definitions(${target} PRIVATE NOMINMAX)
    endif()
endfunction()

function(bts_enable_owned_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endfunction()

add_library(bts_foundation OBJECT
    ${BEYONDTHESTARS_NATIVE_FOUNDATION_SOURCES})
add_library(bts_world OBJECT
    ${BEYONDTHESTARS_NATIVE_WORLD_SOURCES})
add_library(bts_planning OBJECT
    ${BEYONDTHESTARS_NATIVE_PLANNING_SOURCES}
    ${BEYONDTHESTARS_NATIVE_PLANNING_PIPELINE_SOURCES})
add_library(bts_registry OBJECT
    ${BEYONDTHESTARS_NATIVE_REGISTRY_SOURCES})
add_library(bts_providers OBJECT
    ${BEYONDTHESTARS_NATIVE_PROVIDER_SOURCES})
add_library(bts_observability OBJECT
    ${BEYONDTHESTARS_NATIVE_OBSERVABILITY_SOURCES})
add_library(bts_runtime OBJECT
    ${BEYONDTHESTARS_NATIVE_RUNTIME_SOURCES})
add_library(bts_c_api OBJECT
    ${BEYONDTHESTARS_NATIVE_C_API_SOURCES})
add_library(bts_plugins OBJECT
    ${BEYONDTHESTARS_NATIVE_PLUGIN_SOURCES})

set(bts_owned_targets
    bts_foundation
    bts_world
    bts_planning
    bts_registry
    bts_providers
    bts_observability
    bts_runtime
    bts_c_api
    bts_plugins)
foreach(target IN LISTS bts_owned_targets)
    bts_configure_object_target(${target})
    bts_enable_owned_warnings(${target})
endforeach()

set(bts_product_objects
    $<TARGET_OBJECTS:bts_foundation>
    $<TARGET_OBJECTS:bts_world>
    $<TARGET_OBJECTS:bts_planning>
    $<TARGET_OBJECTS:bts_registry>
    $<TARGET_OBJECTS:bts_providers>
    $<TARGET_OBJECTS:bts_observability>
    $<TARGET_OBJECTS:bts_runtime>
    $<TARGET_OBJECTS:bts_c_api>
    $<TARGET_OBJECTS:bts_plugins>)

if(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
    add_library(bts_motion OBJECT
        ${BEYONDTHESTARS_NATIVE_AVOIDANCE_SOURCES})
    add_library(bts_backend_avoidance OBJECT
        ${BEYONDTHESTARS_NATIVE_RECIPROCAL_AVOIDANCE_SOURCES})
    bts_configure_object_target(bts_motion)
    bts_configure_object_target(bts_backend_avoidance)
    bts_enable_owned_warnings(bts_motion)

    include(GenerateExportHeader)
    set(avoidance_generated
        "${CMAKE_CURRENT_BINARY_DIR}/generated/avoidance")
    file(MAKE_DIRECTORY "${avoidance_generated}")
    generate_export_header(bts_backend_avoidance BASE_NAME BTS_AVOIDANCE
        EXPORT_FILE_NAME "${avoidance_generated}/Export.h")
    foreach(target bts_motion bts_backend_avoidance)
        target_include_directories(${target} SYSTEM PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/avoidance/reciprocal"
            "${avoidance_generated}")
    endforeach()
    list(APPEND bts_product_objects
        $<TARGET_OBJECTS:bts_motion>
        $<TARGET_OBJECTS:bts_backend_avoidance>)
endif()

if(BEYONDTHESTARS_NATIVE_ENABLE_GROUND)
    add_library(bts_ground_provider OBJECT
        ${BEYONDTHESTARS_NATIVE_GROUND_SOURCES})
    add_library(bts_backend_ground OBJECT
        ${BEYONDTHESTARS_NATIVE_GROUND_INTERNAL_SOURCES})
    bts_configure_object_target(bts_ground_provider)
    bts_configure_object_target(bts_backend_ground)
    bts_enable_owned_warnings(bts_ground_provider)
    foreach(target bts_ground_provider bts_backend_ground)
        target_include_directories(${target} SYSTEM PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/ground/build"
            "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/ground/query")
    endforeach()
    list(APPEND bts_product_objects
        $<TARGET_OBJECTS:bts_ground_provider>
        $<TARGET_OBJECTS:bts_backend_ground>)
endif()

add_library(beyond_the_stars_native
    ${bts_product_objects}
    ${BEYONDTHESTARS_NATIVE_PUBLIC_HEADERS}
    ${BEYONDTHESTARS_NATIVE_INTERNAL_HEADERS})
add_library(BeyondTheStars::Native ALIAS beyond_the_stars_native)

find_package(Threads REQUIRED)
target_link_libraries(beyond_the_stars_native
    PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
target_compile_features(beyond_the_stars_native PUBLIC cxx_std_20)
target_include_directories(beyond_the_stars_native
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")

if(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
    target_compile_definitions(beyond_the_stars_native
        PUBLIC BEYONDTHESTARS_HAS_AVOIDANCE=1)
endif()
if(BEYONDTHESTARS_NATIVE_ENABLE_GROUND)
    target_compile_definitions(beyond_the_stars_native
        PUBLIC BEYONDTHESTARS_HAS_GROUND=1)
endif()

set_target_properties(beyond_the_stars_native PROPERTIES
    CXX_EXTENSIONS OFF
    EXPORT_NAME Native
    OUTPUT_NAME beyond_the_stars_native
    POSITION_INDEPENDENT_CODE ON
    VERSION "${PROJECT_VERSION}"
    SOVERSION "${PROJECT_VERSION_MAJOR}"
    WINDOWS_EXPORT_ALL_SYMBOLS ON)

if(BEYONDTHESTARS_NATIVE_INSTALL)
    include(CMakePackageConfigHelpers)

    install(TARGETS beyond_the_stars_native beyond_the_stars_plugin_sdk
        EXPORT BeyondTheStarsNativeTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
        INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    install(DIRECTORY include/beyond_the_stars
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    install(EXPORT BeyondTheStarsNativeTargets
        FILE BeyondTheStarsNativeTargets.cmake
        NAMESPACE BeyondTheStars::
        DESTINATION "${BEYONDTHESTARS_NATIVE_INSTALL_CMAKEDIR}")

    configure_package_config_file(
        cmake/beyond_the_stars_config.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/BeyondTheStarsConfig.cmake"
        INSTALL_DESTINATION "${BEYONDTHESTARS_NATIVE_INSTALL_CMAKEDIR}")
    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/BeyondTheStarsConfigVersion.cmake"
        VERSION "${PROJECT_VERSION}"
        COMPATIBILITY SameMajorVersion)
    install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/BeyondTheStarsConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/BeyondTheStarsConfigVersion.cmake"
        DESTINATION "${BEYONDTHESTARS_NATIVE_INSTALL_CMAKEDIR}")
    install(FILES
        "${PROJECT_SOURCE_DIR}/LICENSE"
        "${PROJECT_SOURCE_DIR}/third_party.md"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars")
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/licenses/AVOIDANCE_LICENSE"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars/licenses"
        RENAME AVOIDANCE-LICENSE)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/licenses/DISTANCE_FIELD_LICENSE"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars/licenses"
        RENAME DISTANCE-FIELD-LICENSE)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/licenses/GROUND_NAVMESH_LICENSE"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars/licenses"
        RENAME GROUND-NAVMESH-LICENSE)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/licenses/SPATIAL_INDEX_LICENSE"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars/licenses"
        RENAME SPATIAL-INDEX-LICENSE)
endif()

if(BEYONDTHESTARS_NATIVE_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(BEYONDTHESTARS_NATIVE_BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()

if(BEYONDTHESTARS_NATIVE_BUILD_TOOLS)
    add_subdirectory(tools)
endif()
