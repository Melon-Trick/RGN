add_executable(beyond-the-stars.lab
    src/lab_runner.cpp
    src/obstacle_motion.cpp
    src/physics_world.cpp
    src/scenario.cpp
    src/telemetry.cpp
    src/terrain.cpp
    src/main.cpp)

target_compile_features(beyond-the-stars.lab PRIVATE cxx_std_20)
target_include_directories(beyond-the-stars.lab PRIVATE include)
target_include_directories(beyond-the-stars.lab SYSTEM PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../integrations/jolt)
target_link_libraries(beyond-the-stars.lab PRIVATE
    BeyondTheStars::Native
    BeyondTheStars::RerunTelemetry
    Jolt
    nlohmann_json::nlohmann_json)
bts_enable_clang_tidy(beyond-the-stars.lab)

if(MSVC)
    target_compile_options(beyond-the-stars.lab PRIVATE /W4 /permissive-)
else()
    target_compile_options(beyond-the-stars.lab PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

function(bts_add_lab_scenario scenario)
    get_filename_component(scenario_id "${scenario}" NAME_WE)
    string(REPLACE "_" "-" test_id "${scenario_id}")
    add_test(NAME beyond-the-stars.lab-${test_id}
        COMMAND beyond-the-stars.lab
            --scenario "${scenario}"
            --output ${CMAKE_CURRENT_BINARY_DIR}/artifacts/${scenario_id}
            --headless)
    set_tests_properties(beyond-the-stars.lab-${test_id} PROPERTIES
        LABELS "lab;physics;navigation"
        TIMEOUT 60)
endfunction()

file(GLOB lab_scenarios CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/*.json")
foreach(scenario IN LISTS lab_scenarios)
    if(NOT scenario MATCHES "\\.schema\\.json$")
        bts_add_lab_scenario(${scenario})
    endif()
endforeach()
