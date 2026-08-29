add_library(beyond_the_stars_test_support STATIC
    src/NavigationPathTest.cpp
    src/NavigationRaycasterTest.cpp
    src/NavigationTestVolume.cpp)
target_link_libraries(beyond_the_stars_test_support
    PUBLIC BeyondTheStars::Native)
target_include_directories(beyond_the_stars_test_support
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(beyond_the_stars_test_support PUBLIC cxx_std_20)

function(beyond_the_stars_native_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE
        BeyondTheStars::Native
        beyond_the_stars_test_support)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

beyond_the_stars_native_test(beyond-the-stars.math-svo math_svo_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.pathfinding pathfinding_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.registry-pipeline registry_pipeline_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.path-following path_following_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.dynamic-navigation dynamic_navigation_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.semantic-navigation semantic_navigation_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.multi-domain multi_domain_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.agent-route agent_route_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.movement-controller movement_controller_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.surface-navigation surface_navigation_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.tactical-navigation tactical_navigation_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.upstream-parity upstream_parity_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.runtime-scalability runtime_scalability_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.query-scheduler query_scheduler_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.navigator navigator_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.world-state world_state_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.topology topology_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.snapshot-cow snapshot_cow_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.occupancy-delta occupancy_delta_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.volume-query volume_query_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.production-runtime production_runtime_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.incremental-topology incremental_topology_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.archive-fuzz archive_fuzz_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.core-api core_api_tests.cpp)

add_executable(beyond-the-stars.c-api c_api_tests.c)
target_link_libraries(beyond-the-stars.c-api PRIVATE BeyondTheStars::Native)
set_target_properties(beyond-the-stars.c-api PROPERTIES LINKER_LANGUAGE CXX)
add_test(NAME beyond-the-stars.c-api COMMAND beyond-the-stars.c-api)

if(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
    beyond_the_stars_native_test(beyond-the-stars.avoidance avoidance_tests.cpp)
endif()

if(BEYONDTHESTARS_NATIVE_ENABLE_GROUND)
    beyond_the_stars_native_test(beyond-the-stars.ground ground_tests.cpp)
endif()
