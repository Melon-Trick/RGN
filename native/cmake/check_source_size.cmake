include_guard(GLOBAL)

# New implementation files must stay reviewable. Existing oversized kernels
# have an explicit ratchet: refactors may shrink them, but no change may grow
# them while they are being decomposed.
function(bts_check_native_source_sizes)
    set(maximum_new_source_lines 600)
    set(legacy_budgets
        "src/navigation/ground/query/ground_query.cpp=3695"
        "src/navigation/ground/build/ground_builder_regions.cpp=1819"
        "src/navigation/ground/query/ground_query_mesh.cpp=1519"
        "src/navigation/ground/build/ground_builder_mesh.cpp=1557"
        "src/navigation/ground/build/ground_builder_mesh_detail.cpp=1478"
        "src/navigation/plugins/navigation_plugin_host.cpp=1266"
        "src/navigation/ground/build/ground_builder_contours.cpp=1100"
        "src/navigation/ground/query/ground_query_mesh_builder.cpp=805"
        "src/navigation/ground/build/ground_builder_areas.cpp=721"
        "src/navigation/ground/build/ground_builder_layers.cpp=656")

    foreach(source IN LISTS bts_registered_native_sources)
        file(RELATIVE_PATH relative "${CMAKE_CURRENT_SOURCE_DIR}" "${source}")
        file(STRINGS "${source}" lines)
        list(LENGTH lines line_count)
        if(line_count LESS_EQUAL maximum_new_source_lines)
            continue()
        endif()

        set(allowed_lines 0)
        foreach(entry IN LISTS legacy_budgets)
            string(REPLACE "=" ";" fields "${entry}")
            list(GET fields 0 legacy_source)
            list(GET fields 1 legacy_limit)
            if(relative STREQUAL legacy_source)
                set(allowed_lines "${legacy_limit}")
                break()
            endif()
        endforeach()
        if(allowed_lines EQUAL 0)
            message(FATAL_ERROR
                "Native source ${relative} has ${line_count} lines; new files are limited to "
                "${maximum_new_source_lines}. Split it by responsibility.")
        endif()
        if(line_count GREATER allowed_lines)
            message(FATAL_ERROR
                "Native source ${relative} grew from its ${allowed_lines}-line migration budget "
                "to ${line_count}. Split it instead of increasing the budget.")
        endif()
    endforeach()
endfunction()
