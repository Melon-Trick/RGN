cmake_minimum_required(VERSION 3.26)
project(BeyondTheStarsConsumer LANGUAGES C CXX)

if(DEFINED BEYONDTHESTARS_NATIVE_SOURCE_DIR)
    add_subdirectory("${BEYONDTHESTARS_NATIVE_SOURCE_DIR}"
        BeyondTheStars-native EXCLUDE_FROM_ALL)
else()
    find_package(BeyondTheStars CONFIG REQUIRED)
endif()

add_executable(beyond-the-stars-consumer main.cpp)
target_link_libraries(beyond-the-stars-consumer PRIVATE BeyondTheStars::Native)
target_compile_features(beyond-the-stars-consumer PRIVATE cxx_std_20)

add_library(beyond-the-stars-consumer-plugin MODULE plugin.c)
target_link_libraries(beyond-the-stars-consumer-plugin
    PRIVATE BeyondTheStars::PluginSDK)
target_compile_features(beyond-the-stars-consumer-plugin PRIVATE c_std_17)
set_target_properties(beyond-the-stars-consumer-plugin PROPERTIES
    C_EXTENSIONS OFF
    PREFIX "")
add_dependencies(beyond-the-stars-consumer beyond-the-stars-consumer-plugin)
target_compile_definitions(beyond-the-stars-consumer PRIVATE
    BTS_CONSUMER_PLUGIN_PATH="$<TARGET_FILE:beyond-the-stars-consumer-plugin>")

add_executable(beyond-the-stars-c-consumer c_api.c)
target_link_libraries(beyond-the-stars-c-consumer PRIVATE BeyondTheStars::CAPI)
target_compile_features(beyond-the-stars-c-consumer PRIVATE c_std_17)
set_target_properties(beyond-the-stars-c-consumer PROPERTIES C_EXTENSIONS OFF)
