add_executable(beyond-the-stars.clearance-benchmark
    clearance_benchmark.cpp)
target_link_libraries(beyond-the-stars.clearance-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.clearance-benchmark PRIVATE cxx_std_20)

add_executable(beyond-the-stars.navigation-pipeline-benchmark
    navigation_pipeline_benchmark.cpp)
target_link_libraries(beyond-the-stars.navigation-pipeline-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.navigation-pipeline-benchmark PRIVATE cxx_std_20)

add_executable(beyond-the-stars.runtime-scalability-benchmark
    runtime_scalability_benchmark.cpp)
target_link_libraries(beyond-the-stars.runtime-scalability-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.runtime-scalability-benchmark PRIVATE cxx_std_20)

add_executable(beyond-the-stars.production-runtime-benchmark
    production_runtime_benchmark.cpp)
target_link_libraries(beyond-the-stars.production-runtime-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.production-runtime-benchmark PRIVATE cxx_std_20)
