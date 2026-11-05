cmake_minimum_required(VERSION 3.23)
project(RGNKernel VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# Private, locally retained generation only: no Detour search or remote fetch.
set(recastSources
    src/world/ground/recast/Recast.cpp src/world/ground/recast/RecastArea.cpp src/world/ground/recast/RecastContour.cpp
    src/world/ground/recast/RecastFilter.cpp src/world/ground/recast/RecastMesh.cpp
    src/world/ground/recast/RecastRasterization.cpp src/world/ground/recast/RecastRegion.cpp)
add_library(rgn_ground_backend OBJECT ${recastSources})
target_compile_features(rgn_ground_backend PRIVATE cxx_std_20)
target_include_directories(rgn_ground_backend PRIVATE src/world/ground/recast src/world/ground include)
set_target_properties(rgn_ground_backend PROPERTIES POSITION_INDEPENDENT_CODE ON)

# One native owner for the shared world geometry. Domain builders and consumers
# link this target; they do not compile their own copies of kernel sources.
set(kernelSources src/world/geometry.cpp
    src/planning/search/best_first.cpp src/planning/search/registry.cpp
    src/planning/search/changes.cpp
    src/planning/search/incremental.cpp
    src/world/ground/recast_context.cpp src/world/ground/frame.cpp
    src/world/ground/recast_builder.cpp src/planning/search/ground_space.cpp)
list(APPEND kernelSources src/movement/cubic_motion.cpp src/movement/declaration.cpp src/movement/sequence.cpp
    src/movement/catalogue.cpp src/movement/preparation.cpp src/movement/sampling.cpp)
list(APPEND kernelSources src/planning/movement/space.cpp src/planning/movement/ground_source.cpp src/planning/movement/volume_source.cpp src/planning/movement/graph.cpp)
list(APPEND kernelSources src/navigation/execution.cpp src/navigation/configuration.cpp src/navigation/movement_configuration.cpp src/navigation/navigation.cpp src/navigation/session.cpp)
list(APPEND kernelSources src/motion/steering.cpp)
list(APPEND kernelSources src/world/volume/sparse_volume.cpp)
list(APPEND kernelSources src/planning/search/volume_space.cpp)
add_library(rgn_kernel STATIC ${kernelSources} $<TARGET_OBJECTS:rgn_ground_backend>)
target_include_directories(rgn_kernel PRIVATE src/world/ground/recast)
add_library(RGN::Kernel ALIAS rgn_kernel)
set_target_properties(rgn_kernel PROPERTIES EXPORT_NAME Kernel)
target_compile_features(rgn_kernel PUBLIC cxx_std_20)
set_target_properties(rgn_kernel PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(rgn_kernel PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")

configure_file(include/rgn/version.h.in include/rgn/version.h @ONLY)
configure_package_config_file(cmake/RGNKernelConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/RGNKernelConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/RGNKernel")
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/RGNKernelConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}" COMPATIBILITY ExactVersion)

install(TARGETS rgn_kernel EXPORT RGNKernelTargets)
install(EXPORT RGNKernelTargets NAMESPACE RGN:: DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/RGNKernel")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/include/rgn/version.h" DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn")
install(FILES include/rgn/world/geometry.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn/world")
install(FILES include/rgn/world/ground.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn/world")
install(FILES include/rgn/world/volume.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn/world")
install(FILES include/rgn/planning/ground_search.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn/planning")
install(FILES include/rgn/planning/volume_search.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn/planning")
install(FILES include/rgn/planning/search.h include/rgn/planning/search_registry.h include/rgn/planning/search_graph.h include/rgn/planning/incremental_search.h
    include/rgn/planning/movement_search.h include/rgn/planning/movement_graph.h include/rgn/planning/ground_movement.h include/rgn/planning/volume_movement.h
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn/planning")
install(FILES include/rgn/support/work_budget.h include/rgn/support/source_revision.h
    include/rgn/support/work_context.h include/rgn/support/interval_arithmetic.h
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn/support")
install(FILES include/rgn/movement/movement.h include/rgn/movement/movement_builder.h include/rgn/movement/movement_sequence.h
    include/rgn/movement/movement_catalogue.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn/movement")
install(FILES include/rgn/motion/steering.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn/motion")
install(FILES include/rgn/navigation/execution.h include/rgn/navigation/configuration.h include/rgn/navigation/navigation.h
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn/navigation")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/RGNKernelConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/RGNKernelConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/RGNKernel")
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/../LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/rgn")
install(FILES src/world/ground/recast/License.txt DESTINATION "${CMAKE_INSTALL_DATADIR}/rgn/recast")
export(EXPORT RGNKernelTargets NAMESPACE RGN::
    FILE "${CMAKE_CURRENT_BINARY_DIR}/RGNKernelTargets.cmake")

if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
endif()
if(BUILD_TESTING)
    add_executable(rgn.steering-contracts tests/steering_tests.cpp)
    target_link_libraries(rgn.steering-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.steering-contracts PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
    foreach(category composition validity resources configuration integration)
        add_test(NAME "rgn.steering-${category}" COMMAND rgn.steering-contracts "${category}")
        set_tests_properties("rgn.steering-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.kernel-build-contract tests/package/main.cpp)
    target_link_libraries(rgn.kernel-build-contract PRIVATE RGN::Kernel)
    add_test(NAME rgn.kernel-build-contract COMMAND rgn.kernel-build-contract)
    add_executable(rgn.volume-contracts tests/volume_tests.cpp)
    target_link_libraries(rgn.volume-contracts PRIVATE RGN::Kernel)
    foreach(category construction queries precision validity resources)
        add_test(NAME "rgn.volume-${category}" COMMAND rgn.volume-contracts "${category}")
        set_tests_properties("rgn.volume-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.volume-search-contracts tests/volume_search_tests.cpp)
    target_link_libraries(rgn.volume-search-contracts PRIVATE RGN::Kernel)
    foreach(category routes anchors availability validity resources)
        add_test(NAME "rgn.volume-search-${category}" COMMAND rgn.volume-search-contracts "${category}")
        set_tests_properties("rgn.volume-search-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.geometry-contracts tests/geometry_tests.cpp)
    add_executable(rgn.volume-movement-contracts tests/volume_movement_tests.cpp)
    target_link_libraries(rgn.volume-movement-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.volume-movement-contracts PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
    foreach(category generation routes availability validity resources)
        add_test(NAME "rgn.volume-movement-${category}" COMMAND rgn.volume-movement-contracts "${category}")
        set_tests_properties("rgn.volume-movement-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.geometry-contracts PRIVATE RGN::Kernel)
    foreach(category vectors admission bounds triangles numerics)
        add_test(NAME "rgn.geometry-${category}" COMMAND rgn.geometry-contracts "${category}")
    endforeach()
    add_executable(rgn.search-contracts tests/search_tests.cpp)
    add_executable(rgn.cost-contracts tests/cost_tests.cpp)
    target_link_libraries(rgn.cost-contracts PRIVATE RGN::Kernel)
    foreach(category arithmetic order range resources)
        add_test(NAME "rgn.cost-${category}" COMMAND rgn.cost-contracts "${category}")
        set_tests_properties("rgn.cost-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.search-change-contracts tests/search_change_tests.cpp)
    add_executable(rgn.incremental-contracts tests/incremental_tests.cpp)
    add_executable(rgn.dstar-lite-contracts tests/dstar_lite_tests.cpp)
    target_link_libraries(rgn.dstar-lite-contracts PRIVATE RGN::Kernel)
    foreach(category repair moving-start updates resources composition)
        add_test(NAME "rgn.dstar-lite-${category}" COMMAND rgn.dstar-lite-contracts "${category}")
        set_tests_properties("rgn.dstar-lite-${category}" PROPERTIES TIMEOUT 30)
        add_test(NAME "rgn.dstar-${category}" COMMAND rgn.dstar-lite-contracts "${category}" dstar)
        set_tests_properties("rgn.dstar-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.incremental-contracts PRIVATE RGN::Kernel)
    foreach(category repair updates resources validity composition)
        add_test(NAME "rgn.incremental-${category}" COMMAND rgn.incremental-contracts "${category}")
        set_tests_properties("rgn.incremental-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.search-change-contracts PRIVATE RGN::Kernel)
    foreach(category canonical revisions lifetime resources isolation)
        add_test(NAME "rgn.search-change-${category}" COMMAND rgn.search-change-contracts "${category}")
        set_tests_properties("rgn.search-change-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.search-contracts PRIVATE RGN::Kernel)
    foreach(category paths identities resources invalidation composition)
        add_test(NAME "rgn.search-${category}" COMMAND rgn.search-contracts "${category}")
        add_test(NAME "rgn.dijkstra-${category}" COMMAND rgn.search-contracts "${category}" dijkstra)
    endforeach()
    add_executable(rgn.movement-contracts tests/movement_tests.cpp)
    add_executable(rgn.phase-contracts tests/phase_tests.cpp)
    target_link_libraries(rgn.phase-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.phase-contracts PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
    foreach(category composition queries validity resources integration)
        add_test(NAME "rgn.phase-${category}" COMMAND rgn.phase-contracts "${category}")
        set_tests_properties("rgn.phase-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.sequence-contracts tests/sequence_execution_tests.cpp)
    target_link_libraries(rgn.sequence-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.sequence-contracts PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
    foreach(category protocol junctions observations interruptions resources)
        add_test(NAME "rgn.sequence-${category}" COMMAND rgn.sequence-contracts "${category}")
        set_tests_properties("rgn.sequence-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.navigation-contracts tests/navigation_tests.cpp)
    add_executable(rgn.navigation-session-contracts tests/navigation_session_tests.cpp)
    target_link_libraries(rgn.navigation-session-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.navigation-session-contracts PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
    foreach(category native native-dstar native-original selection ownership authority resources mobile-native mobile-original mobile-identities mobile-resources mobile-authority mobile-composition)
        add_test(NAME "rgn.navigation-session-${category}" COMMAND rgn.navigation-session-contracts "${category}")
        set_tests_properties("rgn.navigation-session-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.movement-graph-contracts tests/movement_graph_tests.cpp)
    target_link_libraries(rgn.movement-graph-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.movement-graph-contracts PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
    foreach(category ground volume repair resources validity)
        add_test(NAME "rgn.movement-graph-${category}" COMMAND rgn.movement-graph-contracts "${category}")
        set_tests_properties("rgn.movement-graph-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.navigation-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.navigation-contracts PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
    foreach(category configuration selection journeys validity resources repaired-preparation
        configuration-incremental-resolution configuration-incremental-permissions configuration-incremental-snapshot
        snapshot-admission snapshot-interruption snapshot-receipts snapshot-isolation snapshot-lifetime)
        add_test(NAME "rgn.navigation-${category}" COMMAND rgn.navigation-contracts "${category}")
        set_tests_properties("rgn.navigation-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.catalogue-contracts tests/catalogue_tests.cpp)
    target_link_libraries(rgn.catalogue-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.catalogue-contracts PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
    foreach(category composition revisions lifetime resources integration)
        add_test(NAME "rgn.catalogue-${category}" COMMAND rgn.catalogue-contracts "${category}")
        set_tests_properties("rgn.catalogue-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.profile-contracts tests/profile_tests.cpp)
    target_link_libraries(rgn.profile-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.profile-contracts PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
    foreach(category resolution capabilities lifetime resources integration)
        add_test(NAME "rgn.profile-${category}" COMMAND rgn.profile-contracts "${category}")
        set_tests_properties("rgn.profile-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.movement-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.movement-contracts PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
    foreach(category extensions physical numerics validity resources)
        add_test(NAME "rgn.movement-${category}" COMMAND rgn.movement-contracts "${category}")
        set_tests_properties("rgn.movement-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.journey-contracts tests/journey_tests.cpp)
    target_link_libraries(rgn.journey-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.journey-contracts PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
    foreach(category lattice composition validity resources extensions)
        add_test(NAME "rgn.journey-${category}" COMMAND rgn.journey-contracts "${category}")
        set_tests_properties("rgn.journey-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.execution-contracts tests/execution_tests.cpp)
    target_link_libraries(rgn.execution-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.execution-contracts PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
    foreach(category protocol journeys observations interruptions resources)
        add_test(NAME "rgn.execution-${category}" COMMAND rgn.execution-contracts "${category}")
        set_tests_properties("rgn.execution-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    find_package(Threads REQUIRED)
    add_executable(rgn.ground-contracts tests/ground_tests.cpp)
    target_link_libraries(rgn.ground-contracts PRIVATE RGN::Kernel)
    foreach(category generation parameters precision resources)
        add_test(NAME "rgn.ground-${category}" COMMAND rgn.ground-contracts "${category}")
    endforeach()
    add_test(NAME rgn.ground-consumption COMMAND rgn.ground-contracts consumption
        "${CMAKE_CURRENT_SOURCE_DIR}/../../test/fixtures/recast-v1.6.0/nav_test.obj")
    foreach(corpus dungeon undulating)
        add_test(NAME "rgn.ground-consumption-${corpus}" COMMAND rgn.ground-contracts consumption
            "${CMAKE_CURRENT_SOURCE_DIR}/../../test/fixtures/recast-v1.6.0/${corpus}.obj")
        set_tests_properties("rgn.ground-consumption-${corpus}" PROPERTIES TIMEOUT 30)
    endforeach()
    set_tests_properties(rgn.ground-generation rgn.ground-parameters rgn.ground-precision
        rgn.ground-resources rgn.ground-consumption PROPERTIES TIMEOUT 30)
    add_executable(rgn.recast-contracts tests/recast_backend_tests.cpp)
    target_include_directories(rgn.recast-contracts PRIVATE src/world/ground/recast src/world/ground)
    target_link_libraries(rgn.recast-contracts PRIVATE RGN::Kernel Threads::Threads)
    set(RGN_BACKEND_TEST_TIMEOUT 30 CACHE STRING "Seconds allowed for each private backend contract")
    foreach(category generation ownership aborts isolation contracts)
        add_test(NAME "rgn.backend-${category}" COMMAND rgn.recast-contracts "${category}")
        set_tests_properties("rgn.backend-${category}" PROPERTIES TIMEOUT "${RGN_BACKEND_TEST_TIMEOUT}")
    endforeach()
    # Explicit developer validation target, excluded from product/default builds.
    # Same source list, no copied SDK/tree; no CTest registration for an unbuilt target.
    if(UNIX AND NOT APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_library(rgn.sanitized-kernel OBJECT EXCLUDE_FROM_ALL ${kernelSources} ${recastSources})
        target_compile_features(rgn.sanitized-kernel PRIVATE cxx_std_20)
        target_include_directories(rgn.sanitized-kernel PRIVATE include src/world/ground/recast src/world/ground)
        target_compile_options(rgn.sanitized-kernel PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        add_executable(rgn.backend-sanitized EXCLUDE_FROM_ALL tests/recast_backend_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.ground-sanitized EXCLUDE_FROM_ALL tests/ground_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.movement-sanitized EXCLUDE_FROM_ALL tests/movement_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.journey-sanitized EXCLUDE_FROM_ALL tests/journey_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.execution-sanitized EXCLUDE_FROM_ALL tests/execution_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.volume-sanitized EXCLUDE_FROM_ALL tests/volume_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.search-sanitized EXCLUDE_FROM_ALL tests/search_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.cost-sanitized EXCLUDE_FROM_ALL tests/cost_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.volume-search-sanitized EXCLUDE_FROM_ALL tests/volume_search_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.volume-movement-sanitized EXCLUDE_FROM_ALL tests/volume_movement_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.phase-sanitized EXCLUDE_FROM_ALL tests/phase_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.sequence-sanitized EXCLUDE_FROM_ALL tests/sequence_execution_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.navigation-sanitized EXCLUDE_FROM_ALL tests/navigation_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.navigation-session-sanitized EXCLUDE_FROM_ALL tests/navigation_session_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.catalogue-sanitized EXCLUDE_FROM_ALL tests/catalogue_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.profile-sanitized EXCLUDE_FROM_ALL tests/profile_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.search-change-sanitized EXCLUDE_FROM_ALL tests/search_change_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.incremental-sanitized EXCLUDE_FROM_ALL tests/incremental_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.dstar-lite-sanitized EXCLUDE_FROM_ALL tests/dstar_lite_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.movement-graph-sanitized EXCLUDE_FROM_ALL tests/movement_graph_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.steering-sanitized EXCLUDE_FROM_ALL tests/steering_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.steering-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.steering-sanitized PRIVATE include "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
        target_compile_options(rgn.steering-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.steering-sanitized PRIVATE -fsanitize=address,undefined)
        foreach(target rgn.backend-sanitized rgn.ground-sanitized rgn.movement-sanitized rgn.journey-sanitized rgn.execution-sanitized rgn.volume-sanitized rgn.search-sanitized rgn.cost-sanitized rgn.volume-search-sanitized rgn.volume-movement-sanitized rgn.phase-sanitized rgn.sequence-sanitized rgn.navigation-sanitized rgn.navigation-session-sanitized rgn.catalogue-sanitized rgn.profile-sanitized rgn.search-change-sanitized rgn.incremental-sanitized rgn.dstar-lite-sanitized rgn.movement-graph-sanitized)
            target_compile_features(${target} PRIVATE cxx_std_20)
            target_include_directories(${target} PRIVATE include src/world/ground/recast src/world/ground)
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endforeach()
        foreach(target rgn.movement-sanitized rgn.journey-sanitized rgn.execution-sanitized rgn.volume-movement-sanitized rgn.phase-sanitized rgn.sequence-sanitized rgn.navigation-sanitized rgn.navigation-session-sanitized rgn.catalogue-sanitized rgn.profile-sanitized rgn.movement-graph-sanitized)
            target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-studio/src")
        endforeach()
        target_link_libraries(rgn.backend-sanitized PRIVATE Threads::Threads)
    endif()
endif()
