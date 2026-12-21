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
elseif(APPLE)
    set(rgnJniPlatform darwin)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(rgnJniPlatform linux)
else()
    message(FATAL_ERROR "RGN JNI supports Windows, Linux and macOS")
endif()

set(rgnJniProcessor "${CMAKE_SYSTEM_PROCESSOR}")
if(MSVC AND CMAKE_CXX_COMPILER_ARCHITECTURE_ID)
    set(rgnJniProcessor "${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}")
elseif(APPLE AND CMAKE_OSX_ARCHITECTURES)
    set(rgnJniProcessor "${CMAKE_OSX_ARCHITECTURES}")
endif()
string(TOLOWER "${rgnJniProcessor}" rgnJniProcessor)
if(CMAKE_SIZEOF_VOID_P EQUAL 8 AND rgnJniProcessor MATCHES "^(amd64|x86_64|x64)$")
    set(rgnJniArchitecture x64)
elseif(CMAKE_SIZEOF_VOID_P EQUAL 8 AND rgnJniProcessor MATCHES "^(aarch64|arm64)$")
    set(rgnJniArchitecture arm64)
else()
    message(FATAL_ERROR "RGN JNI requires a single x64 or ARM64 target: ${rgnJniProcessor}")
endif()
if(DEFINED RGN_JNI_ARCHITECTURE AND NOT RGN_JNI_ARCHITECTURE STREQUAL rgnJniArchitecture)
    message(FATAL_ERROR "JNI package architecture ${RGN_JNI_ARCHITECTURE} disagrees with the C++ target ${rgnJniArchitecture}")
endif()
# Common typed adapters and wire accounting for the JNI library and the C
# contract tests. JVM types and headers belong to the JNI object target.
add_library(rgn_java_support STATIC
    src/main/cpp/support/owner_call.cpp
    src/main/cpp/support/wire_layout.cpp
    src/main/cpp/motion/steering/builtin_registry.cpp
    src/main/cpp/motion/steering/standalone.cpp
    src/main/cpp/navigation/field/physical_source.cpp)
target_link_libraries(rgn_java_support PUBLIC RGN::Kernel)
target_include_directories(rgn_java_support PUBLIC src/main/cpp)
set_target_properties(rgn_java_support PROPERTIES POSITION_INDEPENDENT_CODE ON CXX_VISIBILITY_PRESET hidden)

