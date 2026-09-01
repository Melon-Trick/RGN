if(NOT DEFINED TOOL OR NOT EXISTS "${TOOL}")
    message(FATAL_ERROR "The ABI layout tool does not exist: ${TOOL}")
endif()
if(NOT DEFINED BASELINE OR NOT EXISTS "${BASELINE}")
    message(FATAL_ERROR "The ABI layout baseline does not exist: ${BASELINE}")
endif()

execute_process(
    COMMAND "${TOOL}" --abi-1.7
    RESULT_VARIABLE result
    OUTPUT_VARIABLE actual
    ERROR_VARIABLE error)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Unable to inspect ABI layouts: ${error}")
endif()

file(READ "${BASELINE}" expected)
string(REPLACE "\r\n" "\n" actual "${actual}")
string(REPLACE "\r\n" "\n" expected "${expected}")
string(STRIP "${actual}" actual)
string(STRIP "${expected}" expected)
if(NOT actual STREQUAL expected)
    message(FATAL_ERROR
        "C ABI 1.7 layout drift detected. A released structure prefix or dispatch offset changed.")
endif()

message(STATUS "C ABI 1.7 layout and dispatch baseline matches.")
