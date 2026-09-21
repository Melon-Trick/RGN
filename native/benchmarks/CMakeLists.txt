function(bts_add_benchmark_contract benchmark)
    set(test_name "beyond-the-stars.benchmark-contract.${benchmark}")
    add_test(NAME "${test_name}" COMMAND ${ARGN})
    # Absolute wall-time ceilings require isolation from all tests, not just benchmarks.
    # A RESOURCE_LOCK shared only by benchmarks would still allow functional competitors.
    set_tests_properties("${test_name}" PROPERTIES
        LABELS "benchmark;native" TIMEOUT 180 RUN_SERIAL TRUE)
endfunction()

function(bts_add_native_benchmark benchmark source)
    set(target "beyond-the-stars.${benchmark}-benchmark")
    add_executable(${target} ${source})
    target_link_libraries(${target} PRIVATE BeyondTheStars::Native)
    target_compile_features(${target} PRIVATE cxx_std_20)

    set_property(GLOBAL APPEND PROPERTY BTS_NATIVE_BENCHMARK_TARGETS ${target})
    set_property(GLOBAL APPEND PROPERTY BTS_NATIVE_BENCHMARK_MANIFEST
        "${benchmark}|$<TARGET_FILE:${target}>")

    if(BUILD_TESTING AND BEYONDTHESTARS_NATIVE_VERIFY_BENCHMARKS)
        set(baseline
            "${PROJECT_SOURCE_DIR}/test/benchmarks/baselines/native/${benchmark}.txt")
        bts_add_benchmark_contract("${benchmark}" "${CMAKE_COMMAND}"
                "-DBTS_BENCHMARK_EXECUTABLE=$<TARGET_FILE:${target}>"
                "-DBTS_BENCHMARK_BASELINE=${baseline}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/run_benchmark_contract.cmake")
    endif()
endfunction()

bts_add_native_benchmark(clearance clearance_benchmark.cpp)
bts_add_native_benchmark(registry-pipeline registry_pipeline_benchmark.cpp)
bts_add_native_benchmark(navigation-pipeline navigation_pipeline_benchmark.cpp)
bts_add_native_benchmark(kinematic-pathfinding kinematic_pathfinding_benchmark.cpp)
bts_add_native_benchmark(runtime-scalability runtime_scalability_benchmark.cpp)
bts_add_native_benchmark(world-state world_state_benchmark.cpp)
bts_add_native_benchmark(snapshot-cow snapshot_cow_benchmark.cpp)
target_sources(beyond-the-stars.snapshot-cow-benchmark PRIVATE allocation_probe.cpp)
bts_add_native_benchmark(production-runtime production_runtime_benchmark.cpp)
bts_add_native_benchmark(volume-query volume_query_benchmark.cpp)
bts_add_native_benchmark(surface-navigation surface_navigation_benchmark.cpp)
bts_add_native_benchmark(navigation-engine navigation_engine_benchmark.cpp)

if(BEYONDTHESTARS_NATIVE_ENABLE_GROUND)
    bts_add_native_benchmark(ground-navigation ground_navigation_benchmark.cpp)
    bts_add_native_benchmark(ground-streaming ground_streaming_benchmark.cpp)
    bts_add_native_benchmark(ground-scenarios ground_scenarios_benchmark.cpp)
endif()

if(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
    bts_add_native_benchmark(avoidance avoidance_benchmark.cpp)
endif()

bts_add_native_benchmark(multi-domain multi_domain_benchmark.cpp)
target_sources(beyond-the-stars.multi-domain-benchmark PRIVATE allocation_probe.cpp)
if(BUILD_TESTING AND BEYONDTHESTARS_NATIVE_VERIFY_BENCHMARKS)
    bts_add_benchmark_contract(link-publication
        beyond-the-stars.multi-domain-benchmark --link-publication)
endif()
bts_add_native_benchmark(trajectory trajectory_benchmark.cpp)
bts_add_native_benchmark(trajectory-retarget trajectory_retarget_benchmark.cpp)
bts_add_native_benchmark(path-following path_following_benchmark.cpp)
target_sources(beyond-the-stars.path-following-benchmark PRIVATE allocation_probe.cpp)
target_sources(beyond-the-stars.volume-query-benchmark PRIVATE allocation_probe.cpp)
bts_add_native_benchmark(advanced-runtime advanced_runtime_benchmark.cpp)

get_property(benchmark_targets GLOBAL PROPERTY BTS_NATIVE_BENCHMARK_TARGETS)
get_property(benchmark_manifest GLOBAL PROPERTY BTS_NATIVE_BENCHMARK_MANIFEST)
set(benchmark_manifest_content "")
foreach(entry IN LISTS benchmark_manifest)
    string(APPEND benchmark_manifest_content "${entry}\n")
    if(BEYONDTHESTARS_NATIVE_VERIFY_BENCHMARKS)
        string(REGEX REPLACE "\\|.*$" "" benchmark_name "${entry}")
        set(baseline
            "${PROJECT_SOURCE_DIR}/test/benchmarks/baselines/native/${benchmark_name}.txt")
        if(NOT EXISTS "${baseline}")
            message(FATAL_ERROR
                "Native benchmark '${benchmark_name}' has no reviewed baseline: ${baseline}")
        endif()
    endif()
endforeach()
file(GENERATE
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/benchmark-manifest-$<CONFIG>.txt"
    CONTENT "${benchmark_manifest_content}")

bts_enable_directory_owned_warnings()
bts_enable_directory_clang_tidy()

if(BUILD_TESTING AND BEYONDTHESTARS_NATIVE_VERIFY_BENCHMARKS)
    if(Python3_Interpreter_FOUND)
        add_test(NAME beyond-the-stars.benchmark-isolation
            COMMAND "${Python3_EXECUTABLE}"
                "${PROJECT_SOURCE_DIR}/tools/test/check_benchmark_isolation.py"
                --ctest "${CMAKE_CTEST_COMMAND}" --build "${CMAKE_BINARY_DIR}"
                --configuration "$<CONFIG>")
        set_tests_properties(beyond-the-stars.benchmark-isolation PROPERTIES
            LABELS "architecture;quality" TIMEOUT 90)
    endif()
    add_custom_target(beyond-the-stars.verify-benchmarks
        COMMAND "${CMAKE_CTEST_COMMAND}"
            --test-dir "${CMAKE_BINARY_DIR}"
            --output-on-failure
            -L "^benchmark$"
            -C "$<CONFIG>"
        DEPENDS ${benchmark_targets}
        USES_TERMINAL
        VERBATIM)
endif()
