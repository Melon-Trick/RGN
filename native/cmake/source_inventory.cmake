include_guard(GLOBAL)

# A configure-local snapshot of explicitly supplied, immutable source trees. The caller
# must capture it after generating any owned source; those trees must then stay
# immutable until configuration completes. Repeated globs with different contents
# within one configure still fail through CMake's own consistency guard.
# CONFIGURE_DEPENDS still observes additions/removals on every subsequent build. No
# directory/global/persistent cache survives this scope or a new CMake configuration.
function(rgn_capture_source_inventory inventory)
    set(roots ${ARGN})
    set(index 0)
    foreach(root IN LISTS roots)
        file(GLOB_RECURSE files CONFIGURE_DEPENDS "${root}/*.h" "${root}/*.cpp")
        set("${inventory}_${index}" "${files}" PARENT_SCOPE)
        math(EXPR index "${index} + 1")
    endforeach()
    set("${inventory}_ROOTS" "${roots}" PARENT_SCOPE)
endfunction()

# Collect exactly the old per-root *.h/*.cpp glob (sorted, files only). A subtree
# can borrow the captured inventory only through the same physical path: an explicit
# symlink root can traverse a directory that its parent glob intentionally omits.
# External, aliased, pattern and symlink roots retain the original watched glob.
# For N captured files, R requested roots and maximum path length L, filtering costs
# O(R*N*L) comparisons and O(K*L) result storage for K matches per root; snapshots
# retain O(N*L). CMake list appends can additionally copy O(K*K*L) characters per
# root; no constant-time append or configure-CPU improvement is assumed. Each owned
# tree is recursively enumerated once, instead of per overlapping
# module root. This reduces filesystem traversals, not the asymptotic filter work.
# REAL_PATH probes, CMake glob implementation, allocator and destruction costs remain
# separate. Source content checks, file ordering, nearest ownership and symlink policy
# are unchanged. Measured traversal counts/timings belong in the retained evidence.
function(rgn_sources_from_inventory output root inventory)
    set(fallback FALSE)
    foreach(pattern_character IN ITEMS "*" "?" "[")
        string(FIND "${root}" "${pattern_character}" position)
        if(NOT position EQUAL -1)
            set(fallback TRUE)
        endif()
    endforeach()
    set(index 0)
    foreach(base IN LISTS ${inventory}_ROOTS)
        if(fallback)
            break()
        endif()
        set(relative_root "${root}")
        set(relative_base "${base}/")
        if(WIN32)
            string(TOLOWER "${relative_root}" relative_root)
            string(TOLOWER "${relative_base}" relative_base)
        endif()
        # Match a directory boundary, never a sibling with the same name prefix.
        string(FIND "${relative_root}/" "${relative_base}" prefix)
        if(prefix EQUAL 0)
            file(REAL_PATH "${root}" physical)
            set(logical "${root}")
            if(WIN32)
                string(TOLOWER "${physical}" physical)
                string(TOLOWER "${logical}" logical)
            endif()
            if(NOT physical STREQUAL logical)
                break()
            endif()
            set(files)
            foreach(source IN LISTS ${inventory}_${index})
                set(comparable "${source}")
                if(WIN32)
                    string(TOLOWER "${comparable}" comparable)
                endif()
                string(FIND "${comparable}" "${relative_root}/" position)
                if(position EQUAL 0)
                    # Windows globs preserve the caller's prefix spelling. A case
                    # alias needs its own glob rather than a differently spelled path.
                    string(FIND "${source}" "${root}/" exact_position)
                    if(NOT exact_position EQUAL 0)
                        set(fallback TRUE)
                        break()
                    endif()
                    list(APPEND files "${source}")
                endif()
            endforeach()
            if(NOT fallback)
                set("${output}" "${files}" PARENT_SCOPE)
                return()
            endif()
            break()
        endif()
        math(EXPR index "${index} + 1")
    endforeach()
    file(GLOB_RECURSE files CONFIGURE_DEPENDS "${root}/*.h" "${root}/*.cpp")
    set("${output}" "${files}" PARENT_SCOPE)
endfunction()
