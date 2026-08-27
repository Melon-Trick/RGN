cmake_minimum_required(VERSION 3.26)
project(BeyondTheStars VERSION 0.1.0 LANGUAGES CXX)

# The repository exposes one product root and one public library target.
if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
    enable_testing()
endif()
set(BEYONDTHESTARS_STANDALONE_BUILD ${PROJECT_IS_TOP_LEVEL})
add_subdirectory(BeyondTheStars)
