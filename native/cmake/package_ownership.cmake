include_guard(GLOBAL)

# Package names are relative to include/beyond_the_stars, internal/beyond_the_stars or src.
# Resolve the nearest declared ancestor, never a substring: world/geometry_extra is not geometry.
# This lets physical pipeline packages migrate independently without bypassing module boundaries.
function(bts_native_package_owner output package)
    set(candidate "${package}")
    while(NOT candidate STREQUAL "")
        get_property(owner GLOBAL PROPERTY "BTS_NATIVE_NAMESPACE_${candidate}")
        if(owner)
            set(${output} "${owner}" PARENT_SCOPE)
            return()
        endif()
        get_filename_component(candidate "${candidate}" DIRECTORY)
    endwhile()
    set(${output} "" PARENT_SCOPE)
endfunction()
