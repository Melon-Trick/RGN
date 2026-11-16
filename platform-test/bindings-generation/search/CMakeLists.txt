# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNSearchFactoryBindingProbe LANGUAGES CXX)
include(CTest)
find_package(RGNKernel CONFIG REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(RGN_BINDGEN bindgen REQUIRED)
find_program(RGN_RUSTC rustc REQUIRED)

set(root "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
set(tools "${root}/tools/bindings")
set(kernel "${root}/modules/rgn-kernel/include/rgn")
set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
include("${CMAKE_CURRENT_LIST_DIR}/../probe_exports.cmake")
set(header "${generated}/search_probe.h")
set(codec "${generated}/search_probe_codec.h")
set(exports "${generated}/probe.${probeExportFormat}")
set(rustBindings "${generated}/bindings.rs")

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

add_custom_command(OUTPUT "${rustBindings}"
    COMMAND "${RGN_BINDGEN}" "${header}" --allowlist-type "RgnSearchProbe.*"
        --allowlist-function "rgnSearchProbe.*" --allowlist-var "rgnSearchProbe.*"
        --no-rustfmt-bindings --output "${rustBindings}" -- -x c -std=c11 -pedantic-errors
    DEPENDS "${header}" VERBATIM)
set(rustProbe "${CMAKE_CURRENT_BINARY_DIR}/rgn-search-rust${CMAKE_EXECUTABLE_SUFFIX}")
add_custom_command(OUTPUT "${rustProbe}"
    COMMAND "${CMAKE_COMMAND}" -E env "RGN_SEARCH_BINDINGS=${rustBindings}"
        "${RGN_RUSTC}" --test --edition=2021 "${CMAKE_CURRENT_SOURCE_DIR}/probe.rs"
        -L "native=$<TARGET_LINKER_FILE_DIR:rgn_search_probe>" -l dylib=rgn_search_probe
        -o "${rustProbe}"
    DEPENDS "${rustBindings}" rgn_search_probe probe.rs VERBATIM)
add_custom_target(rgn_search_rust ALL DEPENDS "${rustProbe}")

if(WIN32)
    set(runtimePath PATH)
elseif(APPLE)
    set(runtimePath DYLD_LIBRARY_PATH)
else()
    set(runtimePath LD_LIBRARY_PATH)
endif()
foreach(scope IN ITEMS parity scope_expiration credits host_error copy_transaction query_cancel)
    add_test(NAME "rgn.search-rust-${scope}" COMMAND "${rustProbe}" --exact "${scope}")
    set_tests_properties("rgn.search-rust-${scope}" PROPERTIES ENVIRONMENT_MODIFICATION
        "${runtimePath}=path_list_prepend:$<TARGET_FILE_DIR:rgn_search_probe>")
endforeach()
