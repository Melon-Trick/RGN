cmake_minimum_required(VERSION 3.23)
project(RGNJavaNative LANGUAGES C CXX)

# Bind only the checked-in, source-derived projection. Building/installing the
# product never runs Clang/SWIG or downloads a generator. Reconfigure on each
# declaration/policy change so a direct CMake build cannot use stale outputs.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
function(rgnVerifyGenerated family outputVariable)
    set(generated "${CMAKE_CURRENT_SOURCE_DIR}/src/generated/${family}")
    file(READ "${generated}/manifest.json" manifest)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${generated}/manifest.json")
    foreach(group IN ITEMS inputs outputs)
        string(JSON count LENGTH "${manifest}" ${group})
        math(EXPR last "${count} - 1")
        foreach(index RANGE ${last})
            string(JSON name MEMBER "${manifest}" ${group} ${index})
            if(group STREQUAL "inputs")
                set(path "${CMAKE_CURRENT_SOURCE_DIR}/../../${name}")
            else()
                set(path "${generated}/${name}")
            endif()
            file(REAL_PATH "${path}" path)
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
        endforeach()
    endforeach()
    execute_process(COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/bindings/${family}.py" --verify
        RESULT_VARIABLE verified OUTPUT_VARIABLE check ERROR_VARIABLE failure)
    if(NOT verified EQUAL 0)
        message(FATAL_ERROR "Generated ${family} binding is stale or modified: ${check}${failure}")
    endif()
    set(${outputVariable} "${generated}" PARENT_SCOPE)
endfunction()
rgnVerifyGenerated(changes rgnChangesGenerated)
rgnVerifyGenerated(search rgnSearchGenerated)
rgnVerifyGenerated(incremental rgnIncrementalGenerated)
rgnVerifyGenerated(raw rgnRawGenerated)
rgnVerifyGenerated(controls rgnControlsGenerated)
get_property(rgnGeneratedDependencies DIRECTORY PROPERTY CMAKE_CONFIGURE_DEPENDS)
list(REMOVE_DUPLICATES rgnGeneratedDependencies)
set_property(DIRECTORY PROPERTY CMAKE_CONFIGURE_DEPENDS ${rgnGeneratedDependencies})
find_package(RGNKernel CONFIG REQUIRED)
if(NOT EXISTS "${RGN_JAVA_HOME}/include/jni.h"
    OR NOT EXISTS "${RGN_JNI_HEADERS}/rgn_internal_runtime_NativeLibrary.h")
    message(FATAL_ERROR "RGN Java requires explicit RGN_JAVA_HOME and javac -h RGN_JNI_HEADERS")
endif()
if(WIN32)
    set(rgnJniPlatform win32)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(rgnJniPlatform linux)
else()
    message(FATAL_ERROR "RGN Java currently qualifies Windows/Linux JNI only")
endif()
# One implementation of JNI ownership/scopes. The private archive also lets
# opt-in generation benches consume the built support without source copies.
add_library(rgn_java_support STATIC
    src/main/cpp/support/owner_call.cpp
    src/main/cpp/jni/support/call.cpp src/main/cpp/jni/support/global_reference.cpp
    src/main/cpp/jni/support/query_context.cpp)
target_link_libraries(rgn_java_support PUBLIC RGN::Kernel)
target_include_directories(rgn_java_support PUBLIC src/main/cpp
    "${RGN_JAVA_HOME}/include" "${RGN_JAVA_HOME}/include/${rgnJniPlatform}"
    "${RGN_JNI_HEADERS}")
set_target_properties(rgn_java_support PROPERTIES POSITION_INDEPENDENT_CODE ON CXX_VISIBILITY_PRESET hidden)

