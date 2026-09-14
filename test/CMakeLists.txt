include("${PROJECT_SOURCE_DIR}/cmake/jolt.cmake")

set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
set(JSON_Install OFF CACHE BOOL "" FORCE)
add_subdirectory(integrations/json EXCLUDE_FROM_ALL)
set(nlohmann_json_FOUND TRUE)

add_subdirectory(
    ${PROJECT_SOURCE_DIR}/tools/rerun
    ${CMAKE_CURRENT_BINARY_DIR}/tools/rerun)
add_subdirectory(benchmarks)
add_subdirectory(lab)
