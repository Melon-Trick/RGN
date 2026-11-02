set(RGN_LAB_TEST_OUTPUT_ROOT "${CMAKE_CURRENT_BINARY_DIR}" CACHE PATH
    "Explicit owner of generated Lab test reports (use Linux /tmp for WSL campaigns)")

add_library(rgn_lab_world STATIC
    src/io/scenario_file.cpp
    src/obstacle_motion.cpp
    src/physics_world.cpp
    src/physics/jolt_context.cpp
    src/physics/jolt_scene_step.cpp
    src/physics/jolt_scene_capture.cpp
    src/physics/observation/jolt.cpp
    src/physics/worker_resources.cpp
    src/physics/jolt_branch.cpp
    src/physics/world_attempt.cpp
    src/scenario.cpp
    src/terrain.cpp
    src/geometry/box.cpp)

target_compile_features(rgn_lab_world PUBLIC cxx_std_20)
target_include_directories(rgn_lab_world PUBLIC include)
target_include_directories(rgn_lab_world SYSTEM PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../integrations/jolt)
target_link_libraries(rgn_lab_world PUBLIC RGN::Native PRIVATE
    Jolt rgn_jolt_runtime nlohmann_json::nlohmann_json)
rgn_enable_clang_tidy(rgn_lab_world)
rgn_enable_owned_warnings(rgn_lab_world)

add_library(rgn_lab_runner STATIC src/lab_runner.cpp src/telemetry.cpp)

target_compile_features(rgn_lab_runner PUBLIC cxx_std_20)
target_include_directories(rgn_lab_runner PUBLIC include)
target_include_directories(rgn_lab_runner SYSTEM PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../integrations/jolt)
target_link_libraries(rgn_lab_runner PUBLIC rgn_lab_world PRIVATE
    RGN::Native Jolt nlohmann_json::nlohmann_json)
rgn_enable_clang_tidy(rgn_lab_runner)
rgn_enable_owned_warnings(rgn_lab_runner)

add_executable(rgn.lab src/main.cpp)
target_link_libraries(rgn.lab PRIVATE rgn_lab_runner)
rgn_enable_clang_tidy(rgn.lab)
rgn_enable_owned_warnings(rgn.lab)

add_executable(rgn.lab-agent-body tests/agent_body_tests.cpp)
target_link_libraries(rgn.lab-agent-body PRIVATE rgn_lab_world)
# Qualify driven receipts through the public Motion contract, like an SDK host.
rgn_enable_clang_tidy(rgn.lab-agent-body)
rgn_enable_owned_warnings(rgn.lab-agent-body)
add_test(NAME rgn.lab-agent-body COMMAND rgn.lab-agent-body)
set_tests_properties(rgn.lab-agent-body PROPERTIES LABELS "lab;physics;body;regression" TIMEOUT 60)

