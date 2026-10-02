include(GNUInstallDirs)

option(RGN_NATIVE_ENABLE_AVOIDANCE
    "Enable integrated local avoidance" ${RGN_NATIVE_STANDALONE})
option(RGN_NATIVE_ENABLE_GROUND
    "Enable integrated ground navigation" ${RGN_NATIVE_STANDALONE})
option(RGN_NATIVE_ENABLE_VULKAN
    "Enable the optional Vulkan compute routing backend" OFF)
option(RGN_NATIVE_BUILD_TESTS
    "Build native package tests" ${RGN_NATIVE_STANDALONE})
option(RGN_NATIVE_VISUAL_EVIDENCE
    "Run native obstacle captures and render images with Python during tests" OFF)
if(RGN_NATIVE_VISUAL_EVIDENCE AND
   (NOT RGN_NATIVE_BUILD_TESTS OR NOT RGN_NATIVE_ENABLE_GROUND))
    message(FATAL_ERROR "Visual evidence requires native tests and Ground navigation")
endif()
option(RGN_NATIVE_BUILD_BENCHMARKS
    "Build native performance benchmarks" OFF)
option(RGN_NATIVE_VERIFY_BENCHMARKS
    "Register native benchmark correctness contracts with CTest" OFF)
option(RGN_NATIVE_BUILD_TOOLS
    "Build native simulator and diagnostic tools" ${RGN_NATIVE_STANDALONE})
option(RGN_NATIVE_INSTALL
    "Generate native package install rules" ${RGN_NATIVE_STANDALONE})
option(RGN_WARNINGS_AS_ERRORS
    "Treat warnings in first-party targets as build errors"
    ${RGN_NATIVE_STANDALONE})
option(RGN_ENABLE_PROFILING
    "Preserve native call stacks for sampling profilers" OFF)
option(RGN_MINGW_STATIC_RUNTIME
    "Embed the MinGW runtime in native Windows artifacts" ON)

# Native Windows artifacts must remain runnable outside the compiler's bin
# directory (CLion, CTest, Minecraft and foreign-language hosts all launch
# them from different working directories).  Make that deployment property
# uniform instead of relying on each launcher to repair PATH.
if(MINGW AND RGN_MINGW_STATIC_RUNTIME)
    add_link_options(-static -static-libgcc -static-libstdc++)
endif()

if(RGN_ENABLE_PROFILING)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fno-omit-frame-pointer -fno-optimize-sibling-calls)
        if(UNIX AND NOT APPLE)
            add_link_options(-Wl,--build-id)
        endif()
    else()
        message(FATAL_ERROR
            "RGN_ENABLE_PROFILING requires GCC or Clang")
    endif()
endif()

set(RGN_NATIVE_INSTALL_CMAKEDIR
    "${CMAKE_INSTALL_LIBDIR}/cmake/RGN"
    CACHE STRING "Install location for RGN CMake package files")

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/sources.cmake")

# native_api.h is the single source of truth for the stable C ABI version. Keep
# the shared-library filename and package metadata mechanically synchronized
# with the contract foreign-language bindings compile against.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/include/rgn/native_api.h"
    rgn_native_api_header)
foreach(component MAJOR MINOR PATCH)
    string(REGEX MATCH
        "RGN_NATIVE_ABI_VERSION_${component}[ \t]*=[ \t]*([0-9]+)"
        rgn_native_abi_${component}_match
        "${rgn_native_api_header}")
    if(NOT rgn_native_abi_${component}_match)
        message(FATAL_ERROR
            "Unable to read ABI ${component} from rgn/native_api.h")
    endif()
    set(RGN_NATIVE_ABI_VERSION_${component} "${CMAKE_MATCH_1}")
endforeach()
set(RGN_NATIVE_ABI_VERSION
    "${RGN_NATIVE_ABI_VERSION_MAJOR}.${RGN_NATIVE_ABI_VERSION_MINOR}.${RGN_NATIVE_ABI_VERSION_PATCH}")

