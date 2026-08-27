cmake_minimum_required(VERSION 3.26)
project(Nav3D VERSION 0.1.0 LANGUAGES CXX)

option(NAV3D_ENABLE_AVOIDANCE "Enable Nav3D local multi-agent avoidance" ON)
option(NAV3D_ENABLE_GROUND "Enable Nav3D ground navigation" ON)
option(NAV3D_BUILD_TESTS "Build tests" ON)

include(cmake/Modules.cmake)
nav3d_add_internal_modules()

function(nav3d_enable_strict_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endfunction()

add_library(nav3d_core
    src/math.cpp
    src/svo.cpp
    src/raycast.cpp
    src/pathfinding.cpp
    src/tactical.cpp
    src/navigation.cpp)
target_compile_features(nav3d_core PUBLIC cxx_std_20)
target_include_directories(nav3d_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_include_directories(nav3d_core SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/modules/spatial/morton")
nav3d_enable_strict_warnings(nav3d_core)

add_library(nav3d INTERFACE)
add_library(Nav3D::Nav3D ALIAS nav3d)
target_link_libraries(nav3d INTERFACE nav3d_core)
if(TARGET nav3d_avoidance_rvo3d)
    add_library(nav3d_avoidance src/avoidance.cpp)
    target_compile_features(nav3d_avoidance PUBLIC cxx_std_20)
    target_include_directories(nav3d_avoidance PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_include_directories(nav3d_avoidance SYSTEM PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/modules/avoidance/rvo3d/src"
        "${CMAKE_CURRENT_BINARY_DIR}/generated/rvo3d")
    target_link_libraries(nav3d_avoidance PRIVATE nav3d_avoidance_rvo3d)
    nav3d_enable_strict_warnings(nav3d_avoidance)
    target_compile_definitions(nav3d INTERFACE NAV3D_HAS_AVOIDANCE=1)
    target_link_libraries(nav3d INTERFACE nav3d_avoidance)
endif()
if(TARGET nav3d_ground_recast)
    add_library(nav3d_ground src/ground.cpp)
    target_compile_features(nav3d_ground PUBLIC cxx_std_20)
    target_include_directories(nav3d_ground PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_include_directories(nav3d_ground SYSTEM PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/modules/ground/recast/Recast/Include")
    target_link_libraries(nav3d_ground PRIVATE nav3d_ground_recast nav3d_ground_detour)
    nav3d_enable_strict_warnings(nav3d_ground)
    target_compile_definitions(nav3d INTERFACE NAV3D_HAS_GROUND=1)
    target_link_libraries(nav3d INTERFACE nav3d_ground)
endif()

if(NAV3D_BUILD_TESTS)
    include(CTest)
    enable_testing()
    add_subdirectory(tests)
endif()
