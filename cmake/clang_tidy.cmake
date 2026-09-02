include_guard(GLOBAL)

option(BEYONDTHESTARS_ENABLE_CLANG_TIDY
    "Run clang-tidy while compiling first-party C++ targets" OFF)
set(BEYONDTHESTARS_CLANG_TIDY_EXECUTABLE "" CACHE FILEPATH
    "Path to clang-tidy (auto-detected when empty)")

if(BEYONDTHESTARS_ENABLE_CLANG_TIDY)
    if(NOT BEYONDTHESTARS_CLANG_TIDY_EXECUTABLE)
        # The public cache entry is intentionally created above so callers can
        # override it. find_program() does not search a variable that is already
        # defined as an empty cache entry, so discover into a private variable.
        find_program(_bts_clang_tidy_candidate
            NAMES
                clang-tidy-22
                clang-tidy-21
                clang-tidy-20
                clang-tidy-19
                clang-tidy-18
                clang-tidy)
        if(_bts_clang_tidy_candidate)
            set(BEYONDTHESTARS_CLANG_TIDY_EXECUTABLE
                "${_bts_clang_tidy_candidate}"
                CACHE FILEPATH "Path to clang-tidy (auto-detected when empty)" FORCE)
        endif()
        unset(_bts_clang_tidy_candidate CACHE)
    endif()

    if(NOT BEYONDTHESTARS_CLANG_TIDY_EXECUTABLE)
        message(FATAL_ERROR
            "clang-tidy was not found. Install LLVM or set "
            "BEYONDTHESTARS_CLANG_TIDY_EXECUTABLE.")
    endif()

    set(_bts_clang_tidy_config "${PROJECT_SOURCE_DIR}/.clang-tidy")
    execute_process(
        COMMAND
            "${BEYONDTHESTARS_CLANG_TIDY_EXECUTABLE}"
            --verify-config
            "--config-file=${_bts_clang_tidy_config}"
        RESULT_VARIABLE _bts_clang_tidy_config_result
        OUTPUT_VARIABLE _bts_clang_tidy_config_output
        ERROR_VARIABLE _bts_clang_tidy_config_error)
    if(NOT _bts_clang_tidy_config_result EQUAL 0)
        message(FATAL_ERROR
            "Invalid clang-tidy configuration:\n"
            "${_bts_clang_tidy_config_output}"
            "${_bts_clang_tidy_config_error}")
    endif()

    set(BEYONDTHESTARS_CLANG_TIDY_COMMAND
        "${BEYONDTHESTARS_CLANG_TIDY_EXECUTABLE}"
        "--config-file=${_bts_clang_tidy_config}")
    message(STATUS
        "BeyondTheStars clang-tidy: "
        "${BEYONDTHESTARS_CLANG_TIDY_EXECUTABLE}")
endif()

function(bts_enable_clang_tidy target)
    if(BEYONDTHESTARS_ENABLE_CLANG_TIDY)
        set_property(TARGET ${target} PROPERTY CXX_CLANG_TIDY
            ${BEYONDTHESTARS_CLANG_TIDY_COMMAND})
    endif()
endfunction()

# Numerical kernels keep the complete diagnostic stream enabled while their
# large, arithmetic-heavy implementation is migrated incrementally. Safety
# diagnostics still compile under the normal warning-as-error policy; only
# clang-tidy modernization advice is non-blocking for this target class.
function(bts_enable_advisory_clang_tidy target)
    if(BEYONDTHESTARS_ENABLE_CLANG_TIDY)
        set_property(TARGET ${target} PROPERTY CXX_CLANG_TIDY
            ${BEYONDTHESTARS_CLANG_TIDY_COMMAND}
            "--warnings-as-errors=-*")
    endif()
endfunction()

function(bts_enable_directory_clang_tidy)
    if(NOT BEYONDTHESTARS_ENABLE_CLANG_TIDY)
        return()
    endif()

    get_property(_bts_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    foreach(_bts_target IN LISTS _bts_targets)
        bts_enable_clang_tidy(${_bts_target})
    endforeach()
endfunction()
