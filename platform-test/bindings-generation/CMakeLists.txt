# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNGeneratedBindingProbe LANGUAGES CXX)
find_package(RGNKernel CONFIG REQUIRED)
foreach(required RGN_GENERATED RGN_JNI_SUPPORT RGN_JAVA_HOME RGN_BINDING_CPP RGN_GENERATED_HEADERS)
    if(NOT DEFINED ${required})
        message(FATAL_ERROR "Missing ${required}")
    endif()
endforeach()
if(NOT EXISTS "${RGN_JNI_SUPPORT}" OR NOT EXISTS "${RGN_GENERATED}/budget_wrap.cpp")
    message(FATAL_ERROR "Generate sources and build the actual JNI support first")
endif()
if(WIN32)
    set(jniPlatform win32)
else()
    set(jniPlatform linux)
endif()
# Experimental consumer only. It links existing products and is never installed
# in the SDK or selected by a production factory/backend.
add_library(rgn_generated_probe SHARED "${RGN_GENERATED}/budget_wrap.cpp")
target_link_libraries(rgn_generated_probe PRIVATE "${RGN_JNI_SUPPORT}" RGN::Kernel)
target_include_directories(rgn_generated_probe PRIVATE "${RGN_BINDING_CPP}"
    "${RGN_JAVA_HOME}/include" "${RGN_JAVA_HOME}/include/${jniPlatform}")
target_compile_features(rgn_generated_probe PRIVATE cxx_std_20)
if(DEFINED RGN_CALLBACK_GENERATED)
    file(TO_CMAKE_PATH "${RGN_CALLBACK_HEADERS}" callbackHeaders)
    target_sources(rgn_generated_probe PRIVATE "${RGN_CALLBACK_GENERATED}/callback_wrap.cpp"
        cpp/callback_probe.cpp "${RGN_QUERY_OBJECT}")
    target_include_directories(rgn_generated_probe PRIVATE cpp "${RGN_CALLBACK_GENERATED}")
    target_compile_options(rgn_generated_probe PRIVATE
        "SHELL:-include \"${callbackHeaders}/rgn_generated_probe_CallbacksJni.h\"")
endif()
if(DEFINED RGN_PROFILE_GENERATED)
    file(TO_CMAKE_PATH "${RGN_PROFILE_HEADERS}" profileHeaders)
    target_sources(rgn_generated_probe PRIVATE "${RGN_PROFILE_GENERATED}/profile_wrap.cpp"
        cpp/profile_probe.cpp cpp/profile_fixture.cpp "${RGN_TEXT_OBJECT}")
    target_include_directories(rgn_generated_probe PRIVATE cpp "${RGN_PROFILE_GENERATED}")
    target_compile_options(rgn_generated_probe PRIVATE
        "SHELL:-include \"${profileHeaders}/rgn_generated_probe_ProfilesJni.h\"")
endif()
if(DEFINED RGN_EXECUTION_GENERATED)
    file(TO_CMAKE_PATH "${RGN_EXECUTION_HEADERS}" executionHeaders)
    target_sources(rgn_generated_probe PRIVATE "${RGN_EXECUTION_GENERATED}/execution_wrap.cpp"
        cpp/execution_probe.cpp)
    target_include_directories(rgn_generated_probe PRIVATE "${RGN_EXECUTION_GENERATED}"
        "${RGN_STUDIO_SOURCE}")
    # Studio's existing executable-only objects are not PIC. Compile only the
    # four physical host support units required by this opt-in shared fixture.
    foreach(unit player_input force_player_input yaw_boxes yaw_phase)
        target_sources(rgn_generated_probe PRIVATE "${RGN_STUDIO_SOURCE}/simulation/${unit}.cpp")
    endforeach()
    target_compile_options(rgn_generated_probe PRIVATE
        "SHELL:-include \"${executionHeaders}/rgn_generated_probe_ExecutionJni.h\"")
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    file(TO_CMAKE_PATH "${RGN_GENERATED_HEADERS}" ownerHeaders)
    target_compile_options(rgn_generated_probe PRIVATE -fno-strict-aliasing
        "SHELL:-include \"${ownerHeaders}/rgn_generated_probe_BudgetJni.h\"")
endif()
if(MINGW)
    target_link_options(rgn_generated_probe PRIVATE -static -static-libgcc -static-libstdc++)
    set_target_properties(rgn_generated_probe PROPERTIES PREFIX "")
endif()
