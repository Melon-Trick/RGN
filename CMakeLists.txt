cmake_minimum_required(VERSION 3.26)
project(BeyondTheStars VERSION 0.1.0 LANGUAGES C CXX)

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
