# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNChangeBindingProbe LANGUAGES C CXX)
include(CTest)
find_package(RGNKernel CONFIG REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(RGN_BINDGEN bindgen REQUIRED)
find_program(RGN_RUSTC rustc REQUIRED)
execute_process(COMMAND "${RGN_BINDGEN}" --version
    OUTPUT_VARIABLE bindgenVersion OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
if(NOT bindgenVersion STREQUAL "bindgen 0.66.1")
    message(FATAL_ERROR "The change probe uses bindgen 0.66.1")
endif()

set(root "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
set(tools "${root}/tools/bindings")
set(planning "${root}/modules/rgn-kernel/include/rgn/planning")
set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
include("${CMAKE_CURRENT_LIST_DIR}/../probe_exports.cmake")
set(header "${generated}/changes_probe.h")
set(codec "${generated}/changes_codec.h")
set(exports "${generated}/probe.${probeExportFormat}")
set(rustBindings "${generated}/bindings.rs")
add_custom_command(OUTPUT "${header}" "${codec}" "${exports}"
    COMMAND "${Python3_EXECUTABLE}" -B "${tools}/changes_c.py" --output "${generated}"
        --export-format "${probeExportFormat}"
    DEPENDS "${tools}/changes_c.py" "${tools}/change_contract.py" "${tools}/cpp_values.py"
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

add_custom_command(OUTPUT "${rustBindings}"
    COMMAND "${RGN_BINDGEN}" "${header}" --allowlist-type "RgnChange.*"
        --allowlist-function "rgnChange.*" --allowlist-var "rgnChange.*"
        --no-rustfmt-bindings --output "${rustBindings}" -- -x c -std=c11
    DEPENDS "${header}" VERBATIM)
set(rustProbe "${CMAKE_CURRENT_BINARY_DIR}/rgn-changes-rust${CMAKE_EXECUTABLE_SUFFIX}")
add_custom_command(OUTPUT "${rustProbe}"
    COMMAND "${CMAKE_COMMAND}" -E env "RGN_CHANGE_BINDINGS=${rustBindings}"
        "${RGN_RUSTC}" --test --edition=2021 "${CMAKE_CURRENT_SOURCE_DIR}/probe.rs"
        -L "native=$<TARGET_LINKER_FILE_DIR:rgn_changes_probe>" -l dylib=rgn_changes_probe
        -o "${rustProbe}"
    DEPENDS "${rustBindings}" rgn_changes_probe probe.rs VERBATIM)
add_custom_target(rgn_changes_rust ALL DEPENDS "${rustProbe}")
add_test(NAME rgn.changes-rust COMMAND "${rustProbe}")
if(WIN32)
    set(runtimePath PATH)
elseif(APPLE)
    set(runtimePath DYLD_LIBRARY_PATH)
else()
    set(runtimePath LD_LIBRARY_PATH)
endif()
set_tests_properties(rgn.changes-rust PROPERTIES ENVIRONMENT_MODIFICATION
    "${runtimePath}=path_list_prepend:$<TARGET_FILE_DIR:rgn_changes_probe>")
