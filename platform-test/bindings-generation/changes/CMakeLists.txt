# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNChangeBindingProbe LANGUAGES C CXX)
include(CTest)
find_package(RGNKernel CONFIG REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(root "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
set(tools "${root}/tools/bindings")
set(planning "${root}/modules/rgn-kernel/include/rgn/planning")
set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
include("${CMAKE_CURRENT_LIST_DIR}/../probe_exports.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../rust_probe.cmake")
set(header "${generated}/changes_probe.h")
set(codec "${generated}/changes_codec.h")
set(exports "${generated}/probe.${probeExportFormat}")
add_custom_command(OUTPUT "${header}" "${codec}" "${exports}"
    COMMAND "${Python3_EXECUTABLE}" -B "${tools}/changes_c.py" --output "${generated}"
        --export-format "${probeExportFormat}"
    DEPENDS "${tools}/changes_c.py" "${tools}/change_contract.py" "${tools}/cpp_values.py"
        "${tools}/cpp_callables.py"
        "${tools}/c_values.py" "${tools}/probe_exports.py"
        "${tools}/common.py" "${planning}/search_change_page.h"
        "${planning}/search_graph.h" "${planning}/search.h"
        "${planning}/../support/source_revision.h"
    VERBATIM)
add_library(rgn_changes_probe SHARED ../cpp/changes_probe.cpp "${header}" "${codec}")
target_compile_features(rgn_changes_probe PRIVATE cxx_std_20)
target_include_directories(rgn_changes_probe PRIVATE "${generated}")
target_link_libraries(rgn_changes_probe PRIVATE RGN::Kernel)
rgn_probe_exports(rgn_changes_probe "${exports}")

rgn_add_rust_probe(changes rgn_changes_probe "${header}" Change RGN_CHANGE_BINDINGS)
execute_process(COMMAND "${RGN_BINDGEN}" --version
    OUTPUT_VARIABLE bindgenVersion OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
if(NOT bindgenVersion STREQUAL "bindgen 0.66.1")
    message(FATAL_ERROR "The change probe uses bindgen 0.66.1")
endif()