add_library(rgn_java_jni OBJECT
    "${rgnRawGenerated}/cpp/raw_wrap.cpp"
    src/main/cpp/jni/navigation/search/raw/query.cpp
    src/main/cpp/jni/navigation/search/raw/source.cpp
    "${rgnIncrementalGenerated}/cpp/incremental_wrap.cpp"
    src/main/cpp/jni/navigation/search/incremental/factory.cpp
    src/main/cpp/jni/navigation/search/incremental/session.cpp
    src/main/cpp/jni/navigation/search/incremental/context.cpp
    src/main/cpp/jni/navigation/search/incremental/delegation.cpp
    "${rgnChangesGenerated}/cpp/changes_wrap.cpp"
    "${rgnSearchGenerated}/cpp/factory_wrap.cpp"
    src/main/cpp/jni/navigation/search/factory.cpp
    src/main/cpp/jni/navigation/search/detail/query.cpp
    src/main/cpp/jni/navigation/search/detail/context.cpp
    src/main/cpp/jni/support/library.cpp src/main/cpp/jni/support/query_values.cpp
    src/main/cpp/jni/support/text.cpp
    src/main/cpp/jni/geometry/values.cpp src/main/cpp/jni/geometry/operations.cpp
    src/main/cpp/jni/geometry/rotation.cpp src/main/cpp/jni/motion/controls.cpp
    src/main/cpp/jni/motion/steering/choice.cpp
    src/main/cpp/jni/motion/avoidance/values.cpp
    src/main/cpp/jni/motion/avoidance/neighbors.cpp
    src/main/cpp/jni/motion/avoidance/query.cpp
    src/main/cpp/jni/motion/avoidance/population.cpp
    src/main/cpp/jni/motion/avoidance/separation_proof.cpp
    src/main/cpp/jni/motion/avoidance/trace.cpp
    src/main/cpp/jni/motion/avoidance/input.cpp
    src/main/cpp/jni/motion/avoidance/contingency.cpp
    src/main/cpp/jni/motion/steering/detail/guards.cpp
    src/main/cpp/jni/motion/steering/detail/input_source.cpp
    src/main/cpp/jni/motion/steering/detail/choice_source.cpp
    src/main/cpp/jni/motion/steering/detail/request.cpp
    src/main/cpp/jni/motion/steering/values.cpp src/main/cpp/jni/motion/steering/callbacks.cpp
    src/main/cpp/jni/motion/steering/registry.cpp src/main/cpp/jni/motion/steering/evaluation.cpp
    src/main/cpp/jni/motion/steering/population_guidance.cpp
    src/main/cpp/jni/motion/steering/flock_guidance.cpp
    src/main/cpp/jni/motion/steering/formation_targets.cpp
    src/main/cpp/jni/motion/steering/traffic_guidance.cpp
    src/main/cpp/jni/motion/smoothing/registry.cpp src/main/cpp/jni/motion/smoothing/pass.cpp
    src/main/cpp/jni/geometry/ground/values.cpp src/main/cpp/jni/geometry/ground/mesh.cpp
    src/main/cpp/jni/navigation/context/ground_sampler.cpp
    src/main/cpp/jni/navigation/context/composition.cpp
    src/main/cpp/jni/navigation/context/source.cpp
    src/main/cpp/jni/geometry/volume/volume.cpp src/main/cpp/jni/geometry/volume/values.cpp
    src/main/cpp/jni/geometry/volume/external.cpp
    src/main/cpp/jni/navigation/values.cpp src/main/cpp/jni/navigation/search/registry.cpp
    src/main/cpp/jni/navigation/context/context.cpp src/main/cpp/jni/navigation/context/agent.cpp
    src/main/cpp/jni/navigation/plan/plan.cpp
    src/main/cpp/jni/navigation/regional/world.cpp
    src/main/cpp/jni/navigation/regional/configuration.cpp
    src/main/cpp/jni/navigation/regional/declared_provider.cpp
    src/main/cpp/jni/navigation/regional/geometry_provider.cpp
    src/main/cpp/jni/navigation/regional/topology.cpp
    src/main/cpp/jni/navigation/regional/route_query.cpp
    src/main/cpp/jni/navigation/regional/guide.cpp
    src/main/cpp/jni/navigation/regional/execution.cpp
    src/main/cpp/jni/navigation/plan/admission.cpp
    src/main/cpp/jni/navigation/steering/execution.cpp
    src/main/cpp/jni/navigation/steering/model_input.cpp
    src/main/cpp/jni/navigation/steering/owner.cpp
    src/main/cpp/jni/navigation/steering/values.cpp
    src/main/cpp/jni/navigation/smoothing.cpp
    src/main/cpp/jni/navigation/detail/permissions.cpp
    src/main/cpp/jni/navigation/following/program_source.cpp
    src/main/cpp/jni/navigation/following/detail/input.cpp
    src/main/cpp/jni/navigation/following/values.cpp
    src/main/cpp/jni/navigation/following/session.cpp
    src/main/cpp/jni/navigation/search/changes.cpp
    src/main/cpp/jni/navigation/session/session.cpp
    src/main/cpp/jni/navigation/session/admission.cpp
    src/main/cpp/jni/navigation/execution/values.cpp src/main/cpp/jni/navigation/execution/stop.cpp
    src/main/cpp/jni/navigation/execution/sampling.cpp
    src/main/cpp/jni/navigation/execution/proposal.cpp
    src/main/cpp/jni/navigation/execution/commands.cpp
    src/main/cpp/jni/navigation/execution/permit_protection.cpp
    src/main/cpp/jni/navigation/execution/group_start.cpp
    src/main/cpp/jni/navigation/execution/group_stop.cpp
    src/main/cpp/jni/navigation/profile/profile.cpp
    src/main/cpp/jni/navigation/profile/composition.cpp
    src/main/cpp/jni/navigation/profile/values.cpp src/main/cpp/jni/navigation/profile/values_output.cpp
    src/main/cpp/jni/movement/values.cpp src/main/cpp/jni/movement/context.cpp
    src/main/cpp/jni/movement/callbacks.cpp src/main/cpp/jni/movement/model.cpp
    src/main/cpp/jni/movement/world.cpp src/main/cpp/jni/movement/trajectory.cpp
    src/main/cpp/jni/movement/bounds_trajectory.cpp
    src/main/cpp/jni/movement/world_capabilities.cpp src/main/cpp/jni/movement/model_view.cpp
    src/main/cpp/jni/movement/prepared.cpp src/main/cpp/jni/movement/preparation.cpp
    src/main/cpp/jni/movement/declared_preparation.cpp
    src/main/cpp/jni/movement/sampled_search.cpp
    src/main/cpp/jni/movement/engagement.cpp
    src/main/cpp/jni/movement/catalogue/catalogue.cpp
    src/main/cpp/jni/movement/catalogue/values.cpp src/main/cpp/jni/movement/catalogue/selection.cpp)
