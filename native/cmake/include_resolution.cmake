include_guard(GLOBAL)

# Capture once in the caller's configuration scope, after owned sources have been
# materialized. The three ownership roots and indexed parent directories must not
# move/retarget until that scope ends. Files themselves remain observed per lookup:
# no negative/file-existence cache, and leaf symlinks always take REAL_PATH.
# The existing live entry point below does not acquire this stronger precondition.
function(rgn_capture_include_directory_context context native_root inventory)
    if(context STREQUAL "" OR DEFINED ${context}_READY)
        message(FATAL_ERROR "Include directory context requires a new nonempty owner")
    endif()
    if(NOT IS_ABSOLUTE "${native_root}" OR NOT COMMAND rgn_sources_from_inventory
            OR NOT DEFINED ${inventory}_ROOTS)
        message(FATAL_ERROR "Include directory context requires an absolute root and captured source inventory")
    endif()
    # For N supplied files, D distinct parent directories and maximum path length L,
    # directory hashing/expected variable lookup costs O(N*L), with O(D*L) retained
    # context/local entries, plus D+3 canonical-directory filesystem operations.
    # Input collection retains source_inventory.cmake's own costs. Scope lookup,
    # filesystem latency, CMake allocation/copying and destruction remain separate.
    # SHA256 only names variable slots; raw-directory equality is checked before
    # every hit, so a hash collision can lose a hit but cannot change resolution.
    foreach(kind IN ITEMS include internal src)
        set(logical "${native_root}/${kind}")
        if(NOT kind STREQUAL "src")
            string(APPEND logical "/rgn")
        endif()
        set(physical "")
        if(EXISTS "${logical}")
            file(REAL_PATH "${logical}" physical)
            rgn_sources_from_inventory(files "${logical}" "${inventory}")
            foreach(source IN LISTS files)
                get_filename_component(directory "${source}" DIRECTORY)
                string(SHA256 directory_key "${directory}")
                if(NOT DEFINED _rgn_include_seen_${directory_key}
                        OR NOT "${_rgn_include_seen_${directory_key}}" STREQUAL "${directory}")
                    file(REAL_PATH "${directory}" canonical)
                    set(_rgn_include_seen_${directory_key} "${directory}")
                    set(${context}_DIRECTORY_LOGICAL_${directory_key} "${directory}" PARENT_SCOPE)
                    set(${context}_DIRECTORY_PHYSICAL_${directory_key} "${canonical}" PARENT_SCOPE)
                endif()
            endforeach()
        endif()
        set(${context}_${kind} "${physical}" PARENT_SCOPE)
    endforeach()
    set(${context}_NATIVE_ROOT "${native_root}" PARENT_SCOPE)
    # Publish readiness only after all borrowed directory metadata is available.
    # No global/persistent cache survives the owning configuration scope.
    set(${context}_READY TRUE PARENT_SCOPE)
endfunction()

# The caller has just observed a present, non-directory candidate. Only an
# ordinary basename under an exactly indexed, immutable parent can reuse that
# parent's canonical path. Do not normalize dot segments or backslashes across
# a possible directory symlink; all such spellings retain the filesystem oracle.
function(_rgn_native_resolved_include output candidate context)
    if(NOT context STREQUAL "" AND NOT candidate MATCHES "(^|/)[.][.]?(/|$)")
        string(FIND "${candidate}" "\\" backslash)
        if(backslash EQUAL -1)
            get_filename_component(directory "${candidate}" DIRECTORY)
            get_filename_component(filename "${candidate}" NAME)
            string(SHA256 directory_key "${directory}")
            if(NOT filename STREQUAL "" AND NOT filename MATCHES ":"
                    AND DEFINED ${context}_DIRECTORY_LOGICAL_${directory_key}
                    AND "${${context}_DIRECTORY_LOGICAL_${directory_key}}" STREQUAL "${directory}"
                    AND NOT IS_SYMLINK "${candidate}")
                set(parent "${${context}_DIRECTORY_PHYSICAL_${directory_key}}")
                cmake_path(APPEND parent "${filename}" OUTPUT_VARIABLE canonical)
                set(${output} "${canonical}" PARENT_SCOPE)
                return()
            endif()
        endif()
    endif()
    file(REAL_PATH "${candidate}" canonical)
    set(${output} "${canonical}" PARENT_SCOPE)
