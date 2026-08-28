include(GNUInstallDirs)

# Domain backends are compiled into the same target and remain opt-in so
# consumers only pay for the navigation domains they use.
option(BEYONDTHESTARS_ENABLE_AVOIDANCE "Enable integrated local avoidance" OFF)
option(BEYONDTHESTARS_ENABLE_GROUND "Enable integrated ground navigation" OFF)
option(BEYONDTHESTARS_BUILD_TESTS "Build BeyondTheStars tests"
    ${BEYONDTHESTARS_STANDALONE_BUILD})
option(BEYONDTHESTARS_INSTALL "Generate BeyondTheStars package rules"
    ${BEYONDTHESTARS_STANDALONE_BUILD})

set(BEYONDTHESTARS_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/BeyondTheStars"
    CACHE STRING "Install location for BeyondTheStars CMake package files")

include("${CMAKE_CURRENT_SOURCE_DIR}/CMake/Sources.cmake")
set(beyond_the_stars_sources ${BEYONDTHESTARS_CORE_SOURCES})
if(BEYONDTHESTARS_ENABLE_AVOIDANCE)
    list(APPEND beyond_the_stars_sources
        ${BEYONDTHESTARS_AVOIDANCE_SOURCES}
        ${BEYONDTHESTARS_AVOIDANCE_BACKEND_SOURCES})
endif()
if(BEYONDTHESTARS_ENABLE_GROUND)
    list(APPEND beyond_the_stars_sources
        ${BEYONDTHESTARS_GROUND_SOURCES}
        ${BEYONDTHESTARS_GROUND_BACKEND_SOURCES})
endif()

# Every integrated subsystem is compiled into this one library. There are no
# public backend targets and no nested dependency repositories.
add_library(beyond_the_stars ${beyond_the_stars_sources})
add_library(BeyondTheStars::BeyondTheStars ALIAS beyond_the_stars)
target_compile_features(beyond_the_stars PUBLIC cxx_std_20)
target_include_directories(beyond_the_stars PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Include>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/API>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_include_directories(beyond_the_stars PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Internal")
target_include_directories(beyond_the_stars SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Spatial/Indexing")

if(BEYONDTHESTARS_ENABLE_AVOIDANCE)
    include(GenerateExportHeader)
    set(avoidance_generated "${CMAKE_CURRENT_BINARY_DIR}/Generated/Avoidance")
    file(MAKE_DIRECTORY "${avoidance_generated}")
    generate_export_header(beyond_the_stars BASE_NAME RVO3D
        EXPORT_FILE_NAME "${avoidance_generated}/Export.h")
    target_include_directories(beyond_the_stars SYSTEM PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Avoidance/Reciprocal/src"
        "${avoidance_generated}")
    target_compile_definitions(beyond_the_stars PUBLIC BEYONDTHESTARS_HAS_AVOIDANCE=1)
endif()

if(BEYONDTHESTARS_ENABLE_GROUND)
    target_include_directories(beyond_the_stars SYSTEM PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Ground/NavMesh/Recast/Include"
        "${CMAKE_CURRENT_SOURCE_DIR}/Ground/NavMesh/Detour/Include")
    target_compile_definitions(beyond_the_stars PUBLIC BEYONDTHESTARS_HAS_GROUND=1)
endif()

if(WIN32)
    target_compile_definitions(beyond_the_stars PRIVATE NOMINMAX)
endif()
set(beyond_the_stars_owned_sources
    ${BEYONDTHESTARS_CORE_SOURCES}
    ${BEYONDTHESTARS_AVOIDANCE_SOURCES}
    ${BEYONDTHESTARS_GROUND_SOURCES})
if(MSVC)
    set_source_files_properties(${beyond_the_stars_owned_sources}
        PROPERTIES COMPILE_OPTIONS "/W4;/permissive-")
else()
    set_source_files_properties(${beyond_the_stars_owned_sources}
        PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow")
endif()

# Imported snapshots retain their upstream warning profile; strict project flags
# apply only to BeyondTheStars-owned code.
set_source_files_properties(
    ${BEYONDTHESTARS_AVOIDANCE_BACKEND_SOURCES}
    ${BEYONDTHESTARS_GROUND_BACKEND_SOURCES}
    PROPERTIES SKIP_LINTING ON)

set_target_properties(beyond_the_stars PROPERTIES
    CXX_EXTENSIONS OFF
    EXPORT_NAME BeyondTheStars
    POSITION_INDEPENDENT_CODE ON
    VERSION "${PROJECT_VERSION}"
    SOVERSION "${PROJECT_VERSION_MAJOR}"
    WINDOWS_EXPORT_ALL_SYMBOLS ON)

if(BEYONDTHESTARS_INSTALL)
    include(CMakePackageConfigHelpers)
    install(TARGETS beyond_the_stars
        EXPORT BeyondTheStarsTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
        INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    install(DIRECTORY API/beyond_the_stars DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    install(DIRECTORY Include/BeyondTheStars DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    install(EXPORT BeyondTheStarsTargets
        FILE BeyondTheStarsTargets.cmake
        NAMESPACE BeyondTheStars::
        DESTINATION "${BEYONDTHESTARS_INSTALL_CMAKEDIR}")

    configure_package_config_file(
        CMake/BeyondTheStarsConfig.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/BeyondTheStarsConfig.cmake"
        INSTALL_DESTINATION "${BEYONDTHESTARS_INSTALL_CMAKEDIR}")
    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/BeyondTheStarsConfigVersion.cmake"
        VERSION "${PROJECT_VERSION}"
        COMPATIBILITY SameMajorVersion)
    install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/BeyondTheStarsConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/BeyondTheStarsConfigVersion.cmake"
        DESTINATION "${BEYONDTHESTARS_INSTALL_CMAKEDIR}")
    install(FILES
        "${PROJECT_SOURCE_DIR}/LICENSE"
        "${PROJECT_SOURCE_DIR}/THIRD_PARTY.md"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars")
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/Avoidance/Reciprocal/LICENSE"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars/licenses"
        RENAME AVOIDANCE-LICENSE)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/Ground/NavMesh/License.txt"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/BeyondTheStars/licenses"
        RENAME GROUND-NAVMESH-LICENSE)
endif()

if(BEYONDTHESTARS_BUILD_TESTS)
    add_subdirectory(Tests)
endif()
