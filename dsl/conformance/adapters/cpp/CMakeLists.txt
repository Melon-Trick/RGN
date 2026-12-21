cmake_minimum_required(VERSION 3.24)
project(RGNDslConsumer LANGUAGES CXX)
find_package(RGNDsl CONFIG REQUIRED)
enable_testing()
foreach(client IN ITEMS local_journey local_measure)
    add_executable(${client} ${client}.cpp)
    target_link_libraries(${client} PRIVATE rgn::dsl)
    target_include_directories(${client} PRIVATE
        ../../../examples/cpp
        ../../../../modules/rgn-kernel/tests/support)
endforeach()
foreach(scenario IN ITEMS ground airborne incomplete airborne-incomplete disconnected
                          airborne-disconnected ownership budget stationary
                          lost duplicate late takeover callback thread reentrant dropped)
    add_test(NAME "dsl.local.${scenario}" COMMAND local_journey "${scenario}")
endforeach()
