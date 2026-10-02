add_library(beyond_the_stars_test_support STATIC
    src/navigation_path_test.cpp
    src/navigation_raycaster_test.cpp
    src/navigation_test_volume.cpp)
target_link_libraries(beyond_the_stars_test_support
    PUBLIC BeyondTheStars::Native)
target_include_directories(beyond_the_stars_test_support
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(beyond_the_stars_test_support PUBLIC cxx_std_20)

function(beyond_the_stars_native_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE
        BeyondTheStars::Native
        beyond_the_stars_test_support)
    add_test(NAME ${name} COMMAND ${name} ${ARGN})
endfunction()

# No aggregate product or test-support archive: the linker must prove that these kernels do not
# reach back into concrete providers or Engine, even when those features are enabled in the build.
function(beyond_the_stars_kernel_test name source)
    add_executable(${name} ${source})
    foreach(module IN LISTS ARGN)
        target_sources(${name} PRIVATE $<TARGET_OBJECTS:${module}>)
    endforeach()
    target_link_libraries(${name} PRIVATE bts_contracts Threads::Threads ${CMAKE_DL_LIBS})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES LABELS "architecture;kernel")
endfunction()

beyond_the_stars_kernel_test(beyond-the-stars.framework framework_tests.cpp bts_framework)
target_sources(beyond-the-stars.framework PRIVATE framework_compatibility_tests.cpp)
target_include_directories(beyond-the-stars.framework PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")

beyond_the_stars_native_test(beyond-the-stars.inspection inspection_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.playback-schedule playback_schedule_tests.cpp "${PROJECT_BINARY_DIR}")
beyond_the_stars_native_test(beyond-the-stars.multi-domain-cost multi_domain_cost_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.formation formation_tests.cpp
    "${PROJECT_BINARY_DIR}/formation-layouts.csv")
target_sources(beyond-the-stars.formation PRIVATE src/allocation_failure.cpp)
add_executable(beyond-the-stars.formation-corpus formation_corpus_tests.cpp)
target_link_libraries(beyond-the-stars.formation-corpus PRIVATE BeyondTheStars::Native)
foreach(corpus dungeon undulating)
    add_test(NAME beyond-the-stars.formation.${corpus}
        COMMAND beyond-the-stars.formation-corpus
            "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
            "${PROJECT_BINARY_DIR}/formation-${corpus}.csv")
    set_tests_properties(beyond-the-stars.formation.${corpus} PROPERTIES
        LABELS "corpus;regression;formation" TIMEOUT 180)
endforeach()
beyond_the_stars_native_test(beyond-the-stars.formation-api formation_api_tests.cpp)
target_link_libraries(beyond-the-stars.formation-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.formation-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
beyond_the_stars_native_test(beyond-the-stars.mapf mapf_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.mapf-api mapf_api_tests.cpp)
target_link_libraries(beyond-the-stars.mapf-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.mapf-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
foreach(corpus dungeon undulating)
    add_test(NAME beyond-the-stars.mapf.${corpus}
        COMMAND beyond-the-stars.mapf
            "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
            "${PROJECT_BINARY_DIR}/mapf-${corpus}.csv")
    set_tests_properties(beyond-the-stars.mapf.${corpus} PROPERTIES LABELS "regression;corpus" TIMEOUT 180)
endforeach()

beyond_the_stars_native_test(beyond-the-stars.domain-incremental domain_incremental_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.provider-incremental provider_incremental_tests.cpp)
add_executable(beyond-the-stars.provider-incremental-corpus provider_incremental_corpus_tests.cpp)
target_link_libraries(beyond-the-stars.provider-incremental-corpus PRIVATE BeyondTheStars::Native)
foreach(corpus dungeon undulating)
    add_test(NAME beyond-the-stars.provider-incremental.${corpus}
        COMMAND beyond-the-stars.provider-incremental-corpus
            "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
            "${PROJECT_BINARY_DIR}/provider-incremental-${corpus}.csv")
    set_tests_properties(beyond-the-stars.provider-incremental.${corpus} PROPERTIES
        LABELS "corpus;regression" TIMEOUT 180)
endforeach()
beyond_the_stars_native_test(beyond-the-stars.incremental incremental_tests.cpp)
foreach(corpus dungeon undulating)
    add_test(NAME beyond-the-stars.incremental.${corpus}
        COMMAND beyond-the-stars.incremental
            "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
            "${PROJECT_BINARY_DIR}/incremental-${corpus}.csv")
    set_tests_properties(beyond-the-stars.incremental.${corpus} PROPERTIES LABELS "regression;corpus")
endforeach()
beyond_the_stars_native_test(beyond-the-stars.coordination coordination_tests.cpp "${PROJECT_BINARY_DIR}/coordination.csv")
beyond_the_stars_native_test(beyond-the-stars.traffic-collection traffic_collection_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.traffic-arbitration traffic_arbitration_tests.cpp
    "${PROJECT_BINARY_DIR}/traffic-arbitration.csv")
beyond_the_stars_native_test(beyond-the-stars.reserved-traffic reserved_traffic_tests.cpp)
target_include_directories(beyond-the-stars.reserved-traffic PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
beyond_the_stars_native_test(beyond-the-stars.reservation-batch reservation_batch_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.cbs-reservations cbs_reservations_tests.cpp "${PROJECT_BINARY_DIR}/cbs-reservations.csv")
target_sources(beyond-the-stars.cbs-reservations PRIVATE src/allocation_failure.cpp)
target_include_directories(beyond-the-stars.cbs-reservations PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
beyond_the_stars_native_test(beyond-the-stars.moving-formation moving_formation_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.moving-deformation moving_deformation_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.moving-execution moving_execution_tests.cpp)
target_include_directories(beyond-the-stars.moving-execution PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_include_directories(beyond-the-stars.moving-deformation PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
beyond_the_stars_native_test(beyond-the-stars.moving-metric moving_metric_tests.cpp)
target_include_directories(beyond-the-stars.moving-metric PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
beyond_the_stars_native_test(beyond-the-stars.moving-restoration moving_restoration_tests.cpp)
target_include_directories(beyond-the-stars.moving-restoration PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
beyond_the_stars_native_test(beyond-the-stars.moving-formation-extent moving_formation_extent_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.moving-separation moving_separation_tests.cpp)
target_include_directories(beyond-the-stars.moving-separation PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_include_directories(beyond-the-stars.moving-formation-extent PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
beyond_the_stars_native_test(beyond-the-stars.engine-moving-formation engine_moving_formation_tests.cpp)
add_executable(beyond-the-stars.engine-formation-observation engine_formation_observation_tests.cpp)
target_link_libraries(beyond-the-stars.engine-formation-observation PRIVATE BeyondTheStars::Native)
foreach(case IN ITEMS prepare update)
    add_test(NAME beyond-the-stars.engine-formation-observation.${case}
        COMMAND beyond-the-stars.engine-formation-observation ${case})
    set_tests_properties(beyond-the-stars.engine-formation-observation.${case}
        PROPERTIES LABELS "engine;coordination;regression" TIMEOUT 10)
endforeach()
beyond_the_stars_native_test(beyond-the-stars.cbs-catalog cbs_catalog_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.cbs-catalog-engine cbs_catalog_engine_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.cbs-occupancy cbs_occupancy_tests.cpp)
target_include_directories(beyond-the-stars.cbs-occupancy PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
set_tests_properties(beyond-the-stars.cbs-catalog PROPERTIES LABELS "coordination;motion;regression" TIMEOUT 120)
foreach(case IN ITEMS domain-contracts optimality-fixed optimality-catalog trajectory-index contact-band difference-bounds)
    string(REPLACE "-" "_" source_case "${case}")
    if(case STREQUAL "domain-contracts")
        set(source_case domain_contract)
    endif()
    beyond_the_stars_native_test(beyond-the-stars.cbs-${case} cbs_${source_case}_tests.cpp)
    target_include_directories(beyond-the-stars.cbs-${case} PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
    set_tests_properties(beyond-the-stars.cbs-${case} PROPERTIES LABELS "coordination;regression" TIMEOUT 120)
endforeach()
beyond_the_stars_native_test(beyond-the-stars.compute compute_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.volume-capture volume_capture_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.velocity-envelope velocity_envelope_tests.cpp)
if(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
    beyond_the_stars_native_test(beyond-the-stars.reachable-velocity reachable_velocity_tests.cpp)
    target_include_directories(beyond-the-stars.reachable-velocity PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
    beyond_the_stars_native_test(beyond-the-stars.physical-avoidance physical_avoidance_tests.cpp)
    target_include_directories(beyond-the-stars.physical-avoidance PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
    beyond_the_stars_native_test(beyond-the-stars.orca-intent orca_intent_tests.cpp)
    target_include_directories(beyond-the-stars.orca-intent PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
    beyond_the_stars_native_test(beyond-the-stars.physical-intents physical_intent_tests.cpp)
    target_sources(beyond-the-stars.physical-intents PRIVATE physical_arrival_tests.cpp physical_detour_tests.cpp)
    target_include_directories(beyond-the-stars.physical-intents PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
    beyond_the_stars_native_test(beyond-the-stars.intent-preparation intent_preparation_tests.cpp)
    target_include_directories(beyond-the-stars.intent-preparation PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
    set_tests_properties(beyond-the-stars.intent-preparation PROPERTIES LABELS "avoidance;async;regression" TIMEOUT 30)
    beyond_the_stars_native_test(beyond-the-stars.prepared-avoidance-api prepared_avoidance_api_tests.cpp)
    target_include_directories(beyond-the-stars.prepared-avoidance-api PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
    target_link_libraries(beyond-the-stars.prepared-avoidance-api PRIVATE BeyondTheStars::CAPI)
    set_tests_properties(beyond-the-stars.prepared-avoidance-api PROPERTIES LABELS "avoidance;async;ffi;regression" TIMEOUT 15
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
endif()
beyond_the_stars_native_test(beyond-the-stars.avoidance-capability avoidance_capability_tests.cpp)
set_tests_properties(beyond-the-stars.avoidance-capability PROPERTIES LABELS "architecture;motion;regression")
beyond_the_stars_native_test(beyond-the-stars.volume-registry-reentrance volume_registry_reentrance_tests.cpp remove)
set_tests_properties(beyond-the-stars.volume-registry-reentrance PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
foreach(case IN ITEMS clear publish retained refused)
    add_test(NAME beyond-the-stars.volume-registry-reentrance.${case}
        COMMAND beyond-the-stars.volume-registry-reentrance ${case})
    set_tests_properties(beyond-the-stars.volume-registry-reentrance.${case} PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
endforeach()
target_include_directories(beyond-the-stars.velocity-envelope PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
add_test(NAME beyond-the-stars.volume-capture-large COMMAND beyond-the-stars.volume-capture --large)
set_tests_properties(beyond-the-stars.volume-capture-large PROPERTIES LABELS "regression;volume;scale" TIMEOUT 120)
add_test(NAME beyond-the-stars.volume-capture-extended COMMAND beyond-the-stars.volume-capture --extended)
set_tests_properties(beyond-the-stars.volume-capture-extended PROPERTIES LABELS "regression;volume;scale" TIMEOUT 120)
target_link_libraries(beyond-the-stars.compute PRIVATE BeyondTheStars::CAPI)
target_include_directories(beyond-the-stars.compute PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
set_tests_properties(beyond-the-stars.compute PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
if(BEYONDTHESTARS_NATIVE_ENABLE_VULKAN)
    add_test(NAME beyond-the-stars.compute-gpu COMMAND beyond-the-stars.compute --gpu)
    set_tests_properties(beyond-the-stars.compute-gpu PROPERTIES LABELS "gpu;compute" TIMEOUT 120
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
else()
    add_test(NAME beyond-the-stars.compute-unavailable COMMAND beyond-the-stars.compute --unavailable)
    set_tests_properties(beyond-the-stars.compute-unavailable PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
endif()
beyond_the_stars_native_test(beyond-the-stars.moving-formation-api moving_formation_api_tests.cpp)
target_link_libraries(beyond-the-stars.moving-formation-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.moving-formation-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
beyond_the_stars_native_test(beyond-the-stars.driven-motion driven_motion_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.engine-driven engine_driven_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.engine-driven-interruption engine_driven_interruption_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.engine-composite-traffic engine_composite_traffic_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.action-trajectory action_trajectory_tests.cpp)
target_link_libraries(beyond-the-stars.action-trajectory PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.action-trajectory PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.driven-motion-api driven_motion_api_tests.cpp)
target_link_libraries(beyond-the-stars.driven-motion-api PRIVATE BeyondTheStars::CAPI)
target_include_directories(beyond-the-stars.driven-motion-api PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
set_tests_properties(beyond-the-stars.driven-motion-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
beyond_the_stars_native_test(beyond-the-stars.reservation-execution reservation_execution_tests.cpp
    "${PROJECT_BINARY_DIR}/reservation-execution.csv")
beyond_the_stars_native_test(beyond-the-stars.reservation-recovery reservation_recovery_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.reservation-replan reservation_replan_tests.cpp "${PROJECT_BINARY_DIR}/reservation-replan.csv")
beyond_the_stars_native_test(beyond-the-stars.group-navigation group_navigation_tests.cpp "${PROJECT_BINARY_DIR}/group-navigation.csv")
beyond_the_stars_native_test(beyond-the-stars.formation-navigation formation_navigation_tests.cpp "${PROJECT_BINARY_DIR}/formation-navigation.csv")
add_test(NAME beyond-the-stars.formation-alternatives-navigation
    COMMAND beyond-the-stars.formation-navigation --alternatives)
set_tests_properties(beyond-the-stars.formation-alternatives-navigation PROPERTIES LABELS "regression;formation" TIMEOUT 60)
beyond_the_stars_native_test(beyond-the-stars.formation-parallel formation_parallel_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.large-body-clearance large_body_clearance_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.any-angle-cost any_angle_cost_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.weighted-any-angle weighted_any_angle_tests.cpp)
target_link_libraries(beyond-the-stars.reservation-batch PRIVATE BeyondTheStars::CAPI)
target_include_directories(beyond-the-stars.reservation-batch PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
set_tests_properties(beyond-the-stars.reservation-batch PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>" LABELS "coordination;regression")
target_link_libraries(beyond-the-stars.coordination PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.coordination PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>" LABELS "coordination;regression")
beyond_the_stars_native_test(beyond-the-stars.residency residency_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.residency-publication residency_publication_tests.cpp)
target_sources(beyond-the-stars.residency-publication PRIVATE src/allocation_failure.cpp)
target_include_directories(beyond-the-stars.residency-publication PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_tests_properties(beyond-the-stars.residency-publication PROPERTIES TIMEOUT 60)
beyond_the_stars_native_test(beyond-the-stars.path-batch path_batch_tests.cpp)
set_tests_properties(beyond-the-stars.path-batch PROPERTIES TIMEOUT 60)
beyond_the_stars_native_test(beyond-the-stars.query-policy query_policy_tests.cpp
    "${PROJECT_BINARY_DIR}/query-policy.csv")
target_link_libraries(beyond-the-stars.query-policy PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.query-policy PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
beyond_the_stars_native_test(beyond-the-stars.corridor-geometry corridor_geometry_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.math-svo math_svo_tests.cpp)
add_executable(beyond-the-stars.morton-decode morton_decode_tests.cpp)
target_include_directories(beyond-the-stars.morton-decode PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_compile_features(beyond-the-stars.morton-decode PRIVATE cxx_std_20)
add_test(NAME beyond-the-stars.morton-decode COMMAND beyond-the-stars.morton-decode)
add_executable(beyond-the-stars.morton-lut morton_lut_tests.cpp)
target_include_directories(beyond-the-stars.morton-lut PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_compile_features(beyond-the-stars.morton-lut PRIVATE cxx_std_20)
add_test(NAME beyond-the-stars.morton-lut COMMAND beyond-the-stars.morton-lut)
beyond_the_stars_native_test(beyond-the-stars.pathfinding pathfinding_tests.cpp)
target_include_directories(beyond-the-stars.pathfinding PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
beyond_the_stars_native_test(beyond-the-stars.registry-pipeline registry_pipeline_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.path-following path_following_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.dynamic-navigation dynamic_navigation_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.semantic-navigation semantic_navigation_tests.cpp)
beyond_the_stars_kernel_test(beyond-the-stars.multi-domain multi_domain_tests.cpp
    bts_framework bts_foundation bts_world bts_planning)
beyond_the_stars_native_test(beyond-the-stars.continuous-portals continuous_portals_tests.cpp)
beyond_the_stars_kernel_test(beyond-the-stars.multi-domain-publication multi_domain_publication_tests.cpp
    bts_framework bts_foundation bts_world bts_planning)
target_sources(beyond-the-stars.multi-domain-publication PRIVATE src/allocation_failure.cpp)
target_include_directories(beyond-the-stars.multi-domain-publication PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
beyond_the_stars_native_test(beyond-the-stars.engine-region-publication engine_region_publication_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.slot-registry-reentrance slot_registry_reentrance_tests.cpp)
target_sources(beyond-the-stars.slot-registry-reentrance PRIVATE src/allocation_failure.cpp)
target_include_directories(beyond-the-stars.slot-registry-reentrance PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
set_tests_properties(beyond-the-stars.slot-registry-reentrance PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
foreach(case IN ITEMS replace clear rollback allocation)
    add_test(NAME beyond-the-stars.slot-registry-reentrance.${case}
        COMMAND beyond-the-stars.slot-registry-reentrance ${case})
    set_tests_properties(beyond-the-stars.slot-registry-reentrance.${case} PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
endforeach()
beyond_the_stars_native_test(beyond-the-stars.engine-obstacle-publication engine_obstacle_publication_tests.cpp)
target_sources(beyond-the-stars.engine-obstacle-publication PRIVATE src/allocation_failure.cpp)
target_include_directories(beyond-the-stars.engine-obstacle-publication PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_sources(beyond-the-stars.engine-region-publication PRIVATE src/allocation_failure.cpp)
target_include_directories(beyond-the-stars.engine-region-publication PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
set_tests_properties(beyond-the-stars.engine-region-publication PROPERTIES TIMEOUT 60)
beyond_the_stars_kernel_test(beyond-the-stars.graph-metadata-memory graph_metadata_memory_tests.cpp
    bts_framework bts_foundation bts_world bts_planning)
target_include_directories(beyond-the-stars.graph-metadata-memory PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
beyond_the_stars_native_test(beyond-the-stars.agent-route agent_route_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.movement-controller movement_controller_tests.cpp)
target_sources(beyond-the-stars.movement-controller PRIVATE controller_recovery_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.steering-visibility steering_visibility_tests.cpp)
target_include_directories(beyond-the-stars.steering-visibility PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_include_directories(beyond-the-stars.movement-controller PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
beyond_the_stars_native_test(beyond-the-stars.surface-navigation surface_navigation_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.surface-incremental surface_incremental_tests.cpp)
foreach(mesh dungeon undulating)
    add_test(NAME beyond-the-stars.surface-incremental.${mesh}
        COMMAND beyond-the-stars.surface-incremental "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${mesh}.obj")
    set_tests_properties(beyond-the-stars.surface-incremental.${mesh} PROPERTIES LABELS "corpus;surface;regression" TIMEOUT 600)
endforeach()
beyond_the_stars_native_test(beyond-the-stars.tactical-navigation tactical_navigation_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.upstream-parity upstream_parity_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.runtime-scalability runtime_scalability_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.query-scheduler query_scheduler_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.query-scheduler-reentrance query_scheduler_reentrance_tests.cpp shutdown)
target_sources(beyond-the-stars.query-scheduler-reentrance PRIVATE src/allocation_failure.cpp)
set_tests_properties(beyond-the-stars.query-scheduler-reentrance PROPERTIES TIMEOUT 15 LABELS "architecture;runtime;regression")
foreach(case IN ITEMS allocation-free admission capacity)
    add_test(NAME beyond-the-stars.query-scheduler-reentrance.${case}
        COMMAND beyond-the-stars.query-scheduler-reentrance ${case})
    set_tests_properties(beyond-the-stars.query-scheduler-reentrance.${case} PROPERTIES TIMEOUT 15 LABELS "architecture;runtime;regression")
endforeach()
beyond_the_stars_native_test(beyond-the-stars.navigator navigator_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.navigation-service navigation_service_tests.cpp)
target_sources(beyond-the-stars.navigation-service PRIVATE src/allocation_failure.cpp)
target_include_directories(beyond-the-stars.navigation-service PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
beyond_the_stars_kernel_test(beyond-the-stars.action-lifecycle action_lifecycle_tests.cpp
    bts_framework bts_foundation bts_world bts_planning bts_motion)
set_tests_properties(beyond-the-stars.action-lifecycle PROPERTIES TIMEOUT 15)
beyond_the_stars_native_test(beyond-the-stars.action-registry-reentrance action_registry_reentrance_tests.cpp action_duplicate)
set_tests_properties(beyond-the-stars.action-registry-reentrance PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
foreach(case IN ITEMS transition_duplicate provider_duplicate action_remove transition_remove provider_remove batch copy release)
    add_test(NAME beyond-the-stars.action-registry-reentrance.${case}
        COMMAND beyond-the-stars.action-registry-reentrance ${case})
    set_tests_properties(beyond-the-stars.action-registry-reentrance.${case} PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
endforeach()
beyond_the_stars_kernel_test(beyond-the-stars.motion-route motion_route_tests.cpp
    bts_framework bts_foundation bts_world bts_planning bts_motion)
beyond_the_stars_native_test(beyond-the-stars.provider-link-motion provider_link_motion_tests.cpp)
target_include_directories(beyond-the-stars.provider-link-motion PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.provider-link-motion PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.provider-link-motion PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
beyond_the_stars_native_test(beyond-the-stars.corridor-view corridor_view_tests.cpp)
target_include_directories(beyond-the-stars.corridor-view PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.corridor-view PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.corridor-view PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
beyond_the_stars_native_test(beyond-the-stars.navigation-engine navigation_engine_tests.cpp)
add_executable(beyond-the-stars.engine-setup engine_setup_tests.cpp)
# An unmanifested executable named "setup" can trigger Windows installer detection (error 740).
# The test only needs the invoking user's rights, including on ARM64 systems without admin access.
if(MINGW)
    enable_language(RC)
    target_sources(beyond-the-stars.engine-setup PRIVATE windows/as_invoker.rc)
    target_include_directories(beyond-the-stars.engine-setup PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/windows")
endif()
target_link_libraries(beyond-the-stars.engine-setup PRIVATE BeyondTheStars::Native)
add_test(NAME beyond-the-stars.engine-setup COMMAND beyond-the-stars.engine-setup
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0")
set_tests_properties(beyond-the-stars.engine-setup PROPERTIES LABELS "api;engine;corpus" TIMEOUT 120)
target_include_directories(beyond-the-stars.navigation-engine PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
beyond_the_stars_native_test(beyond-the-stars.volume-motion volume_motion_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.managed-cache managed_cache_tests.cpp)
add_executable(beyond-the-stars.managed-cache-retirement managed_cache_retirement_tests.cpp src/allocation_failure.cpp)
target_link_libraries(beyond-the-stars.managed-cache-retirement PRIVATE BeyondTheStars::Native)
target_include_directories(beyond-the-stars.managed-cache-retirement PRIVATE include "${PROJECT_SOURCE_DIR}/native/internal")
target_compile_features(beyond-the-stars.managed-cache-retirement PRIVATE cxx_std_20)
foreach(managed_retirement_case IN ITEMS invalidate no-allocation revision capacity reserve resize reclaim global destruction reinsert refill)
    add_test(NAME beyond-the-stars.managed-cache-retirement.${managed_retirement_case}
        COMMAND beyond-the-stars.managed-cache-retirement ${managed_retirement_case})
    set_tests_properties(beyond-the-stars.managed-cache-retirement.${managed_retirement_case} PROPERTIES TIMEOUT 10)
endforeach()

beyond_the_stars_native_test(beyond-the-stars.query-scratch-memory query_scratch_memory_tests.cpp)
target_include_directories(beyond-the-stars.multi-domain PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_include_directories(beyond-the-stars.query-scratch-memory PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
beyond_the_stars_native_test(beyond-the-stars.route-publication route_publication_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.engine-async-publication engine_async_publication_tests.cpp)
target_sources(beyond-the-stars.engine-async-publication PRIVATE src/allocation_failure.cpp)
beyond_the_stars_native_test(beyond-the-stars.engine-scheduler-memory engine_scheduler_memory_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.engine-scheduler-reentrance engine_scheduler_reentrance_tests.cpp all)
target_sources(beyond-the-stars.engine-scheduler-reentrance PRIVATE src/allocation_failure.cpp)
target_include_directories(beyond-the-stars.engine-scheduler-reentrance PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
set_tests_properties(beyond-the-stars.engine-scheduler-reentrance PROPERTIES TIMEOUT 15 LABELS "architecture;runtime;regression")
foreach(case IN ITEMS requests allocation-free admission detached-admission copy-request copy-detached copy-worker)
    add_test(NAME beyond-the-stars.engine-scheduler-reentrance.${case}
        COMMAND beyond-the-stars.engine-scheduler-reentrance ${case})
    set_tests_properties(beyond-the-stars.engine-scheduler-reentrance.${case} PROPERTIES TIMEOUT 15 LABELS "architecture;runtime;regression")
endforeach()
target_sources(beyond-the-stars.engine-scheduler-memory PRIVATE src/allocation_failure.cpp)
target_include_directories(beyond-the-stars.engine-scheduler-memory PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
set_tests_properties(beyond-the-stars.engine-scheduler-memory PROPERTIES TIMEOUT 30)
beyond_the_stars_kernel_test(beyond-the-stars.kinematic-link-builder kinematic_link_builder_tests.cpp
    bts_framework bts_foundation bts_world bts_planning bts_providers)
beyond_the_stars_native_test(beyond-the-stars.path-composition path_composition_tests.cpp)
target_include_directories(beyond-the-stars.path-composition PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_include_directories(beyond-the-stars.managed-cache PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
set_tests_properties(beyond-the-stars.managed-cache PROPERTIES TIMEOUT 15)
beyond_the_stars_native_test(beyond-the-stars.world-state world_state_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.topology topology_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.snapshot-cow snapshot_cow_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.occupancy-delta occupancy_delta_tests.cpp)
target_sources(beyond-the-stars.occupancy-delta PRIVATE src/allocation_failure.cpp)
beyond_the_stars_native_test(beyond-the-stars.volume-query volume_query_tests.cpp)
set_tests_properties(beyond-the-stars.volume-query PROPERTIES TIMEOUT 60)
beyond_the_stars_native_test(beyond-the-stars.production-runtime production_runtime_tests.cpp)
target_link_libraries(beyond-the-stars.production-runtime PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.production-runtime PROPERTIES
    ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
beyond_the_stars_native_test(beyond-the-stars.incremental-topology incremental_topology_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.archive-fuzz archive_fuzz_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.core-api core_api_tests.cpp)
beyond_the_stars_native_test(
    beyond-the-stars.public-contracts public_contracts_tests.cpp)
beyond_the_stars_native_test(
    beyond-the-stars.trajectory-shape trajectory_shape_tests.cpp)
set_tests_properties(beyond-the-stars.trajectory-shape PROPERTIES TIMEOUT 30)
beyond_the_stars_native_test(beyond-the-stars.smoothing smoothing_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.motion-model-api motion_model_api_tests.cpp
    "${PROJECT_BINARY_DIR}/motion-model.csv")
beyond_the_stars_native_test(beyond-the-stars.motion-model-registry-reentrance motion_model_registry_reentrance_tests.cpp duplicate)
set_tests_properties(beyond-the-stars.motion-model-registry-reentrance PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
foreach(case IN ITEMS unregister clear)
    add_test(NAME beyond-the-stars.motion-model-registry-reentrance.${case}
        COMMAND beyond-the-stars.motion-model-registry-reentrance ${case})
    set_tests_properties(beyond-the-stars.motion-model-registry-reentrance.${case} PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
endforeach()
target_link_libraries(beyond-the-stars.motion-model-api PRIVATE BeyondTheStars::CAPI)
target_include_directories(beyond-the-stars.motion-model-api PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
set_tests_properties(beyond-the-stars.motion-model-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
beyond_the_stars_native_test(beyond-the-stars.smoothing-strategy smoothing_strategy_tests.cpp
    "${PROJECT_BINARY_DIR}/smoothing-strategy.csv")
target_link_libraries(beyond-the-stars.smoothing-strategy PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.smoothing-strategy PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
beyond_the_stars_native_test(beyond-the-stars.steering-intent steering_intent_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.dijkstra dijkstra_tests.cpp)
beyond_the_stars_native_test(
    beyond-the-stars.ground-trajectory ground_trajectory_tests.cpp)
beyond_the_stars_native_test(
    beyond-the-stars.spatial-runtime spatial_runtime_tests.cpp)

function(beyond_the_stars_test_plugin target)
    add_library(${target} MODULE plugin_fixture.c)
    target_link_libraries(${target} PRIVATE BeyondTheStars::PluginSDK)
    target_compile_features(${target} PRIVATE c_std_17)
    set_target_properties(${target} PROPERTIES
        C_EXTENSIONS OFF
        PREFIX "")
endfunction()

beyond_the_stars_test_plugin(beyond-the-stars.reference-plugin)
beyond_the_stars_test_plugin(beyond-the-stars.incompatible-plugin)
target_compile_definitions(beyond-the-stars.incompatible-plugin
    PRIVATE BTS_TEST_PLUGIN_INCOMPATIBLE=1)
beyond_the_stars_test_plugin(beyond-the-stars.failing-plugin)
target_compile_definitions(beyond-the-stars.failing-plugin
    PRIVATE BTS_TEST_PLUGIN_FAILING=1)
beyond_the_stars_test_plugin(beyond-the-stars.legacy-plugin)
target_compile_definitions(beyond-the-stars.legacy-plugin
    PRIVATE BTS_TEST_PLUGIN_LEGACY=1)
beyond_the_stars_test_plugin(beyond-the-stars.invalid-capabilities-plugin)
target_compile_definitions(beyond-the-stars.invalid-capabilities-plugin
    PRIVATE BTS_TEST_PLUGIN_INVALID_CAPABILITIES=1)

add_executable(beyond-the-stars.plugin-lifecycle plugin_lifecycle_tests.cpp src/allocation_failure.cpp)
target_link_libraries(beyond-the-stars.plugin-lifecycle PRIVATE BeyondTheStars::Native)
target_include_directories(beyond-the-stars.plugin-lifecycle PRIVATE include)
target_compile_features(beyond-the-stars.plugin-lifecycle PRIVATE cxx_std_20)
add_dependencies(beyond-the-stars.plugin-lifecycle beyond-the-stars.reference-plugin beyond-the-stars.legacy-plugin)
foreach(plugin_lifecycle_case IN ITEMS move sweep persistent)
    add_test(NAME beyond-the-stars.plugin-lifecycle-${plugin_lifecycle_case}
        COMMAND beyond-the-stars.plugin-lifecycle $<TARGET_FILE:beyond-the-stars.reference-plugin> ${plugin_lifecycle_case})
    set_tests_properties(beyond-the-stars.plugin-lifecycle-${plugin_lifecycle_case} PROPERTIES TIMEOUT 30)
endforeach()
add_test(NAME beyond-the-stars.plugin-lifecycle-legacy
    COMMAND beyond-the-stars.plugin-lifecycle $<TARGET_FILE:beyond-the-stars.legacy-plugin> sweep test.fixture-legacy)
set_tests_properties(beyond-the-stars.plugin-lifecycle-legacy PROPERTIES TIMEOUT 30)

add_executable(beyond-the-stars.plugin-host plugin_host_tests.cpp)
target_link_libraries(beyond-the-stars.plugin-host PRIVATE
    BeyondTheStars::Native)
target_compile_features(beyond-the-stars.plugin-host PRIVATE cxx_std_20)
add_dependencies(beyond-the-stars.plugin-host
    beyond-the-stars.reference-plugin
    beyond-the-stars.incompatible-plugin
    beyond-the-stars.failing-plugin
    beyond-the-stars.legacy-plugin)
add_test(NAME beyond-the-stars.plugin-host
    COMMAND beyond-the-stars.plugin-host
        $<TARGET_FILE:beyond-the-stars.reference-plugin>
        $<TARGET_FILE:beyond-the-stars.incompatible-plugin>
        $<TARGET_FILE:beyond-the-stars.failing-plugin>
        $<TARGET_FILE:beyond-the-stars.legacy-plugin>)

add_executable(beyond-the-stars.plugin-query-contract plugin_query_contract_tests.cpp)
target_link_libraries(beyond-the-stars.plugin-query-contract PRIVATE BeyondTheStars::Native)
target_include_directories(beyond-the-stars.plugin-query-contract PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_compile_features(beyond-the-stars.plugin-query-contract PRIVATE cxx_std_20)
add_dependencies(beyond-the-stars.plugin-query-contract beyond-the-stars.legacy-plugin beyond-the-stars.reference-plugin beyond-the-stars.invalid-capabilities-plugin)
add_test(NAME beyond-the-stars.plugin-query-contract
    COMMAND beyond-the-stars.plugin-query-contract
        $<TARGET_FILE:beyond-the-stars.legacy-plugin>
        $<TARGET_FILE:beyond-the-stars.reference-plugin>
        $<TARGET_FILE:beyond-the-stars.invalid-capabilities-plugin>)

function(beyond_the_stars_c_api_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE BeyondTheStars::CAPI)
    set_target_properties(${name} PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
endfunction()

beyond_the_stars_c_api_test(beyond-the-stars.c-api c_api_tests.c)
beyond_the_stars_c_api_test(beyond-the-stars.c-api-motion-policy c_api_motion_policy_tests.c)
beyond_the_stars_c_api_test(beyond-the-stars.c-api-inspection c_api_inspection_tests.c)
beyond_the_stars_c_api_test(beyond-the-stars.c-api-steering c_api_steering_tests.c)
beyond_the_stars_c_api_test(beyond-the-stars.c-api-avoidance c_api_avoidance_tests.c)
beyond_the_stars_c_api_test(beyond-the-stars.c-api-corridor c_api_corridor_tests.c)
beyond_the_stars_c_api_test(beyond-the-stars.c-api-volume-corridor c_api_volume_corridor_tests.c)
beyond_the_stars_c_api_test(beyond-the-stars.c-api-guided-links c_api_guided_links_tests.c)
beyond_the_stars_c_api_test(beyond-the-stars.c-api-engine-memory c_api_engine_memory_tests.c)
beyond_the_stars_c_api_test(beyond-the-stars.c-api-prepared-reservations c_api_prepared_reservations_tests.c)
beyond_the_stars_native_test(beyond-the-stars.c-api-exceptions c_api_exceptions_tests.cpp)
# This transport framework must link without Engine, providers or the aggregate native library.
add_executable(beyond-the-stars.ffi-transport ffi_transport_tests.cpp
    "${PROJECT_SOURCE_DIR}/native/src/ffi/framework/transport/error_boundary.cpp")
target_link_libraries(beyond-the-stars.ffi-transport PRIVATE bts_contracts Threads::Threads)
target_include_directories(beyond-the-stars.ffi-transport PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
add_test(NAME beyond-the-stars.ffi-transport COMMAND beyond-the-stars.ffi-transport)
set_tests_properties(beyond-the-stars.ffi-transport PROPERTIES LABELS "architecture;kernel")
# Use the actual compiled ABI objects so scalar allocation injection also reaches the boundary
# on Windows, where replacement new in an executable does not interpose a separate DLL.
target_sources(beyond-the-stars.c-api-exceptions PRIVATE
    $<TARGET_OBJECTS:bts_c_api> src/allocation_failure.cpp)
target_include_directories(beyond-the-stars.c-api-exceptions PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
beyond_the_stars_c_api_test(beyond-the-stars.c-api-ground-lod c_api_ground_lod_tests.c)

add_executable(beyond-the-stars.c-api-v1-consumer c_api_v1_consumer.c)
target_include_directories(beyond-the-stars.c-api-v1-consumer BEFORE PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/compat/v1")
target_link_libraries(beyond-the-stars.c-api-v1-consumer PRIVATE BeyondTheStars::CAPI)
set_target_properties(beyond-the-stars.c-api-v1-consumer PROPERTIES LINKER_LANGUAGE CXX)
add_test(NAME beyond-the-stars.c-api-v1-consumer
    COMMAND beyond-the-stars.c-api-v1-consumer)
set_tests_properties(beyond-the-stars.c-api-v1-consumer PROPERTIES
    ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

add_executable(beyond-the-stars.java-abi-layout java_abi_layout.cpp)
target_link_libraries(beyond-the-stars.java-abi-layout PRIVATE BeyondTheStars::PluginSDK BeyondTheStars::Native)
target_compile_features(beyond-the-stars.java-abi-layout PRIVATE cxx_std_20)
target_include_directories(beyond-the-stars.java-abi-layout PRIVATE
    "${PROJECT_SOURCE_DIR}/native/internal" "${CMAKE_CURRENT_SOURCE_DIR}/include")
add_test(NAME beyond-the-stars.java-abi-layout
    COMMAND beyond-the-stars.java-abi-layout)
add_test(NAME beyond-the-stars.c-api-v1-7-layout
    COMMAND "${CMAKE_COMMAND}"
        "-DTOOL=$<TARGET_FILE:beyond-the-stars.java-abi-layout>"
        "-DBASELINE=${CMAKE_CURRENT_SOURCE_DIR}/../abi/native_api_1_7.layout"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../cmake/check_abi_layout.cmake")

add_executable(beyond-the-stars.c-api-signatures c_api_signature_tests.cpp)
target_link_libraries(beyond-the-stars.c-api-signatures PRIVATE BeyondTheStars::PluginSDK)
target_compile_features(beyond-the-stars.c-api-signatures PRIVATE cxx_std_20)
add_test(NAME beyond-the-stars.c-api-signatures COMMAND beyond-the-stars.c-api-signatures)

if(WIN32 AND CMAKE_OBJDUMP)
    add_test(NAME beyond-the-stars.c-api-exports
        COMMAND "${CMAKE_COMMAND}"
            "-DLIBRARY=$<TARGET_FILE:beyond_the_stars_c>"
            "-DSYMBOL_TOOL=${CMAKE_OBJDUMP}"
            -DSYMBOL_TOOL_MODE=pe-objdump
            "-DBASELINE=${CMAKE_CURRENT_SOURCE_DIR}/../abi/native_api_1.exports"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/../cmake/check_abi_exports.cmake")
elseif(CMAKE_NM)
    add_test(NAME beyond-the-stars.c-api-exports
        COMMAND "${CMAKE_COMMAND}"
            "-DLIBRARY=$<TARGET_FILE:beyond_the_stars_c>"
            "-DSYMBOL_TOOL=${CMAKE_NM}"
            -DSYMBOL_TOOL_MODE=nm
            "-DBASELINE=${CMAKE_CURRENT_SOURCE_DIR}/../abi/native_api_1.exports"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/../cmake/check_abi_exports.cmake")
endif()

if(BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
    beyond_the_stars_native_test(beyond-the-stars.avoidance avoidance_tests.cpp)
endif()

if(BEYONDTHESTARS_NATIVE_ENABLE_GROUND)
    add_executable(beyond-the-stars.retained-load retained_load_tests.cpp ../benchmarks/allocation_probe.cpp)
    add_executable(beyond-the-stars.compute-corpus compute_corpus_tests.cpp)
    add_executable(beyond-the-stars.cbs-physical-corpus cbs_physical_corpus_tests.cpp)
    target_link_libraries(beyond-the-stars.cbs-physical-corpus PRIVATE BeyondTheStars::Native beyond_the_stars_test_support)
    add_test(NAME beyond-the-stars.cbs-physical-corpus.dungeon
        COMMAND beyond-the-stars.cbs-physical-corpus "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" 12 "${PROJECT_BINARY_DIR}/cbs-dungeon.csv")
    add_test(NAME beyond-the-stars.cbs-physical-corpus.undulating
        COMMAND beyond-the-stars.cbs-physical-corpus "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/undulating.obj" 14 "${PROJECT_BINARY_DIR}/cbs-undulating.csv")
    set_tests_properties(beyond-the-stars.cbs-physical-corpus.dungeon beyond-the-stars.cbs-physical-corpus.undulating
        PROPERTIES LABELS "coordination;corpus;regression" TIMEOUT 300)
    foreach(corpus IN ITEMS dungeon undulating)
        if(corpus STREQUAL "dungeon")
            set(corpus_pair 12)
        else()
            set(corpus_pair 14)
        endif()
        foreach(group IN ITEMS 2 4 8 16)
            add_test(NAME beyond-the-stars.cbs-physical-catalog.${corpus}-${group}
                COMMAND beyond-the-stars.cbs-physical-corpus
                    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
                    "${corpus_pair}" "${PROJECT_BINARY_DIR}/cbs-${corpus}-catalog-${group}.csv" "${group}")
            set_tests_properties(beyond-the-stars.cbs-physical-catalog.${corpus}-${group}
                PROPERTIES LABELS "coordination;corpus;regression;scale" TIMEOUT 300)
        endforeach()
    endforeach()
    target_link_libraries(beyond-the-stars.compute-corpus PRIVATE BeyondTheStars::Native)
    foreach(corpus IN ITEMS dungeon undulating)
        add_test(NAME beyond-the-stars.compute-corpus.${corpus}
            COMMAND beyond-the-stars.compute-corpus
                "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
                "${PROJECT_BINARY_DIR}/compute-${corpus}-cpu.csv"
                "${PROJECT_BINARY_DIR}/compute-field-${corpus}-cpu.csv")
        set_tests_properties(beyond-the-stars.compute-corpus.${corpus} PROPERTIES LABELS "compute;corpus;regression" TIMEOUT 180)
        if(BEYONDTHESTARS_NATIVE_ENABLE_VULKAN)
            add_test(NAME beyond-the-stars.compute-corpus-gpu.${corpus}
                COMMAND beyond-the-stars.compute-corpus
                    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
                    "${PROJECT_BINARY_DIR}/compute-${corpus}-gpu.csv"
                    "${PROJECT_BINARY_DIR}/compute-field-${corpus}-gpu.csv" vulkan)
            set_tests_properties(beyond-the-stars.compute-corpus-gpu.${corpus} PROPERTIES LABELS "gpu;compute;corpus;regression" TIMEOUT 180)
        endif()
    endforeach()
    target_link_libraries(beyond-the-stars.retained-load PRIVATE BeyondTheStars::Native)
    foreach(corpus dungeon undulating)
        add_test(NAME beyond-the-stars.retained-load.${corpus}
            COMMAND beyond-the-stars.retained-load
                "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
                "${PROJECT_BINARY_DIR}/retained-load-${corpus}.csv" 64)
        set_tests_properties(beyond-the-stars.retained-load.${corpus} PROPERTIES
            LABELS "corpus;regression;profiling" TIMEOUT 240 RUN_SERIAL TRUE)
    endforeach()
    beyond_the_stars_native_test(beyond-the-stars.ground-incremental ground_incremental_tests.cpp)
    foreach(mesh dungeon undulating)
        add_test(NAME beyond-the-stars.ground-incremental.${mesh}
            COMMAND beyond-the-stars.ground-incremental "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${mesh}.obj")
        set_tests_properties(beyond-the-stars.ground-incremental.${mesh} PROPERTIES LABELS "corpus;ground;regression" TIMEOUT 600)
    endforeach()
    beyond_the_stars_native_test(beyond-the-stars.ground-publication-failure ground_publication_failure_tests.cpp)
    beyond_the_stars_native_test(beyond-the-stars.ground-build-ownership ground_build_ownership_tests.cpp)
    target_include_directories(beyond-the-stars.ground-build-ownership PRIVATE
        "${PROJECT_SOURCE_DIR}/native/internal/beyond_the_stars/navigation/ground/query")
    beyond_the_stars_native_test(beyond-the-stars.ground-traversal-memory ground_traversal_memory_tests.cpp)
    target_include_directories(beyond-the-stars.ground-traversal-memory PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
    beyond_the_stars_native_test(beyond-the-stars.engine-ground-memory engine_ground_memory_tests.cpp)
    beyond_the_stars_native_test(beyond-the-stars.ground ground_tests.cpp)
    target_include_directories(beyond-the-stars.ground PRIVATE
        "${PROJECT_SOURCE_DIR}/native/internal/beyond_the_stars/navigation/ground/query")
    beyond_the_stars_native_test(beyond-the-stars.ground-streaming ground_streaming_tests.cpp)
    beyond_the_stars_native_test(beyond-the-stars.ground-path-support ground_path_support_tests.cpp)
    beyond_the_stars_native_test(beyond-the-stars.ground-streaming-actions ground_streaming_action_tests.cpp)
    beyond_the_stars_native_test(beyond-the-stars.ground-obstacle-visual ground_obstacle_visual_tests.cpp)
    if(BEYONDTHESTARS_NATIVE_VISUAL_EVIDENCE)
        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        execute_process(COMMAND "${Python3_EXECUTABLE}" -c "import matplotlib, numpy"
            RESULT_VARIABLE visual_dependencies_result OUTPUT_QUIET ERROR_QUIET)
        if(NOT visual_dependencies_result EQUAL 0)
            message(FATAL_ERROR
                "Visual evidence needs matplotlib and numpy: ${Python3_EXECUTABLE} -m pip install -r ${PROJECT_SOURCE_DIR}/tools/visualization/requirements.txt")
        endif()
        set(visual_evidence_command "${Python3_EXECUTABLE}"
            "${PROJECT_SOURCE_DIR}/tools/visualization/run_obstacle_evidence.py"
            --executable "$<TARGET_FILE:beyond-the-stars.ground-obstacle-visual>"
            --trajectory-executable "$<TARGET_FILE:beyond-the-stars.ground-trajectory>"
            --output "${PROJECT_BINARY_DIR}/visual-evidence/$<CONFIG>"
            --configuration "$<CONFIG>")
        add_test(NAME beyond-the-stars.ground-obstacle-images COMMAND ${visual_evidence_command})
        set_tests_properties(beyond-the-stars.ground-obstacle-images PROPERTIES
            LABELS "ground;visual" TIMEOUT 360)
        add_custom_target(beyond-the-stars.visual-evidence
            COMMAND ${visual_evidence_command}
            DEPENDS beyond-the-stars.ground-obstacle-visual beyond-the-stars.ground-trajectory
            USES_TERMINAL VERBATIM)
    endif()
    set_tests_properties(beyond-the-stars.ground-streaming-actions PROPERTIES TIMEOUT 600)
    # The external oracle must use the reviewed upstream bytes on every host.
    set(recast_corpus "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0")
    file(READ "${recast_corpus}/manifest.json" recast_manifest)
    string(JSON recast_file_count LENGTH "${recast_manifest}" files)
    math(EXPR recast_last_file "${recast_file_count} - 1")
    foreach(index RANGE 0 ${recast_last_file})
        string(JSON upstream_path GET "${recast_manifest}" files ${index} path)
        string(JSON expected_hash GET "${recast_manifest}" files ${index} sha256)
        get_filename_component(corpus_filename "${upstream_path}" NAME)
        file(SHA256 "${recast_corpus}/${corpus_filename}" actual_hash)
        if(NOT actual_hash STREQUAL expected_hash)
            message(FATAL_ERROR "Recast corpus checksum mismatch: ${corpus_filename}")
        endif()
    endforeach()
    add_executable(beyond-the-stars.ground-corpus ground_corpus_tests.cpp)
    target_link_libraries(beyond-the-stars.ground-corpus PRIVATE BeyondTheStars::Native)
    add_executable(beyond-the-stars.ground-regions ground_region_tests.cpp)
    target_link_libraries(beyond-the-stars.ground-regions PRIVATE BeyondTheStars::Native)
    target_include_directories(beyond-the-stars.ground-regions PRIVATE
        "${PROJECT_SOURCE_DIR}/native/internal/beyond_the_stars/navigation/ground/build")
    foreach(mesh dungeon nav_test undulating)
        add_test(NAME beyond-the-stars.residency-corpus.${mesh}
            COMMAND beyond-the-stars.residency "${recast_corpus}/${mesh}.obj")
        set_tests_properties(beyond-the-stars.residency-corpus.${mesh} PROPERTIES
            LABELS "corpus;residency" TIMEOUT 600)
        add_test(NAME beyond-the-stars.ground-regions.${mesh}
            COMMAND beyond-the-stars.ground-regions "${recast_corpus}/${mesh}.obj")
        set_tests_properties(beyond-the-stars.ground-regions.${mesh} PROPERTIES
            LABELS "corpus;ground" TIMEOUT 600)
    endforeach()
    add_test(NAME beyond-the-stars.ground-corpus.dungeon
        COMMAND beyond-the-stars.ground-corpus
            "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" 64)
    set_tests_properties(beyond-the-stars.ground-corpus.dungeon PROPERTIES
            LABELS "corpus;ground" TIMEOUT 600)
    # Seed 42, pair 11 descends into a tight rounded bend. Both directions start on the
    # projected navigation surface; original off-support input refusals remain in ground-corpus.
    add_test(NAME beyond-the-stars.ground-motion-corpus
        COMMAND beyond-the-stars.ground-corpus
            "${recast_corpus}/dungeon.obj" 12 walk 42 "" --audit-motion)
    set_tests_properties(beyond-the-stars.ground-motion-corpus PROPERTIES
        LABELS "corpus;ground;motion" TIMEOUT 120)
    # Seed 42, pair 13 starts on a nonplanar polygon boundary. The previous funnel height
    # caused an artificial vertical discontinuity; keep both traversal modes in regression.
    foreach(mode walk links)
        add_test(NAME beyond-the-stars.ground-corpus.undulating-${mode}
            COMMAND beyond-the-stars.ground-corpus
                "${recast_corpus}/undulating.obj" 14 "${mode}" 42)
        set_tests_properties(beyond-the-stars.ground-corpus.undulating-${mode} PROPERTIES
            LABELS "corpus;ground" TIMEOUT 600)
    endforeach()
    beyond_the_stars_native_test(beyond-the-stars.ground-refinement-cache ground_refinement_cache_tests.cpp)
    target_include_directories(beyond-the-stars.ground-refinement-cache PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
    set_tests_properties(beyond-the-stars.ground-refinement-cache PROPERTIES TIMEOUT 30)
    beyond_the_stars_kernel_test(beyond-the-stars.ground-portals ground_portal_tests.cpp
        bts_framework bts_foundation bts_world bts_planning bts_ground bts_ground_detail)
    target_include_directories(beyond-the-stars.ground-portals PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
    beyond_the_stars_native_test(beyond-the-stars.ground-contours ground_contour_tests.cpp)
    beyond_the_stars_native_test(beyond-the-stars.ground-vectors ground_vector_tests.cpp)
    beyond_the_stars_native_test(beyond-the-stars.packed-masks packed_masks_tests.cpp)
    target_include_directories(beyond-the-stars.packed-masks PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
    target_include_directories(beyond-the-stars.ground-vectors PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
    target_include_directories(beyond-the-stars.ground-contours PRIVATE
        "${PROJECT_SOURCE_DIR}/native/internal/beyond_the_stars/navigation/ground/build")
endif()

bts_enable_directory_owned_warnings()
bts_enable_directory_clang_tidy()

beyond_the_stars_native_test(beyond-the-stars.provider-host-api provider_host_api_tests.cpp)
target_link_libraries(beyond-the-stars.provider-host-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.provider-host-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.planner-host-api planner_host_api_tests.cpp)
target_link_libraries(beyond-the-stars.planner-host-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.planner-host-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.query-services query_services_tests.cpp)
target_include_directories(beyond-the-stars.query-services PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")

beyond_the_stars_native_test(beyond-the-stars.path-transfer path_transfer_tests.cpp)
target_include_directories(beyond-the-stars.path-transfer PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.path-transfer PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.path-transfer PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.query-observer query_observer_tests.cpp)
target_link_libraries(beyond-the-stars.query-observer PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.query-observer PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.query-pipeline-api query_pipeline_api_tests.cpp)
target_link_libraries(beyond-the-stars.query-pipeline-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.query-pipeline-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.events-api events_api_tests.cpp)
target_include_directories(beyond-the-stars.events-api PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.events-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.events-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.path-data path_data_tests.cpp)
target_include_directories(beyond-the-stars.path-data PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.path-data PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.path-data PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.streaming-api streaming_api_tests.cpp)
beyond_the_stars_native_test(beyond-the-stars.surface-streaming-api surface_streaming_api_tests.cpp)
target_link_libraries(beyond-the-stars.surface-streaming-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.surface-streaming-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
target_link_libraries(beyond-the-stars.streaming-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.streaming-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.archive-api archive_api_tests.cpp)
target_link_libraries(beyond-the-stars.archive-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.archive-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.connectivity-api connectivity_api_tests.cpp)
target_link_libraries(beyond-the-stars.connectivity-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.connectivity-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.immutable-provider-api immutable_provider_api_tests.cpp)
target_link_libraries(beyond-the-stars.immutable-provider-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.immutable-provider-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.resolution-api resolution_api_tests.cpp)
target_link_libraries(beyond-the-stars.resolution-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.resolution-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.modifier-api modifier_api_tests.cpp)
target_link_libraries(beyond-the-stars.modifier-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.modifier-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.provider-services provider_services_tests.cpp)
target_include_directories(beyond-the-stars.provider-services PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.provider-services PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.provider-services PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.semantic-api semantic_api_tests.cpp)
target_include_directories(beyond-the-stars.semantic-api PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.semantic-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.semantic-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.spatial-api spatial_api_tests.cpp)
target_include_directories(beyond-the-stars.spatial-api PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.spatial-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.spatial-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.raycast-api raycast_api_tests.cpp)
target_include_directories(beyond-the-stars.raycast-api PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.raycast-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.raycast-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.post-process-api post_process_api_tests.cpp)
target_include_directories(beyond-the-stars.post-process-api PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.post-process-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.post-process-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.reachability-contracts reachability_contract_tests.cpp)
add_test(NAME beyond-the-stars.reachability-sampling COMMAND beyond-the-stars.reachability-contracts sampling)
set_tests_properties(beyond-the-stars.reachability-sampling PROPERTIES TIMEOUT 5)

beyond_the_stars_native_test(beyond-the-stars.reachability-api reachability_api_tests.cpp)
target_include_directories(beyond-the-stars.reachability-api PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.reachability-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.reachability-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.tactical-api tactical_api_tests.cpp)
target_include_directories(beyond-the-stars.tactical-api PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.tactical-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.tactical-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.replan-api replan_api_tests.cpp)
target_include_directories(beyond-the-stars.replan-api PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.replan-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.replan-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.occlusion-api occlusion_api_tests.cpp)
target_link_libraries(beyond-the-stars.occlusion-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.occlusion-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")
beyond_the_stars_native_test(beyond-the-stars.tracker-api tracker_api_tests.cpp)
target_include_directories(beyond-the-stars.tracker-api PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.tracker-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.tracker-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.navigator-api navigator_api_tests.cpp)
target_include_directories(beyond-the-stars.navigator-api PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(beyond-the-stars.navigator-api PRIVATE BeyondTheStars::CAPI)
set_tests_properties(beyond-the-stars.navigator-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:beyond_the_stars_c>")

beyond_the_stars_native_test(beyond-the-stars.engine-action-execution engine_action_execution_tests.cpp)
