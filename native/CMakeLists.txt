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

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/Sources.cmake")

# Internal modules enforce dependency direction while the installed product
# remains a single BeyondTheStars::Native library.
add_library(bts_foundation INTERFACE)
target_compile_features(bts_foundation INTERFACE cxx_std_20)
target_include_directories(bts_foundation INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")

add_library(bts_registry OBJECT ${BEYONDTHESTARS_NATIVE_REGISTRY_SOURCES})
target_link_libraries(bts_registry PRIVATE bts_foundation)
target_include_directories(bts_registry PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/internal")
set_target_properties(bts_registry PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON)

add_library(bts_planning_pipeline OBJECT
    ${BEYONDTHESTARS_NATIVE_PLANNING_PIPELINE_SOURCES})
target_link_libraries(bts_planning_pipeline PRIVATE bts_foundation)
set_target_properties(bts_planning_pipeline PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON)

set(beyond_the_stars_native_sources
    ${BEYONDTHESTARS_NATIVE_CORE_SOURCES}
    $<TARGET_OBJECTS:bts_registry>
    $<TARGET_OBJECTS:bts_planning_pipeline>
    ${BEYONDTHESTARS_NATIVE_PUBLIC_HEADERS}
    ${BEYONDTHESTARS_NATIVE_INTERNAL_HEADERS}
    ${BEYONDTHESTARS_NATIVE_DISTANCE_BACKEND_SOURCES}
    ${BEYONDTHESTARS_NATIVE_DISTANCE_BACKEND_HEADERS}
    ${BEYONDTHESTARS_NATIVE_SPATIAL_BACKEND_HEADERS})
if(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
    list(APPEND beyond_the_stars_native_sources
        ${BEYONDTHESTARS_NATIVE_AVOIDANCE_SOURCES}
        ${BEYONDTHESTARS_NATIVE_AVOIDANCE_BACKEND_SOURCES}
        ${BEYONDTHESTARS_NATIVE_AVOIDANCE_BACKEND_HEADERS})
endif()
if(BEYONDTHESTARS_NATIVE_ENABLE_GROUND)
    list(APPEND beyond_the_stars_native_sources
        ${BEYONDTHESTARS_NATIVE_GROUND_SOURCES}
        ${BEYONDTHESTARS_NATIVE_GROUND_BACKEND_SOURCES}
        ${BEYONDTHESTARS_NATIVE_GROUND_BACKEND_HEADERS})
endif()

add_library(beyond_the_stars_native ${beyond_the_stars_native_sources})
add_library(BeyondTheStars::Native ALIAS beyond_the_stars_native)

find_package(Threads REQUIRED)
target_link_libraries(beyond_the_stars_native PUBLIC Threads::Threads)

target_compile_features(beyond_the_stars_native PUBLIC cxx_std_20)
target_include_directories(beyond_the_stars_native
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/internal")
target_include_directories(beyond_the_stars_native SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/distance/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/spatial/include")

if(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
    include(GenerateExportHeader)
    set(avoidance_generated
        "${CMAKE_CURRENT_BINARY_DIR}/generated/avoidance")
    file(MAKE_DIRECTORY "${avoidance_generated}")
    generate_export_header(beyond_the_stars_native BASE_NAME BTS_AVOIDANCE
        EXPORT_FILE_NAME "${avoidance_generated}/Export.h")
    target_include_directories(beyond_the_stars_native SYSTEM PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/backends/avoidance/include"
        "${avoidance_generated}")
    target_compile_definitions(beyond_the_stars_native
        PUBLIC BEYONDTHESTARS_HAS_AVOIDANCE=1)
endif()

if(BEYONDTHESTARS_NATIVE_ENABLE_GROUND)
    target_include_directories(beyond_the_stars_native SYSTEM PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/build/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/query/include")
    target_compile_definitions(beyond_the_stars_native
        PUBLIC BEYONDTHESTARS_HAS_GROUND=1)
endif()

if(WIN32)
    target_compile_definitions(beyond_the_stars_native PRIVATE NOMINMAX)
endif()

set(beyond_the_stars_owned_sources
    ${BEYONDTHESTARS_NATIVE_CORE_SOURCES}
    ${BEYONDTHESTARS_NATIVE_REGISTRY_SOURCES}
    ${BEYONDTHESTARS_NATIVE_PLANNING_PIPELINE_SOURCES}
    ${BEYONDTHESTARS_NATIVE_AVOIDANCE_SOURCES}
    ${BEYONDTHESTARS_NATIVE_GROUND_SOURCES})
if(MSVC)
    set_source_files_properties(${beyond_the_stars_owned_sources}
        PROPERTIES COMPILE_OPTIONS "/W4;/permissive-")
else()
    set_source_files_properties(${beyond_the_stars_owned_sources}
        PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow")
endif()

set_source_files_properties(
    ${BEYONDTHESTARS_NATIVE_DISTANCE_BACKEND_SOURCES}
    ${BEYONDTHESTARS_NATIVE_AVOIDANCE_BACKEND_SOURCES}
    ${BEYONDTHESTARS_NATIVE_GROUND_BACKEND_SOURCES}
    PROPERTIES SKIP_LINTING ON)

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

    install(TARGETS beyond_the_stars_native
        EXPORT BeyondTheStarsNativeTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
        INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    install(DIRECTORY include/BeyondTheStars
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    install(EXPORT BeyondTheStarsNativeTargets
        FILE BeyondTheStarsNativeTargets.cmake
        NAMESPACE BeyondTheStars::
        DESTINATION "${BEYONDTHESTARS_NATIVE_INSTALL_CMAKEDIR}")

    configure_package_config_file(
        cmake/BeyondTheStarsConfig.cmake.in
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
        "${PROJECT_SOURCE_DIR}/THIRD_PARTY.md"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars")
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/backends/avoidance/LICENSE"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars/licenses"
        RENAME AVOIDANCE-LICENSE)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/backends/distance/LICENSE"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars/licenses"
        RENAME DISTANCE-FIELD-LICENSE)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/backends/ground/LICENSE"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars/licenses"
        RENAME GROUND-NAVMESH-LICENSE)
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
