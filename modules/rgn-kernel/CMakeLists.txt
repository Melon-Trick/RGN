cmake_minimum_required(VERSION 3.23)
project(RGNKernel VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# The first kernel target carries build/public-header contracts only. It does
# not advertise navigation capabilities or manufacture a dummy runtime library.
add_library(rgn_kernel INTERFACE)
add_library(RGN::Kernel ALIAS rgn_kernel)
set_target_properties(rgn_kernel PROPERTIES EXPORT_NAME Kernel)
target_compile_features(rgn_kernel INTERFACE cxx_std_20)
target_include_directories(rgn_kernel INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")

configure_file(include/rgn/version.h.in include/rgn/version.h @ONLY)
configure_package_config_file(cmake/RGNKernelConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/RGNKernelConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/RGNKernel")
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/RGNKernelConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}" COMPATIBILITY ExactVersion)

install(TARGETS rgn_kernel EXPORT RGNKernelTargets)
install(EXPORT RGNKernelTargets NAMESPACE RGN:: DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/RGNKernel")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/include/rgn/version.h" DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/RGNKernelConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/RGNKernelConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/RGNKernel")
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/../LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/rgn")
export(EXPORT RGNKernelTargets NAMESPACE RGN::
    FILE "${CMAKE_CURRENT_BINARY_DIR}/RGNKernelTargets.cmake")

if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
endif()
if(BUILD_TESTING)
    add_executable(rgn.kernel-build-contract tests/package/main.cpp)
    target_link_libraries(rgn.kernel-build-contract PRIVATE RGN::Kernel)
    add_test(NAME rgn.kernel-build-contract COMMAND rgn.kernel-build-contract)
endif()
