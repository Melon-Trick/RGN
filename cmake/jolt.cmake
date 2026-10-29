include_guard(GLOBAL)
set(ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(ENABLE_ALL_WARNINGS OFF CACHE BOOL "" FORCE)
set(GENERATE_DEBUG_SYMBOLS OFF CACHE BOOL "" FORCE)
set(INTERPROCEDURAL_OPTIMIZATION OFF CACHE BOOL "" FORCE)
set(OVERRIDE_CXX_FLAGS OFF CACHE BOOL "" FORCE)
set(CROSS_PLATFORM_DETERMINISTIC ON CACHE BOOL "" FORCE)
set(DEBUG_RENDERER_IN_DEBUG_AND_RELEASE OFF CACHE BOOL "" FORCE)
set(PROFILER_IN_DEBUG_AND_RELEASE OFF CACHE BOOL "" FORCE)
add_subdirectory("${PROJECT_SOURCE_DIR}/test/integrations/jolt/Build"
    "${PROJECT_BINARY_DIR}/dependencies/jolt" EXCLUDE_FROM_ALL)

# One registration owner for Lab and Studio; never part of the host-neutral SDK.
add_library(rgn_jolt_runtime STATIC
    "${PROJECT_SOURCE_DIR}/test/runtime/jolt/src/jolt_runtime.cpp")
target_compile_features(rgn_jolt_runtime PUBLIC cxx_std_20)
target_include_directories(rgn_jolt_runtime PUBLIC
    "${PROJECT_SOURCE_DIR}/test/runtime/jolt/include")
target_include_directories(rgn_jolt_runtime SYSTEM PRIVATE
    "${PROJECT_SOURCE_DIR}/test/integrations/jolt")
target_link_libraries(rgn_jolt_runtime PRIVATE Jolt)
rgn_enable_owned_warnings(rgn_jolt_runtime)
rgn_enable_clang_tidy(rgn_jolt_runtime)
