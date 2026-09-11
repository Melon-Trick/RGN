cmake_minimum_required(VERSION 3.26)

if(NOT DEFINED BTS_BENCHMARK_EXECUTABLE OR NOT EXISTS "${BTS_BENCHMARK_EXECUTABLE}")
    message(FATAL_ERROR "Benchmark executable is missing: ${BTS_BENCHMARK_EXECUTABLE}")
endif()
if(NOT DEFINED BTS_BENCHMARK_BASELINE OR NOT EXISTS "${BTS_BENCHMARK_BASELINE}")
    message(FATAL_ERROR "Reviewed benchmark baseline is missing: ${BTS_BENCHMARK_BASELINE}")
endif()

execute_process(
    COMMAND "${BTS_BENCHMARK_EXECUTABLE}" ${BTS_BENCHMARK_ARGUMENTS}
    RESULT_VARIABLE benchmark_result
    OUTPUT_VARIABLE benchmark_output
    ERROR_VARIABLE benchmark_error
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_STRIP_TRAILING_WHITESPACE)
if(NOT benchmark_result EQUAL 0)
    message(FATAL_ERROR
        "Benchmark contract failed with exit code ${benchmark_result}.\n"
        "stdout:\n${benchmark_output}\n"
        "stderr:\n${benchmark_error}")
endif()

file(STRINGS "${BTS_BENCHMARK_BASELINE}" baseline_lines)
string(REPLACE "\r\n" "\n" benchmark_output "${benchmark_output}")
string(REPLACE "\r" "\n" benchmark_output "${benchmark_output}")
string(REPLACE "\n" ";" result_lines "${benchmark_output}")

set(baseline_keys "")
set(number_pattern "[+-]?([0-9]+(\\.[0-9]*)?|\\.[0-9]+)([eE][+-]?[0-9]+)?")
function(bts_require_finite_number value description)
    if(NOT value MATCHES "^${number_pattern}$"
       OR value GREATER 1.7976931348623157e308
       OR value LESS -1.7976931348623157e308)
        message(FATAL_ERROR "Nonfinite or non-numeric ${description}: ${value}")
    endif()
endfunction()
foreach(line IN LISTS baseline_lines)
    if(line STREQUAL "" OR line MATCHES "^[ \\t]*#")
        continue()
    endif()
    if(NOT line MATCHES "^([A-Za-z_][A-Za-z_0-9]*)(==|<=|>=|=)([^=<>]+)$")
        message(FATAL_ERROR "Malformed benchmark baseline contract: ${line}")
    endif()
    set(key "${CMAKE_MATCH_1}")
    set(operator "${CMAKE_MATCH_2}")
    set(expected "${CMAKE_MATCH_3}")
    if(key IN_LIST baseline_keys)
        message(FATAL_ERROR "Duplicate benchmark baseline key: ${key}")
    endif()
    if(operator STREQUAL "<=" OR operator STREQUAL ">=")
        bts_require_finite_number("${expected}" "benchmark bound")
    endif()
    list(APPEND baseline_keys "${key}")
endforeach()
set(result_keys "")
if(NOT baseline_keys)
    message(FATAL_ERROR "Benchmark baseline has no contracts")
endif()
foreach(line IN LISTS result_lines)
    if(NOT line MATCHES "^[A-Za-z_][A-Za-z_0-9]*=[^=]+$")
        message(FATAL_ERROR "Malformed benchmark output: ${line}")
    endif()
    string(REGEX REPLACE "=.*$" "" key "${line}")
    list(APPEND result_keys "${key}")
endforeach()

if(NOT "${baseline_keys}" STREQUAL "${result_keys}")
    message(FATAL_ERROR
        "Benchmark output schema differs from its reviewed baseline.\n"
        "Expected keys: ${baseline_keys}\n"
        "Actual keys: ${result_keys}")
endif()

# Legacy key=value lines remain reviewed telemetry snapshots. New contracts may use ==, <= or >=
# to enforce deterministic correctness counters and intentionally generous performance ceilings.
foreach(line IN LISTS baseline_lines)
    if(line STREQUAL "" OR line MATCHES "^[ \\t]*#")
        continue()
    endif()
    string(REGEX REPLACE "[<>=].*$" "" key "${line}")
    set(actual "")
    foreach(result_line IN LISTS result_lines)
        if(result_line MATCHES "^${key}=(.*)$")
            set(actual "${CMAKE_MATCH_1}")
            break()
        endif()
    endforeach()
    if(line MATCHES "^[^=<>]+==(.+)$")
        set(expected "${CMAKE_MATCH_1}")
        if(NOT actual STREQUAL expected)
            message(FATAL_ERROR "Benchmark invariant failed: ${key}=${actual}, expected ${expected}")
        endif()
    elseif(line MATCHES "^[^=<>]+<=(.+)$")
        set(limit "${CMAKE_MATCH_1}")
        bts_require_finite_number("${actual}" "benchmark metric ${key}")
        if(actual GREATER limit)
            message(FATAL_ERROR "Benchmark ceiling failed: ${key}=${actual}, maximum ${limit}")
        endif()
    elseif(line MATCHES "^[^=<>]+>=(.+)$")
        set(limit "${CMAKE_MATCH_1}")
        bts_require_finite_number("${actual}" "benchmark metric ${key}")
        if(actual LESS limit)
            message(FATAL_ERROR "Benchmark floor failed: ${key}=${actual}, minimum ${limit}")
        endif()
    endif()
endforeach()

if(DEFINED BTS_BENCHMARK_OUTPUT_FILE)
    file(WRITE "${BTS_BENCHMARK_OUTPUT_FILE}" "${benchmark_output}\n")
endif()
message(STATUS "${benchmark_output}")
