include(GNUInstallDirs)

option(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE
    "Enable integrated local avoidance" ${BEYONDTHESTARS_NATIVE_STANDALONE})
option(BEYONDTHESTARS_NATIVE_ENABLE_GROUND
    "Enable integrated ground navigation" ${BEYONDTHESTARS_NATIVE_STANDALONE})
option(BEYONDTHESTARS_NATIVE_ENABLE_VULKAN
    "Enable the optional Vulkan compute routing backend" OFF)
option(BEYONDTHESTARS_NATIVE_BUILD_TESTS
    "Build native package tests" ${BEYONDTHESTARS_NATIVE_STANDALONE})
option(BEYONDTHESTARS_NATIVE_VISUAL_EVIDENCE
    "Run native obstacle captures and render images with Python during tests" OFF)
if(BEYONDTHESTARS_NATIVE_VISUAL_EVIDENCE AND
   (NOT BEYONDTHESTARS_NATIVE_BUILD_TESTS OR NOT BEYONDTHESTARS_NATIVE_ENABLE_GROUND))
    message(FATAL_ERROR "Visual evidence requires native tests and Ground navigation")
endif()
option(BEYONDTHESTARS_NATIVE_BUILD_BENCHMARKS
    "Build native performance benchmarks" OFF)
option(BEYONDTHESTARS_NATIVE_VERIFY_BENCHMARKS
    "Register native benchmark correctness contracts with CTest" OFF)
option(BEYONDTHESTARS_NATIVE_BUILD_TOOLS
    "Build native simulator and diagnostic tools" ${BEYONDTHESTARS_NATIVE_STANDALONE})
option(BEYONDTHESTARS_NATIVE_INSTALL
    "Generate native package install rules" ${BEYONDTHESTARS_NATIVE_STANDALONE})
option(BEYONDTHESTARS_WARNINGS_AS_ERRORS
    "Treat warnings in first-party targets as build errors"
    ${BEYONDTHESTARS_NATIVE_STANDALONE})
option(BEYONDTHESTARS_ENABLE_PROFILING
    "Preserve native call stacks for sampling profilers" OFF)
option(BEYONDTHESTARS_MINGW_STATIC_RUNTIME
    "Embed the MinGW runtime in native Windows artifacts" ON)

# Native Windows artifacts must remain runnable outside the compiler's bin
# directory (CLion, CTest, Minecraft and foreign-language hosts all launch
# them from different working directories).  Make that deployment property
# uniform instead of relying on each launcher to repair PATH.
if(MINGW AND BEYONDTHESTARS_MINGW_STATIC_RUNTIME)
    add_link_options(-static -static-libgcc -static-libstdc++)
endif()

if(BEYONDTHESTARS_ENABLE_PROFILING)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fno-omit-frame-pointer -fno-optimize-sibling-calls)
        if(UNIX AND NOT APPLE)
            add_link_options(-Wl,--build-id)
        endif()
    else()
        message(FATAL_ERROR
            "BEYONDTHESTARS_ENABLE_PROFILING requires GCC or Clang")
    endif()
endif()

set(BEYONDTHESTARS_NATIVE_INSTALL_CMAKEDIR
    "${CMAKE_INSTALL_LIBDIR}/cmake/BeyondTheStars"
    CACHE STRING "Install location for BeyondTheStars CMake package files")

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/sources.cmake")

# native_api.h is the single source of truth for the stable C ABI version. Keep
# the shared-library filename and package metadata mechanically synchronized
# with the contract foreign-language bindings compile against.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/include/beyond_the_stars/native_api.h"
    bts_native_api_header)
foreach(component MAJOR MINOR PATCH)
    string(REGEX MATCH
        "BTS_NATIVE_ABI_VERSION_${component}[ \t]*=[ \t]*([0-9]+)"
        bts_native_abi_${component}_match
        "${bts_native_api_header}")
    if(NOT bts_native_abi_${component}_match)
        message(FATAL_ERROR
            "Unable to read ABI ${component} from beyond_the_stars/native_api.h")
    endif()
    set(BEYONDTHESTARS_NATIVE_ABI_VERSION_${component} "${CMAKE_MATCH_1}")
endforeach()
set(BEYONDTHESTARS_NATIVE_ABI_VERSION
    "${BEYONDTHESTARS_NATIVE_ABI_VERSION_MAJOR}.${BEYONDTHESTARS_NATIVE_ABI_VERSION_MINOR}.${BEYONDTHESTARS_NATIVE_ABI_VERSION_PATCH}")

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
        CXX_VISIBILITY_PRESET hidden
        POSITION_INDEPENDENT_CODE ON)
    # CMake maps inline visibility to a MinGW-only GCC flag that clang-tidy's
    # Clang parser does not understand. Production builds retain the flag;
    # analysis builds omit only this linker-visibility optimization.
    if(NOT MINGW OR NOT BEYONDTHESTARS_ENABLE_CLANG_TIDY)
        set_property(TARGET ${target} PROPERTY VISIBILITY_INLINES_HIDDEN YES)
    endif()
    if(WIN32)
        target_compile_definitions(${target} PRIVATE NOMINMAX)
    endif()
