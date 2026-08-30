cmake_minimum_required(VERSION 3.26)
project(BeyondTheStars VERSION 0.1.0 LANGUAGES C CXX)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/clang_tidy.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/clang_format.cmake")

# The repository exposes one product root and one public library target.
if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
    enable_testing()
endif()
set(BEYONDTHESTARS_NATIVE_STANDALONE ${PROJECT_IS_TOP_LEVEL})
add_subdirectory(native)

option(BEYONDTHESTARS_BUILD_LAB
    "Build the isolated closed-loop validation laboratory" OFF)
if(BEYONDTHESTARS_BUILD_LAB)
    add_subdirectory(test)
endif()
