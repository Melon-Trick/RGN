cmake_minimum_required(VERSION 3.23)
project(RGNDocumentationExamples LANGUAGES CXX)

find_package(RGNKernel CONFIG REQUIRED)
add_executable(rgn-volume-example volume.cpp)
target_link_libraries(rgn-volume-example PRIVATE RGN::Kernel)
