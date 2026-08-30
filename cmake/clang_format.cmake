include_guard(GLOBAL)

find_program(BEYONDTHESTARS_CLANG_FORMAT_EXECUTABLE
    NAMES clang-format-22 clang-format)

if(WIN32)
    find_program(BEYONDTHESTARS_POWERSHELL_EXECUTABLE
        NAMES pwsh powershell REQUIRED)
    set(_bts_format_runner
        "${BEYONDTHESTARS_POWERSHELL_EXECUTABLE}"
        -NoProfile
        -ExecutionPolicy Bypass
        -File "${PROJECT_SOURCE_DIR}/tools/format/run_clang_format.ps1")
    if(BEYONDTHESTARS_CLANG_FORMAT_EXECUTABLE)
        list(APPEND _bts_format_runner
            -Executable "${BEYONDTHESTARS_CLANG_FORMAT_EXECUTABLE}")
    endif()
else()
    find_program(BEYONDTHESTARS_BASH_EXECUTABLE NAMES bash REQUIRED)
    set(_bts_format_runner
        "${BEYONDTHESTARS_BASH_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/format/run_clang_format.sh")
    if(BEYONDTHESTARS_CLANG_FORMAT_EXECUTABLE)
        list(APPEND _bts_format_runner
            --executable "${BEYONDTHESTARS_CLANG_FORMAT_EXECUTABLE}")
    endif()
endif()

add_custom_target(format
    COMMAND ${_bts_format_runner}
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    USES_TERMINAL
    COMMENT "Formatting first-party C and C++ sources")

add_custom_target(format-check
    COMMAND ${_bts_format_runner} --check
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    USES_TERMINAL
    COMMENT "Checking first-party C and C++ formatting")
