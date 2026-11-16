# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNSearchFactoryBindingProbe LANGUAGES CXX)
include(CTest)
find_package(RGNKernel CONFIG REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(root "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
set(tools "${root}/tools/bindings")
set(kernel "${root}/modules/rgn-kernel/include/rgn")
set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
include("${CMAKE_CURRENT_LIST_DIR}/../probe_exports.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../rust_probe.cmake")
set(header "${generated}/search_probe.h")
set(codec "${generated}/search_probe_codec.h")
set(exports "${generated}/probe.${probeExportFormat}")

add_custom_command(OUTPUT "${header}" "${codec}" "${exports}"
    COMMAND "${Python3_EXECUTABLE}" -B "${tools}/search_c.py" --output "${generated}"
        --export-format "${probeExportFormat}"
    DEPENDS "${tools}/search_c.py" "${tools}/search_contract.py" "${tools}/cpp_callables.py"
        "${tools}/c_values.py" "${tools}/probe_exports.py"
        "${tools}/cpp_values.py" "${tools}/common.py" "${kernel}/planning/search.h"
        "${kernel}/planning/search_registry.h" "${kernel}/support/source_revision.h"
    VERBATIM)
add_library(rgn_search_probe SHARED ../cpp/search_probe.cpp "${header}" "${codec}")
target_compile_features(rgn_search_probe PRIVATE cxx_std_20)
target_include_directories(rgn_search_probe PRIVATE "${generated}")
target_link_libraries(rgn_search_probe PRIVATE RGN::Kernel)
rgn_probe_exports(rgn_search_probe "${exports}")

rgn_add_rust_probe(search rgn_search_probe "${header}" SearchProbe RGN_SEARCH_BINDINGS
    SCOPES parity scope_expiration credits host_error copy_transaction query_cancel)