endfunction()

# Resolve the compiler spelling before looking up module ownership. Relative and
# bare local includes are not exempt from boundaries. The extra roots are the
# owning target's configured include directories (including private kernels).
function(_rgn_native_include_namespace output visibility native_root source spelling context)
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
    # C candidate spellings of maximum length L, U distinct spellings: stable
    # duplicate removal preserves first-match precedence and reduces subsequent
    # metadata conditions from C to U per call, with O(C*L) auxiliary strings.
    # Conservative CPU bound O(C*C*L); CMake's implementation/allocator costs are
    # separate from filesystem latency. No alias/case/dot-segment normalization,
    # cross-call cache or CPU/asymptotic whole-configure gain is assumed.
    list(REMOVE_DUPLICATES candidates)
    set(resolved "")
    foreach(candidate IN LISTS candidates)
        if(EXISTS "${candidate}" AND NOT IS_DIRECTORY "${candidate}")
            _rgn_native_resolved_include(resolved "${candidate}" "${context}")
            break()
        endif()
    endforeach()
    set(package "")
    set(access "external")
    # I includes/J resolved files, R=3 ownership roots: the live contract still
    # reobserves each resolved file/root, including symlink retargeting between
    # calls (sdk-include-resolution-20261021). An explicitly captured directory
    # context replaces J*R ownership-root probes/canonicalizations and ordinary
    # file canonicalizations by its D+R directory captures plus live alias misses.
    # Candidates/existence and leaf symlinks stay live. Classification retains
    # O(J*R*L) lexical work; context lookup adds expected path hashing/variable
    # lookup, with O(D*L) scope-retained metadata and O((C+R)*L) per-call strings.
    # This reduces filesystem operations, not whole-pass asymptotic CPU work.
    # Input inventory, basename index, filesystem latency, variable-scope depth,
    # CMake allocation/copying and reclamation keep their separate costs.
    if(resolved)
        foreach(kind IN ITEMS include internal src)
            if(NOT context STREQUAL "")
                set(root "${${context}_${kind}}")
                if(root STREQUAL "")
                    continue()
                endif()
            else()
                set(root "${native_root}/${kind}")
                if(NOT kind STREQUAL "src")
                    string(APPEND root "/rgn")
                endif()
                if(NOT EXISTS "${root}")
                    continue()
                endif()
                file(REAL_PATH "${root}" root)
            endif()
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

function(rgn_native_include_namespace output visibility native_root source spelling)
    _rgn_native_include_namespace(_package _access "${native_root}" "${source}" "${spelling}" "" ${ARGN})
    set(${output} "${_package}" PARENT_SCOPE)
    set(${visibility} "${_access}" PARENT_SCOPE)
endfunction()

function(rgn_native_include_namespace_from_context output visibility context source spelling)
    if(context STREQUAL "" OR NOT DEFINED ${context}_READY OR NOT ${context}_READY)
        message(FATAL_ERROR "Include lookup requires a captured directory context")
    endif()
    _rgn_native_include_namespace(_package _access "${${context}_NATIVE_ROOT}" "${source}" "${spelling}" "${context}" ${ARGN})
    set(${output} "${_package}" PARENT_SCOPE)
    set(${visibility} "${_access}" PARENT_SCOPE)
endfunction()

# Measured workload, metadata counts and limits (no whole-pass CPU claim):
# test/benchmarks/reports/cmake-include-directories-20261029/README.md.
