function(beyond_the_stars_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE BeyondTheStars::BeyondTheStars)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

beyond_the_stars_test(beyond-the-stars.math-svo math_svo_tests.cpp)
beyond_the_stars_test(beyond-the-stars.pathfinding pathfinding_tests.cpp)
beyond_the_stars_test(beyond-the-stars.path-following path_following_tests.cpp)
beyond_the_stars_test(beyond-the-stars.tactical-navigation tactical_navigation_tests.cpp)
beyond_the_stars_test(beyond-the-stars.upstream-parity upstream_parity_tests.cpp)

if(BEYONDTHESTARS_ENABLE_AVOIDANCE)
    beyond_the_stars_test(beyond-the-stars.avoidance avoidance_tests.cpp)
endif()

if(BEYONDTHESTARS_ENABLE_GROUND)
    beyond_the_stars_test(beyond-the-stars.ground ground_tests.cpp)
endif()
