cmake_minimum_required(VERSION 3.26)
project(NativeSdkConsumer LANGUAGES CXX)

# Deliberately resolve only an installed package. Do not add the repository's include/internal roots.
find_package(BeyondTheStars CONFIG REQUIRED)
add_executable(native-sdk-consumer main.cpp)
target_link_libraries(native-sdk-consumer PRIVATE BeyondTheStars::Native)
add_executable(world-sdk-consumer world.cpp)
target_link_libraries(world-sdk-consumer PRIVATE BeyondTheStars::Native)
enable_testing()
add_test(NAME native-sdk-consumer COMMAND native-sdk-consumer)
add_test(NAME world-sdk-consumer COMMAND world-sdk-consumer)
