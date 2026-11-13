cmake_minimum_required(VERSION 3.23)
project(RGNJniFoundation LANGUAGES CXX)
find_package(RGNKernel CONFIG REQUIRED)
if(NOT EXISTS "${RGN_JAVA_HOME}/include/jni.h"
    OR NOT EXISTS "${RGN_JNI_HEADERS}/rgn_jni_Foundation.h")
    message(FATAL_ERROR "JNI foundation requires the explicit JDK and javac -h output")
endif()
if(WIN32)
    set(jniPlatform win32)
else()
    set(jniPlatform linux)
endif()
find_package(Threads REQUIRED)
set(jniRoot "${CMAKE_CURRENT_SOURCE_DIR}/../../../main/cpp/jni")
add_library(rgn_jni_foundation SHARED foundation.cpp
    "${jniRoot}/support/call.cpp" "${jniRoot}/support/global_reference.cpp" "${jniRoot}/support/query_context.cpp"
    "${jniRoot}/geometry/values.cpp" "${jniRoot}/geometry/operations.cpp"
    "${jniRoot}/geometry/ground/values.cpp"
    "${jniRoot}/movement/values.cpp" "${jniRoot}/movement/context.cpp" "${jniRoot}/movement/callbacks.cpp")
target_link_libraries(rgn_jni_foundation PRIVATE RGN::Kernel)
target_link_libraries(rgn_jni_foundation PRIVATE Threads::Threads)
target_include_directories(rgn_jni_foundation PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../main/cpp"
    "${RGN_JAVA_HOME}/include" "${RGN_JAVA_HOME}/include/${jniPlatform}" "${RGN_JNI_HEADERS}"
    "${RGN_MAIN_JNI_HEADERS}")
set_target_properties(rgn_jni_foundation PROPERTIES CXX_VISIBILITY_PRESET hidden)
if(MINGW)
    target_link_options(rgn_jni_foundation PRIVATE -static -static-libgcc -static-libstdc++)
    set_target_properties(rgn_jni_foundation PROPERTIES PREFIX "")
endif()
# Deliberately no install/package target: this proves a boundary, not another SDK.
