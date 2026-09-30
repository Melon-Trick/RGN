include_guard(GLOBAL)

include(CMakeParseArguments)

# Every implementation module is a real object target, including optional
# modules that are not linked into the selected product configuration. This
# gives IDEs a compilation context for every translation unit without changing
# which capabilities are shipped by a minimal build.
function(bts_add_native_module target)
    cmake_parse_arguments(PARSE_ARGV 1 module
        "NUMERICAL_KERNEL;PRODUCT"
        "BOUNDARY;FEATURE"
        "SOURCES;SYSTEM_INCLUDES;ROOTS;OWNS;DEPENDS;OPTIONAL_DEPENDS")

    if(NOT module_SOURCES)
        message(FATAL_ERROR "Native module ${target} has no sources")
    endif()
    if(NOT module_BOUNDARY)
        string(REGEX REPLACE "^bts_" "" module_BOUNDARY "${target}")
    endif()
    get_property(existing_boundary GLOBAL PROPERTY
        "BTS_NATIVE_BOUNDARY_${module_BOUNDARY}")
    if(module_OWNS OR NOT existing_boundary)
        if(existing_boundary)
            message(FATAL_ERROR
                "Native boundary ${module_BOUNDARY} is already owned by ${existing_boundary}")
        endif()
        set_property(GLOBAL PROPERTY
            "BTS_NATIVE_BOUNDARY_${module_BOUNDARY}" "${target}")
        set_property(GLOBAL APPEND PROPERTY BTS_NATIVE_BOUNDARIES
            "${module_BOUNDARY}")
    endif()
    if(module_OWNS)
        foreach(namespace IN LISTS module_OWNS)
            get_property(existing_owner GLOBAL PROPERTY
                "BTS_NATIVE_NAMESPACE_${namespace}")
            if(existing_owner)
                message(FATAL_ERROR
                    "Navigation namespace ${namespace} is owned by both "
                    "${existing_owner} and ${module_BOUNDARY}")
            endif()
            set_property(GLOBAL PROPERTY
                "BTS_NATIVE_NAMESPACE_${namespace}" "${module_BOUNDARY}")
        endforeach()
    endif()

    add_library(${target} OBJECT EXCLUDE_FROM_ALL ${module_SOURCES})
    set_property(GLOBAL APPEND PROPERTY BTS_NATIVE_MODULE_TARGETS "${target}")
    bts_configure_object_target(${target})
    bts_enable_owned_warnings(${target})
    if(module_NUMERICAL_KERNEL)
        # Integer widths in the owned ground kernel are part of its packed
        # mesh format. Keep conversion diagnostics visible, but require an
        # explicit semantic migration before making them fatal.
        if(NOT MSVC)
            target_compile_options(${target} PRIVATE
                -Wno-error=conversion
                -Wno-error=sign-conversion
                -Wno-error=old-style-cast)
        endif()
        bts_enable_advisory_clang_tidy(${target})
    else()
        bts_enable_clang_tidy(${target})
    endif()
    if(module_SYSTEM_INCLUDES)
        target_include_directories(${target} SYSTEM PRIVATE
            ${module_SYSTEM_INCLUDES})
    endif()

    source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}"
        FILES ${module_SOURCES})
    set_target_properties(${target} PROPERTIES
        BTS_NATIVE_MODULE_BOUNDARY "${module_BOUNDARY}"
        BTS_NATIVE_MODULE_DEPENDS "${module_DEPENDS}"
        BTS_NATIVE_MODULE_OPTIONAL_DEPENDS "${module_OPTIONAL_DEPENDS}"
        BTS_NATIVE_MODULE_OWNS "${module_OWNS}"
        BTS_NATIVE_MODULE_FEATURE "${module_FEATURE}"
        BTS_NATIVE_MODULE_ROOTS "${module_ROOTS}"
        FOLDER "native/modules")

    if(module_PRODUCT)
        set_property(GLOBAL APPEND PROPERTY BTS_NATIVE_PRODUCT_MODULES "${target}")
    endif()
endfunction()

