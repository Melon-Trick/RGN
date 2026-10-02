add_executable(rgn.avoidance-benchmarks
    src/avoidance_benchmarks.cpp)

target_compile_features(rgn.avoidance-benchmarks PRIVATE cxx_std_20)
target_link_libraries(rgn.avoidance-benchmarks PRIVATE
    RGN::Native
    nlohmann_json::nlohmann_json)
rgn_enable_clang_tidy(rgn.avoidance-benchmarks)
rgn_enable_owned_warnings(rgn.avoidance-benchmarks)

add_test(NAME rgn.benchmark-avoidance-smoke
    COMMAND rgn.avoidance-benchmarks
        --catalog ${CMAKE_CURRENT_SOURCE_DIR}/catalogs/avoidance_smoke.json
        --output ${CMAKE_CURRENT_BINARY_DIR}/results/avoidance_smoke.json)
set_tests_properties(rgn.benchmark-avoidance-smoke PROPERTIES
    LABELS "benchmark;avoidance;flight"
    TIMEOUT 60)
