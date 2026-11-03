cmake_minimum_required(VERSION 3.23)
project(RGNKernel VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# One native owner for the shared world geometry. Domain builders and consumers
# link this target; they do not compile their own copies of kernel sources.
add_library(rgn_kernel STATIC src/world/geometry.cpp
    src/planning/search/a_star.cpp src/planning/search/registry.cpp)
add_library(RGN::Kernel ALIAS rgn_kernel)
set_target_properties(rgn_kernel PROPERTIES EXPORT_NAME Kernel)
target_compile_features(rgn_kernel PUBLIC cxx_std_20)
set_target_properties(rgn_kernel PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(rgn_kernel PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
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
install(FILES include/rgn/world/geometry.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn/world")
install(FILES include/rgn/planning/search.h include/rgn/planning/search_registry.h
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn/planning")
install(FILES include/rgn/support/work_budget.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn/support")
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
    add_executable(rgn.geometry-contracts tests/geometry_tests.cpp)
    target_link_libraries(rgn.geometry-contracts PRIVATE RGN::Kernel)
    foreach(category vectors admission bounds triangles numerics)
        add_test(NAME "rgn.geometry-${category}" COMMAND rgn.geometry-contracts "${category}")
    endforeach()
    add_executable(rgn.search-contracts tests/search_tests.cpp)
    target_link_libraries(rgn.search-contracts PRIVATE RGN::Kernel)
    foreach(category paths identities resources invalidation composition)
        add_test(NAME "rgn.search-${category}" COMMAND rgn.search-contracts "${category}")
    endforeach()
endif()
