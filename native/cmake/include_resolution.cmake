include_guard(GLOBAL)

# Resolve the compiler spelling before looking up module ownership. Relative and
# bare local includes are not exempt from boundaries. The extra roots are the
# owning target's configured include directories (including private kernels).
function(rgn_native_include_namespace output visibility native_root source spelling)
    set(roots "${native_root}/include" "${native_root}/internal" "${native_root}/src" ${ARGN})
    get_filename_component(source_directory "${source}" DIRECTORY)
    set(candidates "${source_directory}/${spelling}")
    if(IS_ABSOLUTE "${spelling}")
        set(candidates "${spelling}")
    else()
        foreach(root IN LISTS roots)
            if(NOT root MATCHES "^[$]<")
                list(APPEND candidates "${root}/${spelling}")
            endif()
        endforeach()
    endif()
    set(resolved "")
    foreach(candidate IN LISTS candidates)
        if(EXISTS "${candidate}" AND NOT IS_DIRECTORY "${candidate}")
            file(REAL_PATH "${candidate}" resolved)
            break()
        endif()
    endforeach()
    set(package "")
    set(access "external")
    # For I includes, R=3 ownership roots and C candidate paths per include,
    # candidate discovery still costs O(I*C) metadata probes. Only the J resolved
    # includes need O(J*R) ownership-root probes/canonicalizations, instead of
    # O(I*R). R is fixed, so this reduces a coefficient, not whole-pass big-O.
    # Auxiliary storage stays O(C+R), with no retained cache. Every resolved
    # candidate/root is reobserved, including symlink retargeting between calls;
    # unresolved owned names still take the rejection/index path below. The
    # basename index, filesystem latency, CMake allocation and reclamation costs
    # remain separate. Measurements: sdk-include-resolution-20261021 report.
    if(resolved)
        foreach(kind IN ITEMS include internal src)
            set(root "${native_root}/${kind}")
            if(NOT kind STREQUAL "src")
                string(APPEND root "/rgn")
            endif()
            if(NOT EXISTS "${root}")
                continue()
            endif()
            file(REAL_PATH "${root}" root)
            file(RELATIVE_PATH relative "${root}" "${resolved}")
            if(NOT relative MATCHES "^[.][.](/|$)" AND NOT IS_ABSOLUTE "${relative}")
                get_filename_component(package "${relative}" DIRECTORY)
                set(access "${kind}")
                break()
            endif()
        endforeach()
    endif()
    if(NOT resolved)
        if(spelling MATCHES "(^|/)rgn/" OR spelling MATCHES "^[.][.]?/")
            message(FATAL_ERROR "Unresolved owned/relative include ${spelling} in ${source}")
        endif()
        # A known owned basename must not silently become a system/vendor include
        # when the target has forgotten its private include directory.
        get_property(indexed GLOBAL PROPERTY RGN_NATIVE_OWNED_HEADERS_INDEXED)
        if(NOT indexed)
            file(GLOB_RECURSE headers "${native_root}/include/*.h" "${native_root}/internal/*.h" "${native_root}/src/*.h")
            foreach(header IN LISTS headers)
                get_filename_component(name "${header}" NAME)
                set_property(GLOBAL PROPERTY "RGN_NATIVE_OWNED_HEADER_${name}" TRUE)
            endforeach()
            set_property(GLOBAL PROPERTY RGN_NATIVE_OWNED_HEADERS_INDEXED TRUE)
        endif()
        get_filename_component(name "${spelling}" NAME)
        get_property(owned GLOBAL PROPERTY "RGN_NATIVE_OWNED_HEADER_${name}")
        if(owned)
            message(FATAL_ERROR "Unresolved owned include ${spelling} in ${source}")
        endif()
    endif()
    set(${output} "${package}" PARENT_SCOPE)
    set(${visibility} "${access}" PARENT_SCOPE)
endfunction()
