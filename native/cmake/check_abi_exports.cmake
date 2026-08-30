if(NOT DEFINED LIBRARY OR NOT EXISTS "${LIBRARY}")
    message(FATAL_ERROR "The C ABI library does not exist: ${LIBRARY}")
endif()
if(NOT DEFINED SYMBOL_TOOL OR NOT EXISTS "${SYMBOL_TOOL}")
    message(FATAL_ERROR "The symbol reader does not exist: ${SYMBOL_TOOL}")
endif()
if(NOT DEFINED BASELINE OR NOT EXISTS "${BASELINE}")
    message(FATAL_ERROR "The ABI baseline does not exist: ${BASELINE}")
endif()

if(SYMBOL_TOOL_MODE STREQUAL "pe-objdump")
    set(symbol_arguments -p)
else()
    set(symbol_arguments --defined-only --extern-only --dynamic)
endif()

execute_process(
    COMMAND "${SYMBOL_TOOL}" ${symbol_arguments} "${LIBRARY}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE symbol_output
    ERROR_VARIABLE symbol_error)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Unable to read C ABI exports: ${symbol_error}")
endif()

string(REPLACE "\r\n" "\n" symbol_output "${symbol_output}")
string(REPLACE "\n" ";" symbol_lines "${symbol_output}")
set(actual_exports)
foreach(line IN LISTS symbol_lines)
    if(line MATCHES "[ \\t](_?bts_[A-Za-z0-9_]+)$")
        string(REGEX REPLACE "^_" "" symbol "${CMAKE_MATCH_1}")
        list(APPEND actual_exports "${symbol}")
    endif()
endforeach()
list(REMOVE_DUPLICATES actual_exports)
list(SORT actual_exports)

file(STRINGS "${BASELINE}" expected_exports REGEX "^bts_[A-Za-z0-9_]+$")
list(REMOVE_DUPLICATES expected_exports)
list(SORT expected_exports)

if(NOT actual_exports STREQUAL expected_exports)
    string(JOIN "\n" actual_text ${actual_exports})
    string(JOIN "\n" expected_text ${expected_exports})
    message(FATAL_ERROR
        "C ABI export drift detected.\nExpected:\n${expected_text}\nActual:\n${actual_text}")
endif()

list(LENGTH actual_exports export_count)
message(STATUS "C ABI export baseline matches (${export_count} symbols).")
