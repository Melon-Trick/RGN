add_executable(rgn.lab
    src/lab_runner.cpp
    src/io/scenario_file.cpp
    src/obstacle_motion.cpp
    src/physics_world.cpp
    src/scenario.cpp
    src/telemetry.cpp
    src/terrain.cpp
    src/geometry/box.cpp
    src/main.cpp)

target_compile_features(rgn.lab PRIVATE cxx_std_20)
target_include_directories(rgn.lab PRIVATE include)
target_include_directories(rgn.lab SYSTEM PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../integrations/jolt)
target_link_libraries(rgn.lab PRIVATE
    RGN::Native
    Jolt
    nlohmann_json::nlohmann_json)
rgn_enable_clang_tidy(rgn.lab)
rgn_enable_owned_warnings(rgn.lab)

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
            --output ${CMAKE_CURRENT_BINARY_DIR}/artifacts/${scenario_id}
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
