cmake_minimum_required(VERSION 3.23)
project(RGNKernelConsumer LANGUAGES CXX)

find_package(RGNKernel CONFIG REQUIRED)
add_executable(rgn.kernel-consumer main.cpp)
target_link_libraries(rgn.kernel-consumer PRIVATE RGN::Kernel)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME rgn.kernel-installed-consumer COMMAND rgn.kernel-consumer)
endif()