add_library(rgn_java_jni OBJECT
    "${rgnRawGenerated}/cpp/raw_wrap.cpp"
    src/main/cpp/jni/navigation/search/raw/query.cpp
    src/main/cpp/jni/navigation/search/raw/source.cpp
    src/main/cpp/jni/navigation/field/destination_table.cpp
    src/main/cpp/jni/navigation/field/destination_field.cpp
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
    src/main/cpp/jni/support/call.cpp src/main/cpp/jni/support/global_reference.cpp
    src/main/cpp/jni/support/query_context.cpp
    src/main/cpp/jni/support/library.cpp src/main/cpp/jni/support/query_values.cpp
    src/main/cpp/jni/support/text.cpp
    src/main/cpp/jni/mission/condition.cpp src/main/cpp/jni/mission/condition_source.cpp
    src/main/cpp/jni/mission/decision.cpp src/main/cpp/jni/mission/values.cpp
    src/main/cpp/jni/mission/state_machine.cpp src/main/cpp/jni/mission/instance.cpp
    src/main/cpp/jni/mission/observation.cpp src/main/cpp/jni/mission/payload.cpp
    src/main/cpp/jni/mission/action.cpp src/main/cpp/jni/mission/action_values.cpp
    src/main/cpp/jni/mission/robot_peer.cpp src/main/cpp/jni/mission/journey.cpp
    src/main/cpp/jni/mission/robot_trace.cpp
    src/main/cpp/jni/mission/robot.cpp src/main/cpp/jni/mission/robot_host.cpp
    src/main/cpp/jni/mission/robot_regional.cpp
    src/main/cpp/jni/mission/robot_values.cpp
    src/main/cpp/jni/geometry/values.cpp src/main/cpp/jni/geometry/operations.cpp
    src/main/cpp/jni/geometry/rotation.cpp src/main/cpp/jni/motion/controls.cpp
    src/main/cpp/jni/motion/steering/choice.cpp
    src/main/cpp/jni/motion/avoidance/values.cpp
    src/main/cpp/jni/motion/avoidance/neighbors.cpp
    src/main/cpp/jni/motion/avoidance/external_neighbors.cpp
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
    src/main/cpp/jni/motion/steering/standalone.cpp
    src/main/cpp/jni/motion/steering/field.cpp
    src/main/cpp/jni/motion/steering/fixed_values.cpp
    src/main/cpp/jni/motion/steering/guide.cpp
    src/main/cpp/jni/motion/steering/targets.cpp
    src/main/cpp/jni/motion/steering/target_collections.cpp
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
    src/main/cpp/jni/navigation/context/destination_ranking.cpp
    src/main/cpp/jni/navigation/plan/plan.cpp
    src/main/cpp/jni/navigation/regional/world.cpp
    src/main/cpp/jni/navigation/regional/configuration.cpp
    src/main/cpp/jni/navigation/regional/declared_provider.cpp
    src/main/cpp/jni/navigation/regional/geometry_provider.cpp
    src/main/cpp/jni/navigation/regional/streaming.cpp
    src/main/cpp/jni/navigation/regional/topology.cpp
    src/main/cpp/jni/navigation/regional/route_query.cpp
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
    src/main/cpp/jni/navigation/execution/calibration.cpp
    src/main/cpp/jni/navigation/execution/sampling.cpp
    src/main/cpp/jni/navigation/execution/proposal.cpp
    src/main/cpp/jni/navigation/execution/commands.cpp
    src/main/cpp/jni/navigation/execution/permit_protection.cpp
    src/main/cpp/jni/navigation/execution/group_start.cpp
    src/main/cpp/jni/navigation/execution/group_stop.cpp
    src/main/cpp/jni/navigation/coordination/schedule.cpp
    src/main/cpp/jni/navigation/coordination/schedule_world.cpp
    src/main/cpp/jni/navigation/coordination/replay.cpp
    src/main/cpp/jni/navigation/profile/profile.cpp
    src/main/cpp/jni/navigation/profile/composition.cpp
    src/main/cpp/jni/navigation/profile/values.cpp src/main/cpp/jni/navigation/profile/values_output.cpp
    src/main/cpp/jni/navigation/profile/corridor.cpp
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
find_package(Threads REQUIRED)
target_link_libraries(rgn_java_jni PRIVATE rgn_java_support RGN::Kernel Threads::Threads)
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
set_property(SOURCE src/main/cpp/jni/navigation/regional/topology.cpp
    src/main/cpp/jni/navigation/coordination/schedule.cpp
    src/main/cpp/jni/navigation/regional/route_query.cpp APPEND PROPERTY
    INCLUDE_DIRECTORIES "${rgnRawGenerated}/cpp")

function(rgnConfigureBindingLibrary target)
    target_link_libraries(${target} PRIVATE rgn_java_support RGN::Kernel)
    set_target_properties(${target} PROPERTIES CXX_VISIBILITY_PRESET hidden)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        set(exportMap "${CMAKE_CURRENT_BINARY_DIR}/${target}.exports.map")
        file(GENERATE OUTPUT "${exportMap}" CONTENT "{ global: Java_*; local: *; };\n")
        set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${exportMap}")
        target_link_options(${target} PRIVATE "LINKER:--no-undefined"
            "LINKER:--version-script,${exportMap}")
    elseif(APPLE)
        set(exportList "${CMAKE_CURRENT_BINARY_DIR}/${target}.exports")
        file(GENERATE OUTPUT "${exportList}" CONTENT "_Java_*\n")
        set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${exportList}")
        target_link_options(${target} PRIVATE "LINKER:-exported_symbols_list,${exportList}")
    endif()
    if(WIN32)
        set_target_properties(${target} PROPERTIES PREFIX "")
    endif()
    if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_link_options(${target} PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endfunction()

add_library(rgn_java SHARED $<TARGET_OBJECTS:rgn_java_jni>)
rgnConfigureBindingLibrary(rgn_java)

if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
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

include(CTest)
if(BUILD_TESTING)
    include(../cmake/NativeExports.cmake)
    rgn_find_export_inspector(rgnJniExportTool)
    if(WIN32)
        set(rgnJniExportFormat pe)
    elseif(APPLE)
        set(rgnJniExportFormat macho)
    else()
        set(rgnJniExportFormat elf)
    endif()
    add_test(NAME rgn.java-jni-exports
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/bindings/check_jni_exports.py"
            "${rgnJniExportFormat}" "${rgnJniExportTool}" "$<TARGET_FILE:rgn_java>" "${RGN_JNI_HEADERS}")

    foreach(domain IN ITEMS ground volume mixed)
        add_executable(rgn_java_${domain}_parity src/test/cpp/${domain}_parity.cpp)
        target_link_libraries(rgn_java_${domain}_parity PRIVATE RGN::Kernel)
        if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_link_options(rgn_java_${domain}_parity PRIVATE -static -static-libgcc -static-libstdc++)
        endif()
        add_test(NAME rgn.java-${domain}-parity-native COMMAND rgn_java_${domain}_parity
            "${CMAKE_CURRENT_SOURCE_DIR}/src/test/fixtures/${domain}_parity.tsv")
    endforeach()
    add_library(rgn_java_jni_mismatch SHARED src/test/c/jni_mismatch.c)
    add_library(rgn_java_jni_missing_revision SHARED src/test/c/jni_missing_revision.c)
    foreach(fixture IN ITEMS rgn_java_jni_mismatch rgn_java_jni_missing_revision)
        target_include_directories(${fixture} PRIVATE
            "${RGN_JAVA_HOME}/include" "${RGN_JAVA_HOME}/include/${rgnJniPlatform}" "${RGN_JNI_HEADERS}")
        if(WIN32)
            set_target_properties(${fixture} PROPERTIES PREFIX "")
        endif()
    endforeach()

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