function(bts_finalize_native_modules)
    get_property(boundaries GLOBAL PROPERTY BTS_NATIVE_BOUNDARIES)
    foreach(boundary IN LISTS boundaries)
        get_property(target GLOBAL PROPERTY "BTS_NATIVE_BOUNDARY_${boundary}")
        get_target_property(dependencies ${target} BTS_NATIVE_MODULE_DEPENDS)
        get_target_property(optional_dependencies ${target}
            BTS_NATIVE_MODULE_OPTIONAL_DEPENDS)
        foreach(dependency IN LISTS dependencies optional_dependencies)
            get_property(dependency_target GLOBAL PROPERTY
                "BTS_NATIVE_BOUNDARY_${dependency}")
            if(NOT dependency_target)
                message(FATAL_ERROR
                    "Native module ${boundary} references unknown dependency ${dependency}")
            endif()
        endforeach()
        foreach(dependency IN LISTS dependencies)
            get_property(dependency_target GLOBAL PROPERTY
                "BTS_NATIVE_BOUNDARY_${dependency}")
            target_link_libraries(${target} PRIVATE ${dependency_target})
        endforeach()
        foreach(dependency IN LISTS optional_dependencies)
            get_property(dependency_target GLOBAL PROPERTY
                "BTS_NATIVE_BOUNDARY_${dependency}")
            get_target_property(feature ${dependency_target} BTS_NATIVE_MODULE_FEATURE)
            set(dependency_enabled TRUE)
            if(feature)
                if(NOT ${feature})
                    set(dependency_enabled FALSE)
                endif()
            endif()
            if(dependency_enabled)
                target_link_libraries(${target} PRIVATE ${dependency_target})
            endif()
        endforeach()
    endforeach()

    get_property(product_candidates GLOBAL PROPERTY BTS_NATIVE_PRODUCT_MODULES)
    set(product_modules)
    foreach(target IN LISTS product_candidates)
        get_target_property(feature ${target} BTS_NATIVE_MODULE_FEATURE)
        set(module_enabled TRUE)
        if(feature)
            if(NOT ${feature})
                set(module_enabled FALSE)
            endif()
        endif()
        if(module_enabled)
            list(APPEND product_modules ${target})
        endif()
    endforeach()
    set(bts_product_modules ${product_modules} PARENT_SCOPE)
endfunction()

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

bts_add_native_module(bts_framework PRODUCT
    OWNS framework
    SOURCES ${BEYONDTHESTARS_NATIVE_FRAMEWORK_SOURCES})
bts_add_native_module(bts_foundation PRODUCT
    OWNS navigation/configuration navigation/foundation
    DEPENDS framework
    SOURCES ${BEYONDTHESTARS_NATIVE_FOUNDATION_SOURCES})
bts_add_native_module(bts_world PRODUCT
    OWNS world/geometry world/spatial
         world/clearance world/hierarchy world/occupancy world/persistence
         world/query world/raycasting world/streaming world/topology world/volume
    DEPENDS framework foundation
    SOURCES ${BEYONDTHESTARS_NATIVE_WORLD_SOURCES})
bts_add_native_module(bts_planning PRODUCT
    OWNS planning
    DEPENDS framework foundation world
    SOURCES ${BEYONDTHESTARS_NATIVE_PLANNING_SOURCES})
bts_add_native_module(bts_providers PRODUCT
    OWNS navigation/providers navigation/surface
    DEPENDS framework foundation world planning
    SOURCES ${BEYONDTHESTARS_NATIVE_PROVIDER_SOURCES})
bts_add_native_module(bts_observability PRODUCT
    OWNS engine/diagnostics
    DEPENDS foundation world planning
    SOURCES ${BEYONDTHESTARS_NATIVE_OBSERVABILITY_SOURCES})
bts_add_native_module(bts_motion PRODUCT
    OWNS motion/trajectory motion/following motion/control motion/agent motion/actions motion/models motion/intent motion/constraints
    DEPENDS framework foundation world planning
    SOURCES ${BEYONDTHESTARS_NATIVE_MOTION_SOURCES})
bts_add_native_module(bts_runtime PRODUCT
    OWNS engine/events engine/agents engine/session engine/routing engine/scheduling
         engine/streaming engine/persistence engine/world
    DEPENDS framework foundation world planning providers observability motion
    SOURCES ${BEYONDTHESTARS_NATIVE_RUNTIME_SOURCES})
