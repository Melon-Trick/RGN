add_executable(beyond-the-stars.clearance-benchmark
    clearance_benchmark.cpp)
target_link_libraries(beyond-the-stars.clearance-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.clearance-benchmark PRIVATE cxx_std_20)

add_executable(beyond-the-stars.registry-pipeline-benchmark
    registry_pipeline_benchmark.cpp)
target_link_libraries(beyond-the-stars.registry-pipeline-benchmark
    PRIVATE BeyondTheStars::Native)
target_compile_features(beyond-the-stars.registry-pipeline-benchmark
    PRIVATE cxx_std_20)

add_executable(beyond-the-stars.navigation-pipeline-benchmark
    navigation_pipeline_benchmark.cpp)
target_link_libraries(beyond-the-stars.navigation-pipeline-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.navigation-pipeline-benchmark PRIVATE cxx_std_20)

add_executable(beyond-the-stars.kinematic-pathfinding-benchmark
    kinematic_pathfinding_benchmark.cpp)
target_link_libraries(beyond-the-stars.kinematic-pathfinding-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.kinematic-pathfinding-benchmark PRIVATE cxx_std_20)

add_executable(beyond-the-stars.runtime-scalability-benchmark
    runtime_scalability_benchmark.cpp)
target_link_libraries(beyond-the-stars.runtime-scalability-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.runtime-scalability-benchmark PRIVATE cxx_std_20)

add_executable(beyond-the-stars.world-state-benchmark
    world_state_benchmark.cpp)
target_link_libraries(beyond-the-stars.world-state-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.world-state-benchmark PRIVATE cxx_std_20)

add_executable(beyond-the-stars.snapshot-cow-benchmark
    snapshot_cow_benchmark.cpp)
target_link_libraries(beyond-the-stars.snapshot-cow-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.snapshot-cow-benchmark PRIVATE cxx_std_20)

add_executable(beyond-the-stars.production-runtime-benchmark
    production_runtime_benchmark.cpp)
target_link_libraries(beyond-the-stars.production-runtime-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.production-runtime-benchmark PRIVATE cxx_std_20)

add_executable(beyond-the-stars.volume-query-benchmark
    volume_query_benchmark.cpp)
target_link_libraries(beyond-the-stars.volume-query-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.volume-query-benchmark PRIVATE cxx_std_20)

add_executable(beyond-the-stars.surface-navigation-benchmark
    surface_navigation_benchmark.cpp)
target_link_libraries(beyond-the-stars.surface-navigation-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.surface-navigation-benchmark PRIVATE
    cxx_std_20)

if(BEYONDTHESTARS_NATIVE_ENABLE_GROUND)
    add_executable(beyond-the-stars.ground-navigation-benchmark
        ground_navigation_benchmark.cpp)
    target_link_libraries(beyond-the-stars.ground-navigation-benchmark PRIVATE
        BeyondTheStars::Native)
    target_compile_features(beyond-the-stars.ground-navigation-benchmark PRIVATE
        cxx_std_20)
endif()

add_executable(beyond-the-stars.multi-domain-benchmark
    multi_domain_benchmark.cpp)
target_link_libraries(beyond-the-stars.multi-domain-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.multi-domain-benchmark PRIVATE
    cxx_std_20)

add_executable(beyond-the-stars.trajectory-benchmark
    trajectory_benchmark.cpp)
target_link_libraries(beyond-the-stars.trajectory-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.trajectory-benchmark PRIVATE
    cxx_std_20)

add_executable(beyond-the-stars.advanced-runtime-benchmark
    advanced_runtime_benchmark.cpp)
target_link_libraries(beyond-the-stars.advanced-runtime-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.advanced-runtime-benchmark PRIVATE
    cxx_std_20)

bts_enable_directory_owned_warnings()
bts_enable_directory_clang_tidy()