target_link_libraries(rgn_java_jni PRIVATE rgn_java_support RGN::Kernel)
target_compile_definitions(rgn_java_jni PRIVATE RGN_JAVA_BUILD)
target_include_directories(rgn_java_jni PRIVATE src/main/cpp
    "${rgnChangesGenerated}/cpp"
    "${RGN_JAVA_HOME}/include" "${RGN_JAVA_HOME}/include/${rgnJniPlatform}" "${RGN_JNI_HEADERS}")
set_target_properties(rgn_java_jni PROPERTIES POSITION_INDEPENDENT_CODE ON CXX_VISIBILITY_PRESET hidden)
set_source_files_properties(
    "${rgnSearchGenerated}/cpp/factory_wrap.cpp"
    src/main/cpp/jni/navigation/search/factory.cpp
    src/main/cpp/jni/navigation/search/detail/query.cpp
    src/main/cpp/jni/navigation/search/detail/context.cpp
    src/main/cpp/jni/navigation/context/context.cpp
    PROPERTIES INCLUDE_DIRECTORIES "${rgnSearchGenerated}/cpp")
set_source_files_properties(src/main/cpp/jni/navigation/steering/execution.cpp
    src/main/cpp/jni/navigation/session/session.cpp
    src/main/cpp/jni/navigation/regional/world.cpp
    src/main/cpp/jni/navigation/regional/topology.cpp
    src/main/cpp/jni/motion/steering/evaluation.cpp
    src/main/cpp/jni/motion/steering/registry.cpp
    src/main/cpp/jni/navigation/profile/profile.cpp
    src/main/cpp/jni/navigation/context/agent.cpp
    src/main/cpp/jni/geometry/ground/mesh.cpp
    src/main/cpp/jni/geometry/volume/volume.cpp
    src/main/cpp/jni/movement/model.cpp
    src/main/cpp/jni/movement/prepared.cpp
    src/main/cpp/jni/movement/preparation.cpp
    src/main/cpp/jni/movement/declared_preparation.cpp
    src/main/cpp/jni/movement/sampled_search.cpp
    src/main/cpp/jni/movement/catalogue/catalogue.cpp
    src/main/cpp/jni/navigation/execution/permit_protection.cpp
    PROPERTIES INCLUDE_DIRECTORIES "${rgnControlsGenerated}/cpp")
set_property(SOURCE src/main/cpp/jni/navigation/context/context.cpp APPEND
    PROPERTY INCLUDE_DIRECTORIES "${rgnControlsGenerated}/cpp")
set_source_files_properties(
    "${rgnIncrementalGenerated}/cpp/incremental_wrap.cpp"
    src/main/cpp/jni/navigation/search/incremental/factory.cpp
    src/main/cpp/jni/navigation/search/incremental/session.cpp
    src/main/cpp/jni/navigation/search/incremental/context.cpp
    src/main/cpp/jni/navigation/search/incremental/delegation.cpp
    PROPERTIES INCLUDE_DIRECTORIES "${rgnIncrementalGenerated}/cpp")
set_source_files_properties(
    "${rgnRawGenerated}/cpp/raw_wrap.cpp"
    src/main/cpp/jni/navigation/search/raw/query.cpp
    src/main/cpp/jni/navigation/search/raw/source.cpp
    PROPERTIES INCLUDE_DIRECTORIES "${rgnRawGenerated}/cpp;${rgnIncrementalGenerated}/cpp")
set_property(SOURCE src/main/cpp/jni/navigation/regional/guide.cpp
    src/main/cpp/jni/navigation/regional/topology.cpp
    src/main/cpp/jni/navigation/regional/route_query.cpp APPEND PROPERTY
    INCLUDE_DIRECTORIES "${rgnRawGenerated}/cpp")

