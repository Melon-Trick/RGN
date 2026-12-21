cmake_minimum_required(VERSION 3.23)
project(RGNKernel VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# Private, locally retained generation only: no Detour search or remote fetch.
set(recastSources
    src/world/ground/recast/Recast.cpp src/world/ground/recast/RecastArea.cpp src/world/ground/recast/RecastContour.cpp
    src/world/ground/recast/RecastFilter.cpp src/world/ground/recast/RecastMesh.cpp
    src/world/ground/recast/RecastRasterization.cpp src/world/ground/recast/RecastRegion.cpp)
add_library(rgn_ground_backend OBJECT ${recastSources})
target_compile_features(rgn_ground_backend PRIVATE cxx_std_20)
target_include_directories(rgn_ground_backend PRIVATE src/world/ground/recast src/world/ground include)
set_target_properties(rgn_ground_backend PROPERTIES POSITION_INDEPENDENT_CODE ON)

# One native owner for the shared world geometry. Domain builders and consumers
# link this target; they do not compile their own copies of kernel sources.
set(kernelSources src/world/geometry.cpp src/world/rigid_rotation.cpp src/world/planar_controls.cpp
    src/motion/controls/planar_drive.cpp
    src/planning/search/detail/best_first.cpp src/planning/search/registry.cpp
    src/planning/search/algorithms/a_star.cpp src/planning/search/algorithms/dijkstra.cpp
    src/planning/search/algorithms/theta_star.cpp src/planning/search/algorithms/lazy_theta_star.cpp
    src/planning/search/changes.cpp src/planning/search/coordination_schedule.cpp
    src/planning/search/destination_field.cpp src/planning/search/destination_ranking.cpp
    src/planning/incremental/registry.cpp src/planning/incremental/algorithms/lpa_star.cpp
    src/planning/incremental/algorithms/d_star_lite.cpp src/planning/incremental/algorithms/d_star.cpp
    src/world/ground/recast_context.cpp src/world/ground/frame.cpp src/world/ground/settings.cpp src/world/ground/import.cpp
    src/world/ground/recast_builder.cpp src/planning/search/ground_space.cpp)
list(APPEND kernelSources src/movement/cubic_motion.cpp src/movement/declaration.cpp src/movement/sampled_movement.cpp src/movement/sequence.cpp src/movement/engagement.cpp
    src/movement/catalogue.cpp src/movement/preparation.cpp src/movement/sampling.cpp
    src/movement/algorithms/anchor_boundary.cpp src/movement/algorithms/endpoint_trajectory.cpp)
list(APPEND kernelSources src/planning/movement/space.cpp src/planning/movement/ground_source.cpp src/planning/movement/volume_source.cpp src/planning/movement/volume_shortcut.cpp src/planning/movement/joined_source.cpp src/planning/movement/graph.cpp)
list(APPEND kernelSources src/planning/movement/route_preferences.cpp
    src/planning/movement/algorithms/fastest_route_cost.cpp
    src/planning/movement/algorithms/clearance_route_cost.cpp
    src/planning/movement/algorithms/balanced_route_cost.cpp)
list(APPEND kernelSources src/planning/movement/regional_window.cpp src/planning/movement/regional_route.cpp
    src/planning/movement/regional_geometry.cpp src/planning/movement/regional_geometry_cache.cpp
    src/planning/movement/regional_geometry_provider.cpp
    src/planning/movement/regional_geometry_streaming.cpp
    src/planning/movement/regional_route_search.cpp)
list(APPEND kernelSources src/planning/movement/declared_source.cpp)
list(APPEND kernelSources src/navigation/execution.cpp src/navigation/profile.cpp src/navigation/profile_composition.cpp src/navigation/configuration.cpp src/navigation/configuration_capture.cpp src/navigation/movement_selection.cpp src/navigation/movement_configuration.cpp src/navigation/navigation.cpp src/navigation/context.cpp src/navigation/source_preparation.cpp src/navigation/session.cpp src/navigation/regional_route.cpp src/navigation/coordination_replay.cpp src/navigation/coordination_permit.cpp)
list(APPEND kernelSources src/navigation/destination_selection.cpp)
list(APPEND kernelSources src/navigation/algorithms/coordinated_start.cpp)
list(APPEND kernelSources src/navigation/stop_origin.cpp src/navigation/algorithms/waypoint_cursor.cpp src/navigation/algorithms/phase_retarget.cpp)
list(APPEND kernelSources src/navigation/steering_execution.cpp src/navigation/oriented_following.cpp
    src/navigation/detail/phase_avoidance.cpp)
list(APPEND kernelSources src/motion/steering/registry.cpp src/motion/steering/selection.cpp
    src/motion/steering/guard_builder.cpp src/motion/steering/recipe.cpp src/motion/steering/program.cpp
    src/motion/steering/detail/guard_validation.cpp src/motion/steering/target_frame.cpp
    src/motion/steering/algorithms/stop.cpp src/motion/steering/algorithms/seek.cpp src/motion/steering/algorithms/arrive.cpp
    src/motion/steering/algorithms/flee.cpp src/motion/steering/algorithms/match_velocity.cpp
    src/motion/steering/algorithms/pursue.cpp src/motion/steering/algorithms/evade.cpp
    src/motion/steering/algorithms/intercept.cpp src/motion/steering/algorithms/lead_target.cpp
    src/motion/steering/algorithms/rendezvous.cpp
    src/motion/steering/algorithms/spring.cpp
    src/motion/steering/algorithms/elastic_follow.cpp
    src/motion/steering/algorithms/maintain_range.cpp src/motion/steering/algorithms/maintain_band.cpp
    src/motion/steering/algorithms/orbit.cpp src/motion/steering/algorithms/elliptic_orbit.cpp
    src/motion/steering/algorithms/strafe.cpp src/motion/steering/algorithms/face_target.cpp
    src/motion/steering/algorithms/face_velocity.cpp src/motion/steering/algorithms/look_ahead.cpp
    src/motion/steering/algorithms/match_attitude.cpp
    src/motion/steering/algorithms/align_orientation.cpp
    src/motion/steering/algorithms/match_angular_velocity.cpp
    src/motion/steering/algorithms/maintain_plane.cpp
    src/motion/steering/algorithms/move_direction.cpp src/motion/steering/algorithms/move_velocity.cpp
    src/motion/steering/algorithms/accelerate.cpp src/motion/steering/algorithms/match_acceleration.cpp
    src/motion/steering/algorithms/brake.cpp
    src/motion/steering/algorithms/coast.cpp
    src/motion/steering/algorithms/select_region_target.cpp
    src/motion/steering/algorithms/select_trail_target.cpp
    src/motion/steering/algorithms/wander.cpp
    src/motion/steering/algorithms/select_random_point.cpp
    src/motion/steering/algorithms/separate.cpp src/motion/steering/algorithms/cohere.cpp
    src/motion/steering/algorithms/align.cpp src/motion/steering/algorithms/flock.cpp
    src/motion/steering/algorithms/formation_center.cpp src/motion/steering/algorithms/formation_slot.cpp
    src/motion/steering/algorithms/select_formation_slot.cpp
    src/motion/steering/algorithms/slot_follow.cpp
    src/motion/steering/algorithms/queue.cpp
    src/motion/steering/algorithms/yield.cpp
    src/motion/steering/algorithms/keep_side.cpp src/motion/steering/algorithms/passing_side.cpp
    src/motion/steering/algorithms/lane_follow.cpp src/motion/steering/algorithms/lane_center.cpp
    src/motion/steering/algorithms/corridor_follow.cpp
    src/motion/steering/algorithms/adaptive_following.cpp
    src/motion/steering/algorithms/overtake.cpp src/motion/steering/algorithms/merge.cpp
    src/motion/steering/algorithms/flow_field.cpp src/motion/steering/algorithms/vector_field.cpp
    src/motion/steering/algorithms/surface_flow.cpp
    src/motion/steering/algorithms/follow_surface.cpp src/motion/steering/algorithms/terrain_follow.cpp
    src/motion/steering/algorithms/climb_direction.cpp
    src/motion/steering/detail/facing_geometry.cpp src/motion/steering/detail/attitude_geometry.cpp)
list(APPEND kernelSources src/navigation/path_following.cpp)
list(APPEND kernelSources src/navigation/partial_route.cpp)
list(APPEND kernelSources src/navigation/algorithms/guide_recovery.cpp)
list(APPEND kernelSources src/motion/avoidance/neighborhood.cpp
    src/motion/avoidance/algorithms/bvh_neighbors.cpp
    src/motion/avoidance/algorithms/orca.cpp
    src/motion/avoidance/algorithms/trajectory_clearance.cpp
    src/motion/avoidance/orca_population.cpp
    src/motion/avoidance/detail/velocity_projection.cpp)
list(APPEND kernelSources src/motion/smoothing/registry.cpp
    src/motion/smoothing/algorithms/greedy_shortcut.cpp
    src/motion/smoothing/algorithms/catmull_rom.cpp
    src/motion/smoothing/algorithms/gradient_descent.cpp
    src/motion/smoothing/algorithms/natural_cubic.cpp
    src/motion/smoothing/algorithms/cubic_b_spline.cpp
    src/motion/smoothing/algorithms/adaptive.cpp
    src/motion/smoothing/algorithms/ground_funnel.cpp
    src/motion/smoothing/detail/ground_corridor.cpp)
list(APPEND kernelSources src/world/volume/sparse_volume.cpp)
list(APPEND kernelSources src/planning/search/volume_space.cpp)
list(APPEND kernelSources src/mission/condition.cpp src/mission/decision.cpp
    src/navigation/calibration.cpp
    src/mission/robot.cpp src/mission/robot_builder.cpp src/mission/robot_navigation.cpp
    src/mission/robot_journey.cpp src/mission/robot_trace.cpp
    src/mission/robot_regional.cpp src/mission/robot_regional_recovery.cpp
    src/mission/action_plan.cpp src/mission/action_run.cpp src/mission/mission_actions.cpp
    src/mission/detail/action_binding.cpp src/mission/algorithms/action_ready.cpp
    src/mission/state_machine.cpp src/mission/mission_instance.cpp src/mission/submachine_run.cpp
    src/mission/detail/mission_step.cpp src/mission/detail/submachine_storage.cpp
    src/mission/algorithms/condition_evaluation.cpp src/mission/algorithms/transition_selection.cpp
    src/mission/algorithms/state_hierarchy.cpp src/mission/algorithms/timer_schedule.cpp)
add_library(rgn_kernel STATIC ${kernelSources} $<TARGET_OBJECTS:rgn_ground_backend>)
target_include_directories(rgn_kernel PRIVATE src/world/ground/recast)
add_library(RGN::Kernel ALIAS rgn_kernel)
set_target_properties(rgn_kernel PROPERTIES EXPORT_NAME Kernel)
target_compile_features(rgn_kernel PUBLIC cxx_std_20)
set_target_properties(rgn_kernel PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(rgn_kernel PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")

configure_file(include/rgn/version.h.in include/rgn/version.h @ONLY)
configure_package_config_file(cmake/RGNKernelConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/RGNKernelConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/RGNKernel")
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/RGNKernelConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}" COMPATIBILITY ExactVersion)

install(TARGETS rgn_kernel EXPORT RGNKernelTargets)
install(EXPORT RGNKernelTargets NAMESPACE RGN:: DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/RGNKernel")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/include/rgn/version.h" DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/rgn")
# The public include tree is the SDK inventory, including transitive headers.
install(DIRECTORY include/rgn DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    FILES_MATCHING PATTERN "*.h")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/RGNKernelConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/RGNKernelConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/RGNKernel")
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/../LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/rgn")
install(FILES src/world/ground/recast/License.txt src/world/ground/recast/manifest.json
    DESTINATION "${CMAKE_INSTALL_DATADIR}/rgn/recast")
export(EXPORT RGNKernelTargets NAMESPACE RGN::
    FILE "${CMAKE_CURRENT_BINARY_DIR}/RGNKernelTargets.cmake")

if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
endif()
if(BUILD_TESTING)
    set(rgnStudioFixtures "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/studio/src")
    add_executable(rgn.planar-controls-contracts tests/planar_controls_tests.cpp)
    target_link_libraries(rgn.planar-controls-contracts PRIVATE RGN::Kernel)
    foreach(category boundary turn handoff freshness protected tracking feedback limits safety anticipation)
        add_test(NAME "rgn.planar-controls-${category}" COMMAND rgn.planar-controls-contracts "${category}")
    endforeach()
    add_executable(rgn.mission-action-contracts tests/mission_action_tests.cpp)
    target_link_libraries(rgn.mission-action-contracts PRIVATE RGN::Kernel)
    foreach(category schemas cancellation sequence parallel quotas)
        add_test(NAME "rgn.mission-action-${category}" COMMAND rgn.mission-action-contracts "${category}")
        set_tests_properties("rgn.mission-action-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.mission-condition-contracts tests/mission_condition_tests.cpp)
    target_link_libraries(rgn.mission-condition-contracts PRIVATE RGN::Kernel)
    foreach(category truth order branches validity resources)
        add_test(NAME "rgn.mission-condition-${category}"
            COMMAND rgn.mission-condition-contracts "${category}")
        set_tests_properties("rgn.mission-condition-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.mission-state-machine-contracts tests/mission_state_machine_tests.cpp)
    target_link_libraries(rgn.mission-state-machine-contracts PRIVATE RGN::Kernel)
    foreach(category definition priority instances values resources)
        add_test(NAME "rgn.mission-state-machine-${category}"
            COMMAND rgn.mission-state-machine-contracts "${category}")
        set_tests_properties("rgn.mission-state-machine-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.mission-hierarchy-contracts tests/mission_hierarchy_tests.cpp)
    target_link_libraries(rgn.mission-hierarchy-contracts PRIVATE RGN::Kernel)
    foreach(category structure history timers submachines resources)
        add_test(NAME "rgn.mission-hierarchy-${category}"
            COMMAND rgn.mission-hierarchy-contracts "${category}")
        set_tests_properties("rgn.mission-hierarchy-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.quota-contracts tests/quota_tests.cpp)
    target_link_libraries(rgn.quota-contracts PRIVATE RGN::Kernel)
    foreach(category limits arenas upstream)
        add_test(NAME "rgn.quota-${category}" COMMAND rgn.quota-contracts "${category}")
        set_tests_properties("rgn.quota-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.orca-contracts tests/orca_tests.cpp)
    target_link_libraries(rgn.orca-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.orca-contracts PRIVATE src)
    foreach(category geometry reciprocity projection validity resources)
        add_test(NAME "rgn.orca-${category}" COMMAND rgn.orca-contracts "${category}")
        set_tests_properties("rgn.orca-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category coverage external reciprocal validity resources)
        add_test(NAME "rgn.orca-population-${category}" COMMAND rgn.orca-contracts "population-${category}")
        set_tests_properties("rgn.orca-population-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.velocity-projection-contracts tests/velocity_projection_tests.cpp)
    target_link_libraries(rgn.velocity-projection-contracts PRIVATE RGN::Kernel Threads::Threads)
    target_include_directories(rgn.velocity-projection-contracts PRIVATE src)
    foreach(category geometry dimensions optimality validity resources planar-geometry planar-refusals
            reachable-geometry reachable-refusals)
        add_test(NAME "rgn.velocity-projection-${category}" COMMAND rgn.velocity-projection-contracts "${category}")
        set_tests_properties("rgn.velocity-projection-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.neighbor-contracts tests/neighbor_tests.cpp)
    target_link_libraries(rgn.neighbor-contracts PRIVATE RGN::Kernel Threads::Threads)
    target_include_directories(rgn.neighbor-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category data geometry ownership composition resources)
        add_test(NAME "rgn.neighbor-${category}" COMMAND rgn.neighbor-contracts "${category}")
        set_tests_properties("rgn.neighbor-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.navigation-following-contracts tests/navigation_following_tests.cpp)
    target_link_libraries(rgn.navigation-following-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.navigation-following-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category configuration composition transactions authority resources recovery)
        add_test(NAME "rgn.navigation-following-${category}" COMMAND rgn.navigation-following-contracts "${category}")
        set_tests_properties("rgn.navigation-following-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category configuration junctions refusals resources authority)
        add_test(NAME "rgn.navigation-recovery-policy-${category}" COMMAND rgn.navigation-following-contracts "recovery-policy-${category}")
        set_tests_properties("rgn.navigation-recovery-policy-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category journeys capabilities receipts resources epochs)
        add_test(NAME "rgn.navigation-retarget-${category}" COMMAND rgn.navigation-following-contracts "retarget-${category}")
        set_tests_properties("rgn.navigation-retarget-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category configuration journeys epochs geometry resources)
        add_test(NAME "rgn.navigation-avoidance-${category}" COMMAND rgn.navigation-following-contracts "avoidance-${category}")
        set_tests_properties("rgn.navigation-avoidance-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category crossing geometry receipts epochs resources permit permit-receipt protected-stop
                     revoke-offer revoke-active revoke-receipts revoke-epochs revoke-resources)
        add_test(NAME "rgn.coordination-${category}" COMMAND rgn.navigation-following-contracts "coordination-${category}")
        set_tests_properties("rgn.coordination-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category geometry execution binding resources
                     window-execution window-late window-conflict window-binding window-resources)
        add_test(NAME "rgn.contingency-${category}" COMMAND rgn.navigation-following-contracts "contingency-${category}")
        set_tests_properties("rgn.contingency-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category pass denied handoff resources)
        add_test(NAME "rgn.corridor-${category}" COMMAND rgn.navigation-following-contracts "corridor-${category}")
        set_tests_properties("rgn.corridor-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category corridor refusals bounds epochs simultaneous subgroups subgroup-limits automatic-subgroups prefix replay-stale replay-receipts replay-boundary replay-authority)
        add_test(NAME "rgn.coordination-schedule-${category}" COMMAND rgn.navigation-following-contracts "schedule-${category}")
        set_tests_properties("rgn.coordination-schedule-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.coordination-group-contracts tests/coordination_group_tests.cpp)
    target_link_libraries(rgn.coordination-group-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.coordination-group-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category endpoint-composition endpoint-contracts endpoint-ownership endpoint-resources endpoint-consumers
                     native-start-composition native-start-contracts native-start-ownership native-start-resources native-start-consumers
                     rotation conflicts epochs receipts resources abandon deferred-stop all-stop stop-epochs stop-resources
                     early-brake brake-refusals brake-separation brake-epochs brake-resources
                     mixed-braking mixed-conflict mixed-coverage mixed-receipts mixed-resources
                     brake-clock brake-clock-range)
        add_test(NAME "rgn.coordination-group-${category}" COMMAND rgn.coordination-group-contracts "${category}")
        set_tests_properties("rgn.coordination-group-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.coordination-permits-contracts tests/coordination_permit_tests.cpp)
    target_link_libraries(rgn.coordination-permits-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.coordination-permits-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category shared-window incompatible-windows receipts clocks-quota)
        add_test(NAME "rgn.coordination-permits-${category}" COMMAND rgn.coordination-permits-contracts "${category}")
        set_tests_properties("rgn.coordination-permits-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.path-following-contracts tests/path_following_tests.cpp)
    target_link_libraries(rgn.path-following-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.path-following-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category selection physics authority resources integration adaptive-targets adaptive-corner adaptive-resources
            recovery recovery-window recovery-refusals
            program-journey program-refusals program-observations-journey program-observations-refusals
            program-observations-publication)
        add_test(NAME "rgn.path-following-${category}" COMMAND rgn.path-following-contracts "${category}")
        set_tests_properties("rgn.path-following-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.phase-policy-contracts tests/phase_policy_tests.cpp)
    target_link_libraries(rgn.phase-policy-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.phase-policy-contracts PRIVATE src "${rgnStudioFixtures}")
    foreach(category composition barriers authority resources integration)
        add_test(NAME "rgn.phase-policy-${category}" COMMAND rgn.phase-policy-contracts "${category}")
        set_tests_properties("rgn.phase-policy-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category sweep candidate external epochs resources)
        add_test(NAME "rgn.avoidance-admission-${category}" COMMAND rgn.phase-policy-contracts "avoidance-${category}")
        set_tests_properties("rgn.avoidance-admission-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category motion epochs resources)
        add_test(NAME "rgn.avoidance-trace-${category}" COMMAND rgn.phase-policy-contracts "avoidance-trace-${category}")
        set_tests_properties("rgn.avoidance-trace-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.navigation-smoothing-contracts tests/navigation_smoothing_tests.cpp)
    target_link_libraries(rgn.navigation-smoothing-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.navigation-smoothing-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category composition transactions authority resources integration chain-owners)
        add_test(NAME "rgn.navigation-smoothing-${category}" COMMAND rgn.navigation-smoothing-contracts "${category}")
        set_tests_properties("rgn.navigation-smoothing-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.smoothing-contracts tests/smoothing_tests.cpp)
    target_link_libraries(rgn.smoothing-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.smoothing-contracts PRIVATE "${rgnStudioFixtures}")
    add_test(NAME rgn.navigation-smoothing-native-integration COMMAND rgn.smoothing-contracts owners)
    set_tests_properties(rgn.navigation-smoothing-native-integration PROPERTIES TIMEOUT 30)
    foreach(category composition validity resources configuration integration
            chain chain-failures chain-resources chain-configuration
            catmull-geometry catmull-degenerate catmull-refusals catmull-physical catmull-chain
            gradient-energy gradient-limits gradient-refusals gradient-physical gradient-chain
            natural-geometry natural-numeric natural-physics natural-resources natural-composition
            adaptive-geometry adaptive-cost adaptive-choices adaptive-protection adaptive-resources
            funnel-geometry funnel-coverage funnel-physics funnel-composition funnel-resources)
        add_test(NAME "rgn.smoothing-${category}" COMMAND rgn.smoothing-contracts "${category}")
        set_tests_properties("rgn.smoothing-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.steering-contracts tests/steering_tests.cpp)
    add_executable(rgn.steering-target-contracts tests/steering_target_tests.cpp)
    add_executable(rgn.steering-range-contracts tests/steering_range_tests.cpp)
    target_link_libraries(rgn.steering-range-contracts PRIVATE RGN::Kernel)
    foreach(category geometry dynamics configuration validity resources)
        add_test(NAME "rgn.steering-range-${category}" COMMAND rgn.steering-range-contracts "${category}")
        set_tests_properties("rgn.steering-range-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.steering-recipe-contracts tests/steering_recipe_tests.cpp)
    target_link_libraries(rgn.steering-recipe-contracts PRIVATE RGN::Kernel)
    foreach(category axes ownership validity resources composition)
        add_test(NAME "rgn.steering-recipe-${category}"
            COMMAND rgn.steering-recipe-contracts "${category}")
        set_tests_properties("rgn.steering-recipe-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.steering-guard-builder-contracts tests/steering_guard_tests.cpp)
    add_executable(rgn.steering-program-contracts tests/steering_program_tests.cpp)
    target_link_libraries(rgn.steering-program-contracts PRIVATE RGN::Kernel)
    foreach(category composition conditions ownership resources query-order query-validity query-ownership query-resources
            distance distance-refusals distance-resources)
        add_test(NAME "rgn.steering-program-${category}"
            COMMAND rgn.steering-program-contracts "${category}")
        set_tests_properties("rgn.steering-program-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.steering-guard-builder-contracts PRIVATE RGN::Kernel)
    foreach(category logic validity ownership resources composition)
        add_test(NAME "rgn.steering-guard-builder-${category}"
            COMMAND rgn.steering-guard-builder-contracts "${category}")
        set_tests_properties("rgn.steering-guard-builder-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.steering-axes-contracts tests/steering_composition_tests.cpp)
    target_link_libraries(rgn.steering-axes-contracts PRIVATE RGN::Kernel)
    foreach(category axes composition configuration validity resources conditional-order conditional-validity
            conditional-refusal guard-order guard-validity guard-resources velocity-heading velocity-validity
            look-ahead-heading look-ahead-validity relative-pose relative-pose-validity linear-base
            attitude-targets angular-rate-target
            facing-recipes facing-recipe-validity
            orbit-geometry orbit-validity spiral-schedule spiral-validity
            ellipse-geometry ellipse-validity
            moving-orbit-geometry moving-orbit-validity
            interception-geometry interception-validity
            lead-geometry lead-validity
            rendezvous-geometry rendezvous-validity spring-dynamics spring-validity
            plane-distance plane-composition plane-validity drive-input drive-composition drive-validity
            acceleration-input acceleration-composition acceleration-validity
            brake-input brake-composition brake-validity coast-composition speed-limit-composition
            normal-velocity-composition normal-velocity-validity)
        add_test(NAME "rgn.steering-axes-${category}" COMMAND rgn.steering-axes-contracts "${category}")
        set_tests_properties("rgn.steering-axes-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.steering-execution-contracts tests/steering_execution_tests.cpp)
    target_link_libraries(rgn.steering-execution-contracts PRIVATE RGN::Kernel)
    foreach(category standalone-ground standalone-volume standalone-contracts standalone-resources standalone-continuation
            ground volume sweep authority resources configured-recipe owned-program
            distance-ground distance-volume distance-stale
            conditional-ground conditional-volume conditional-obstacle conditional-stop guarded-phase
            guided-ground guided-volume guided-sweep guided-junctions guided-observation
            relative-pose-ground relative-pose-volume relative-pose-refusals
            attitude-align attitude-match attitude-refusals
            facing-radial-motion facing-independent-motion facing-motion-refusals
            orbit-ground orbit-volume orbit-refusals spiral-ground spiral-volume spiral-refusals
            ellipse-ground ellipse-volume ellipse-refusals
            moving-orbit-ground moving-orbit-volume moving-orbit-refusals
            interception-ground interception-volume interception-refusals
            lead-ground lead-volume lead-refusals
            rendezvous-ground rendezvous-volume rendezvous-refusals
            spring-ground spring-volume spring-refusals
            follow-offset-ground follow-offset-volume follow-offset-refusals
            trail-ground trail-volume trail-refusals
            direct-avoidance-ground direct-avoidance-volume direct-avoidance-refusals
            direct-avoidance-permit direct-avoidance-configuration planar-avoidance planar-endpoint
            reachable-ground reachable-volume reachable-endpoint continuation-ground
            continuation-volume continuation-refusals continuation-receipts continuation-permits
            plane-realization plane-capability drive-realization drive-constraint
            acceleration-realization acceleration-constraint brake-realization brake-constraint
            coast-realization coast-contracts coast-coverage speed-limit-realization
            speed-limit-passive speed-limit-avoidance speed-limit-refusals
            vertical-rate-realization vertical-datum-realization vertical-refusals
            region-realization region-refusals)
        add_test(NAME "rgn.steering-execution-${category}" COMMAND rgn.steering-execution-contracts "${category}")
        set_tests_properties("rgn.steering-execution-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.steering-realization-contracts tests/steering_realization_tests.cpp)
    target_link_libraries(rgn.steering-realization-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.steering-realization-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category realization composition refusals authority resources offset-ground offset-volume)
        add_test(NAME "rgn.steering-realization-${category}" COMMAND rgn.steering-realization-contracts "${category}")
        set_tests_properties("rgn.steering-realization-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.oriented-following-contracts tests/oriented_following_tests.cpp)
    target_link_libraries(rgn.oriented-following-contracts PRIVATE RGN::Kernel)
    foreach(category ground volume collision fences observations
            owner-plan owner-session owner-world-pose owner-profile owner-capability owner-epochs
            context-journeys context-capabilities context-epochs
            velocity-plan velocity-session velocity-stop look-ahead-plan look-ahead-session look-ahead-epochs
            independent-plan independent-session independent-observations independent-collision independent-limits
            adaptive-facing-plan adaptive-facing-session adaptive-facing-refusals
            adaptive-avoidance-plan adaptive-avoidance-session adaptive-avoidance-refusals
            adaptive-avoidance-permits adaptive-avoidance-planar conditional-avoidance
            adaptive-guide-facing adaptive-guide-avoidance
            program-facing program-facing-refusals program-facing-avoidance)
        add_test(NAME "rgn.oriented-following-${category}" COMMAND rgn.oriented-following-contracts "${category}")
        set_tests_properties("rgn.oriented-following-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.steering-target-contracts PRIVATE RGN::Kernel)
    foreach(category configuration geometry composition validity resources offset-frame offset-validity
            region-selection region-contracts wander-sampling random-point-sampling
            trail-geometry trail-contracts
            flock-preferences flock-limits formation-center formation-slots formation-revisions
            queue-order queue-braking yield-decisions yield-clearance side-preferences side-validity
            lane-guidance section-contracts overtaking-stages merge-openings field-samples
            surface-guidance climbing-support)
        add_test(NAME "rgn.steering-target-${category}" COMMAND rgn.steering-target-contracts "${category}")
        set_tests_properties("rgn.steering-target-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.steering-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.steering-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category composition validity resources configuration integration)
        add_test(NAME "rgn.steering-${category}" COMMAND rgn.steering-contracts "${category}")
        set_tests_properties("rgn.steering-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.kernel-build-contract tests/package/main.cpp)
    target_link_libraries(rgn.kernel-build-contract PRIVATE RGN::Kernel)
    add_test(NAME rgn.kernel-build-contract COMMAND rgn.kernel-build-contract)
    add_executable(rgn.volume-contracts tests/volume_tests.cpp)
    target_link_libraries(rgn.volume-contracts PRIVATE RGN::Kernel)
    foreach(category construction queries precision validity resources)
        add_test(NAME "rgn.volume-${category}" COMMAND rgn.volume-contracts "${category}")
        set_tests_properties("rgn.volume-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.volume-search-contracts tests/volume_search_tests.cpp)
    target_link_libraries(rgn.volume-search-contracts PRIVATE RGN::Kernel)
    foreach(category routes anchors availability validity resources port-index)
        add_test(NAME "rgn.volume-search-${category}" COMMAND rgn.volume-search-contracts "${category}")
        set_tests_properties("rgn.volume-search-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.geometry-contracts tests/geometry_tests.cpp)
    add_executable(rgn.volume-movement-contracts tests/volume_movement_tests.cpp)
    target_link_libraries(rgn.volume-movement-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.volume-movement-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category generation routes availability validity resources
                     ports-values ports-incidence ports-routes ports-resources ports-epochs
                     theta-actions theta-clearance theta-costs theta-limits
                     lazy-theta-actions lazy-theta-clearance lazy-theta-costs lazy-theta-limits)
        add_test(NAME "rgn.volume-movement-${category}" COMMAND rgn.volume-movement-contracts "${category}")
        set_tests_properties("rgn.volume-movement-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.geometry-contracts PRIVATE RGN::Kernel)
    foreach(category vectors admission bounds triangles numerics)
        add_test(NAME "rgn.geometry-${category}" COMMAND rgn.geometry-contracts "${category}")
    endforeach()
    add_executable(rgn.search-contracts tests/search_tests.cpp)
    add_executable(rgn.cost-contracts tests/cost_tests.cpp)
    target_link_libraries(rgn.cost-contracts PRIVATE RGN::Kernel)
    foreach(category arithmetic order range resources)
        add_test(NAME "rgn.cost-${category}" COMMAND rgn.cost-contracts "${category}")
        set_tests_properties("rgn.cost-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.search-change-contracts tests/search_change_tests.cpp)
    add_executable(rgn.incremental-contracts tests/incremental_tests.cpp)
    add_executable(rgn.dstar-lite-contracts tests/dstar_lite_tests.cpp)
    target_link_libraries(rgn.dstar-lite-contracts PRIVATE RGN::Kernel)
    foreach(category repair moving-start updates resources composition)
        add_test(NAME "rgn.dstar-lite-${category}" COMMAND rgn.dstar-lite-contracts "${category}")
        set_tests_properties("rgn.dstar-lite-${category}" PROPERTIES TIMEOUT 30)
        add_test(NAME "rgn.dstar-${category}" COMMAND rgn.dstar-lite-contracts "${category}" dstar)
        set_tests_properties("rgn.dstar-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.incremental-contracts PRIVATE RGN::Kernel)
    foreach(category repair updates resources validity composition destination-routes destination-resources)
        add_test(NAME "rgn.incremental-${category}" COMMAND rgn.incremental-contracts "${category}")
        set_tests_properties("rgn.incremental-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category routes exact refusals)
        add_test(NAME "rgn.destination-ranking-${category}" COMMAND rgn.incremental-contracts "ranking-${category}")
        set_tests_properties("rgn.destination-ranking-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.search-change-contracts PRIVATE RGN::Kernel)
    foreach(category canonical revisions lifetime resources isolation)
        add_test(NAME "rgn.search-change-${category}" COMMAND rgn.search-change-contracts "${category}")
        set_tests_properties("rgn.search-change-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.search-contracts PRIVATE RGN::Kernel)
    foreach(category paths identities resources invalidation composition
                     prefix-selection prefix-availability prefix-resources prefix-coverage-gap)
        add_test(NAME "rgn.search-${category}" COMMAND rgn.search-contracts "${category}")
        add_test(NAME "rgn.dijkstra-${category}" COMMAND rgn.search-contracts "${category}" dijkstra)
    endforeach()
    add_executable(rgn.movement-contracts tests/movement_tests.cpp)
    add_executable(rgn.phase-contracts tests/phase_tests.cpp)
    target_link_libraries(rgn.phase-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.phase-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category composition queries validity resources integration)
        add_test(NAME "rgn.phase-${category}" COMMAND rgn.phase-contracts "${category}")
        set_tests_properties("rgn.phase-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.sequence-contracts tests/sequence_execution_tests.cpp)
    target_link_libraries(rgn.sequence-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.sequence-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category protocol junctions observations interruptions resources)
        add_test(NAME "rgn.sequence-${category}" COMMAND rgn.sequence-contracts "${category}")
        set_tests_properties("rgn.sequence-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.calibration-contracts tests/calibration_tests.cpp)
    target_link_libraries(rgn.calibration-contracts PRIVATE RGN::Kernel)
    foreach(category estimates validation evidence clocks limits)
        add_test(NAME "rgn.calibration-${category}" COMMAND rgn.calibration-contracts "${category}")
    endforeach()
    add_executable(rgn.navigation-contracts tests/navigation_tests.cpp)
    set(sessionContracts tests/navigation_session_tests.cpp tests/robot_trace_tests.cpp
        tests/volume_flight_tests.cpp)
    add_executable(rgn.navigation-session-contracts ${sessionContracts})
    target_link_libraries(rgn.navigation-session-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.navigation-session-contracts PRIVATE "${rgnStudioFixtures}")
    add_test(NAME rgn.calibration-journey COMMAND rgn.navigation-session-contracts robot-calibration 3)
    add_test(NAME rgn.calibration-detail COMMAND rgn.navigation-session-contracts robot-calibration-detail 3)
    foreach(category profile arrival stop resources isolation journey-arrival journey-receipts journey-cancel journey-refusal journey-isolation journey-parity
            trace-roundtrip trace-divergence trace-receipts trace-faults drone shared-flight trace-order trace-limits)
        add_test(NAME "rgn.robot-${category}" COMMAND rgn.navigation-session-contracts "robot-${category}")
        set_tests_properties("rgn.robot-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category native native-dstar native-original selection ownership authority resources mobile-native mobile-original mobile-identities mobile-resources mobile-authority mobile-composition stop-canonical stop-connector stop-reopened stop-refresh)
        add_test(NAME "rgn.navigation-session-${category}" COMMAND rgn.navigation-session-contracts "${category}")
        set_tests_properties("rgn.navigation-session-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category composition ownership validity resources execution)
        add_test(NAME "rgn.navigation-agent-${category}" COMMAND rgn.navigation-session-contracts "agent-${category}")
        set_tests_properties("rgn.navigation-agent-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category values authority journeys resources epochs)
        add_test(NAME "rgn.navigation-restart-${category}" COMMAND rgn.navigation-session-contracts "restart-${category}")
        set_tests_properties("rgn.navigation-restart-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category composition ownership validity resources execution)
        add_test(NAME "rgn.navigation-context-${category}" COMMAND rgn.navigation-session-contracts "context-${category}")
        set_tests_properties("rgn.navigation-context-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.declared-source-contracts tests/declared_source_tests.cpp)
    target_link_libraries(rgn.declared-source-contracts PRIVATE RGN::Kernel)
    foreach(category composition contracts ownership resources consumers)
        add_test(NAME "rgn.declared-source-${category}" COMMAND rgn.declared-source-contracts "${category}")
        set_tests_properties("rgn.declared-source-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.movement-graph-contracts tests/movement_graph_tests.cpp)
    target_link_libraries(rgn.movement-graph-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.movement-graph-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category ground volume repair resources validity flow-field destination-ranking)
        add_test(NAME "rgn.movement-graph-${category}" COMMAND rgn.movement-graph-contracts "${category}")
        set_tests_properties("rgn.movement-graph-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category ground volume)
        add_test(NAME "rgn.navigation-destination-${category}" COMMAND rgn.movement-graph-contracts "rank-${category}")
        set_tests_properties("rgn.navigation-destination-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.movement-selection-contracts tests/movement_selection_tests.cpp)
    target_link_libraries(rgn.movement-selection-contracts PRIVATE RGN::Kernel)
    foreach(category capture contracts resources ownership consumers)
        add_test(NAME "rgn.movement-selection-${category}" COMMAND rgn.movement-selection-contracts "${category}")
        set_tests_properties("rgn.movement-selection-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.configuration-capture-contracts tests/configuration_capture_tests.cpp)
    target_link_libraries(rgn.configuration-capture-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.configuration-capture-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category layers lifetime movements resources consumers)
        add_test(NAME "rgn.configuration-capture-${category}" COMMAND rgn.configuration-capture-contracts "${category}")
        set_tests_properties("rgn.configuration-capture-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.navigation-profile-contracts tests/navigation_profile_tests.cpp tests/profile_composition_tests.cpp tests/profile_preset_tests.cpp)
    target_include_directories(rgn.navigation-profile-contracts PRIVATE "${rgnStudioFixtures}")
    target_link_libraries(rgn.navigation-profile-contracts PRIVATE RGN::Kernel)
    foreach(category preset-contracts preset-ground preset-execution fluent-composition fluent-lifetime fluent-permissions fluent-resources fluent-consumers composition ownership permissions resources request-resolution request-permissions request-lifetime request-resources storage-sharing storage-builder storage-projection storage-resources)
        add_test(NAME "rgn.navigation-profile-${category}"
            COMMAND rgn.navigation-profile-contracts "${category}")
        set_tests_properties("rgn.navigation-profile-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category values contracts resources lifetime consumers)
        add_test(NAME "rgn.navigation-profile-repair-layers-${category}"
            COMMAND rgn.navigation-profile-contracts "repair-layers-${category}")
        set_tests_properties("rgn.navigation-profile-repair-layers-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category values ownership validity resources)
        add_test(NAME "rgn.navigation-profile-following-${category}"
            COMMAND rgn.navigation-profile-contracts "following-${category}")
        set_tests_properties("rgn.navigation-profile-following-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_test(NAME rgn.navigation-profile-following-consumers COMMAND rgn.navigation-following-contracts fluent-recovery)
    set_tests_properties(rgn.navigation-profile-following-consumers PROPERTIES TIMEOUT 30)
    add_executable(rgn.navigation-steering-recipe-contracts tests/navigation_steering_recipe_tests.cpp)
    target_link_libraries(rgn.navigation-steering-recipe-contracts PRIVATE RGN::Kernel)
    foreach(category resolution permissions lifetime resources program-resolution program-permissions program-lifetime program-resources)
        add_test(NAME "rgn.navigation-steering-recipe-${category}"
            COMMAND rgn.navigation-steering-recipe-contracts "${category}")
        set_tests_properties("rgn.navigation-steering-recipe-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.navigation-contracts PRIVATE RGN::Kernel)
    add_test(NAME rgn.navigation-theta-volume COMMAND rgn.navigation-contracts theta-volume)
    set_tests_properties(rgn.navigation-theta-volume PROPERTIES TIMEOUT 30)
    add_test(NAME rgn.navigation-lazy-theta-volume COMMAND rgn.navigation-contracts lazy-theta-volume)
    set_tests_properties(rgn.navigation-lazy-theta-volume PROPERTIES TIMEOUT 30)
    target_include_directories(rgn.navigation-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category configuration selection journeys validity resources repaired-preparation
        waypoint-order waypoint-receipts waypoint-ground waypoint-volume random-point-journeys
        configuration-incremental-resolution configuration-incremental-permissions configuration-incremental-snapshot
        snapshot-admission snapshot-interruption snapshot-receipts snapshot-isolation snapshot-lifetime
        route-modes route-custom route-refusals route-smoothing route-incremental
        partial-preparation partial-coverage partial-refusals partial-configuration
        partial-coverage-gap partial-volume-coverage partial-resume partial-resume-refusals)
        add_test(NAME "rgn.navigation-${category}" COMMAND rgn.navigation-contracts "${category}")
        set_tests_properties("rgn.navigation-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.compound-body-contracts tests/compound_body_tests.cpp)
    target_link_libraries(rgn.compound-body-contracts PRIVATE RGN::Kernel)
    foreach(category ground volume constraints revisions-quotas rotation)
        add_test(NAME "rgn.compound-body-${category}" COMMAND rgn.compound-body-contracts "${category}")
        set_tests_properties("rgn.compound-body-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.catalogue-contracts tests/catalogue_tests.cpp)
    target_link_libraries(rgn.catalogue-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.catalogue-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category composition revisions lifetime resources integration)
        add_test(NAME "rgn.catalogue-${category}" COMMAND rgn.catalogue-contracts "${category}")
        set_tests_properties("rgn.catalogue-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.profile-contracts tests/profile_tests.cpp)
    target_link_libraries(rgn.profile-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.profile-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category resolution capabilities lifetime resources integration)
        add_test(NAME "rgn.profile-${category}" COMMAND rgn.profile-contracts "${category}")
        set_tests_properties("rgn.profile-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    target_link_libraries(rgn.movement-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.movement-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category extensions physical numerics validity resources world-pose)
        add_test(NAME "rgn.movement-${category}" COMMAND rgn.movement-contracts "${category}")
        set_tests_properties("rgn.movement-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.movement-allocation-contracts tests/movement_allocation_tests.cpp)
    target_link_libraries(rgn.movement-allocation-contracts PRIVATE RGN::Kernel)
    foreach(category composition resources lifetime failures consumers)
        add_test(NAME "rgn.movement-allocation-${category}" COMMAND rgn.movement-allocation-contracts "${category}")
        set_tests_properties("rgn.movement-allocation-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.sampled-movement-contracts tests/sampled_movement_tests.cpp)
    target_link_libraries(rgn.sampled-movement-contracts PRIVATE RGN::Kernel)
    foreach(category coverage refusals authority resources search-detour search-refusals search-resources)
        add_test(NAME "rgn.sampled-movement-${category}" COMMAND rgn.sampled-movement-contracts "${category}")
        set_tests_properties("rgn.sampled-movement-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.journey-contracts tests/journey_tests.cpp)
    target_link_libraries(rgn.journey-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.journey-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category lattice composition validity resources extensions)
        add_test(NAME "rgn.journey-${category}" COMMAND rgn.journey-contracts "${category}")
        set_tests_properties("rgn.journey-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.execution-contracts tests/execution_tests.cpp)
    target_link_libraries(rgn.execution-contracts PRIVATE RGN::Kernel)
    target_include_directories(rgn.execution-contracts PRIVATE "${rgnStudioFixtures}")
    foreach(category protocol journeys observations interruptions resources)
        add_test(NAME "rgn.execution-${category}" COMMAND rgn.execution-contracts "${category}")
        set_tests_properties("rgn.execution-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    find_package(Threads REQUIRED)
    add_executable(rgn.ground-levels-contracts tests/ground_levels_tests.cpp)
    target_link_libraries(rgn.ground-levels-contracts PRIVATE RGN::Kernel)
    foreach(category separation transfer frame resources relief)
        add_test(NAME "rgn.ground-levels-${category}" COMMAND rgn.ground-levels-contracts "${category}")
        set_tests_properties("rgn.ground-levels-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.ground-proposal-contracts tests/ground_proposal_tests.cpp)
    target_link_libraries(rgn.ground-proposal-contracts PRIVATE RGN::Kernel)
    foreach(category parity boundaries resources revisions shared)
        add_test(NAME "rgn.ground-proposal-${category}" COMMAND rgn.ground-proposal-contracts "${category}")
        set_tests_properties("rgn.ground-proposal-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.differential-journey-contracts tests/differential_journey_tests.cpp)
    target_link_libraries(rgn.differential-journey-contracts PRIVATE RGN::Kernel)
    add_test(NAME rgn.robot-differential COMMAND rgn.differential-journey-contracts robot-differential)
    add_executable(rgn.discrete-journey-contracts tests/discrete_journey_tests.cpp)
    target_link_libraries(rgn.discrete-journey-contracts PRIVATE RGN::Kernel)
    add_test(NAME rgn.robot-discrete COMMAND rgn.discrete-journey-contracts robot-discrete)
    set_tests_properties(rgn.robot-differential rgn.robot-discrete PROPERTIES TIMEOUT 30)
    add_executable(rgn.mixed-journey-contracts tests/mixed_journey_tests.cpp)
    target_link_libraries(rgn.mixed-journey-contracts PRIVATE RGN::Kernel)
    add_test(NAME rgn.robot-mixed COMMAND rgn.mixed-journey-contracts robot-mixed)
    set_tests_properties(rgn.robot-mixed PROPERTIES TIMEOUT 30)
    add_executable(rgn.joined-movement-contracts tests/joined_movement_tests.cpp)
    target_link_libraries(rgn.joined-movement-contracts PRIVATE RGN::Kernel)
    foreach(category journey frame rotated axes frame-errors noncardinal noncardinal-errors
            refusals revisions resources regional regional-noncardinal regional-relay regional-revoked
            regional-streamed regional-streamed-profile
            revisable-index revisable-repair revisable-authority)
        add_test(NAME "rgn.joined-movement-${category}" COMMAND rgn.joined-movement-contracts "${category}")
        set_tests_properties("rgn.joined-movement-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category composition ownership resources frames repair domains chain)
        add_test(NAME "rgn.navigation-source-${category}" COMMAND rgn.joined-movement-contracts "native-${category}")
        set_tests_properties("rgn.navigation-source-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category frames resources)
        add_test(NAME "rgn.navigation-destination-${category}" COMMAND rgn.joined-movement-contracts "rank-${category}")
        set_tests_properties("rgn.navigation-destination-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_test(NAME rgn.navigation-partial-frames COMMAND rgn.joined-movement-contracts partial-frames)
    set_tests_properties(rgn.navigation-partial-frames PROPERTIES TIMEOUT 30)
    add_executable(rgn.regional-movement-contracts tests/regional_movement_tests.cpp)
    target_link_libraries(rgn.regional-movement-contracts PRIVATE RGN::Kernel)
    foreach(category passage coverage revisions resources rolling robot-stream handoff handoff-refusals handoff-budget
            coordinated-handoff coordinated-pending coordinated-refusals
            passage-order passage-pending passage-revoked)
        add_test(NAME "rgn.regional-movement-${category}" COMMAND rgn.regional-movement-contracts "${category}")
        set_tests_properties("rgn.regional-movement-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.native-regional-contracts tests/native_regional_tests.cpp)
    target_link_libraries(rgn.native-regional-contracts PRIVATE RGN::Kernel Threads::Threads)
    foreach(category ground volume coverage resources moving-ground moving-volume moving-revoked
            probe-local probe-ready probe-late probe-stale
            robot-ground robot-volume robot-refusals robot-receipts robot-resources
            robot-rejoin robot-restart robot-restart-refusals
            renew-ground renew-volume renew-refusals renew-revoked
            restart-ground restart-volume restart-refusals restart-stationary
            availability-ground availability-volume availability-refusals
            curved-collision local-ground local-volume local-refusals local-observation
            routed-ground routed-volume route-selection route-refusals route-search-owner domain-policies catalogue-policies
            repair-ground repair-volume repair-refusals repair-revisions
            scale-ground scale-volume far-precision far-refused distant-unavailable
            shared-ground shared-volume shared-refusals resident-identity resident-pressure
            resident-refusals resident-ground resident-volume
            streaming-priority streaming-withdrawal streaming-pressure streaming-worker
            streaming-edits streaming-revision-barrier streaming-revision-leases
            streaming-recovery-ground streaming-recovery-volume)
        add_test(NAME "rgn.native-regional-${category}" COMMAND rgn.native-regional-contracts "${category}")
        set_tests_properties("rgn.native-regional-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.planar-movement-contracts tests/planar_movement_tests.cpp)
    target_link_libraries(rgn.planar-movement-contracts PRIVATE RGN::Kernel)
    foreach(category route dimensions plane frame resources crossing-ordered crossing-conflict crossing-resources
                     links-geometry links-stop links-limits)
        add_test(NAME "rgn.planar-movement-${category}" COMMAND rgn.planar-movement-contracts "${category}")
        set_tests_properties("rgn.planar-movement-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.long-distance-contracts tests/long_distance_tests.cpp)
    target_link_libraries(rgn.long-distance-contracts PRIVATE RGN::Kernel)
    foreach(category ground volume coverage resources)
        add_test(NAME "rgn.long-distance-${category}" COMMAND rgn.long-distance-contracts "${category}")
        set_tests_properties("rgn.long-distance-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(rgn.ground-contracts tests/ground_tests.cpp)
    target_link_libraries(rgn.ground-contracts PRIVATE RGN::Kernel)
    add_executable(rgn.ground-import-contracts tests/ground_import_tests.cpp)
    target_link_libraries(rgn.ground-import-contracts PRIVATE RGN::Kernel)
    foreach(category values contracts precision resources consumers)
        add_test(NAME "rgn.ground-import-${category}" COMMAND rgn.ground-import-contracts "${category}")
        set_tests_properties("rgn.ground-import-${category}" PROPERTIES TIMEOUT 30)
    endforeach()
    foreach(category generation parameters precision resources)
        add_test(NAME "rgn.ground-${category}" COMMAND rgn.ground-contracts "${category}")
    endforeach()
    add_test(NAME rgn.ground-consumption COMMAND rgn.ground-contracts consumption
        "${CMAKE_CURRENT_SOURCE_DIR}/../../test/fixtures/recast-v1.6.0/nav_test.obj")
    foreach(corpus dungeon undulating)
        add_test(NAME "rgn.ground-consumption-${corpus}" COMMAND rgn.ground-contracts consumption
            "${CMAKE_CURRENT_SOURCE_DIR}/../../test/fixtures/recast-v1.6.0/${corpus}.obj")
        set_tests_properties("rgn.ground-consumption-${corpus}" PROPERTIES TIMEOUT 30)
    endforeach()
    set_tests_properties(rgn.ground-generation rgn.ground-parameters rgn.ground-precision
        rgn.ground-resources rgn.ground-consumption PROPERTIES TIMEOUT 30)
    add_executable(rgn.recast-contracts tests/recast_backend_tests.cpp)
    target_include_directories(rgn.recast-contracts PRIVATE src/world/ground/recast src/world/ground)
    target_link_libraries(rgn.recast-contracts PRIVATE RGN::Kernel Threads::Threads)
    set(RGN_BACKEND_TEST_TIMEOUT 30 CACHE STRING "Seconds allowed for each private backend contract")
    foreach(category generation ownership aborts isolation contracts compact-range)
        add_test(NAME "rgn.backend-${category}" COMMAND rgn.recast-contracts "${category}")
        set_tests_properties("rgn.backend-${category}" PROPERTIES TIMEOUT "${RGN_BACKEND_TEST_TIMEOUT}")
    endforeach()
    # Some native contracts use the development ForceHost directly. Build its
    # scene index and player hooks once per fixture variant, outside the SDK.
    set(studioForceSources "${rgnStudioFixtures}/scene/box_index.cpp"
        "${rgnStudioFixtures}/simulation/player_input.cpp"
        "${rgnStudioFixtures}/simulation/force_player_input.cpp"
        "${rgnStudioFixtures}/simulation/yaw_boxes.cpp"
        "${rgnStudioFixtures}/simulation/yaw_phase.cpp")
    set(studioForceTests catalogue coordination-group coordination-permits execution journey movement movement-graph
        navigation navigation-following navigation-session navigation-smoothing neighbor
        path-following phase phase-policy profile sequence smoothing steering steering-execution
        steering-range steering-realization volume-movement)
    add_library(rgn.test-studio-force STATIC ${studioForceSources})
    target_include_directories(rgn.test-studio-force PRIVATE "${rgnStudioFixtures}")
    target_link_libraries(rgn.test-studio-force PRIVATE RGN::Kernel)
    foreach(suite IN LISTS studioForceTests)
        target_link_libraries(rgn.${suite}-contracts PRIVATE rgn.test-studio-force)
    endforeach()
    target_link_libraries(rgn.configuration-capture-contracts PRIVATE rgn.test-studio-force)
    target_link_libraries(rgn.navigation-profile-contracts PRIVATE rgn.test-studio-force)

    # Explicit developer validation target, excluded from product/default builds.
    # Same source list, no copied SDK/tree; no CTest registration for an unbuilt target.
    if(UNIX AND NOT APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_library(rgn.sanitized-kernel OBJECT EXCLUDE_FROM_ALL ${kernelSources} ${recastSources})
        target_compile_features(rgn.sanitized-kernel PRIVATE cxx_std_20)
        target_include_directories(rgn.sanitized-kernel PRIVATE include src/world/ground/recast src/world/ground)
        target_compile_options(rgn.sanitized-kernel PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        add_library(rgn.sanitized-studio-force OBJECT EXCLUDE_FROM_ALL ${studioForceSources})
        target_compile_features(rgn.sanitized-studio-force PRIVATE cxx_std_20)
        target_include_directories(rgn.sanitized-studio-force PRIVATE include "${rgnStudioFixtures}")
        target_compile_options(rgn.sanitized-studio-force PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        add_executable(rgn.backend-sanitized EXCLUDE_FROM_ALL tests/recast_backend_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.ground-sanitized EXCLUDE_FROM_ALL tests/ground_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.ground-levels-sanitized EXCLUDE_FROM_ALL tests/ground_levels_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.ground-levels-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.ground-levels-sanitized PRIVATE include)
        target_compile_options(rgn.ground-levels-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.ground-levels-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.ground-proposal-sanitized EXCLUDE_FROM_ALL tests/ground_proposal_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.ground-proposal-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.ground-proposal-sanitized PRIVATE include)
        target_compile_options(rgn.ground-proposal-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.ground-proposal-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.joined-movement-sanitized EXCLUDE_FROM_ALL tests/joined_movement_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.joined-movement-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.joined-movement-sanitized PRIVATE include)
        target_compile_options(rgn.joined-movement-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.joined-movement-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.regional-movement-sanitized EXCLUDE_FROM_ALL tests/regional_movement_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.regional-movement-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.regional-movement-sanitized PRIVATE include)
        target_compile_options(rgn.regional-movement-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.regional-movement-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.native-regional-sanitized EXCLUDE_FROM_ALL tests/native_regional_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.native-regional-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.native-regional-sanitized PRIVATE include)
        target_compile_options(rgn.native-regional-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.native-regional-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.planar-movement-sanitized EXCLUDE_FROM_ALL tests/planar_movement_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.planar-movement-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.planar-movement-sanitized PRIVATE include)
        target_compile_options(rgn.planar-movement-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.planar-movement-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.long-distance-sanitized EXCLUDE_FROM_ALL tests/long_distance_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.long-distance-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.long-distance-sanitized PRIVATE include)
        target_compile_options(rgn.long-distance-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.long-distance-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.movement-sanitized EXCLUDE_FROM_ALL tests/movement_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.compound-body-sanitized EXCLUDE_FROM_ALL tests/compound_body_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.compound-body-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.compound-body-sanitized PRIVATE include)
        target_compile_options(rgn.compound-body-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.compound-body-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.journey-sanitized EXCLUDE_FROM_ALL tests/journey_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.execution-sanitized EXCLUDE_FROM_ALL tests/execution_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.phase-policy-sanitized EXCLUDE_FROM_ALL tests/phase_policy_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.phase-policy-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.phase-policy-sanitized PRIVATE include src "${rgnStudioFixtures}")
        target_compile_options(rgn.phase-policy-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.phase-policy-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.path-following-sanitized EXCLUDE_FROM_ALL tests/path_following_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.path-following-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.path-following-sanitized PRIVATE include "${rgnStudioFixtures}")
        target_compile_options(rgn.path-following-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.path-following-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.navigation-following-sanitized EXCLUDE_FROM_ALL tests/navigation_following_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.navigation-following-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.navigation-following-sanitized PRIVATE include "${rgnStudioFixtures}")
        target_compile_options(rgn.navigation-following-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.navigation-following-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.coordination-group-sanitized EXCLUDE_FROM_ALL tests/coordination_group_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.coordination-group-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.coordination-group-sanitized PRIVATE include "${rgnStudioFixtures}")
        target_compile_options(rgn.coordination-group-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.coordination-group-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.coordination-permits-sanitized EXCLUDE_FROM_ALL tests/coordination_permit_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.coordination-permits-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.coordination-permits-sanitized PRIVATE include "${rgnStudioFixtures}")
        target_compile_options(rgn.coordination-permits-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.coordination-permits-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.volume-sanitized EXCLUDE_FROM_ALL tests/volume_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.search-sanitized EXCLUDE_FROM_ALL tests/search_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.cost-sanitized EXCLUDE_FROM_ALL tests/cost_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.volume-search-sanitized EXCLUDE_FROM_ALL tests/volume_search_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.volume-movement-sanitized EXCLUDE_FROM_ALL tests/volume_movement_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.phase-sanitized EXCLUDE_FROM_ALL tests/phase_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.sequence-sanitized EXCLUDE_FROM_ALL tests/sequence_execution_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.navigation-sanitized EXCLUDE_FROM_ALL tests/navigation_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.navigation-session-sanitized EXCLUDE_FROM_ALL ${sessionContracts}
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.catalogue-sanitized EXCLUDE_FROM_ALL tests/catalogue_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.profile-sanitized EXCLUDE_FROM_ALL tests/profile_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.search-change-sanitized EXCLUDE_FROM_ALL tests/search_change_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.incremental-sanitized EXCLUDE_FROM_ALL tests/incremental_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.dstar-lite-sanitized EXCLUDE_FROM_ALL tests/dstar_lite_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.movement-graph-sanitized EXCLUDE_FROM_ALL tests/movement_graph_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.steering-sanitized EXCLUDE_FROM_ALL tests/steering_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.steering-target-sanitized EXCLUDE_FROM_ALL tests/steering_target_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.steering-range-sanitized EXCLUDE_FROM_ALL tests/steering_range_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.neighbor-sanitized EXCLUDE_FROM_ALL tests/neighbor_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        add_executable(rgn.orca-sanitized EXCLUDE_FROM_ALL tests/orca_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.orca-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.orca-sanitized PRIVATE include src)
        target_compile_options(rgn.orca-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.orca-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.velocity-projection-sanitized EXCLUDE_FROM_ALL tests/velocity_projection_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.velocity-projection-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.velocity-projection-sanitized PRIVATE include src)
        target_link_libraries(rgn.velocity-projection-sanitized PRIVATE Threads::Threads)
        target_compile_options(rgn.velocity-projection-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.velocity-projection-sanitized PRIVATE -fsanitize=address,undefined)
        target_compile_features(rgn.neighbor-sanitized PRIVATE cxx_std_20)
        target_link_libraries(rgn.neighbor-sanitized PRIVATE Threads::Threads)
        target_include_directories(rgn.neighbor-sanitized PRIVATE include "${rgnStudioFixtures}")
        target_compile_options(rgn.neighbor-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.neighbor-sanitized PRIVATE -fsanitize=address,undefined)
        target_compile_features(rgn.steering-range-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.steering-range-sanitized PRIVATE include)
        target_compile_options(rgn.steering-range-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.steering-range-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.steering-axes-sanitized EXCLUDE_FROM_ALL tests/steering_composition_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.steering-axes-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.steering-axes-sanitized PRIVATE include)
        target_compile_options(rgn.steering-axes-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.steering-axes-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.steering-execution-sanitized EXCLUDE_FROM_ALL tests/steering_execution_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.steering-execution-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.steering-execution-sanitized PRIVATE include)
        target_compile_options(rgn.steering-execution-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.steering-execution-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.oriented-following-sanitized EXCLUDE_FROM_ALL tests/oriented_following_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.oriented-following-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.oriented-following-sanitized PRIVATE include)
        target_compile_options(rgn.oriented-following-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.oriented-following-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.steering-realization-sanitized EXCLUDE_FROM_ALL tests/steering_realization_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.steering-realization-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.steering-realization-sanitized PRIVATE include "${rgnStudioFixtures}")
        target_compile_options(rgn.steering-realization-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.steering-realization-sanitized PRIVATE -fsanitize=address,undefined)
        target_compile_features(rgn.steering-target-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.steering-target-sanitized PRIVATE include)
        target_compile_options(rgn.steering-target-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.steering-target-sanitized PRIVATE -fsanitize=address,undefined)
        target_compile_features(rgn.steering-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.steering-sanitized PRIVATE include "${rgnStudioFixtures}")
        target_compile_options(rgn.steering-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.steering-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.smoothing-sanitized EXCLUDE_FROM_ALL tests/smoothing_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.smoothing-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.smoothing-sanitized PRIVATE include "${rgnStudioFixtures}")
        target_compile_options(rgn.smoothing-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.smoothing-sanitized PRIVATE -fsanitize=address,undefined)
        add_executable(rgn.navigation-smoothing-sanitized EXCLUDE_FROM_ALL tests/navigation_smoothing_tests.cpp
            $<TARGET_OBJECTS:rgn.sanitized-kernel>)
        target_compile_features(rgn.navigation-smoothing-sanitized PRIVATE cxx_std_20)
        target_include_directories(rgn.navigation-smoothing-sanitized PRIVATE include "${rgnStudioFixtures}")
        target_compile_options(rgn.navigation-smoothing-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.navigation-smoothing-sanitized PRIVATE -fsanitize=address,undefined)
        foreach(target rgn.backend-sanitized rgn.ground-sanitized rgn.movement-sanitized rgn.journey-sanitized rgn.execution-sanitized rgn.volume-sanitized rgn.search-sanitized rgn.cost-sanitized rgn.volume-search-sanitized rgn.volume-movement-sanitized rgn.phase-sanitized rgn.sequence-sanitized rgn.navigation-sanitized rgn.navigation-session-sanitized rgn.catalogue-sanitized rgn.profile-sanitized rgn.search-change-sanitized rgn.incremental-sanitized rgn.dstar-lite-sanitized rgn.movement-graph-sanitized)
            target_compile_features(${target} PRIVATE cxx_std_20)
            target_include_directories(${target} PRIVATE include src/world/ground/recast src/world/ground)
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endforeach()
        foreach(target rgn.movement-sanitized rgn.journey-sanitized rgn.execution-sanitized rgn.volume-movement-sanitized rgn.phase-sanitized rgn.sequence-sanitized rgn.navigation-sanitized rgn.navigation-session-sanitized rgn.catalogue-sanitized rgn.profile-sanitized rgn.movement-graph-sanitized)
            target_include_directories(${target} PRIVATE "${rgnStudioFixtures}")
        endforeach()
        foreach(suite IN LISTS studioForceTests)
            target_sources(rgn.${suite}-sanitized PRIVATE $<TARGET_OBJECTS:rgn.sanitized-studio-force>)
        endforeach()
        target_link_libraries(rgn.backend-sanitized PRIVATE Threads::Threads)
    endif()

    include(../cmake/MinGWExecutableRuntime.cmake)
    rgn_stage_mingw_executable_runtime()
endif()
