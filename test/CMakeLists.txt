include("${PROJECT_SOURCE_DIR}/cmake/jolt.cmake")

set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
set(JSON_Install OFF CACHE BOOL "" FORCE)
add_subdirectory(integrations/json EXCLUDE_FROM_ALL)
set(nlohmann_json_FOUND TRUE)

add_subdirectory(benchmarks)
add_subdirectory(lab)