add_library(rgn_java SHARED src/main/cpp/transport/navigation.cpp src/main/cpp/transport/search_query.cpp src/main/cpp/transport/incremental_query.cpp src/main/cpp/transport/incremental_registry.cpp src/main/cpp/transport/search_registry.cpp src/main/cpp/transport/search_delegation.cpp src/main/cpp/transport/execution.cpp
    src/main/cpp/transport/navigation_profile.cpp src/main/cpp/transport/movement_catalogue.cpp src/main/cpp/transport/host_movement.cpp src/main/cpp/transport/navigation_request.cpp
    src/main/cpp/transport/navigation_context.cpp src/main/cpp/transport/navigation_stop.cpp
    src/main/cpp/transport/movement/trajectory.cpp src/main/cpp/transport/movement/wire.cpp
    src/main/cpp/transport/movement/engagement.cpp src/main/cpp/transport/movement/model.cpp src/main/cpp/transport/movement/preparation.cpp src/main/cpp/transport/movement/prepared.cpp
    src/main/cpp/transport/source_composition.cpp src/main/cpp/transport/geometry/operations.cpp src/main/cpp/transport/geometry/ground_import.cpp src/main/cpp/transport/geometry/host_volume.cpp
    src/main/cpp/transport/movement_source.cpp
    src/main/cpp/transport/navigation_sections.cpp
    src/main/cpp/transport/rotation.cpp src/main/cpp/transport/geometry/ground_mesh.cpp src/main/cpp/transport/geometry/volume.cpp src/main/cpp/transport/geometry/context.cpp src/main/cpp/transport/planar_controls.cpp src/main/cpp/transport/steering.cpp
    src/main/cpp/transport/steering_targets.cpp
    src/main/cpp/transport/steering_recipe.cpp
    src/main/cpp/transport/steering_registry.cpp
    src/main/cpp/transport/steering_program.cpp
    src/main/cpp/transport/flock.cpp
    src/main/cpp/transport/queue.cpp
    src/main/cpp/transport/yield.cpp
    src/main/cpp/transport/passing_side.cpp
    src/main/cpp/transport/steering_section.cpp
    src/main/cpp/transport/traffic_steering.cpp
    src/main/cpp/transport/field_steering.cpp
    src/main/cpp/transport/destination_field.cpp
    src/main/cpp/transport/steering_phase.cpp
    src/main/cpp/transport/following.cpp
    src/main/cpp/transport/oriented_following.cpp
    src/main/cpp/transport/declared_sequence.cpp
    src/main/cpp/transport/declared_search.cpp
    src/main/cpp/transport/volume_navigation.cpp src/main/cpp/transport/incremental_navigation.cpp
    src/main/cpp/transport/mixed_navigation.cpp src/main/cpp/transport/group_start.cpp
    src/main/cpp/transport/avoidance_snapshot.cpp
    src/main/cpp/transport/coordination_phase.cpp
    src/main/cpp/transport/permit_protection.cpp
    src/main/cpp/transport/group_proof.cpp src/main/cpp/transport/trace_proof.cpp
    src/main/cpp/transport/plan_smoothing.cpp src/main/cpp/transport/smoothing_callback.cpp src/main/cpp/transport/smoothing_registry.cpp
    src/main/cpp/transport/regional_route.cpp
    src/main/cpp/transport/regional_plan.cpp
    src/main/cpp/transport/regional_geometry.cpp)
target_link_libraries(rgn_java PRIVATE rgn_java_support RGN::Kernel)
target_sources(rgn_java PRIVATE $<TARGET_OBJECTS:rgn_java_jni>)
target_compile_definitions(rgn_java PRIVATE RGN_JAVA_BUILD)
target_include_directories(rgn_java PUBLIC src/main/cpp/transport)
set_target_properties(rgn_java PROPERTIES CXX_VISIBILITY_PRESET hidden)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_options(rgn_java PRIVATE "LINKER:--exclude-libs,ALL")
endif()
if(WIN32)
    set_target_properties(rgn_java PROPERTIES PREFIX "")
