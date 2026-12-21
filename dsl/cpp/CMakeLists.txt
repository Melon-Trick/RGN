cmake_minimum_required(VERSION 3.24)
project(RGNDsl LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
find_package(Threads REQUIRED)
if(NOT TARGET RGN::Kernel)
    find_package(RGNKernel CONFIG REQUIRED)
endif()

add_library(rgn_dsl STATIC src/runtime.cpp)
add_library(rgn::dsl ALIAS rgn_dsl)
set_target_properties(rgn_dsl PROPERTIES EXPORT_NAME dsl POSITION_INDEPENDENT_CODE ON)
target_compile_features(rgn_dsl PUBLIC cxx_std_20)
target_include_directories(rgn_dsl PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_link_libraries(rgn_dsl PUBLIC RGN::Kernel Threads::Threads)

set(packageDir "${CMAKE_INSTALL_LIBDIR}/cmake/RGNDsl")
configure_package_config_file(cmake/RGNDslConfig.cmake.in RGNDslConfig.cmake
    INSTALL_DESTINATION "${packageDir}")
install(TARGETS rgn_dsl EXPORT RGNDslTargets)
install(EXPORT RGNDslTargets NAMESPACE rgn:: DESTINATION "${packageDir}")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/RGNDslConfig.cmake" DESTINATION "${packageDir}")
install(DIRECTORY include/rgn DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}" FILES_MATCHING PATTERN "*.h")
