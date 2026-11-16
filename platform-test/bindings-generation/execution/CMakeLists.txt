# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNExecutionBindingProbe LANGUAGES CXX)
include(CTest)
find_package(RGNKernel CONFIG REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(RGN_CLANG clang++-22 REQUIRED)

set(probe "${CMAKE_CURRENT_LIST_DIR}/..")
set(root "${probe}/../..")
set(studio "${root}/modules/rgn-studio/src")
set(tools "${root}/tools/bindings")
set(kernel "${root}/modules/rgn-kernel/include/rgn")
set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
include("${probe}/probe_exports.cmake")
include("${probe}/rust_probe.cmake")
set(header "${generated}/execution_bridge.h")
set(bridge "${generated}/execution_bridge.cpp")
set(exports "${generated}/probe.${probeExportFormat}")

add_custom_command(OUTPUT "${header}" "${bridge}" "${exports}"
    COMMAND "${Python3_EXECUTABLE}" -B "${probe}/execution_c.py" --output "${generated}"
        --export-format "${probeExportFormat}"
    DEPENDS "${probe}/execution_c.py" "${probe}/execution_codegen.py" "${probe}/values.py"
        "${probe}/run.py" "${probe}/cpp/execution_probe.h" "${tools}/c_values.py"
        "${tools}/probe_exports.py" "${kernel}/navigation/execution.h"
        "${kernel}/movement/movement.h" "${kernel}/world/geometry.h" "${kernel}/support/source_revision.h"
    VERBATIM)
add_library(rgn_execution_probe SHARED "${bridge}" "${header}" "${probe}/cpp/execution_probe.cpp")
target_compile_features(rgn_execution_probe PRIVATE cxx_std_20)
target_include_directories(rgn_execution_probe PRIVATE "${probe}/cpp" "${studio}")
target_link_libraries(rgn_execution_probe PRIVATE RGN::Kernel)
foreach(unit player_input force_player_input yaw_boxes yaw_phase)
    target_sources(rgn_execution_probe PRIVATE "${studio}/simulation/${unit}.cpp")
endforeach()
rgn_probe_exports(rgn_execution_probe "${exports}")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_options(rgn_execution_probe PRIVATE "LINKER:--no-undefined")
endif()

rgn_add_rust_probe(execution rgn_execution_probe "${header}" ExecutionProbe RGN_EXECUTION_BINDINGS
    LAYOUT SCOPES ownership settlement resources)
add_test(NAME rgn.execution-rust-generation
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_LIST_DIR}/generation.py"
        "${RGN_CLANG}" "${RGN_BINDGEN}" "${RGN_RUSTC}" "${probeExportFormat}" "${generated}")
set_tests_properties(rgn.execution-rust-generation PROPERTIES TIMEOUT 180)
