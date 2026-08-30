set(RERUN_DOWNLOAD_AND_BUILD_ARROW ON CACHE BOOL "" FORCE)
set(RERUN_ARROW_LINK_SHARED OFF CACHE BOOL "" FORCE)
add_subdirectory(sdk/rerun_cpp_sdk sdk-build EXCLUDE_FROM_ALL)

add_library(bts_tool_rerun STATIC
    src/rerun_telemetry.cpp)
add_library(BeyondTheStars::RerunTelemetry ALIAS bts_tool_rerun)

target_compile_features(bts_tool_rerun PUBLIC cxx_std_20)
target_include_directories(bts_tool_rerun PUBLIC include)
target_link_libraries(bts_tool_rerun
    PUBLIC BeyondTheStars::Native
    PRIVATE rerun_sdk)
bts_enable_clang_tidy(bts_tool_rerun)

if(WIN32)
    set(BTS_RERUN_NATIVE_EXECUTABLE
        "${CMAKE_CURRENT_SOURCE_DIR}/bin/rerun.exe")
else()
    set(BTS_RERUN_NATIVE_EXECUTABLE
        "${CMAKE_CURRENT_SOURCE_DIR}/bin/rerun")
endif()
set(BTS_RERUN_WINDOWS_EXECUTABLE
    "${CMAKE_CURRENT_SOURCE_DIR}/bin/rerun.exe")
target_compile_definitions(bts_tool_rerun PRIVATE
    BTS_RERUN_NATIVE_EXECUTABLE="${BTS_RERUN_NATIVE_EXECUTABLE}"
    BTS_RERUN_WINDOWS_EXECUTABLE="${BTS_RERUN_WINDOWS_EXECUTABLE}")

if(MSVC)
    target_compile_options(bts_tool_rerun PRIVATE /W4 /permissive-)
else()
    target_compile_options(bts_tool_rerun PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