endif()
if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # The C boundary owns its allocations and catches exceptions internally.
    target_link_options(rgn_java PRIVATE -static -static-libgcc -static-libstdc++)
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 8 AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(AMD64|amd64|x86_64)$"
    AND (CMAKE_SYSTEM_NAME STREQUAL "Linux"
    OR (MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")))
    if(MINGW)
        file(REAL_PATH "${CMAKE_CXX_COMPILER}" rgnCompiler)
        get_filename_component(rgnCompilerBin "${rgnCompiler}" DIRECTORY)
        set(RGN_JAVA_MINGW_NOTICES "${rgnCompilerBin}/../licenses" CACHE PATH
            "License directories from the MinGW toolchain used to link rgn_java")
        install(FILES "${RGN_JAVA_MINGW_NOTICES}/gcc/COPYING3"
            "${RGN_JAVA_MINGW_NOTICES}/gcc/COPYING.RUNTIME"
            DESTINATION licenses/gcc COMPONENT rgnJavaPackage)
        install(FILES "${RGN_JAVA_MINGW_NOTICES}/winpthreads/COPYING"
            "${RGN_JAVA_MINGW_NOTICES}/winpthreads/COPYING.winpthreads"
            DESTINATION licenses/winpthreads COMPONENT rgnJavaPackage)
        install(FILES "${RGN_JAVA_MINGW_NOTICES}/crt/COPYING"
            "${RGN_JAVA_MINGW_NOTICES}/crt/COPYING.MinGW-w64.txt"
            "${RGN_JAVA_MINGW_NOTICES}/crt/COPYING.MinGW-w64-runtime.txt"
            DESTINATION licenses/mingw-crt COMPONENT rgnJavaPackage)
    endif()
    set(rgnRecastDir "../rgn-kernel/src/world/ground/recast")
    install(FILES ../LICENSE DESTINATION licenses RENAME RGN.txt COMPONENT rgnJavaPackage)
    install(FILES "${rgnRecastDir}/License.txt" DESTINATION licenses
        RENAME Recast.txt COMPONENT rgnJavaPackage)
    install(FILES "${rgnRecastDir}/manifest.json" DESTINATION licenses
        RENAME Recast.provenance.json COMPONENT rgnJavaPackage)
    install(FILES src/main/packaging/README.txt DESTINATION . COMPONENT rgnJavaPackage)
    install(TARGETS rgn_java
        RUNTIME DESTINATION native COMPONENT rgnJavaPackage
        LIBRARY DESTINATION native COMPONENT rgnJavaPackage)
else()
    install(CODE "message(FATAL_ERROR \"The RGN Java package requires x64 Linux or Windows with GNU/MinGW\")"
        COMPONENT rgnJavaPackage)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(rgn_java_prepared_movement_contract src/test/cpp/prepared_movement_contract.cpp)
    target_compile_features(rgn_java_prepared_movement_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_prepared_movement_contract PRIVATE rgn_java Threads::Threads)
    foreach(category values contracts resources ownership consumers)
        add_test(NAME "rgn.java-prepared-movement-${category}" COMMAND rgn_java_prepared_movement_contract "${category}")
        set_tests_properties("rgn.java-prepared-movement-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
endif()
if(BUILD_TESTING)
    add_executable(rgn_java_movement_preparation_contract src/test/cpp/movement_preparation_contract.cpp)
    target_compile_features(rgn_java_movement_preparation_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_movement_preparation_contract PRIVATE rgn_java Threads::Threads)
    foreach(category values contracts resources ownership consumers)
        add_test(NAME "rgn.java-movement-preparation-${category}" COMMAND rgn_java_movement_preparation_contract "${category}")
        set_tests_properties("rgn.java-movement-preparation-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_movement_model_contract src/test/cpp/movement_model_contract.cpp)
    target_compile_features(rgn_java_movement_model_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_movement_model_contract PRIVATE rgn_java RGN::Kernel Threads::Threads)
    target_include_directories(rgn_java_movement_model_contract PRIVATE src/main/cpp/transport)
    foreach(category values contracts resources ownership consumers)
        add_test(NAME "rgn.java-movement-model-${category}" COMMAND rgn_java_movement_model_contract "${category}")
        set_tests_properties("rgn.java-movement-model-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_engagement_contract src/test/cpp/engagement_contract.cpp)
    target_compile_features(rgn_java_engagement_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_engagement_contract PRIVATE rgn_java Threads::Threads)
    target_include_directories(rgn_java_engagement_contract PRIVATE src/main/cpp/transport)
    foreach(category values contracts resources ownership consumers)
        add_test(NAME "rgn.java-engagement-${category}" COMMAND rgn_java_engagement_contract "${category}")
        set_tests_properties("rgn.java-engagement-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_trajectory_contract src/test/cpp/trajectory_contract.cpp)
    target_compile_features(rgn_java_trajectory_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_trajectory_contract PRIVATE rgn_java Threads::Threads)
    foreach(category values boundaries contracts resources consumers)
        add_test(NAME "rgn.java-trajectory-${category}" COMMAND rgn_java_trajectory_contract "${category}")
        set_tests_properties("rgn.java-trajectory-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_geometry_value_contract src/test/cpp/geometry_value_contract.cpp)
    target_compile_features(rgn_java_geometry_value_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_geometry_value_contract PRIVATE rgn_java RGN::Kernel)
    foreach(category vectors bounds frames contracts consumers)
        add_test(NAME "rgn.java-geometry-values-${category}" COMMAND rgn_java_geometry_value_contract "${category}")
        set_tests_properties("rgn.java-geometry-values-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_incremental_registry_contract src/test/cpp/incremental_registry_contract.cpp)
    target_compile_features(rgn_java_incremental_registry_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_incremental_registry_contract PRIVATE rgn_java)
    foreach(category composition contracts resources ownership publication)
        add_test(NAME "rgn.java-incremental-registry-${category}"
            COMMAND rgn_java_incremental_registry_contract "${category}")
        set_tests_properties("rgn.java-incremental-registry-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_incremental_query_contract src/test/cpp/incremental_query_contract.cpp)
    target_compile_features(rgn_java_incremental_query_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_incremental_query_contract PRIVATE rgn_java)
    foreach(category search validity resources ownership publication)
        add_test(NAME "rgn.java-incremental-query-${category}"
            COMMAND rgn_java_incremental_query_contract "${category}")
        set_tests_properties("rgn.java-incremental-query-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_search_query_contract src/test/cpp/search_query_contract.cpp)
    target_compile_features(rgn_java_search_query_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_search_query_contract PRIVATE rgn_java)
    foreach(category search validity resources ownership publication)
        add_test(NAME "rgn.java-search-query-${category}"
            COMMAND rgn_java_search_query_contract "${category}")
        add_test(NAME "rgn.java-search-registry-${category}"
            COMMAND rgn_java_search_query_contract "${category}" registry)
        add_test(NAME "rgn.java-search-delegation-${category}"
            COMMAND rgn_java_search_query_contract "${category}" delegation)
        set_tests_properties("rgn.java-search-delegation-${category}" PROPERTIES TIMEOUT 30)
    endforeach()

    add_executable(rgn_java_profile_steering_contract src/test/c/profile_steering_contract.c)
    target_compile_features(rgn_java_profile_steering_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_profile_steering_contract PRIVATE rgn_java)
    foreach(category selection physics resources lifetime continuation)
        add_test(NAME "rgn.java-profile-steering-${category}"
            COMMAND rgn_java_profile_steering_contract "${category}")
    endforeach()
    add_executable(rgn_java_section_request_contract src/test/c/section_request_contract.c)
    target_compile_features(rgn_java_section_request_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_section_request_contract PRIVATE rgn_java)
    if(UNIX)
        target_link_libraries(rgn_java_section_request_contract PRIVATE m)
    endif()
    foreach(category resolution permissions resources lifetime integration)
        add_test(NAME "rgn.java-section-request-${category}"
            COMMAND rgn_java_section_request_contract "${category}")
    endforeach()
    add_executable(rgn_java_movement_request_contract src/test/c/movement_request_contract.c)
    target_compile_features(rgn_java_movement_request_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_movement_request_contract PRIVATE rgn_java)
    foreach(category selection objective generation resources repair)
        add_test(NAME "rgn.java-movement-request-${category}"
            COMMAND rgn_java_movement_request_contract "${category}")
    endforeach()
    add_executable(rgn_java_profile_request_contract src/test/c/profile_request_contract.c)
    target_compile_features(rgn_java_profile_request_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_profile_request_contract PRIVATE rgn_java)
    foreach(category resolution permissions resources lifetime repair)
        add_test(NAME "rgn.java-profile-request-${category}"
            COMMAND rgn_java_profile_request_contract "${category}")
    endforeach()
    add_executable(rgn_java_destination_field_contract src/test/c/destination_field_contract.c)
    target_compile_features(rgn_java_destination_field_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_destination_field_contract PRIVATE rgn_java)
    if(UNIX)
        target_link_libraries(rgn_java_destination_field_contract PRIVATE m)
    endif()
    foreach(category ground volume lifetime validity resources)
        add_test(NAME "rgn.java-destination-field-${category}"
            COMMAND rgn_java_destination_field_contract "${category}")
    endforeach()
    foreach(domain IN ITEMS ground volume mixed)
        add_executable(rgn_java_${domain}_parity src/test/cpp/${domain}_parity.cpp)
        target_link_libraries(rgn_java_${domain}_parity PRIVATE RGN::Kernel)
        if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_link_options(rgn_java_${domain}_parity PRIVATE -static -static-libgcc -static-libstdc++)
        endif()
        add_test(NAME rgn.java-${domain}-parity-native COMMAND rgn_java_${domain}_parity
            "${CMAKE_CURRENT_SOURCE_DIR}/src/test/fixtures/${domain}_parity.tsv")
    endforeach()
    add_executable(rgn_java_profile_layout src/test/c/profile_layout.c)
    target_compile_features(rgn_java_profile_layout PRIVATE c_std_11)
    target_include_directories(rgn_java_profile_layout PRIVATE src/main/cpp/transport)
    add_library(rgn_java_abi_mismatch SHARED src/test/c/abi_mismatch.c)
    if(WIN32)
        set_target_properties(rgn_java_abi_mismatch PROPERTIES PREFIX "")
    endif()
    target_compile_definitions(rgn_java_abi_mismatch PRIVATE RGN_JAVA_BUILD)
    target_include_directories(rgn_java_abi_mismatch PRIVATE src/main/cpp/transport
        "${RGN_JAVA_HOME}/include" "${RGN_JAVA_HOME}/include/${rgnJniPlatform}" "${RGN_JNI_HEADERS}")
    add_executable(rgn_java_contract src/test/c/ground_contract.c)
    target_compile_features(rgn_java_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_contract PRIVATE rgn_java)
    add_test(NAME rgn.java-ground-contract COMMAND rgn_java_contract)
    add_test(NAME rgn.java-steering-registry-following COMMAND rgn_java_contract registry)
    add_test(NAME rgn.java-following-shared-driver COMMAND rgn_java_contract following)
    add_executable(rgn_java_sampled_search_contract src/test/c/sampled_search_contract.c)
    target_compile_features(rgn_java_sampled_search_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_sampled_search_contract PRIVATE rgn_java)
    foreach(category route refusals resources)
        add_test(NAME "rgn.java-sampled-search-${category}"
            COMMAND rgn_java_sampled_search_contract "${category}")
    endforeach()
    add_executable(rgn_java_volume_contract src/test/c/volume_contract.c)
    target_compile_features(rgn_java_volume_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_volume_contract PRIVATE rgn_java)
    if(UNIX)
        target_link_libraries(rgn_java_contract PRIVATE m)
        target_link_libraries(rgn_java_volume_contract PRIVATE m)
    endif()
    add_test(NAME rgn.java-volume-contract COMMAND rgn_java_volume_contract)
    add_executable(rgn_java_mixed_contract src/test/c/mixed_contract.c)
    target_compile_features(rgn_java_mixed_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_mixed_contract PRIVATE rgn_java)
    add_test(NAME rgn.java-mixed-contract COMMAND rgn_java_mixed_contract)
    add_executable(rgn_java_group_contract src/test/c/group_contract.c)
    target_compile_features(rgn_java_group_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_group_contract PRIVATE rgn_java)
    add_test(NAME rgn.java-group-contract COMMAND rgn_java_group_contract)
    add_executable(rgn_java_dimension_contract src/test/c/dimension_contract.c)
    target_compile_features(rgn_java_dimension_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_dimension_contract PRIVATE rgn_java)
    add_test(NAME rgn.java-dimension-contract COMMAND rgn_java_dimension_contract)
    find_package(Threads REQUIRED)
    add_executable(rgn_java_movement_source_contract src/test/cpp/movement_source_contract.cpp)
    target_compile_features(rgn_java_movement_source_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_movement_source_contract PRIVATE rgn_java Threads::Threads)
    foreach(category composition contracts resources ownership publication)
        add_test(NAME "rgn.java-movement-source-${category}" COMMAND rgn_java_movement_source_contract "${category}")
        set_tests_properties("rgn.java-movement-source-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_destination_table_contract src/test/cpp/destination_table_contract.cpp)
    target_compile_features(rgn_java_destination_table_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_destination_table_contract PRIVATE rgn_java Threads::Threads)
    foreach(category composition contracts resources ownership publication)
        add_test(NAME "rgn.java-destination-table-${category}" COMMAND rgn_java_destination_table_contract "${category}")
        set_tests_properties("rgn.java-destination-table-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_movement_catalogue_contract src/test/cpp/movement_catalogue_contract.cpp)
    target_compile_features(rgn_java_movement_catalogue_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_movement_catalogue_contract PRIVATE rgn_java Threads::Threads)
    foreach(category composition contracts resources ownership publication)
        add_test(NAME "rgn.java-movement-catalogue-${category}" COMMAND rgn_java_movement_catalogue_contract "${category}")
        set_tests_properties("rgn.java-movement-catalogue-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_smoothing_registry_contract src/test/cpp/smoothing_registry_contract.cpp)
    target_compile_features(rgn_java_smoothing_registry_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_smoothing_registry_contract PRIVATE rgn_java Threads::Threads)
    foreach(category composition contracts resources ownership publication)
        add_test(NAME "rgn.java-smoothing-registry-${category}" COMMAND rgn_java_smoothing_registry_contract "${category}")
        set_tests_properties("rgn.java-smoothing-registry-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_repair_layers_contract src/test/cpp/repair_layers_contract.cpp)
    target_compile_features(rgn_java_repair_layers_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_repair_layers_contract PRIVATE rgn_java Threads::Threads)
    foreach(category composition contracts resources ownership publication)
        add_test(NAME "rgn.java-repair-layers-${category}" COMMAND rgn_java_repair_layers_contract "${category}")
        set_tests_properties("rgn.java-repair-layers-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_source_composition_contract src/test/c/source_composition_contract.c src/test/cpp/search_factory_fixture.cpp src/test/cpp/incremental_factory_fixture.cpp)
    target_compile_features(rgn_java_source_composition_contract PRIVATE cxx_std_20)
    target_include_directories(rgn_java_source_composition_contract PRIVATE src/test/cpp)
    target_compile_features(rgn_java_source_composition_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_source_composition_contract PRIVATE RGN::Kernel rgn_java)
    foreach(category journeys ownership resources frames repair domains gravity-table host-table catalogue resident-journeys resident-branches resident-resources)
        add_test(NAME "rgn.java-composition-${category}" COMMAND rgn_java_source_composition_contract "${category}")
        set_tests_properties("rgn.java-composition-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_geometry_contract src/test/cpp/geometry_resource_contract.cpp)
    target_compile_features(rgn_java_geometry_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_geometry_contract PRIVATE rgn_java RGN::Kernel Threads::Threads)
    foreach(category topology volume resources ownership import-data import-contracts import-owners)
        add_test(NAME "rgn.java-geometry-${category}" COMMAND rgn_java_geometry_contract "${category}")
    endforeach()
    add_executable(rgn_java_volume_host_contract src/test/cpp/host_volume_contract.cpp)
    target_compile_features(rgn_java_volume_host_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_volume_host_contract PRIVATE rgn_java RGN::Kernel Threads::Threads)
    foreach(category values contracts resources ownership consumers)
        add_test(NAME "rgn.java-volume-host-${category}" COMMAND rgn_java_volume_host_contract "${category}")
    endforeach()
    add_test(NAME rgn.java-geometry-consumers COMMAND rgn_java_navigation_context_contract geometry)
    add_executable(rgn_java_navigation_context_contract src/test/c/navigation_context_contract.c src/test/cpp/search_factory_fixture.cpp src/test/cpp/incremental_factory_fixture.cpp)
    target_compile_features(rgn_java_navigation_context_contract PRIVATE cxx_std_20)
    target_include_directories(rgn_java_navigation_context_contract PRIVATE src/test/cpp)
    target_compile_features(rgn_java_navigation_context_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_navigation_context_contract PRIVATE RGN::Kernel rgn_java Threads::Threads)
    if(UNIX)
        target_link_libraries(rgn_java_navigation_context_contract PRIVATE m)
    endif()
    add_test(NAME rgn.java-context-repair-layers COMMAND rgn_java_navigation_context_contract repair-layers)
    add_test(NAME rgn.java-composition-repair-layers COMMAND rgn_java_source_composition_contract repair-layers)
    set_tests_properties(rgn.java-context-repair-layers rgn.java-composition-repair-layers PROPERTIES TIMEOUT 30)
    foreach(category journeys contracts resources ownership publication)
        add_test(NAME "rgn.java-context-incremental-${category}"
            COMMAND rgn_java_navigation_context_contract "incremental-${category}")
        set_tests_properties("rgn.java-context-incremental-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category journeys repair)
        add_test(NAME "rgn.java-composition-incremental-${category}"
            COMMAND rgn_java_source_composition_contract "incremental-${category}")
        set_tests_properties("rgn.java-composition-incremental-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category journeys ownership resources epochs keys)
        add_test(NAME "rgn.java-context-registry-${category}"
            COMMAND rgn_java_navigation_context_contract "registry-${category}")
        set_tests_properties("rgn.java-context-registry-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_test(NAME rgn.java-composition-registry COMMAND rgn_java_source_composition_contract registry)
    set_tests_properties(rgn.java-composition-registry PROPERTIES TIMEOUT 30)
    foreach(category values ownership journeys resources epochs)
        add_test(NAME "rgn.java-context-${category}" COMMAND rgn_java_navigation_context_contract "${category}")
        set_tests_properties("rgn.java-context-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category proof ownership journeys resources epochs)
        add_test(NAME "rgn.java-stop-${category}" COMMAND rgn_java_navigation_context_contract "stop-${category}")
        set_tests_properties("rgn.java-stop-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn_java_regional_route_contract src/test/c/regional_route_contract.c)
    target_compile_features(rgn_java_regional_route_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_regional_route_contract PRIVATE rgn_java)
    add_test(NAME rgn.java-regional-route-contract COMMAND rgn_java_regional_route_contract)
    add_executable(rgn_java_steering_program_phase_contract src/test/cpp/steering_program_phase_contract.cpp)
    target_compile_features(rgn_java_steering_program_phase_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_steering_program_phase_contract PRIVATE rgn_java Threads::Threads)
    if(MINGW)
        target_link_options(rgn_java_steering_program_phase_contract PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    foreach(category realization validity ownership resources continuation)
        add_test(NAME "rgn.java-steering-program-phase-${category}"
            COMMAND rgn_java_steering_program_phase_contract "${category}")
        add_test(NAME "rgn.java-steering-data-source-phase-${category}"
            COMMAND rgn_java_steering_program_phase_contract "${category}" source)
        add_test(NAME "rgn.java-steering-registered-phase-${category}"
            COMMAND rgn_java_steering_program_phase_contract "${category}" registry)
    endforeach()
    add_executable(rgn_java_profile_steering_program_contract src/test/cpp/profile_steering_program_contract.cpp)
    target_compile_features(rgn_java_profile_steering_program_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_profile_steering_program_contract PRIVATE rgn_java Threads::Threads)
    if(MINGW)
        target_link_options(rgn_java_profile_steering_program_contract PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    foreach(category layers permissions ownership resources consumers following)
        add_test(NAME "rgn.java-profile-steering-program-${category}"
            COMMAND rgn_java_profile_steering_program_contract "${category}")
    endforeach()
    add_executable(rgn_java_steering_recipe_contract src/test/cpp/steering_recipe_contract.cpp)
    add_executable(rgn_java_steering_registry_contract src/test/cpp/steering_registry_contract.cpp)
    target_compile_features(rgn_java_steering_registry_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_steering_registry_contract PRIVATE rgn_java Threads::Threads)
    if(MINGW)
        target_link_options(rgn_java_steering_registry_contract PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    foreach(category composition contracts resources ownership)
        add_test(NAME "rgn.java-steering-registry-${category}"
            COMMAND rgn_java_steering_registry_contract "${category}")
    endforeach()
    add_executable(rgn_java_steering_program_contract src/test/cpp/steering_program_contract.cpp)
    target_compile_features(rgn_java_steering_program_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_steering_program_contract PRIVATE rgn_java Threads::Threads)
    if(MINGW)
        target_link_options(rgn_java_steering_program_contract PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    foreach(category axes acquisition validity resources ownership)
        add_test(NAME "rgn.java-steering-program-${category}"
            COMMAND rgn_java_steering_program_contract "${category}")
    endforeach()
    target_compile_features(rgn_java_steering_recipe_contract PRIVATE cxx_std_20)
    target_link_libraries(rgn_java_steering_recipe_contract PRIVATE rgn_java Threads::Threads)
    if(MINGW)
        target_link_options(rgn_java_steering_recipe_contract PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    foreach(category axes ownership validity resources composition)
        add_test(NAME "rgn.java-steering-recipe-${category}"
            COMMAND rgn_java_steering_recipe_contract "${category}")
    endforeach()
    add_executable(rgn_java_steering_contract src/test/c/steering_contract.c)
    target_compile_features(rgn_java_steering_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_steering_contract PRIVATE rgn_java)
    add_test(NAME rgn.java-steering-contract COMMAND rgn_java_steering_contract)
    add_executable(rgn_java_steering_phase_contract src/test/c/steering_phase_contract.c)
    target_compile_features(rgn_java_steering_phase_contract PRIVATE c_std_11)
    target_link_libraries(rgn_java_steering_phase_contract PRIVATE rgn_java)
    add_test(NAME rgn.java-steering-phase-contract COMMAND rgn_java_steering_phase_contract)
    if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        # C++ contract fixtures need the configured runtime, including direct
        # CTest/IDE runs. Keep this scoped to tests, with no DLL copies or user
        # PATH changes. Production packaging keeps its existing linkage policy.
        file(REAL_PATH "${CMAKE_CXX_COMPILER}" rgnTestCompiler)
        get_filename_component(rgnTestCompilerBin "${rgnTestCompiler}" DIRECTORY)
        get_property(rgnNativeTests DIRECTORY PROPERTY TESTS)
        set_property(TEST ${rgnNativeTests} APPEND PROPERTY ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:${rgnTestCompilerBin}")
    endif()
endif()
