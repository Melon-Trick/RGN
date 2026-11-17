# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
include_guard(DIRECTORY)

function(rgn_add_rust_probe family bridge header cFamily bindingsEnvironment)
    cmake_parse_arguments(PARSE_ARGV 5 probe "LAYOUT" "LIBRARY" "SCOPES;CONTRACTS")
    find_program(RGN_BINDGEN bindgen REQUIRED)
    find_program(RGN_RUSTC rustc REQUIRED)

    if(NOT probe_LIBRARY)
        set(probe_LIBRARY "${bridge}")
    endif()
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
    set(bindings "${generated}/bindings.rs")
    set(dependencies "${generated}/bindings.d")
    set(source "${CMAKE_CURRENT_SOURCE_DIR}/probe.rs")
    set(executable "${CMAKE_CURRENT_BINARY_DIR}/rgn-${family}-rust${CMAKE_EXECUTABLE_SUFFIX}")
    list(JOIN probe_CONTRACTS "|" supportingFamilies)
    set(types "${cFamily}")
    if(supportingFamilies)
        set(types "(${cFamily}|${supportingFamilies})")
    endif()
    add_custom_command(OUTPUT "${bindings}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${generated}"
        COMMAND "${RGN_BINDGEN}" "${header}" --allowlist-type "Rgn${types}.*"
            --allowlist-function "rgn${types}.*" --allowlist-var "rgn${types}.*"
            --no-rustfmt-bindings --output "${bindings}" --depfile "${dependencies}"
            -- -x c -std=c11 -pedantic-errors
        DEPENDS "${header}" "${RGN_BINDGEN}"
        DEPFILE "${dependencies}" VERBATIM)
    add_custom_command(OUTPUT "${executable}"
        COMMAND "${CMAKE_COMMAND}" -E env "${bindingsEnvironment}=${bindings}"
            "${RGN_RUSTC}" --test --edition=2021 "${source}"
            -L "native=$<TARGET_LINKER_FILE_DIR:${bridge}>" -l "dylib=${probe_LIBRARY}"
            -o "${executable}"
        DEPENDS "${bindings}" "${bridge}" "${source}" "${RGN_RUSTC}" VERBATIM)
    add_custom_target("rgn_${family}_rust" ALL DEPENDS "${executable}")

    set(testPrefix "rgn.${family}-rust")
    set(tests "")
    if(probe_SCOPES)
        foreach(scope IN LISTS probe_SCOPES)
            add_test(NAME "${testPrefix}-${scope}" COMMAND "${executable}" --exact "${scope}")
            list(APPEND tests "${testPrefix}-${scope}")
        endforeach()
    else()
        add_test(NAME "${testPrefix}" COMMAND "${executable}")
        list(APPEND tests "${testPrefix}")
    endif()
    if(probe_LAYOUT)
        add_test(NAME "${testPrefix}-layout" COMMAND "${executable}" bindgen_test_layout_)
        list(APPEND tests "${testPrefix}-layout")
    endif()
    if(WIN32)
        set(runtimePath PATH)
    elseif(APPLE)
        set(runtimePath DYLD_LIBRARY_PATH)
    else()
        set(runtimePath LD_LIBRARY_PATH)
    endif()
    set_tests_properties(${tests} PROPERTIES ENVIRONMENT_MODIFICATION
        "${runtimePath}=path_list_prepend:$<TARGET_FILE_DIR:${bridge}>")
endfunction()
