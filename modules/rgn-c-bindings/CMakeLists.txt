# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNCBindings LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
find_package(RGNKernel CONFIG REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(RGN_BINDING_CLANG NAMES clang++-22 clang++ REQUIRED)

get_target_property(kernelIncludes RGN::Kernel INTERFACE_INCLUDE_DIRECTORIES)
find_path(kernelHeaders rgn/planning/search_change_page.h
    PATHS ${kernelIncludes} NO_DEFAULT_PATH NO_CACHE REQUIRED)
set(sourceHeaders "${CMAKE_CURRENT_SOURCE_DIR}/../rgn-kernel/include")
foreach(relative IN ITEMS rgn/planning/search_change_page.h rgn/planning/search_graph.h
    rgn/planning/search.h rgn/planning/search_registry.h rgn/support/source_revision.h
    rgn/support/work_budget.h rgn/support/work_context.h
    rgn/navigation/execution.h rgn/navigation/execution_release.h
    rgn/navigation/navigation.h rgn/navigation/configuration.h rgn/navigation/profile.h
    rgn/navigation/source_composition.h rgn/navigation/domain.h
    rgn/movement/movement.h rgn/movement/movement_builder.h rgn/world/geometry.h
    rgn/movement/movement_sequence.h rgn/movement/movement_catalogue.h rgn/planning/volume_movement.h
    rgn/planning/incremental_search.h rgn/planning/ground_movement.h
    rgn/world/volume.h rgn/world/ground.h rgn/world/cardinal_rotation.h rgn/world/rigid_rotation.h)
    set(source "${sourceHeaders}/${relative}")
    set(imported "${kernelHeaders}/${relative}")
    list(APPEND contractInputs "${source}" "${imported}")
    list(APPEND contractChecks COMMAND "${CMAKE_COMMAND}" -E compare_files "${source}" "${imported}")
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

foreach(family IN ITEMS changes search execution volume ground session)
    set(header "${generated}/${family}.h")
    set(codec "${generated}/${family}_codec.h")
    set(familyInputs "")
    if(family STREQUAL "ground")
        set(familyInputs "${generated}/execution.h")
    elseif(family STREQUAL "session")
        set(familyInputs ${headers})
    endif()
    add_custom_command(OUTPUT "${header}" "${codec}"
        ${contractChecks}
        COMMAND "${Python3_EXECUTABLE}" -B "${tools}/${family}_c.py"
            --clang "${RGN_BINDING_CLANG}" --output "${generated}"
        DEPENDS "${tools}/${family}_c.py" "${tools}/cpp_values.py"
            "${tools}/cpp_callables.py" "${tools}/c_values.py" "${tools}/common.py"
            "${tools}/probe_exports.py" "${tools}/change_contract.py"
            "${tools}/search_contract.py" ${contractInputs} ${familyInputs}
        VERBATIM)
    list(APPEND headers "${header}")
    list(APPEND codecs "${codec}")
endforeach()
add_custom_command(OUTPUT "${exports}"
    COMMAND "${Python3_EXECUTABLE}" -B "${tools}/probe_exports.py"
        --format "${exportFormat}" --output "${exports}" ${headers}
    DEPENDS "${tools}/probe_exports.py" ${headers} VERBATIM)
add_library(rgn_c_bindings SHARED
    src/changes.cpp src/search.cpp src/execution.cpp src/movement_world.cpp src/volume.cpp
    src/ground.cpp src/ground_sampler.cpp src/session.cpp src/session_composition.cpp
    src/profile.cpp ${headers} ${codecs})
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

include(CTest)
if(BUILD_TESTING AND (CMAKE_SYSTEM_NAME STREQUAL "Linux" OR (MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")))
    if(WIN32)
        set(exportTool "${CMAKE_OBJDUMP}")
    else()
        set(exportTool "${CMAKE_NM}")
    endif()
    add_test(NAME rgn.c-bindings-exports
        COMMAND "${Python3_EXECUTABLE}" -B "${tools}/probe_exports.py"
            --format "${exportFormat}" --verify-binary "${exportTool}" "$<TARGET_FILE:rgn_c_bindings>" ${headers})
endif()
