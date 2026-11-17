# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNExecutionBindingContract LANGUAGES C)
include(CTest)
include("${CMAKE_CURRENT_LIST_DIR}/../rust_probe.cmake")
find_package(RGNCBindings CONFIG REQUIRED)
get_target_property(bindingIncludes RGN::CBindings INTERFACE_INCLUDE_DIRECTORIES)
find_file(header rgn/execution.h PATHS ${bindingIncludes} NO_DEFAULT_PATH NO_CACHE REQUIRED)
rgn_add_rust_probe(execution RGN::CBindings "${header}" Execution RGN_EXECUTION_BINDINGS
    LAYOUT LIBRARY rgn_c_bindings SCOPES ownership settlement engagement resources arrival)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(RGN_PROBE_CLANG NAMES clang++-22 clang++ REQUIRED)
add_test(NAME rgn.execution-rust-generation
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_LIST_DIR}/generation.py"
        --clang "${RGN_PROBE_CLANG}" --bindgen "${RGN_BINDGEN}" --rustc "${RGN_RUSTC}"
        --installed-header "${header}" --scratch "${CMAKE_CURRENT_BINARY_DIR}/generated")
set_tests_properties(rgn.execution-rust-generation PROPERTIES TIMEOUT 180)
