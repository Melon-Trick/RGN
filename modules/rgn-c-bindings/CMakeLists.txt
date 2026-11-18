# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNCBindings LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
find_package(RGNKernel CONFIG REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(RGN_BINDING_CLANG NAMES clang++-22 clang++ REQUIRED)

get_target_property(kernelIncludes RGN::Kernel INTERFACE_INCLUDE_DIRECTORIES)
foreach(directory IN LISTS kernelIncludes)
    list(APPEND kernelArguments --kernel-include "${directory}")
endforeach()
set(tools "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/bindings")
set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
if(WIN32)
    set(exportFormat def)
elseif(APPLE)
    set(exportFormat macho)
else()
    set(exportFormat elf)
endif()
set(exports "${generated}/bindings.${exportFormat}")
set(sessionReports "${generated}/session_reports.cpp")

foreach(family IN ITEMS changes search execution volume ground session)
    set(header "${generated}/${family}.h")
    set(codec "${generated}/${family}_codec.h")
    set(depfile "${generated}/${family}.d")
    set(familyInputs "")
    set(familySources "")
    if(family STREQUAL "changes")
        set(familyInputs "${tools}/change_contract.py" "${tools}/probe_exports.py")
    elseif(family STREQUAL "search")
        set(familyInputs "${tools}/search_contract.py")
    elseif(family STREQUAL "ground")
        set(familyInputs "${generated}/execution.h")
    elseif(family STREQUAL "session")
        set(familyInputs ${headers})
        set(familySources "${sessionReports}")
    endif()
    add_custom_command(OUTPUT "${header}" "${codec}" ${familySources}
        COMMAND "${Python3_EXECUTABLE}" -B "${tools}/${family}_c.py"
            --clang "${RGN_BINDING_CLANG}" --output "${generated}"
            --depfile "${depfile}" ${kernelArguments}
        DEPENDS "${tools}/${family}_c.py" "${tools}/cpp_values.py"
            "${tools}/cpp_callables.py" "${tools}/c_values.py" "${tools}/common.py"
            "${RGN_BINDING_CLANG}" ${familyInputs}
        DEPFILE "${depfile}"
        VERBATIM)
    list(APPEND headers "${header}")
    list(APPEND codecs "${codec}")
endforeach()
add_custom_command(OUTPUT "${exports}"
    COMMAND "${Python3_EXECUTABLE}" -B "${tools}/probe_exports.py"
        --format "${exportFormat}" --output "${exports}" ${headers}
    DEPENDS "${tools}/probe_exports.py" ${headers} VERBATIM)
add_library(rgn_c_bindings SHARED
    src/changes.cpp src/search.cpp src/execution.cpp src/movement_world.cpp src/movement_model.cpp src/volume.cpp
    src/ground.cpp src/ground_sampler.cpp src/session.cpp src/session_composition.cpp src/session_guide.cpp
    src/profile.cpp "${sessionReports}" ${headers} ${codecs})
target_compile_features(rgn_c_bindings PRIVATE cxx_std_20)
target_include_directories(rgn_c_bindings PRIVATE "${generated}" "${CMAKE_CURRENT_SOURCE_DIR}/src"
    INTERFACE "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_link_libraries(rgn_c_bindings PRIVATE RGN::Kernel)
set_target_properties(rgn_c_bindings PROPERTIES EXPORT_NAME CBindings LINK_DEPENDS "${exports}")
target_sources(rgn_c_bindings PRIVATE "${exports}")
if(WIN32)
    set_target_properties(rgn_c_bindings PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS OFF)
elseif(APPLE)
    target_link_options(rgn_c_bindings PRIVATE "LINKER:-exported_symbols_list,${exports}")
else()
    target_link_options(rgn_c_bindings PRIVATE "LINKER:--no-undefined" "LINKER:--version-script,${exports}")
endif()
if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(rgn_c_bindings PRIVATE -static -static-libgcc -static-libstdc++)
    file(REAL_PATH "${CMAKE_CXX_COMPILER}" compiler)
    get_filename_component(compilerBin "${compiler}" DIRECTORY)
    set(RGN_C_MINGW_NOTICES "${compilerBin}/../licenses" CACHE PATH
        "License directories of the linked MinGW runtime")
    foreach(group IN ITEMS gcc winpthreads crt)
        install(DIRECTORY "${RGN_C_MINGW_NOTICES}/${group}/"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/rgn-c-bindings/licenses/${group}"
            FILES_MATCHING PATTERN "COPYING*" PATTERN "*.txt")
    endforeach()
endif()

set(packageDir "${CMAKE_INSTALL_LIBDIR}/cmake/RGNCBindings")
configure_package_config_file(cmake/RGNCBindingsConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/RGNCBindingsConfig.cmake" INSTALL_DESTINATION "${packageDir}")
install(TARGETS rgn_c_bindings EXPORT RGNCBindingsTargets)
install(EXPORT RGNCBindingsTargets NAMESPACE RGN:: DESTINATION "${packageDir}")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/RGNCBindingsConfig.cmake" DESTINATION "${packageDir}")
install(FILES ${headers} DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn")
install(FILES ../LICENSE DESTINATION "${CMAKE_INSTALL_DATADIR}/rgn-c-bindings/licenses" RENAME RGN.txt)
install(FILES ../rgn-kernel/src/world/ground/recast/License.txt
    ../rgn-kernel/src/world/ground/recast/manifest.json
    DESTINATION "${CMAKE_INSTALL_DATADIR}/rgn-c-bindings/licenses/recast")

include(CTest)
if(BUILD_TESTING)
    include(../cmake/NativeExports.cmake)
    rgn_find_export_inspector(exportTool)
    add_test(NAME rgn.c-bindings-exports
        COMMAND "${Python3_EXECUTABLE}" -B "${tools}/probe_exports.py"
            --format "${exportFormat}" --verify-binary "${exportTool}" "$<TARGET_FILE:rgn_c_bindings>" ${headers})
endif()
