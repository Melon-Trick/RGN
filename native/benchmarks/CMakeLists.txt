function(rgn_add_benchmark_contract benchmark)
    set(test_name "rgn.benchmark-contract.${benchmark}")
    add_test(NAME "${test_name}" COMMAND ${ARGN})
    # Absolute wall-time ceilings require isolation from all tests, not just benchmarks.
    # A RESOURCE_LOCK shared only by benchmarks would still allow functional competitors.
    set_tests_properties("${test_name}" PROPERTIES
        LABELS "benchmark;native" TIMEOUT 180 RUN_SERIAL TRUE)
endfunction()

function(rgn_add_native_benchmark benchmark source)
    set(target "rgn.${benchmark}-benchmark")
    add_executable(${target} ${source})
    target_link_libraries(${target} PRIVATE RGN::Native)
    target_compile_features(${target} PRIVATE cxx_std_20)

    set_property(GLOBAL APPEND PROPERTY RGN_NATIVE_BENCHMARK_TARGETS ${target})
    set_property(GLOBAL APPEND PROPERTY RGN_NATIVE_BENCHMARK_MANIFEST
        "${benchmark}|$<TARGET_FILE:${target}>")

    if(BUILD_TESTING AND RGN_NATIVE_VERIFY_BENCHMARKS)
        set(baseline
            "${PROJECT_SOURCE_DIR}/test/benchmarks/baselines/native/${benchmark}.txt")
        rgn_add_benchmark_contract("${benchmark}" "${CMAKE_COMMAND}"
                "-DRGN_BENCHMARK_EXECUTABLE=$<TARGET_FILE:${target}>"
                "-DRGN_BENCHMARK_BASELINE=${baseline}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/run_benchmark_contract.cmake")
    endif()
endfunction()

rgn_add_native_benchmark(clearance clearance_benchmark.cpp)
rgn_add_native_benchmark(registry-pipeline registry_pipeline_benchmark.cpp)
rgn_add_native_benchmark(navigation-pipeline navigation_pipeline_benchmark.cpp)
rgn_add_native_benchmark(kinematic-pathfinding kinematic_pathfinding_benchmark.cpp)
rgn_add_native_benchmark(runtime-scalability runtime_scalability_benchmark.cpp)
rgn_add_native_benchmark(world-state world_state_benchmark.cpp)
rgn_add_native_benchmark(snapshot-cow snapshot_cow_benchmark.cpp)
target_sources(rgn.snapshot-cow-benchmark PRIVATE allocation_probe.cpp)
rgn_add_native_benchmark(production-runtime production_runtime_benchmark.cpp)
rgn_add_native_benchmark(volume-query volume_query_benchmark.cpp)
rgn_add_native_benchmark(surface-navigation surface_navigation_benchmark.cpp)
rgn_add_native_benchmark(navigation-engine navigation_engine_benchmark.cpp)

if(RGN_NATIVE_ENABLE_GROUND)
    rgn_add_native_benchmark(ground-navigation ground_navigation_benchmark.cpp)
    rgn_add_native_benchmark(ground-streaming ground_streaming_benchmark.cpp)
    rgn_add_native_benchmark(ground-scenarios ground_scenarios_benchmark.cpp)
endif()

if(RGN_NATIVE_ENABLE_AVOIDANCE)
    rgn_add_native_benchmark(avoidance avoidance_benchmark.cpp)
endif()

rgn_add_native_benchmark(multi-domain multi_domain_benchmark.cpp)
target_sources(rgn.multi-domain-benchmark PRIVATE allocation_probe.cpp)
if(BUILD_TESTING AND RGN_NATIVE_VERIFY_BENCHMARKS)
    rgn_add_benchmark_contract(link-publication
        rgn.multi-domain-benchmark --link-publication)
endif()
rgn_add_native_benchmark(trajectory trajectory_benchmark.cpp)
rgn_add_native_benchmark(trajectory-retarget trajectory_retarget_benchmark.cpp)
rgn_add_native_benchmark(path-following path_following_benchmark.cpp)
target_sources(rgn.path-following-benchmark PRIVATE allocation_probe.cpp)
target_sources(rgn.volume-query-benchmark PRIVATE allocation_probe.cpp)
rgn_add_native_benchmark(advanced-runtime advanced_runtime_benchmark.cpp)

get_property(benchmark_targets GLOBAL PROPERTY RGN_NATIVE_BENCHMARK_TARGETS)
get_property(benchmark_manifest GLOBAL PROPERTY RGN_NATIVE_BENCHMARK_MANIFEST)
set(benchmark_manifest_content "")
foreach(entry IN LISTS benchmark_manifest)
    string(APPEND benchmark_manifest_content "${entry}\n")
    if(RGN_NATIVE_VERIFY_BENCHMARKS)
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

rgn_enable_directory_owned_warnings()
rgn_enable_directory_clang_tidy()

if(BUILD_TESTING AND RGN_NATIVE_VERIFY_BENCHMARKS)
    if(Python3_Interpreter_FOUND)
        add_test(NAME rgn.benchmark-isolation
            COMMAND "${Python3_EXECUTABLE}"
                "${PROJECT_SOURCE_DIR}/tools/test/check_benchmark_isolation.py"
                --ctest "${CMAKE_CTEST_COMMAND}" --build "${CMAKE_BINARY_DIR}"
                --configuration "$<CONFIG>")
        set_tests_properties(rgn.benchmark-isolation PROPERTIES
            LABELS "architecture;quality" TIMEOUT 90)
    endif()
    add_custom_target(rgn.verify-benchmarks
        COMMAND "${CMAKE_CTEST_COMMAND}"
            --test-dir "${CMAKE_BINARY_DIR}"
            --output-on-failure
            -L "^benchmark$"
            -C "$<CONFIG>"
        DEPENDS ${benchmark_targets}
        USES_TERMINAL
        VERBATIM)
endif()
