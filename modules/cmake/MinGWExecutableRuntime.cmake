function(rgn_stage_mingw_executable_runtime)
    if(NOT MINGW OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        return()
    endif()

    set(executables "")
    get_property(targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    foreach(target IN LISTS targets)
        get_target_property(targetType "${target}" TYPE)
        if(targetType STREQUAL "EXECUTABLE")
            list(APPEND executables "${target}")
        endif()
    endforeach()
    if(NOT executables)
        return()
    endif()

    # Each product's executables share CMake's runtime output directory per config.
    list(GET executables 0 referenceExecutable)
    set(runtimeDirectory "$<TARGET_FILE_DIR:${referenceExecutable}>")
    get_filename_component(compilerBin "${CMAKE_CXX_COMPILER}" DIRECTORY)
    set(runtimePaths "")
    set(stagedPaths "")
    foreach(runtime IN ITEMS libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll)
        execute_process(COMMAND "${CMAKE_CXX_COMPILER}" "-print-file-name=${runtime}"
            OUTPUT_VARIABLE runtimePath OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
        if(NOT IS_ABSOLUTE "${runtimePath}")
            set(runtimePath "${compilerBin}/${runtime}")
        endif()
        if(NOT EXISTS "${runtimePath}")
            message(FATAL_ERROR "Missing MinGW runtime ${runtime}: ${runtimePath}")
        endif()
        list(APPEND runtimePaths "${runtimePath}")
        list(APPEND stagedPaths "${runtimeDirectory}/${runtime}")
    endforeach()

    # Run even when no executable needs relinking, so a missing DLL is restored.
    # One copy action per build uses O(runtime bytes) I/O and disk per configuration,
    # independent of the number of executable targets built together.
    set(runtimeTarget "${PROJECT_NAME}_mingw_runtime")
    add_custom_target("${runtimeTarget}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${runtimeDirectory}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${runtimePaths} "${runtimeDirectory}"
        COMMENT "Staging the configured MinGW runtime"
        VERBATIM)
    set_property(TARGET "${runtimeTarget}" PROPERTY ADDITIONAL_CLEAN_FILES "${stagedPaths}")
    foreach(executable IN LISTS executables)
        add_dependencies("${executable}" "${runtimeTarget}")
    endforeach()
endfunction()