# Private branch-state contract;the SDK-like agent/body target stays Jolt-free.
add_executable(rgn.lab-physics-branch tests/physics_branch_tests.cpp)
target_link_libraries(rgn.lab-physics-branch PRIVATE rgn_lab_world Jolt rgn_jolt_runtime)
target_include_directories(rgn.lab-physics-branch PRIVATE
    ${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal)
target_include_directories(rgn.lab-physics-branch SYSTEM PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../integrations/jolt)
rgn_enable_clang_tidy(rgn.lab-physics-branch)
rgn_enable_owned_warnings(rgn.lab-physics-branch)
add_test(NAME rgn.lab-physics-branch COMMAND rgn.lab-physics-branch)
set_tests_properties(rgn.lab-physics-branch PROPERTIES LABELS "lab;physics;branch;regression" TIMEOUT 120)

# Real shared contacts, distinct from the independent-World service cohort.
add_executable(rgn.lab-shared-scene tests/shared_scene_tests.cpp)
target_link_libraries(rgn.lab-shared-scene PRIVATE rgn_lab_world Jolt rgn_jolt_runtime)
target_include_directories(rgn.lab-shared-scene PRIVATE
    ${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal)
target_include_directories(rgn.lab-shared-scene SYSTEM PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../integrations/jolt)
rgn_enable_clang_tidy(rgn.lab-shared-scene)
rgn_enable_owned_warnings(rgn.lab-shared-scene)
foreach(category RANGE 0 4)
    add_test(NAME rgn.lab-shared-scene-${category} COMMAND rgn.lab-shared-scene ${category})
    set_tests_properties(rgn.lab-shared-scene-${category} PROPERTIES
        LABELS "lab;physics;shared-scene;regression" TIMEOUT 120)
endforeach()

if(RGN_NATIVE_ENABLE_GROUND)
    # Independent source and logical admission categories, same physical journey kernel.
    foreach(category RANGE 0 4)
        add_test(NAME rgn.lab-physical-cohort-${category} COMMAND rgn.lab-physics-branch
            --physical-cohort-completion ${category})
        set_tests_properties(rgn.lab-physical-cohort-${category} PROPERTIES
            LABELS "lab;physics;cohort;regression" TIMEOUT 120)
    endforeach()
    # Original terminal refusals: same CLI, source settings, horizons and budgets.
    # Reuse the executable; each explicit test owns one overwritten trace path.
    add_test(NAME rgn.lab-terminal-linear COMMAND rgn.lab-physics-branch
        --ground-terminal-journey "${RGN_LAB_TEST_OUTPUT_ROOT}/terminal-profile/linear"
        0 2 1 64 8)
    add_test(NAME rgn.lab-terminal-natural COMMAND rgn.lab-physics-branch
        --ground-terminal-journey "${RGN_LAB_TEST_OUTPUT_ROOT}/terminal-profile/natural"
        8 9 1 64 8)
    set_tests_properties(rgn.lab-terminal-linear rgn.lab-terminal-natural PROPERTIES
        LABELS "lab;physics;terminal;regression" TIMEOUT 120)

    add_executable(rgn.lab-ground-body-contracts tests/ground_body_contract_tests.cpp)
    target_link_libraries(rgn.lab-ground-body-contracts PRIVATE rgn_lab_world Jolt rgn_jolt_runtime)
    target_include_directories(rgn.lab-ground-body-contracts PRIVATE
        ${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal)
    target_include_directories(rgn.lab-ground-body-contracts SYSTEM PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../integrations/jolt)
    rgn_enable_clang_tidy(rgn.lab-ground-body-contracts)
    rgn_enable_owned_warnings(rgn.lab-ground-body-contracts)
    set(body_category 0)
    foreach(body_kind IN ITEMS sphere slender wide mass-drag oblique-gravity)
        add_test(NAME rgn.lab-ground-body-${body_kind}
            COMMAND rgn.lab-ground-body-contracts
                "${RGN_LAB_TEST_OUTPUT_ROOT}/ground-body-contracts/${body_kind}" ${body_category})
        set_tests_properties(rgn.lab-ground-body-${body_kind} PROPERTIES
            LABELS "lab;physics;ground;body;regression" TIMEOUT 120)
        math(EXPR body_category "${body_category} + 1")
    endforeach()
endif()

# Test-only fault delivery after the real Jolt update; the Lab and SDK keep their
# ordinary linkage. GNU/Itanium symbol wrapping is unavailable on MSVC/Apple ld.
get_target_property(rgn_lab_jolt_kind Jolt TYPE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC AND NOT APPLE
        AND CMAKE_SIZEOF_VOID_P EQUAL 8 AND rgn_lab_jolt_kind STREQUAL "STATIC_LIBRARY")
    add_library(rgn_lab_update_witness STATIC tests/support/update_witness.cpp)
    set(rgn_lab_update_symbol "_ZN3JPH13PhysicsSystem6UpdateEfiPNS_13TempAllocatorEPNS_9JobSystemE")
    target_compile_definitions(rgn_lab_update_witness PRIVATE
        "RGN_LAB_UPDATE_SYMBOL=\"${rgn_lab_update_symbol}\"")
    target_link_libraries(rgn_lab_update_witness PUBLIC rgn_lab_world PRIVATE Jolt)
    target_include_directories(rgn_lab_update_witness SYSTEM PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/../integrations/jolt)
    target_link_options(rgn_lab_update_witness INTERFACE
        "LINKER:--wrap=${rgn_lab_update_symbol}")
    rgn_enable_clang_tidy(rgn_lab_update_witness)
    rgn_enable_owned_warnings(rgn_lab_update_witness)

    add_executable(rgn.lab-update-observation tests/update_observation_tests.cpp)
    target_link_libraries(rgn.lab-update-observation PRIVATE rgn_lab_update_witness)
    rgn_enable_clang_tidy(rgn.lab-update-observation)
    rgn_enable_owned_warnings(rgn.lab-update-observation)
    add_test(NAME rgn.lab-update-observation COMMAND rgn.lab-update-observation)

    add_executable(rgn.lab-physics-admission tests/physics_admission_tests.cpp)
    target_link_libraries(rgn.lab-physics-admission PRIVATE
        rgn_lab_runner rgn_lab_update_witness nlohmann_json::nlohmann_json Jolt rgn_jolt_runtime)
    rgn_enable_clang_tidy(rgn.lab-physics-admission)
    rgn_enable_owned_warnings(rgn.lab-physics-admission)
    add_test(NAME rgn.lab-physics-admission COMMAND rgn.lab-physics-admission
        "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/procedural_hills.json"
        "${RGN_LAB_TEST_OUTPUT_ROOT}/physics-admission-contracts")
else()
    foreach(test IN ITEMS rgn.lab-update-observation rgn.lab-physics-admission)
        add_custom_target(${test}
            COMMAND ${CMAKE_COMMAND} -E echo "unsupported: 64-bit GNU/Itanium static-Jolt update wrapping")
        add_test(NAME ${test} COMMAND ${CMAKE_COMMAND} -E echo
            "unsupported: 64-bit GNU/Itanium static-Jolt update wrapping")
        set_tests_properties(${test} PROPERTIES SKIP_REGULAR_EXPRESSION "unsupported:")
    endforeach()
endif()
set_tests_properties(rgn.lab-update-observation PROPERTIES LABELS "lab;physics;observation;regression" TIMEOUT 60)
set_tests_properties(rgn.lab-physics-admission PROPERTIES LABELS "lab;physics;admission;regression" TIMEOUT 60)

if(RGN_NATIVE_ENABLE_GROUND)
    add_executable(rgn.lab-ground-physics tests/ground_physics_tests.cpp)
    target_link_libraries(rgn.lab-ground-physics PRIVATE rgn_lab_world)
    rgn_enable_clang_tidy(rgn.lab-ground-physics)
    rgn_enable_owned_warnings(rgn.lab-ground-physics)
    add_test(NAME rgn.lab-ground-physics COMMAND rgn.lab-ground-physics
        "${RGN_LAB_TEST_OUTPUT_ROOT}/ground-physics-contracts")
    set_tests_properties(rgn.lab-ground-physics PROPERTIES LABELS "lab;physics;ground;regression" TIMEOUT 120)
endif()

add_executable(rgn.lab-scenario-file tests/scenario_file_tests.cpp src/io/scenario_file.cpp)
target_compile_features(rgn.lab-scenario-file PRIVATE cxx_std_20)
target_include_directories(rgn.lab-scenario-file PRIVATE include)
rgn_enable_owned_warnings(rgn.lab-scenario-file)
rgn_enable_clang_tidy(rgn.lab-scenario-file)
add_test(NAME rgn.lab-scenario-file COMMAND rgn.lab-scenario-file
    "${CMAKE_CURRENT_BINARY_DIR}/scenario-file-contracts")
set_tests_properties(rgn.lab-scenario-file PROPERTIES LABELS "lab;io;regression" TIMEOUT 30)

function(rgn_add_lab_scenario scenario)
    get_filename_component(scenario_id "${scenario}" NAME_WE)
    string(REPLACE "_" "-" test_id "${scenario_id}")
    add_test(NAME rgn.lab-${test_id}
        COMMAND rgn.lab
            --scenario "${scenario}"
            --output "${RGN_LAB_TEST_OUTPUT_ROOT}/artifacts/${scenario_id}"
            --headless)
    set_tests_properties(rgn.lab-${test_id} PROPERTIES
        LABELS "lab;physics;navigation"
        TIMEOUT 60)
endfunction()

file(GLOB lab_scenarios CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/*.json")
foreach(scenario IN LISTS lab_scenarios)
    if(NOT scenario MATCHES "\\.schema\\.json$")
        rgn_add_lab_scenario(${scenario})
    endif()
endforeach()
