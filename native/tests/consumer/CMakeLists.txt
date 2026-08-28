cmake_minimum_required(VERSION 3.26)
project(BeyondTheStarsConsumer LANGUAGES CXX)

if(DEFINED BEYONDTHESTARS_NATIVE_SOURCE_DIR)
    add_subdirectory("${BEYONDTHESTARS_NATIVE_SOURCE_DIR}"
        BeyondTheStars-native EXCLUDE_FROM_ALL)
else()
    find_package(BeyondTheStars CONFIG REQUIRED)
endif()

add_executable(beyond-the-stars-consumer main.cpp)
target_link_libraries(beyond-the-stars-consumer PRIVATE BeyondTheStars::Native)
target_compile_features(beyond-the-stars-consumer PRIVATE cxx_std_20)
