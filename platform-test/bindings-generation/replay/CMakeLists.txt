# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNReplayBindingProbe LANGUAGES CXX)
include(CTest)
find_package(RGNKernel CONFIG REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(RGN_CLANG clang++-22 REQUIRED)

set(root "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
set(tools "${root}/tools/bindings")
set(kernel "${root}/modules/rgn-kernel/include/rgn")
set(studio "${root}/modules/rgn-studio/src")
set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
include("${CMAKE_CURRENT_LIST_DIR}/../probe_exports.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../rust_probe.cmake")
set(header "${generated}/replay_probe.h")
set(codec "${generated}/replay_probe_codec.h")
set(exports "${generated}/probe.${probeExportFormat}")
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

set(rustSource "${CMAKE_CURRENT_SOURCE_DIR}/probe.rs")
rgn_add_rust_probe(replay rgn_replay_probe "${header}" ReplayProbe RGN_REPLAY_BINDINGS
    LAYOUT SCOPES parity ownership credits slot_output)
add_test(NAME rgn.replay-rust-generation
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/generation.py"
        "${contract}" "${generator}" "${RGN_CLANG}" "${RGN_BINDGEN}" "${RGN_RUSTC}"
        "${rustSource}" "${probeExportFormat}" "${generated}")
