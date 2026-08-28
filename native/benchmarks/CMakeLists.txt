add_executable(beyond-the-stars.clearance-benchmark
    clearance_benchmark.cpp)
target_link_libraries(beyond-the-stars.clearance-benchmark PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.clearance-benchmark PRIVATE cxx_std_20)
