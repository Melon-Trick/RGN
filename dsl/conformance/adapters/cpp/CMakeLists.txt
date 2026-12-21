cmake_minimum_required(VERSION 3.24)
project(RGNDslConsumer LANGUAGES CXX)
find_package(RGNDsl CONFIG REQUIRED)
enable_testing()
add_executable(local_journey local_journey.cpp)
target_link_libraries(local_journey PRIVATE rgn::dsl)
target_include_directories(local_journey PRIVATE
    ../../../examples/cpp
    ../../../../modules/rgn-kernel/tests/support)
foreach(scenario IN ITEMS ground airborne incomplete airborne-incomplete disconnected
                          airborne-disconnected ownership budget stationary
                          lost duplicate late takeover callback)
    add_test(NAME "dsl.local.${scenario}" COMMAND local_journey "${scenario}")
endforeach()
