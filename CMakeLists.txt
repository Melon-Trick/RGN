cmake_minimum_required(VERSION 3.26)
project(BeyondTheStars VERSION 0.2.0 LANGUAGES C CXX)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/clang_tidy.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/clang_format.cmake")

# The repository exposes one product root with native, C ABI and plugin targets.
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

option(BEYONDTHESTARS_BUILD_DOCUMENTATION
    "Build the public native SDK reference with Doxygen" OFF)
if(BEYONDTHESTARS_BUILD_DOCUMENTATION)
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/documentation.cmake")
endif()
