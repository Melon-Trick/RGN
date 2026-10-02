include_guard(GLOBAL)

find_program(RGN_CLANG_FORMAT_EXECUTABLE
    NAMES clang-format-22 clang-format)

if(WIN32)
    find_program(RGN_POWERSHELL_EXECUTABLE
        NAMES pwsh powershell REQUIRED)
    set(_rgn_format_runner
        "${RGN_POWERSHELL_EXECUTABLE}"
        -NoProfile
        -ExecutionPolicy Bypass
        -File "${PROJECT_SOURCE_DIR}/tools/format/run_clang_format.ps1")
    if(RGN_CLANG_FORMAT_EXECUTABLE)
        list(APPEND _rgn_format_runner
            -Executable "${RGN_CLANG_FORMAT_EXECUTABLE}")
    endif()
else()
    find_program(RGN_BASH_EXECUTABLE NAMES bash REQUIRED)
    set(_rgn_format_runner
        "${RGN_BASH_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/format/run_clang_format.sh")
    if(RGN_CLANG_FORMAT_EXECUTABLE)
        list(APPEND _rgn_format_runner
            --executable "${RGN_CLANG_FORMAT_EXECUTABLE}")
    endif()
endif()

add_custom_target(format
    COMMAND ${_rgn_format_runner}
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    USES_TERMINAL
    COMMENT "Formatting first-party C and C++ sources")

add_custom_target(format-check
    COMMAND ${_rgn_format_runner} --check
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    USES_TERMINAL
    COMMENT "Checking first-party C and C++ formatting")
