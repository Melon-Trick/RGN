# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNReplayBindingProbe LANGUAGES CXX)
include(CTest)
find_package(RGNKernel CONFIG REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(RGN_BINDGEN bindgen REQUIRED)
find_program(RGN_RUSTC rustc REQUIRED)
find_program(RGN_CLANG clang++-22 REQUIRED)

set(root "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
set(tools "${root}/tools/bindings")
set(kernel "${root}/modules/rgn-kernel/include/rgn")
set(studio "${root}/modules/rgn-studio/src")
set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
include("${CMAKE_CURRENT_LIST_DIR}/../probe_exports.cmake")
set(header "${generated}/replay_probe.h")
set(codec "${generated}/replay_probe_codec.h")
set(exports "${generated}/probe.${probeExportFormat}")
set(rustBindings "${generated}/bindings.rs")
set(contract "${kernel}/navigation/coordination_replay.h")
set(generator "${tools}/replay_c.py")

add_custom_command(OUTPUT "${header}" "${codec}" "${exports}"
    COMMAND "${Python3_EXECUTABLE}" -B "${generator}" --output "${generated}"
        --clang "${RGN_CLANG}" --export-format "${probeExportFormat}"
    DEPENDS "${generator}" "${contract}" "${tools}/cpp_callables.py"
        "${tools}/cpp_values.py" "${tools}/c_values.py" "${tools}/common.py" "${tools}/probe_exports.py"
    VERBATIM)
add_library(rgn_replay_probe SHARED ../cpp/replay_probe.cpp "${header}" "${codec}")
target_compile_features(rgn_replay_probe PRIVATE cxx_std_20)
target_include_directories(rgn_replay_probe PRIVATE "${generated}" "${studio}")
target_link_libraries(rgn_replay_probe PRIVATE RGN::Kernel)
foreach(unit player_input force_player_input yaw_boxes yaw_phase)
    target_sources(rgn_replay_probe PRIVATE "${studio}/simulation/${unit}.cpp")
endforeach()
rgn_probe_exports(rgn_replay_probe "${exports}")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_options(rgn_replay_probe PRIVATE "LINKER:--no-undefined")
endif()

add_custom_command(OUTPUT "${rustBindings}"
    COMMAND "${RGN_BINDGEN}" "${header}" --allowlist-type "RgnReplayProbe.*"
        --allowlist-function "rgnReplayProbe.*" --allowlist-var "rgnReplayProbe.*"
        --no-rustfmt-bindings --output "${rustBindings}" -- -x c -std=c11 -pedantic-errors
    DEPENDS "${header}" VERBATIM)
set(rustSource "${CMAKE_CURRENT_SOURCE_DIR}/probe.rs")
set(rustProbe "${CMAKE_CURRENT_BINARY_DIR}/rgn-replay-rust${CMAKE_EXECUTABLE_SUFFIX}")
add_custom_command(OUTPUT "${rustProbe}"
    COMMAND "${CMAKE_COMMAND}" -E env "RGN_REPLAY_BINDINGS=${rustBindings}"
        "${RGN_RUSTC}" --test --edition=2021 "${rustSource}"
        -L "native=$<TARGET_LINKER_FILE_DIR:rgn_replay_probe>" -l dylib=rgn_replay_probe
        -o "${rustProbe}"
    DEPENDS "${rustBindings}" rgn_replay_probe "${rustSource}" VERBATIM)
add_custom_target(rgn_replay_rust ALL DEPENDS "${rustProbe}")

if(WIN32)
    set(runtimePath PATH)
elseif(APPLE)
    set(runtimePath DYLD_LIBRARY_PATH)
else()
    set(runtimePath LD_LIBRARY_PATH)
endif()
foreach(scope IN ITEMS parity ownership credits slot_output)
    add_test(NAME "rgn.replay-rust-${scope}" COMMAND "${rustProbe}" --exact "${scope}")
    set_tests_properties("rgn.replay-rust-${scope}" PROPERTIES ENVIRONMENT_MODIFICATION
        "${runtimePath}=path_list_prepend:$<TARGET_FILE_DIR:rgn_replay_probe>")
endforeach()
add_test(NAME rgn.replay-rust-layout COMMAND "${rustProbe}" bindgen_test_layout_)
set_tests_properties(rgn.replay-rust-layout PROPERTIES ENVIRONMENT_MODIFICATION
    "${runtimePath}=path_list_prepend:$<TARGET_FILE_DIR:rgn_replay_probe>")
add_test(NAME rgn.replay-rust-generation
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/generation.py"
        "${contract}" "${generator}" "${RGN_CLANG}" "${RGN_BINDGEN}" "${RGN_RUSTC}"
        "${rustSource}" "${probeExportFormat}" "${generated}")
