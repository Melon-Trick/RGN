add_executable(beyond-the-stars.avoidance-benchmarks
    src/avoidance_benchmarks.cpp)

target_compile_features(beyond-the-stars.avoidance-benchmarks PRIVATE cxx_std_20)
target_link_libraries(beyond-the-stars.avoidance-benchmarks PRIVATE
    BeyondTheStars::Native
    nlohmann_json::nlohmann_json)
bts_enable_clang_tidy(beyond-the-stars.avoidance-benchmarks)

if(MSVC)
    target_compile_options(beyond-the-stars.avoidance-benchmarks PRIVATE
        /W4 /permissive-)
else()
    target_compile_options(beyond-the-stars.avoidance-benchmarks PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_test(NAME beyond-the-stars.benchmark-avoidance-smoke
    COMMAND beyond-the-stars.avoidance-benchmarks
        --catalog ${CMAKE_CURRENT_SOURCE_DIR}/catalogs/avoidance_smoke.json
        --output ${CMAKE_CURRENT_BINARY_DIR}/results/avoidance_smoke.json)
set_tests_properties(beyond-the-stars.benchmark-avoidance-smoke PROPERTIES
    LABELS "benchmark;avoidance;flight"
    TIMEOUT 60)
