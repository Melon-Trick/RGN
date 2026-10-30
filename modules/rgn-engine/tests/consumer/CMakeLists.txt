cmake_minimum_required(VERSION 3.26)
project(RGNConsumer LANGUAGES C CXX)

if(DEFINED RGN_NATIVE_SOURCE_DIR)
    add_subdirectory("${RGN_NATIVE_SOURCE_DIR}"
        RGN-native EXCLUDE_FROM_ALL)
else()
    find_package(RGN CONFIG REQUIRED)
endif()

add_executable(rgn-consumer main.cpp)
target_link_libraries(rgn-consumer PRIVATE RGN::Native)
target_compile_features(rgn-consumer PRIVATE cxx_std_20)

add_library(rgn-consumer-plugin MODULE plugin.c)
target_link_libraries(rgn-consumer-plugin
    PRIVATE RGN::PluginSDK)
target_compile_features(rgn-consumer-plugin PRIVATE c_std_17)
set_target_properties(rgn-consumer-plugin PROPERTIES
    C_EXTENSIONS OFF
    PREFIX "")
add_dependencies(rgn-consumer rgn-consumer-plugin)
target_compile_definitions(rgn-consumer PRIVATE
    RGN_CONSUMER_PLUGIN_PATH="$<TARGET_FILE:rgn-consumer-plugin>")

add_executable(rgn-c-consumer c_api.c)
target_link_libraries(rgn-c-consumer PRIVATE RGN::CAPI)
target_compile_features(rgn-c-consumer PRIVATE c_std_17)
set_target_properties(rgn-c-consumer PROPERTIES C_EXTENSIONS OFF)
