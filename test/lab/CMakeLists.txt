add_executable(beyond-the-stars.lab
    src/LabRunner.cpp
    src/ObstacleMotion.cpp
    src/PhysicsWorld.cpp
    src/Scenario.cpp
    src/Telemetry.cpp
    src/Terrain.cpp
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

if(MSVC)
    target_compile_options(beyond-the-stars.lab PRIVATE /W4 /permissive-)
else()
    target_compile_options(beyond-the-stars.lab PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

function(bts_add_lab_scenario name scenario)
    add_test(NAME beyond-the-stars.lab-${name}
        COMMAND beyond-the-stars.lab
            --scenario ${CMAKE_CURRENT_SOURCE_DIR}/scenarios/${scenario}
            --output ${CMAKE_CURRENT_BINARY_DIR}/artifacts/${name}
            --headless)
    set_tests_properties(beyond-the-stars.lab-${name} PROPERTIES
        LABELS "lab;physics;navigation"
        TIMEOUT 60)
endfunction()

bts_add_lab_scenario(smoke procedural_hills.json)
bts_add_lab_scenario(dynamic-repair dynamic_interception.json)
bts_add_lab_scenario(large-agent large_agent.json)
