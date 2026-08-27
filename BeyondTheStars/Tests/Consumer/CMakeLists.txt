cmake_minimum_required(VERSION 3.26)
project(BeyondTheStarsConsumer LANGUAGES CXX)

if(DEFINED BEYONDTHESTARS_SOURCE_DIR)
    add_subdirectory("${BEYONDTHESTARS_SOURCE_DIR}" BeyondTheStars-source EXCLUDE_FROM_ALL)
else()
    find_package(BeyondTheStars CONFIG REQUIRED)
endif()

add_executable(beyond-the-stars-consumer main.cpp)
target_link_libraries(beyond-the-stars-consumer PRIVATE BeyondTheStars::BeyondTheStars)
target_compile_features(beyond-the-stars-consumer PRIVATE cxx_std_20)
