# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNChangeBindingProbe LANGUAGES C)
include(CTest)
include("${CMAKE_CURRENT_LIST_DIR}/../rust_probe.cmake")

find_package(RGNCBindings CONFIG REQUIRED)
get_target_property(bindingIncludes RGN::CBindings INTERFACE_INCLUDE_DIRECTORIES)
find_file(header rgn/changes.h PATHS ${bindingIncludes} NO_DEFAULT_PATH NO_CACHE REQUIRED)
rgn_add_rust_probe(changes RGN::CBindings "${header}" Change RGN_CHANGE_BINDINGS
    LAYOUT LIBRARY rgn_c_bindings SCOPES parity rejects_foreign_contract)
execute_process(COMMAND "${RGN_BINDGEN}" --version
    OUTPUT_VARIABLE bindgenVersion OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
if(NOT bindgenVersion STREQUAL "bindgen 0.66.1")
    message(FATAL_ERROR "The change probe uses bindgen 0.66.1")
endif()