bts_add_native_module(bts_registry PRODUCT
    OWNS engine/registry
    DEPENDS framework foundation world planning providers runtime motion
    SOURCES ${BEYONDTHESTARS_NATIVE_REGISTRY_SOURCES})
bts_add_native_module(bts_plugins PRODUCT
    OWNS engine/plugins
    DEPENDS framework foundation world planning providers runtime registry motion
    SOURCES ${BEYONDTHESTARS_NATIVE_PLUGIN_SOURCES})

bts_add_native_module(bts_avoidance PRODUCT
    FEATURE BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE
    OWNS motion/avoidance
    DEPENDS framework foundation world motion planning
    SOURCES ${BEYONDTHESTARS_NATIVE_AVOIDANCE_SOURCES}
    SYSTEM_INCLUDES
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/motion/avoidance/reciprocal")
bts_add_native_module(bts_avoidance_reciprocal PRODUCT
    BOUNDARY avoidance
    FEATURE BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE
    SOURCES ${BEYONDTHESTARS_NATIVE_RECIPROCAL_AVOIDANCE_SOURCES}
    SYSTEM_INCLUDES
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/motion/avoidance/reciprocal")

bts_add_native_module(bts_ground PRODUCT
    FEATURE BEYONDTHESTARS_NATIVE_ENABLE_GROUND
    OWNS navigation/ground
    DEPENDS framework foundation world planning
    SOURCES ${BEYONDTHESTARS_NATIVE_GROUND_SOURCES}
    SYSTEM_INCLUDES
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/ground/build"
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/ground/query")
bts_add_native_module(bts_ground_detail NUMERICAL_KERNEL PRODUCT
    BOUNDARY ground
    FEATURE BEYONDTHESTARS_NATIVE_ENABLE_GROUND
    SOURCES ${BEYONDTHESTARS_NATIVE_GROUND_INTERNAL_SOURCES}
    SYSTEM_INCLUDES
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/ground/build"
        "${CMAKE_CURRENT_SOURCE_DIR}/internal/beyond_the_stars/navigation/ground/query")

# Optional Engine orchestration over the Ground data backend. Keeping a separate feature target
# preserves minimal builds and gives every streaming translation unit its own compilation context.
bts_add_native_module(bts_ground_streaming PRODUCT
    FEATURE BEYONDTHESTARS_NATIVE_ENABLE_GROUND
    OWNS engine/streaming/ground
    DEPENDS foundation world planning ground
    SOURCES ${BEYONDTHESTARS_NATIVE_GROUND_STREAMING_SOURCES})

bts_add_native_module(bts_engine PRODUCT
    OWNS engine
    DEPENDS framework foundation world planning providers observability runtime registry motion
    OPTIONAL_DEPENDS ground ground_streaming
    SOURCES ${BEYONDTHESTARS_NATIVE_ENGINE_SOURCES})
bts_add_native_module(bts_c_api
    BOUNDARY c_api
    OWNS ffi
    DEPENDS framework foundation world planning providers observability runtime registry engine motion plugins
    OPTIONAL_DEPENDS ground ground_streaming avoidance
    SOURCES ${BEYONDTHESTARS_NATIVE_C_API_SOURCES})
target_compile_definitions(bts_c_api PRIVATE
    BTS_NATIVE_BUILDING_LIBRARY=1
    BTS_NATIVE_SHARED=1)

if(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
    target_compile_definitions(bts_c_api PRIVATE BEYONDTHESTARS_HAS_AVOIDANCE=1)
endif()

if(BEYONDTHESTARS_NATIVE_ENABLE_GROUND)
    target_compile_definitions(bts_c_api PRIVATE BEYONDTHESTARS_HAS_GROUND=1)
    target_compile_definitions(bts_engine PRIVATE BEYONDTHESTARS_HAS_GROUND=1)
endif()

bts_finalize_native_modules()

set(bts_product_objects)
foreach(module_target IN LISTS bts_product_modules)
    list(APPEND bts_product_objects $<TARGET_OBJECTS:${module_target}>)
endforeach()
