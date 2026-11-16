# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
if(WIN32)
    set(probeExportFormat def)
elseif(APPLE)
    set(probeExportFormat macho)
else()
    set(probeExportFormat elf)
endif()

function(rgn_probe_exports target manifest)
    set_property(TARGET "${target}" APPEND PROPERTY LINK_DEPENDS "${manifest}")
    if(WIN32)
        set_target_properties("${target}" PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS OFF)
        # Both MSVC and GNU PE linkers accept a module definition file.
        target_sources("${target}" PRIVATE "${manifest}")
    elseif(APPLE)
        target_link_options("${target}" PRIVATE "LINKER:-exported_symbols_list,${manifest}")
    else()
        target_link_options("${target}" PRIVATE "LINKER:--version-script,${manifest}")
        if(BUILD_TESTING AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
            find_program(CMAKE_NM NAMES llvm-nm nm REQUIRED)
            add_test(NAME "${target}-exports"
                COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/check_exports.py"
                    "${CMAKE_NM}" "$<TARGET_FILE:${target}>" "${manifest}")
        endif()
    endif()
endfunction()
