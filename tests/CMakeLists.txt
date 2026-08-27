function(nav3d_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE Nav3D::Nav3D)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

nav3d_test(nav3d.math-svo math_svo_tests.cpp)
nav3d_test(nav3d.pathfinding pathfinding_tests.cpp)
nav3d_test(nav3d.tactical-navigation tactical_navigation_tests.cpp)

if(NAV3D_ENABLE_AVOIDANCE)
    nav3d_test(nav3d.avoidance avoidance_tests.cpp)
endif()

if(NAV3D_ENABLE_GROUND)
    nav3d_test(nav3d.ground ground_tests.cpp)
endif()