endfunction()

function(bts_enable_owned_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE
            "$<$<COMPILE_LANGUAGE:C,CXX>:/W4>"
            "$<$<COMPILE_LANGUAGE:CXX>:/permissive-;/Zc:__cplusplus>")
    else()
        target_compile_options(${target} PRIVATE
            "$<$<COMPILE_LANGUAGE:C,CXX>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow;-Wformat=2;-Wundef>"
            "$<$<COMPILE_LANGUAGE:CXX>:-Wsign-conversion;-Wnon-virtual-dtor;-Woverloaded-virtual;-Wold-style-cast;-Wnull-dereference;-Wdouble-promotion>")
    endif()
    if(BEYONDTHESTARS_WARNINGS_AS_ERRORS)
        set_property(TARGET ${target} PROPERTY COMPILE_WARNING_AS_ERROR ON)
    endif()
endfunction()

function(bts_enable_directory_owned_warnings)
    get_property(_bts_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    foreach(_bts_target IN LISTS _bts_targets)
        get_target_property(_bts_target_type ${_bts_target} TYPE)
        if(NOT _bts_target_type STREQUAL "UTILITY")
            bts_enable_owned_warnings(${_bts_target})
        endif()
    endforeach()
endfunction()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules.cmake")
if(BEYONDTHESTARS_NATIVE_ENABLE_VULKAN)
    find_path(BEYONDTHESTARS_VULKAN_INCLUDE_DIR vulkan/vulkan.h
        HINTS "$ENV{VULKAN_SDK}/Include" "$ENV{VULKAN_SDK}/include")
    if(NOT BEYONDTHESTARS_VULKAN_INCLUDE_DIR)
        message(FATAL_ERROR "Vulkan compute requires Vulkan headers; set BEYONDTHESTARS_VULKAN_INCLUDE_DIR")
    endif()
    target_include_directories(bts_planning SYSTEM PRIVATE "${BEYONDTHESTARS_VULKAN_INCLUDE_DIR}")
    target_compile_definitions(bts_planning PRIVATE BEYONDTHESTARS_NATIVE_ENABLE_VULKAN=1)
endif()
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/validate_architecture.cmake")

add_library(beyond_the_stars_native STATIC
    ${bts_product_objects}
    ${BEYONDTHESTARS_NATIVE_PUBLIC_HEADERS}
    ${BEYONDTHESTARS_NATIVE_INTERNAL_HEADERS})
add_library(BeyondTheStars::Native ALIAS beyond_the_stars_native)

add_library(beyond_the_stars_c SHARED
    $<TARGET_OBJECTS:bts_c_api>)
add_library(BeyondTheStars::CAPI ALIAS beyond_the_stars_c)

find_package(Threads REQUIRED)
target_link_libraries(beyond_the_stars_native
    PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
target_compile_features(beyond_the_stars_native PUBLIC cxx_std_20)
target_include_directories(beyond_the_stars_native
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")

target_link_libraries(beyond_the_stars_c PRIVATE beyond_the_stars_native)
target_compile_features(beyond_the_stars_c PRIVATE cxx_std_20)
target_include_directories(beyond_the_stars_c
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_compile_definitions(beyond_the_stars_c
    PUBLIC BTS_NATIVE_SHARED=1)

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
    POSITION_INDEPENDENT_CODE ON)

set_target_properties(beyond_the_stars_c PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
    EXPORT_NAME CAPI
    OUTPUT_NAME beyond_the_stars_c
    POSITION_INDEPENDENT_CODE ON
    VERSION "${BEYONDTHESTARS_NATIVE_ABI_VERSION}"
    SOVERSION "${BEYONDTHESTARS_NATIVE_ABI_VERSION_MAJOR}")

if(BEYONDTHESTARS_NATIVE_INSTALL)
    include(CMakePackageConfigHelpers)

    install(TARGETS
        beyond_the_stars_native
        beyond_the_stars_c
        beyond_the_stars_plugin_sdk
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
        "${PROJECT_SOURCE_DIR}/CHANGELOG.md"
        "${PROJECT_SOURCE_DIR}/docs/api_stability.md"
        "${PROJECT_SOURCE_DIR}/third_party.md"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars")
    # Package only notices for source that is actually linked into this configuration. A notice is
    # removed together with the last derived source, never merely because that source is scheduled
    # for a future rewrite.
    set(bts_required_native_licenses
        DISTANCE_FIELD_LICENSE
        SPATIAL_INDEX_LICENSE)
    if(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
        list(APPEND bts_required_native_licenses AVOIDANCE_LICENSE)
    endif()
    if(BEYONDTHESTARS_NATIVE_ENABLE_GROUND)
        list(APPEND bts_required_native_licenses GROUND_NAVMESH_LICENSE)
    endif()
    foreach(license_file IN LISTS bts_required_native_licenses)
        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/licenses/${license_file}")
            message(FATAL_ERROR "Required third-party notice is missing: ${license_file}")
        endif()
        string(REPLACE "_" "-" installed_license_name "${license_file}")
        install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/licenses/${license_file}"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars/licenses"
            RENAME "${installed_license_name}")
    endforeach()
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