# Private targets enforce module boundaries while consumers still install and
# link one RGN::Native product.
add_library(rgn_contracts INTERFACE)
target_compile_features(rgn_contracts INTERFACE cxx_std_20)
target_include_directories(rgn_contracts INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")

add_library(rgn_plugin_sdk INTERFACE)
add_library(RGN::PluginSDK ALIAS rgn_plugin_sdk)
target_include_directories(rgn_plugin_sdk INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
set_target_properties(rgn_plugin_sdk PROPERTIES
    EXPORT_NAME PluginSDK)

function(rgn_configure_object_target target)
    target_link_libraries(${target} PRIVATE rgn_contracts)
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
    if(NOT MINGW OR NOT RGN_ENABLE_CLANG_TIDY)
        set_property(TARGET ${target} PROPERTY VISIBILITY_INLINES_HIDDEN YES)
    endif()
    if(WIN32)
        target_compile_definitions(${target} PRIVATE NOMINMAX)
    endif()
endfunction()

function(rgn_enable_owned_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE
            "$<$<COMPILE_LANGUAGE:C,CXX>:/W4>"
            "$<$<COMPILE_LANGUAGE:CXX>:/permissive-;/Zc:__cplusplus>")
    else()
        target_compile_options(${target} PRIVATE
            "$<$<COMPILE_LANGUAGE:C,CXX>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow;-Wformat=2;-Wundef>"
            "$<$<COMPILE_LANGUAGE:CXX>:-Wsign-conversion;-Wnon-virtual-dtor;-Woverloaded-virtual;-Wold-style-cast;-Wnull-dereference;-Wdouble-promotion>")
    endif()
    if(RGN_WARNINGS_AS_ERRORS)
        set_property(TARGET ${target} PROPERTY COMPILE_WARNING_AS_ERROR ON)
    endif()
endfunction()

function(rgn_enable_directory_owned_warnings)
    get_property(_rgn_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    foreach(_rgn_target IN LISTS _rgn_targets)
        get_target_property(_rgn_target_type ${_rgn_target} TYPE)
        if(NOT _rgn_target_type STREQUAL "UTILITY")
            rgn_enable_owned_warnings(${_rgn_target})
        endif()
    endforeach()
endfunction()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules.cmake")
if(RGN_NATIVE_ENABLE_VULKAN)
    find_path(RGN_VULKAN_INCLUDE_DIR vulkan/vulkan.h
        HINTS "$ENV{VULKAN_SDK}/Include" "$ENV{VULKAN_SDK}/include")
    if(NOT RGN_VULKAN_INCLUDE_DIR)
        message(FATAL_ERROR "Vulkan compute requires Vulkan headers; set RGN_VULKAN_INCLUDE_DIR")
    endif()
    target_include_directories(rgn_planning SYSTEM PRIVATE "${RGN_VULKAN_INCLUDE_DIR}")
    target_compile_definitions(rgn_planning PRIVATE RGN_NATIVE_ENABLE_VULKAN=1)
endif()
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/validate_architecture.cmake")

add_library(rgn_native STATIC
    ${rgn_product_objects}
    ${RGN_NATIVE_PUBLIC_HEADERS}
    ${RGN_NATIVE_INTERNAL_HEADERS})
add_library(RGN::Native ALIAS rgn_native)

add_library(rgn_c SHARED
    $<TARGET_OBJECTS:rgn_c_api>)
add_library(RGN::CAPI ALIAS rgn_c)

find_package(Threads REQUIRED)
target_link_libraries(rgn_native
    PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
target_compile_features(rgn_native PUBLIC cxx_std_20)
target_include_directories(rgn_native
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")

target_link_libraries(rgn_c PRIVATE rgn_native)
target_compile_features(rgn_c PRIVATE cxx_std_20)
target_include_directories(rgn_c
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_compile_definitions(rgn_c
    PUBLIC RGN_NATIVE_SHARED=1)

if(RGN_NATIVE_ENABLE_AVOIDANCE)
    target_compile_definitions(rgn_native
        PUBLIC RGN_HAS_AVOIDANCE=1)
endif()
if(RGN_NATIVE_ENABLE_GROUND)
    target_compile_definitions(rgn_native
        PUBLIC RGN_HAS_GROUND=1)
endif()

set_target_properties(rgn_native PROPERTIES
    CXX_EXTENSIONS OFF
    EXPORT_NAME Native
    OUTPUT_NAME rgn_native
    POSITION_INDEPENDENT_CODE ON)

set_target_properties(rgn_c PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
    EXPORT_NAME CAPI
    OUTPUT_NAME rgn_c
    POSITION_INDEPENDENT_CODE ON
    VERSION "${RGN_NATIVE_ABI_VERSION}"
    SOVERSION "${RGN_NATIVE_ABI_VERSION_MAJOR}")

if(RGN_NATIVE_INSTALL)
    include(CMakePackageConfigHelpers)

    install(TARGETS
        rgn_native
        rgn_c
        rgn_plugin_sdk
        EXPORT RGNNativeTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
        INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    install(DIRECTORY include/rgn
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    install(EXPORT RGNNativeTargets
        FILE RGNNativeTargets.cmake
        NAMESPACE RGN::
        DESTINATION "${RGN_NATIVE_INSTALL_CMAKEDIR}")

    configure_package_config_file(
        cmake/rgn_config.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/RGNConfig.cmake"
        INSTALL_DESTINATION "${RGN_NATIVE_INSTALL_CMAKEDIR}")
    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/RGNConfigVersion.cmake"
        VERSION "${PROJECT_VERSION}"
        COMPATIBILITY SameMajorVersion)
    install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/RGNConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/RGNConfigVersion.cmake"
        DESTINATION "${RGN_NATIVE_INSTALL_CMAKEDIR}")
    install(FILES
        "${PROJECT_SOURCE_DIR}/LICENSE"
        "${PROJECT_SOURCE_DIR}/CHANGELOG.md"
        "${PROJECT_SOURCE_DIR}/docs/api_stability.md"
        "${PROJECT_SOURCE_DIR}/third_party.md"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/RGN")
    # Package only notices for source that is actually linked into this configuration. A notice is
    # removed together with the last derived source, never merely because that source is scheduled
    # for a future rewrite.
    set(rgn_required_native_licenses
        DISTANCE_FIELD_LICENSE
        SPATIAL_INDEX_LICENSE)
    if(RGN_NATIVE_ENABLE_AVOIDANCE)
        list(APPEND rgn_required_native_licenses AVOIDANCE_LICENSE)
    endif()
    if(RGN_NATIVE_ENABLE_GROUND)
        list(APPEND rgn_required_native_licenses GROUND_NAVMESH_LICENSE)
    endif()
    foreach(license_file IN LISTS rgn_required_native_licenses)
        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/licenses/${license_file}")
            message(FATAL_ERROR "Required third-party notice is missing: ${license_file}")
        endif()
        string(REPLACE "_" "-" installed_license_name "${license_file}")
        install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/licenses/${license_file}"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/RGN/licenses"
            RENAME "${installed_license_name}")
    endforeach()
endif()

if(RGN_NATIVE_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(RGN_NATIVE_BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()

if(RGN_NATIVE_BUILD_TOOLS)
    add_subdirectory(tools)
endif()
