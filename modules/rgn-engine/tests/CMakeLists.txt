add_library(rgn_test_support STATIC
    src/navigation_path_test.cpp
    src/navigation_raycaster_test.cpp
    src/navigation_test_volume.cpp)
target_link_libraries(rgn_test_support
    PUBLIC RGN::Native)
target_include_directories(rgn_test_support
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
           "${PROJECT_SOURCE_DIR}/tools/scene")
target_compile_features(rgn_test_support PUBLIC cxx_std_20)

function(rgn_native_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE
        RGN::Native
        rgn_test_support)
    add_test(NAME ${name} COMMAND ${name} ${ARGN})
endfunction()

# No aggregate product or test-support archive: the linker must prove that these kernels do not
# reach back into concrete providers or Engine, even when those features are enabled in the build.
function(rgn_kernel_test name source)
    add_executable(${name} ${source})
    foreach(module IN LISTS ARGN)
        target_sources(${name} PRIVATE $<TARGET_OBJECTS:${module}>)
    endforeach()
    target_link_libraries(${name} PRIVATE rgn_contracts Threads::Threads ${CMAKE_DL_LIBS})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES LABELS "architecture;kernel")
endfunction()

rgn_kernel_test(rgn.framework framework_tests.cpp rgn_framework)
rgn_kernel_test(rgn.binary32-affine binary32_affine_tests.cpp rgn_framework)
rgn_kernel_test(rgn.binary32-plane binary32_plane_tests.cpp rgn_framework)
target_include_directories(rgn.binary32-plane PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_kernel_test(rgn.kinematic-position kinematic_position_tests.cpp rgn_framework rgn_foundation)
rgn_kernel_test(rgn.vector-norm vector_norm_tests.cpp rgn_framework rgn_foundation)
rgn_kernel_test(rgn.float-lattice float_lattice_tests.cpp rgn_foundation)
foreach(target IN ITEMS rgn.binary32-affine rgn.kinematic-position rgn.float-lattice)
    target_include_directories(${target} PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
endforeach()
rgn_kernel_test(rgn.indexed-adjacency indexed_adjacency_tests.cpp rgn_framework)
target_include_directories(rgn.indexed-adjacency PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_sources(rgn.framework PRIVATE framework_compatibility_tests.cpp)
target_include_directories(rgn.framework PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")

rgn_native_test(rgn.inspection inspection_tests.cpp)
rgn_native_test(rgn.voxel-clearance voxel_clearance_tests.cpp)
target_include_directories(rgn.voxel-clearance PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.voxel-row-masks voxel_row_masks_tests.cpp)
target_include_directories(rgn.voxel-row-masks PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.playback-schedule playback_schedule_tests.cpp "${PROJECT_BINARY_DIR}")
rgn_native_test(rgn.multi-domain-cost multi_domain_cost_tests.cpp)
rgn_kernel_test(rgn.multi-domain-pruning multi_domain_pruning_tests.cpp
    rgn_framework rgn_foundation rgn_world rgn_planning)
rgn_native_test(rgn.formation formation_tests.cpp
    "${PROJECT_BINARY_DIR}/formation-layouts.csv")
target_sources(rgn.formation PRIVATE src/allocation_failure.cpp)
add_executable(rgn.formation-corpus formation_corpus_tests.cpp)
target_link_libraries(rgn.formation-corpus PRIVATE RGN::Native)
foreach(corpus dungeon undulating)
    add_test(NAME rgn.formation.${corpus}
        COMMAND rgn.formation-corpus
            "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
            "${PROJECT_BINARY_DIR}/formation-${corpus}.csv")
    set_tests_properties(rgn.formation.${corpus} PROPERTIES
        LABELS "corpus;regression;formation" TIMEOUT 180)
endforeach()
rgn_native_test(rgn.formation-api formation_api_tests.cpp)
target_link_libraries(rgn.formation-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.formation-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
rgn_native_test(rgn.mapf mapf_tests.cpp)
rgn_native_test(rgn.mapf-api mapf_api_tests.cpp)
target_link_libraries(rgn.mapf-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.mapf-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
foreach(corpus dungeon undulating)
    add_test(NAME rgn.mapf.${corpus}
        COMMAND rgn.mapf
            "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
            "${PROJECT_BINARY_DIR}/mapf-${corpus}.csv")
    set_tests_properties(rgn.mapf.${corpus} PROPERTIES LABELS "regression;corpus" TIMEOUT 180)
endforeach()

rgn_native_test(rgn.domain-incremental domain_incremental_tests.cpp)
rgn_native_test(rgn.provider-incremental provider_incremental_tests.cpp)
rgn_native_test(rgn.provider-incremental-control provider_incremental_control_tests.cpp)
target_sources(rgn.provider-incremental-control PRIVATE src/allocation_failure.cpp)

add_executable(rgn.provider-incremental-corpus provider_incremental_corpus_tests.cpp)
target_link_libraries(rgn.provider-incremental-corpus PRIVATE RGN::Native)
foreach(corpus dungeon undulating)
    add_test(NAME rgn.provider-incremental.${corpus}
        COMMAND rgn.provider-incremental-corpus
            "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
            "${PROJECT_BINARY_DIR}/provider-incremental-${corpus}.csv")
    set_tests_properties(rgn.provider-incremental.${corpus} PROPERTIES
        LABELS "corpus;regression" TIMEOUT 180)
endforeach()
rgn_kernel_test(rgn.incremental-kernel incremental_kernel_tests.cpp rgn_framework)
target_include_directories(rgn.incremental-kernel PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.incremental incremental_tests.cpp)
rgn_native_test(rgn.stationary-ground-guidance stationary_ground_guidance_tests.cpp)
target_include_directories(rgn.stationary-ground-guidance PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.deferred-visibility deferred_visibility_tests.cpp)
target_include_directories(rgn.deferred-visibility PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.incremental-execution incremental_execution_tests.cpp)
target_include_directories(rgn.incremental-execution PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_sources(rgn.incremental-execution PRIVATE src/allocation_failure.cpp)

target_include_directories(rgn.incremental PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
foreach(corpus dungeon undulating)
    add_test(NAME rgn.incremental.${corpus}
        COMMAND rgn.incremental
            "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
            "${PROJECT_BINARY_DIR}/incremental-${corpus}.csv")
    set_tests_properties(rgn.incremental.${corpus} PROPERTIES LABELS "regression;corpus")
endforeach()
rgn_native_test(rgn.coordination coordination_tests.cpp "${PROJECT_BINARY_DIR}/coordination.csv")
rgn_native_test(rgn.traffic-collection traffic_collection_tests.cpp)
rgn_native_test(rgn.traffic-arbitration traffic_arbitration_tests.cpp
    "${PROJECT_BINARY_DIR}/traffic-arbitration.csv")
rgn_native_test(rgn.reserved-traffic reserved_traffic_tests.cpp)
target_include_directories(rgn.reserved-traffic PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.reservation-batch reservation_batch_tests.cpp)
rgn_native_test(rgn.cbs-reservations cbs_reservations_tests.cpp "${PROJECT_BINARY_DIR}/cbs-reservations.csv")
target_sources(rgn.cbs-reservations PRIVATE src/allocation_failure.cpp)
target_include_directories(rgn.cbs-reservations PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.moving-formation moving_formation_tests.cpp)
rgn_native_test(rgn.moving-deformation moving_deformation_tests.cpp)
rgn_native_test(rgn.moving-execution moving_execution_tests.cpp)
target_include_directories(rgn.moving-execution PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_include_directories(rgn.moving-deformation PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.moving-metric moving_metric_tests.cpp)
target_include_directories(rgn.moving-metric PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.moving-restoration moving_restoration_tests.cpp)
target_include_directories(rgn.moving-restoration PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.moving-formation-extent moving_formation_extent_tests.cpp)
rgn_native_test(rgn.moving-separation moving_separation_tests.cpp)
target_include_directories(rgn.moving-separation PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_include_directories(rgn.moving-formation-extent PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.engine-moving-formation engine_moving_formation_tests.cpp)
add_executable(rgn.engine-formation-observation engine_formation_observation_tests.cpp)
target_link_libraries(rgn.engine-formation-observation PRIVATE RGN::Native)
foreach(case IN ITEMS prepare update)
    add_test(NAME rgn.engine-formation-observation.${case}
        COMMAND rgn.engine-formation-observation ${case})
    set_tests_properties(rgn.engine-formation-observation.${case}
        PROPERTIES LABELS "engine;coordination;regression" TIMEOUT 10)
endforeach()
rgn_native_test(rgn.cbs-catalog cbs_catalog_tests.cpp)
rgn_native_test(rgn.cbs-catalog-engine cbs_catalog_engine_tests.cpp)
target_include_directories(rgn.cbs-catalog-engine PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.reservation-catalog-acquisition reservation_catalog_acquisition_tests.cpp)
rgn_native_test(rgn.reservation-catalog-forecast reservation_catalog_forecast_tests.cpp)
foreach(target rgn.reservation-catalog-acquisition rgn.reservation-catalog-forecast)
    target_include_directories(${target} PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
endforeach()
rgn_native_test(rgn.reservation-arrival-layout reservation_arrival_layout_tests.cpp)
rgn_native_test(rgn.arrival-placement-api arrival_placement_api_tests.cpp)
rgn_native_test(rgn.rested-arrivals rested_arrival_tests.cpp)
target_sources(rgn.arrival-placement-api PRIVATE $<TARGET_OBJECTS:rgn_c_api>)
rgn_native_test(rgn.arrival-layout-api arrival_layout_api_tests.cpp)
target_sources(rgn.arrival-layout-api PRIVATE $<TARGET_OBJECTS:rgn_c_api>)
set(arrival_layout_cases "${PROJECT_SOURCE_DIR}/modules/rgn-java/src/test/resources/arrival-layout.csv")
rgn_native_test(rgn.arrival-layout-corpus arrival_layout_corpus_tests.cpp "${arrival_layout_cases}")
target_sources(rgn.arrival-layout-corpus PRIVATE $<TARGET_OBJECTS:rgn_c_api>)

target_include_directories(rgn.reservation-arrival-layout PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.cbs-bounded-optimality cbs_bounded_optimality_tests.cpp 1)
target_include_directories(rgn.cbs-bounded-optimality PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.cbs-bounded-optimality
    PROPERTIES LABELS "coordination;regression" TIMEOUT 120)
foreach(factor IN ITEMS 1.25 2)
    add_test(NAME rgn.cbs-bounded-optimality.${factor} COMMAND rgn.cbs-bounded-optimality ${factor})
    set_tests_properties(rgn.cbs-bounded-optimality.${factor}
        PROPERTIES LABELS "coordination;regression" TIMEOUT 120)
endforeach()
rgn_native_test(rgn.cbs-occupancy cbs_occupancy_tests.cpp)
target_sources(rgn.cbs-occupancy PRIVATE spatial_pressure_contract_tests.cpp)
target_include_directories(rgn.cbs-occupancy PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.cbs-catalog PROPERTIES LABELS "coordination;motion;regression" TIMEOUT 120)
foreach(case IN ITEMS domain-contracts optimality-fixed optimality-catalog optimality-wide trajectory-index spatial-bounds witness-hint contact-band difference-bounds conflict-rank)
    string(REPLACE "-" "_" source_case "${case}")
    if(case STREQUAL "domain-contracts")
        set(source_case domain_contract)
    endif()
    rgn_native_test(rgn.cbs-${case} cbs_${source_case}_tests.cpp)
    target_include_directories(rgn.cbs-${case} PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    set_tests_properties(rgn.cbs-${case} PROPERTIES LABELS "coordination;regression" TIMEOUT 120)
endforeach()
rgn_native_test(rgn.compute compute_tests.cpp)
target_sources(rgn.cbs-domain-contracts PRIVATE cbs_pair_cost_support_tests.cpp cbs_search_contract_tests.cpp cbs_budget_contract_tests.cpp)
rgn_native_test(rgn.cbs-domain-composition cbs_domain_composition_tests.cpp)
target_sources(rgn.cbs-domain-composition PRIVATE cbs_matrix_update_tests.cpp)
target_include_directories(rgn.cbs-domain-composition PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.cbs-domain-composition PROPERTIES LABELS "architecture;coordination;regression")
rgn_native_test(rgn.cbs-minimal-composition cbs_minimal_composition_tests.cpp)
target_include_directories(rgn.cbs-minimal-composition PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.cbs-minimal-composition PROPERTIES LABELS "architecture;coordination;regression")
rgn_native_test(rgn.volume-capture volume_capture_tests.cpp)
rgn_native_test(rgn.velocity-envelope velocity_envelope_tests.cpp)
if(RGN_NATIVE_ENABLE_AVOIDANCE)
    rgn_native_test(rgn.reachable-velocity reachable_velocity_tests.cpp)
    target_include_directories(rgn.reachable-velocity PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    rgn_native_test(rgn.physical-avoidance physical_avoidance_tests.cpp)
    target_include_directories(rgn.physical-avoidance PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    rgn_native_test(rgn.orca-intent orca_intent_tests.cpp)
    target_include_directories(rgn.orca-intent PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    rgn_native_test(rgn.physical-intents physical_intent_tests.cpp)
    rgn_native_test(rgn.intent-projection intent_projection_tests.cpp)
    target_include_directories(rgn.intent-projection PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    target_sources(rgn.physical-intents PRIVATE
        physical_arrival_tests.cpp
        physical_detour_tests.cpp
        physical_terrain_detour_tests.cpp)
    target_sources(rgn.physical-intents PRIVATE physical_stationary_intent_tests.cpp)
    target_include_directories(rgn.physical-intents PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    rgn_native_test(rgn.intent-preparation intent_preparation_tests.cpp)
    rgn_native_test(rgn.intent-controller-capture intent_controller_capture_tests.cpp)
    rgn_native_test(rgn.intent-forecast-replacement intent_forecast_replacement_tests.cpp)
    rgn_native_test(rgn.intent-progress intent_progress_tests.cpp)
    target_include_directories(rgn.intent-progress PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    set_tests_properties(rgn.intent-progress PROPERTIES LABELS "avoidance;regression" TIMEOUT 60)
    target_include_directories(rgn.intent-forecast-replacement PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    set_tests_properties(rgn.intent-forecast-replacement PROPERTIES LABELS "avoidance;memory;regression" TIMEOUT 30)
    target_include_directories(rgn.intent-controller-capture PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    set_tests_properties(rgn.intent-controller-capture PROPERTIES LABELS "avoidance;memory;regression" TIMEOUT 30)
    target_include_directories(rgn.intent-preparation PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    set_tests_properties(rgn.intent-preparation PROPERTIES LABELS "avoidance;async;regression" TIMEOUT 30)
    rgn_native_test(rgn.prepared-avoidance-api prepared_avoidance_api_tests.cpp)
    target_include_directories(rgn.prepared-avoidance-api PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    target_link_libraries(rgn.prepared-avoidance-api PRIVATE RGN::CAPI)
    set_tests_properties(rgn.prepared-avoidance-api PROPERTIES LABELS "avoidance;async;ffi;regression" TIMEOUT 15
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
    rgn_native_test(rgn.avoidance-nominal-support-api avoidance_nominal_support_api_tests.cpp
        "${PROJECT_SOURCE_DIR}/modules/rgn-java/src/test/resources/nominal-intent-support.csv")
    target_link_libraries(rgn.avoidance-nominal-support-api PRIVATE RGN::CAPI)
    set_tests_properties(rgn.avoidance-nominal-support-api PROPERTIES LABELS "avoidance;ffi;regression" TIMEOUT 30
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
endif()
rgn_native_test(rgn.avoidance-capability avoidance_capability_tests.cpp)
set_tests_properties(rgn.avoidance-capability PROPERTIES LABELS "architecture;motion;regression")
rgn_native_test(rgn.volume-registry-reentrance volume_registry_reentrance_tests.cpp remove)
set_tests_properties(rgn.volume-registry-reentrance PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
foreach(case IN ITEMS clear publish retained refused)
    add_test(NAME rgn.volume-registry-reentrance.${case}
        COMMAND rgn.volume-registry-reentrance ${case})
    set_tests_properties(rgn.volume-registry-reentrance.${case} PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
endforeach()
target_include_directories(rgn.velocity-envelope PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
add_test(NAME rgn.volume-capture-large COMMAND rgn.volume-capture --large)
set_tests_properties(rgn.volume-capture-large PROPERTIES LABELS "regression;volume;scale" TIMEOUT 120)
add_test(NAME rgn.volume-capture-extended COMMAND rgn.volume-capture --extended)
set_tests_properties(rgn.volume-capture-extended PROPERTIES LABELS "regression;volume;scale" TIMEOUT 120)
target_link_libraries(rgn.compute PRIVATE RGN::CAPI)
target_include_directories(rgn.compute PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.compute PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
if(RGN_NATIVE_ENABLE_VULKAN)
    add_test(NAME rgn.compute-gpu COMMAND rgn.compute --gpu)
    set_tests_properties(rgn.compute-gpu PROPERTIES LABELS "gpu;compute" TIMEOUT 120
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
else()
    add_test(NAME rgn.compute-unavailable COMMAND rgn.compute --unavailable)
    set_tests_properties(rgn.compute-unavailable PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
endif()
rgn_native_test(rgn.moving-formation-api moving_formation_api_tests.cpp)
target_link_libraries(rgn.moving-formation-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.moving-formation-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
rgn_native_test(rgn.moving-formation-progress-api moving_formation_progress_api_tests.cpp)
target_link_libraries(rgn.moving-formation-progress-api PRIVATE RGN::CAPI)
target_compile_definitions(rgn.moving-formation-progress-api PRIVATE
    RGN_FORMATION_PROGRESS_CASES="${PROJECT_SOURCE_DIR}/modules/rgn-java/src/test/resources/formation-progress.csv")
set_tests_properties(rgn.moving-formation-progress-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
rgn_native_test(rgn.driven-motion driven_motion_tests.cpp)
target_include_directories(rgn.driven-motion PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.engine-driven engine_driven_tests.cpp)
target_include_directories(rgn.engine-driven PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.engine-driven-interruption engine_driven_interruption_tests.cpp)
rgn_native_test(rgn.engine-composite-traffic engine_composite_traffic_tests.cpp)
rgn_native_test(rgn.action-trajectory action_trajectory_tests.cpp)
target_link_libraries(rgn.action-trajectory PRIVATE RGN::CAPI)
set_tests_properties(rgn.action-trajectory PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.driven-motion-api driven_motion_api_tests.cpp)
target_sources(rgn.driven-motion-api PRIVATE driven_receipt_controller_tests.cpp)
target_link_libraries(rgn.driven-motion-api PRIVATE RGN::CAPI)
target_include_directories(rgn.driven-motion-api PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.driven-motion-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
rgn_native_test(rgn.reservation-execution reservation_execution_tests.cpp
    "${PROJECT_BINARY_DIR}/reservation-execution.csv")
target_sources(rgn.reservation-execution PRIVATE reservation_wait_geometry_tests.cpp)
rgn_native_test(rgn.movement-continuation reserved_movement_continuation_tests.cpp)
rgn_native_test(rgn.reservation-recovery reservation_recovery_tests.cpp)
rgn_native_test(rgn.reservation-replan reservation_replan_tests.cpp "${PROJECT_BINARY_DIR}/reservation-replan.csv")
target_include_directories(rgn.reservation-replan PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.group-navigation group_navigation_tests.cpp "${PROJECT_BINARY_DIR}/group-navigation.csv")
rgn_native_test(rgn.formation-navigation formation_navigation_tests.cpp "${PROJECT_BINARY_DIR}/formation-navigation.csv")
add_test(NAME rgn.formation-alternatives-navigation
    COMMAND rgn.formation-navigation --alternatives)
set_tests_properties(rgn.formation-alternatives-navigation PROPERTIES LABELS "regression;formation" TIMEOUT 60)
rgn_native_test(rgn.formation-parallel formation_parallel_tests.cpp)
rgn_native_test(rgn.large-body-clearance large_body_clearance_tests.cpp)
rgn_native_test(rgn.any-angle-cost any_angle_cost_tests.cpp)
rgn_native_test(rgn.weighted-any-angle weighted_any_angle_tests.cpp)
target_link_libraries(rgn.reservation-batch PRIVATE RGN::CAPI)
target_include_directories(rgn.reservation-batch PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.reservation-batch PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>" LABELS "coordination;regression")
target_link_libraries(rgn.coordination PRIVATE RGN::CAPI)
set_tests_properties(rgn.coordination PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>" LABELS "coordination;regression")
rgn_native_test(rgn.residency residency_tests.cpp)
rgn_native_test(rgn.residency-publication residency_publication_tests.cpp)
target_sources(rgn.residency-publication PRIVATE src/allocation_failure.cpp)
target_include_directories(rgn.residency-publication PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_tests_properties(rgn.residency-publication PROPERTIES TIMEOUT 60)
rgn_native_test(rgn.path-batch path_batch_tests.cpp)
set_tests_properties(rgn.path-batch PROPERTIES TIMEOUT 60)
rgn_native_test(rgn.query-policy query_policy_tests.cpp
    "${PROJECT_BINARY_DIR}/query-policy.csv")
target_include_directories(rgn.query-policy PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.query-policy PRIVATE RGN::CAPI)
set_tests_properties(rgn.query-policy PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
rgn_native_test(rgn.corridor-geometry corridor_geometry_tests.cpp)
rgn_native_test(rgn.math-svo math_svo_tests.cpp)
add_executable(rgn.morton-decode morton_decode_tests.cpp)
target_include_directories(rgn.morton-decode PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_compile_features(rgn.morton-decode PRIVATE cxx_std_20)
add_test(NAME rgn.morton-decode COMMAND rgn.morton-decode)
add_executable(rgn.morton-lut morton_lut_tests.cpp)
target_include_directories(rgn.morton-lut PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_compile_features(rgn.morton-lut PRIVATE cxx_std_20)
add_test(NAME rgn.morton-lut COMMAND rgn.morton-lut)
rgn_native_test(rgn.pathfinding pathfinding_tests.cpp)
target_include_directories(rgn.pathfinding PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.registry-pipeline registry_pipeline_tests.cpp)
rgn_native_test(rgn.path-following path_following_tests.cpp)
target_include_directories(rgn.path-following PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.dynamic-navigation dynamic_navigation_tests.cpp)
rgn_native_test(rgn.semantic-navigation semantic_navigation_tests.cpp)
rgn_kernel_test(rgn.multi-domain multi_domain_tests.cpp
    rgn_framework rgn_foundation rgn_world rgn_planning)
rgn_native_test(rgn.continuous-portals continuous_portals_tests.cpp)
rgn_kernel_test(rgn.multi-domain-publication multi_domain_publication_tests.cpp
    rgn_framework rgn_foundation rgn_world rgn_planning)
target_sources(rgn.multi-domain-publication PRIVATE src/allocation_failure.cpp)
target_include_directories(rgn.multi-domain-publication PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
rgn_native_test(rgn.engine-region-publication engine_region_publication_tests.cpp)
rgn_native_test(rgn.slot-registry-reentrance slot_registry_reentrance_tests.cpp)
target_sources(rgn.slot-registry-reentrance PRIVATE src/allocation_failure.cpp)
target_include_directories(rgn.slot-registry-reentrance PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.slot-registry-reentrance PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
foreach(case IN ITEMS replace clear rollback allocation)
    add_test(NAME rgn.slot-registry-reentrance.${case}
        COMMAND rgn.slot-registry-reentrance ${case})
    set_tests_properties(rgn.slot-registry-reentrance.${case} PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
endforeach()
rgn_native_test(rgn.engine-obstacle-publication engine_obstacle_publication_tests.cpp)
target_sources(rgn.engine-obstacle-publication PRIVATE src/allocation_failure.cpp)
target_include_directories(rgn.engine-obstacle-publication PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_sources(rgn.engine-region-publication PRIVATE src/allocation_failure.cpp)
target_include_directories(rgn.engine-region-publication PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.engine-region-publication PROPERTIES TIMEOUT 60)
rgn_kernel_test(rgn.graph-metadata-memory graph_metadata_memory_tests.cpp
    rgn_framework rgn_foundation rgn_world rgn_planning)
target_include_directories(rgn.graph-metadata-memory PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.agent-route agent_route_tests.cpp)
rgn_native_test(rgn.movement-controller movement_controller_tests.cpp)
rgn_native_test(rgn.controller-frontier controller_frontier_tests.cpp)
target_include_directories(rgn.controller-frontier PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.controller-frontier PROPERTIES TIMEOUT 180 LABELS "motion;regression")
rgn_native_test(rgn.controller-lookahead controller_lookahead_tests.cpp)
rgn_native_test(rgn.tracking-response tracking_response_tests.cpp)
target_include_directories(rgn.tracking-response PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.tracking-response PROPERTIES TIMEOUT 60 LABELS "motion;regression")
target_include_directories(rgn.controller-lookahead PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.controller-lookahead PROPERTIES TIMEOUT 180 LABELS "motion;regression")
foreach(family IN ITEMS hermite catmull natural)
    add_test(NAME rgn.controller-lookahead.${family} COMMAND rgn.controller-lookahead ${family})
    set_tests_properties(rgn.controller-lookahead.${family} PROPERTIES TIMEOUT 180 LABELS "motion;regression")
endforeach()
target_sources(rgn.movement-controller PRIVATE controller_recovery_tests.cpp controller_prediction_tests.cpp)
target_sources(rgn.movement-controller PRIVATE controller_snapshot_tests.cpp)
rgn_native_test(rgn.steering-visibility steering_visibility_tests.cpp)
target_include_directories(rgn.steering-visibility PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_include_directories(rgn.movement-controller PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.surface-navigation surface_navigation_tests.cpp)
rgn_native_test(rgn.surface-incremental surface_incremental_tests.cpp)
foreach(mesh dungeon undulating)
    add_test(NAME rgn.surface-incremental.${mesh}
        COMMAND rgn.surface-incremental "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${mesh}.obj")
    set_tests_properties(rgn.surface-incremental.${mesh} PROPERTIES LABELS "corpus;surface;regression" TIMEOUT 600)
endforeach()
rgn_native_test(rgn.tactical-navigation tactical_navigation_tests.cpp)
rgn_native_test(rgn.upstream-parity upstream_parity_tests.cpp)
rgn_native_test(rgn.runtime-scalability runtime_scalability_tests.cpp)
rgn_native_test(rgn.query-scheduler query_scheduler_tests.cpp)
rgn_native_test(rgn.query-scheduler-reentrance query_scheduler_reentrance_tests.cpp shutdown)
target_sources(rgn.query-scheduler-reentrance PRIVATE src/allocation_failure.cpp)
set_tests_properties(rgn.query-scheduler-reentrance PROPERTIES TIMEOUT 15 LABELS "architecture;runtime;regression")
foreach(case IN ITEMS allocation-free admission capacity)
    add_test(NAME rgn.query-scheduler-reentrance.${case}
        COMMAND rgn.query-scheduler-reentrance ${case})
    set_tests_properties(rgn.query-scheduler-reentrance.${case} PROPERTIES TIMEOUT 15 LABELS "architecture;runtime;regression")
endforeach()
rgn_native_test(rgn.navigator navigator_tests.cpp)
rgn_native_test(rgn.navigation-service navigation_service_tests.cpp)
target_sources(rgn.navigation-service PRIVATE src/allocation_failure.cpp)
target_include_directories(rgn.navigation-service PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_kernel_test(rgn.action-lifecycle action_lifecycle_tests.cpp
    rgn_framework rgn_foundation rgn_world rgn_planning rgn_motion)
set_tests_properties(rgn.action-lifecycle PROPERTIES TIMEOUT 15)
rgn_native_test(rgn.action-registry-reentrance action_registry_reentrance_tests.cpp action_duplicate)
set_tests_properties(rgn.action-registry-reentrance PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
foreach(case IN ITEMS transition_duplicate provider_duplicate action_remove transition_remove provider_remove batch copy release)
    add_test(NAME rgn.action-registry-reentrance.${case}
        COMMAND rgn.action-registry-reentrance ${case})
    set_tests_properties(rgn.action-registry-reentrance.${case} PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
endforeach()
rgn_kernel_test(rgn.motion-route motion_route_tests.cpp
    rgn_framework rgn_foundation rgn_world rgn_planning rgn_motion)
target_include_directories(rgn.motion-route PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.provider-link-motion provider_link_motion_tests.cpp)
target_include_directories(rgn.provider-link-motion PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.provider-link-motion PRIVATE RGN::CAPI)
set_tests_properties(rgn.provider-link-motion PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
rgn_native_test(rgn.corridor-view corridor_view_tests.cpp)
target_include_directories(rgn.corridor-view PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.corridor-view PRIVATE RGN::CAPI)
set_tests_properties(rgn.corridor-view PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
rgn_native_test(rgn.navigation-engine navigation_engine_tests.cpp)
add_executable(rgn.engine-setup engine_setup_tests.cpp)
# An unmanifested executable named "setup" can trigger Windows installer detection (error 740).
# The test only needs the invoking user's rights, including on ARM64 systems without admin access.
if(MINGW)
    enable_language(RC)
    target_sources(rgn.engine-setup PRIVATE windows/as_invoker.rc)
    target_include_directories(rgn.engine-setup PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/windows")
endif()
target_link_libraries(rgn.engine-setup PRIVATE RGN::Native)
target_include_directories(rgn.engine-setup PRIVATE "${PROJECT_SOURCE_DIR}/tools/scene")
add_test(NAME rgn.engine-setup COMMAND rgn.engine-setup
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0")
set_tests_properties(rgn.engine-setup PROPERTIES LABELS "api;engine;corpus" TIMEOUT 120)
target_include_directories(rgn.navigation-engine PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.volume-motion volume_motion_tests.cpp)
rgn_native_test(rgn.trajectory-segment-query trajectory_segment_query_tests.cpp)
rgn_native_test(rgn.movement-preparation movement_preparation_tests.cpp)
rgn_native_test(rgn.serial-cohort-preparation serial_cohort_preparation_tests.cpp)
rgn_native_test(rgn.stationary-serial-preparation stationary_serial_preparation_tests.cpp)
rgn_native_test(rgn.stationary-cohort-certificate stationary_cohort_certificate_tests.cpp)
set(composition_cases "${PROJECT_SOURCE_DIR}/modules/rgn-java/src/test/resources/composition-capabilities.csv")
rgn_native_test(rgn.stationary-cohort-owner stationary_cohort_owner_tests.cpp "${composition_cases}")
target_include_directories(rgn.stationary-cohort-owner PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.stationary-cohort-owner PROPERTIES LABELS "coordination;preparation;contracts" TIMEOUT 120)
target_sources(rgn.stationary-cohort-certificate PRIVATE src/allocation_failure.cpp)
target_include_directories(rgn.stationary-cohort-certificate PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.stationary-cohort-certificate PROPERTIES LABELS "coordination;preparation;contracts" TIMEOUT 120)
target_include_directories(rgn.stationary-serial-preparation PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.stationary-serial-preparation PROPERTIES LABELS "coordination;preparation;contracts" TIMEOUT 120)
target_include_directories(rgn.serial-cohort-preparation PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.serial-cohort-preparation PROPERTIES LABELS "coordination;preparation;contracts" TIMEOUT 60)
target_include_directories(rgn.trajectory-segment-query PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.managed-cache managed_cache_tests.cpp)
add_executable(rgn.managed-cache-retirement managed_cache_retirement_tests.cpp src/allocation_failure.cpp)
target_link_libraries(rgn.managed-cache-retirement PRIVATE RGN::Native)
target_include_directories(rgn.managed-cache-retirement PRIVATE include "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_compile_features(rgn.managed-cache-retirement PRIVATE cxx_std_20)
foreach(managed_retirement_case IN ITEMS invalidate no-allocation revision capacity reserve resize reclaim global destruction reinsert refill)
    add_test(NAME rgn.managed-cache-retirement.${managed_retirement_case}
        COMMAND rgn.managed-cache-retirement ${managed_retirement_case})
    set_tests_properties(rgn.managed-cache-retirement.${managed_retirement_case} PROPERTIES TIMEOUT 10)
endforeach()

rgn_native_test(rgn.query-scratch-memory query_scratch_memory_tests.cpp)
target_include_directories(rgn.multi-domain PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_include_directories(rgn.query-scratch-memory PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.route-publication route_publication_tests.cpp)
rgn_native_test(rgn.engine-async-publication engine_async_publication_tests.cpp)
target_sources(rgn.engine-async-publication PRIVATE src/allocation_failure.cpp)
rgn_native_test(rgn.engine-scheduler-memory engine_scheduler_memory_tests.cpp)
rgn_native_test(rgn.engine-scheduler-reentrance engine_scheduler_reentrance_tests.cpp all)
target_sources(rgn.engine-scheduler-reentrance PRIVATE src/allocation_failure.cpp)
target_include_directories(rgn.engine-scheduler-reentrance PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.engine-scheduler-reentrance PROPERTIES TIMEOUT 15 LABELS "architecture;runtime;regression")
foreach(case IN ITEMS requests allocation-free admission detached-admission copy-request copy-detached copy-worker)
    add_test(NAME rgn.engine-scheduler-reentrance.${case}
        COMMAND rgn.engine-scheduler-reentrance ${case})
    set_tests_properties(rgn.engine-scheduler-reentrance.${case} PROPERTIES TIMEOUT 15 LABELS "architecture;runtime;regression")
endforeach()
target_sources(rgn.engine-scheduler-memory PRIVATE src/allocation_failure.cpp)
target_include_directories(rgn.engine-scheduler-memory PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.engine-scheduler-memory PROPERTIES TIMEOUT 30)
rgn_kernel_test(rgn.kinematic-link-builder kinematic_link_builder_tests.cpp
    rgn_framework rgn_foundation rgn_world rgn_planning rgn_providers)
rgn_native_test(rgn.path-composition path_composition_tests.cpp)
target_include_directories(rgn.path-composition PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_include_directories(rgn.managed-cache PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.managed-cache PROPERTIES TIMEOUT 15)
rgn_native_test(rgn.world-state world_state_tests.cpp)
rgn_native_test(rgn.topology topology_tests.cpp)
rgn_native_test(rgn.snapshot-cow snapshot_cow_tests.cpp)
rgn_native_test(rgn.occupancy-delta occupancy_delta_tests.cpp)
target_sources(rgn.occupancy-delta PRIVATE src/allocation_failure.cpp)
rgn_native_test(rgn.volume-query volume_query_tests.cpp)
set_tests_properties(rgn.volume-query PROPERTIES TIMEOUT 60)
rgn_native_test(rgn.grid-neighbour-support grid_neighbour_support_tests.cpp)
target_include_directories(rgn.grid-neighbour-support PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.grid-neighbour-support PROPERTIES TIMEOUT 60 LABELS "architecture;regression")
rgn_native_test(rgn.production-runtime production_runtime_tests.cpp)
target_link_libraries(rgn.production-runtime PRIVATE RGN::CAPI)
set_tests_properties(rgn.production-runtime PROPERTIES
    ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
rgn_native_test(rgn.incremental-topology incremental_topology_tests.cpp)
rgn_native_test(rgn.archive-fuzz archive_fuzz_tests.cpp)
rgn_native_test(rgn.core-api core_api_tests.cpp)
rgn_native_test(
    rgn.public-contracts public_contracts_tests.cpp)
rgn_native_test(
    rgn.trajectory-shape trajectory_shape_tests.cpp)
target_include_directories(rgn.trajectory-shape PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.trajectory-shape PROPERTIES TIMEOUT 30)
rgn_native_test(rgn.smoothing smoothing_tests.cpp)
rgn_native_test(rgn.trajectory-prefix trajectory_prefix_tests.cpp)
target_include_directories(rgn.trajectory-prefix PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.trajectory-prefix PROPERTIES LABELS "trajectory;contracts;regression" TIMEOUT 30)
rgn_native_test(rgn.controller-prefix controller_prefix_tests.cpp)
set_tests_properties(rgn.controller-prefix PROPERTIES LABELS "motion;contracts;regression" TIMEOUT 60)
rgn_native_test(rgn.trajectory-position trajectory_position_tests.cpp)
target_include_directories(rgn.trajectory-position PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.trajectory-position PROPERTIES LABELS "trajectory;contracts;regression" TIMEOUT 30)
rgn_native_test(rgn.motion-model-api motion_model_api_tests.cpp
    "${PROJECT_BINARY_DIR}/motion-model.csv")
rgn_native_test(rgn.motion-model-registry-reentrance motion_model_registry_reentrance_tests.cpp duplicate)
set_tests_properties(rgn.motion-model-registry-reentrance PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
foreach(case IN ITEMS unregister clear)
    add_test(NAME rgn.motion-model-registry-reentrance.${case}
        COMMAND rgn.motion-model-registry-reentrance ${case})
    set_tests_properties(rgn.motion-model-registry-reentrance.${case} PROPERTIES TIMEOUT 10 LABELS "architecture;registry;regression")
endforeach()
target_link_libraries(rgn.motion-model-api PRIVATE RGN::CAPI)
target_include_directories(rgn.motion-model-api PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
set_tests_properties(rgn.motion-model-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
rgn_native_test(rgn.smoothing-strategy smoothing_strategy_tests.cpp
    "${PROJECT_BINARY_DIR}/smoothing-strategy.csv")
target_link_libraries(rgn.smoothing-strategy PRIVATE RGN::CAPI)
set_tests_properties(rgn.smoothing-strategy PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
rgn_native_test(rgn.steering-intent steering_intent_tests.cpp)
rgn_native_test(rgn.dijkstra dijkstra_tests.cpp)
rgn_native_test(
    rgn.ground-trajectory ground_trajectory_tests.cpp)
rgn_native_test(
    rgn.spatial-runtime spatial_runtime_tests.cpp)

function(rgn_test_plugin target)
    add_library(${target} MODULE plugin_fixture.c)
    target_link_libraries(${target} PRIVATE RGN::PluginSDK)
    target_compile_features(${target} PRIVATE c_std_17)
    set_target_properties(${target} PROPERTIES
        C_EXTENSIONS OFF
        PREFIX "")
endfunction()

rgn_test_plugin(rgn.reference-plugin)
rgn_test_plugin(rgn.incompatible-plugin)
target_compile_definitions(rgn.incompatible-plugin
    PRIVATE RGN_TEST_PLUGIN_INCOMPATIBLE=1)
rgn_test_plugin(rgn.failing-plugin)
target_compile_definitions(rgn.failing-plugin
    PRIVATE RGN_TEST_PLUGIN_FAILING=1)
rgn_test_plugin(rgn.legacy-plugin)
target_compile_definitions(rgn.legacy-plugin
    PRIVATE RGN_TEST_PLUGIN_LEGACY=1)
rgn_test_plugin(rgn.invalid-capabilities-plugin)
target_compile_definitions(rgn.invalid-capabilities-plugin
    PRIVATE RGN_TEST_PLUGIN_INVALID_CAPABILITIES=1)

add_executable(rgn.plugin-lifecycle plugin_lifecycle_tests.cpp src/allocation_failure.cpp)
target_link_libraries(rgn.plugin-lifecycle PRIVATE RGN::Native)
target_include_directories(rgn.plugin-lifecycle PRIVATE include)
target_compile_features(rgn.plugin-lifecycle PRIVATE cxx_std_20)
add_dependencies(rgn.plugin-lifecycle rgn.reference-plugin rgn.legacy-plugin)
foreach(plugin_lifecycle_case IN ITEMS move sweep persistent)
    add_test(NAME rgn.plugin-lifecycle-${plugin_lifecycle_case}
        COMMAND rgn.plugin-lifecycle $<TARGET_FILE:rgn.reference-plugin> ${plugin_lifecycle_case})
    set_tests_properties(rgn.plugin-lifecycle-${plugin_lifecycle_case} PROPERTIES TIMEOUT 30)
endforeach()
add_test(NAME rgn.plugin-lifecycle-legacy
    COMMAND rgn.plugin-lifecycle $<TARGET_FILE:rgn.legacy-plugin> sweep test.fixture-legacy)
set_tests_properties(rgn.plugin-lifecycle-legacy PROPERTIES TIMEOUT 30)

add_executable(rgn.plugin-host plugin_host_tests.cpp)
target_link_libraries(rgn.plugin-host PRIVATE
    RGN::Native)
target_compile_features(rgn.plugin-host PRIVATE cxx_std_20)
add_dependencies(rgn.plugin-host
    rgn.reference-plugin
    rgn.incompatible-plugin
    rgn.failing-plugin
    rgn.legacy-plugin)
add_test(NAME rgn.plugin-host
    COMMAND rgn.plugin-host
        $<TARGET_FILE:rgn.reference-plugin>
        $<TARGET_FILE:rgn.incompatible-plugin>
        $<TARGET_FILE:rgn.failing-plugin>
        $<TARGET_FILE:rgn.legacy-plugin>)

add_executable(rgn.plugin-query-contract plugin_query_contract_tests.cpp)
target_link_libraries(rgn.plugin-query-contract PRIVATE RGN::Native)
target_include_directories(rgn.plugin-query-contract PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_compile_features(rgn.plugin-query-contract PRIVATE cxx_std_20)
add_dependencies(rgn.plugin-query-contract rgn.legacy-plugin rgn.reference-plugin rgn.invalid-capabilities-plugin)
add_test(NAME rgn.plugin-query-contract
    COMMAND rgn.plugin-query-contract
        $<TARGET_FILE:rgn.legacy-plugin>
        $<TARGET_FILE:rgn.reference-plugin>
        $<TARGET_FILE:rgn.invalid-capabilities-plugin>)

function(rgn_c_api_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE RGN::CAPI)
    set_target_properties(${name} PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME ${name} COMMAND ${name} ${ARGN})
    set_tests_properties(${name} PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
endfunction()

# Diagnostic formatting depends only on the C runtime, independently of the native SDK.
add_executable(rgn.c-api-test-check c_api_test_check_tests.c)
set_target_properties(rgn.c-api-test-check PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
add_test(NAME rgn.c-api-test-check COMMAND rgn.c-api-test-check
    "${CMAKE_CURRENT_BINARY_DIR}/c-api-test-check-output.txt")
set_tests_properties(rgn.c-api-test-check PROPERTIES LABELS "quality;regression")

rgn_c_api_test(rgn.c-api c_api_tests.c)
rgn_c_api_test(rgn.c-api-arrival-layout c_api_arrival_layout_tests.c "${arrival_layout_cases}")
rgn_c_api_test(rgn.c-api-rested-arrivals c_api_rested_arrivals_tests.c)
rgn_c_api_test(rgn.c-api-stationary-ground c_api_stationary_ground_tests.c)
rgn_c_api_test(rgn.c-api-stationary-cohort c_api_stationary_cohort_tests.c "${composition_cases}")
target_include_directories(rgn.c-api-stationary-cohort PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties(rgn.c-api-stationary-cohort PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
set_target_properties(rgn.c-api-stationary-ground PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
rgn_c_api_test(rgn.c-api-deferred-visibility c_api_deferred_visibility_tests.c)
set_target_properties(rgn.c-api-deferred-visibility PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
set_target_properties(rgn.c-api-rested-arrivals PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
set_target_properties(rgn.c-api-arrival-layout PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
target_include_directories(rgn.c-api-arrival-layout PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

rgn_c_api_test(rgn.c-api-motion-policy c_api_motion_policy_tests.c)
rgn_c_api_test(rgn.c-api-segment-query c_api_segment_query_tests.c)
rgn_c_api_test(rgn.c-api-movement-preparation c_api_movement_preparation_tests.c)
rgn_c_api_test(rgn.c-api-movement-continuation c_api_movement_continuation_tests.c)
rgn_c_api_test(rgn.c-api-inspection c_api_inspection_tests.c)
rgn_c_api_test(rgn.c-api-steering c_api_steering_tests.c)
rgn_c_api_test(rgn.c-api-avoidance c_api_avoidance_tests.c)
rgn_c_api_test(rgn.c-api-corridor c_api_corridor_tests.c)
rgn_c_api_test(rgn.c-api-volume-corridor c_api_volume_corridor_tests.c)
rgn_c_api_test(rgn.c-api-guided-links c_api_guided_links_tests.c)
rgn_c_api_test(rgn.c-api-engine-memory c_api_engine_memory_tests.c)
rgn_c_api_test(rgn.c-api-prepared-reservations c_api_prepared_reservations_tests.c)
rgn_native_test(rgn.c-api-cbs-search-defaults c_api_cbs_search_defaults_tests.cpp)
target_include_directories(rgn.c-api-cbs-search-defaults PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_native_test(rgn.c-api-exceptions c_api_exceptions_tests.cpp)
# This transport framework must link without Engine, providers or the aggregate native library.
add_executable(rgn.ffi-transport ffi_transport_tests.cpp
    "${PROJECT_SOURCE_DIR}/modules/rgn-engine/src/ffi/framework/transport/error_boundary.cpp")
target_link_libraries(rgn.ffi-transport PRIVATE rgn_contracts Threads::Threads)
target_include_directories(rgn.ffi-transport PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
add_test(NAME rgn.ffi-transport COMMAND rgn.ffi-transport)
set_tests_properties(rgn.ffi-transport PROPERTIES LABELS "architecture;kernel")
# Use the actual compiled ABI objects so scalar allocation injection also reaches the boundary
# on Windows, where replacement new in an executable does not interpose a separate DLL.
target_sources(rgn.c-api-exceptions PRIVATE
    $<TARGET_OBJECTS:rgn_c_api> src/allocation_failure.cpp)
target_include_directories(rgn.c-api-exceptions PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_c_api_test(rgn.c-api-ground-lod c_api_ground_lod_tests.c)

add_executable(rgn.c-api-v1-consumer c_api_v1_consumer.c)
target_include_directories(rgn.c-api-v1-consumer BEFORE PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/compat/v1")
target_link_libraries(rgn.c-api-v1-consumer PRIVATE RGN::CAPI)
set_target_properties(rgn.c-api-v1-consumer PROPERTIES LINKER_LANGUAGE CXX)
add_test(NAME rgn.c-api-v1-consumer
    COMMAND rgn.c-api-v1-consumer)
set_tests_properties(rgn.c-api-v1-consumer PROPERTIES
    ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

add_executable(rgn.java-abi-layout java_abi_layout.cpp)
target_link_libraries(rgn.java-abi-layout PRIVATE RGN::PluginSDK RGN::Native)
target_compile_features(rgn.java-abi-layout PRIVATE cxx_std_20)
target_include_directories(rgn.java-abi-layout PRIVATE
    "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal" "${CMAKE_CURRENT_SOURCE_DIR}/include")
add_test(NAME rgn.java-abi-layout
    COMMAND rgn.java-abi-layout)
add_test(NAME rgn.c-api-v1-7-layout
    COMMAND "${CMAKE_COMMAND}"
        "-DTOOL=$<TARGET_FILE:rgn.java-abi-layout>"
        "-DBASELINE=${CMAKE_CURRENT_SOURCE_DIR}/../abi/native_api_1_7.layout"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../cmake/check_abi_layout.cmake")

add_executable(rgn.c-api-signatures c_api_signature_tests.cpp)
target_link_libraries(rgn.c-api-signatures PRIVATE RGN::PluginSDK)
target_compile_features(rgn.c-api-signatures PRIVATE cxx_std_20)
add_test(NAME rgn.c-api-signatures COMMAND rgn.c-api-signatures)

if(WIN32 AND CMAKE_OBJDUMP)
    add_test(NAME rgn.c-api-exports
        COMMAND "${CMAKE_COMMAND}"
            "-DLIBRARY=$<TARGET_FILE:rgn_c>"
            "-DSYMBOL_TOOL=${CMAKE_OBJDUMP}"
            -DSYMBOL_TOOL_MODE=pe-objdump
            "-DBASELINE=${CMAKE_CURRENT_SOURCE_DIR}/../abi/native_api_1.exports"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/../cmake/check_abi_exports.cmake")
elseif(CMAKE_NM)
    add_test(NAME rgn.c-api-exports
        COMMAND "${CMAKE_COMMAND}"
            "-DLIBRARY=$<TARGET_FILE:rgn_c>"
            "-DSYMBOL_TOOL=${CMAKE_NM}"
            -DSYMBOL_TOOL_MODE=nm
            "-DBASELINE=${CMAKE_CURRENT_SOURCE_DIR}/../abi/native_api_1.exports"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/../cmake/check_abi_exports.cmake")
endif()

if(RGN_NATIVE_ENABLE_AVOIDANCE)
    rgn_native_test(rgn.avoidance avoidance_tests.cpp)
endif()

if(RGN_NATIVE_ENABLE_GROUND)
    rgn_native_test(rgn.ground-jump-journey ground_jump_journey_tests.cpp)
    set_tests_properties(rgn.ground-jump-journey PROPERTIES TIMEOUT 120 LABELS "ground;actions;regression")
    rgn_native_test(rgn.ground-jump-publication ground_jump_publication_tests.cpp)
    set_tests_properties(rgn.ground-jump-publication PROPERTIES TIMEOUT 120 LABELS "ground;actions;regression")
    add_test(NAME rgn.ground-jump-owned-publication COMMAND rgn.ground-jump-publication --engine-owned)
    set_tests_properties(rgn.ground-jump-owned-publication PROPERTIES TIMEOUT 120 LABELS "ground;actions;regression")
    add_test(NAME rgn.ground-jump-terminal-notifications COMMAND rgn.ground-jump-publication --terminal-notifications)
    add_test(NAME rgn.ground-jump-owned-terminal-notifications COMMAND rgn.ground-jump-publication --engine-owned --terminal-notifications)
    set_tests_properties(rgn.ground-jump-terminal-notifications rgn.ground-jump-owned-terminal-notifications PROPERTIES TIMEOUT 120 LABELS "ground;actions;regression")
    rgn_c_api_test(rgn.c-api-ground-jump-journey c_api_ground_jump_journey_tests.c)
    rgn_c_api_test(rgn.c-api-ground-action-publication c_api_ground_action_publication_tests.c)
    target_include_directories(rgn.c-api-ground-jump-journey PRIVATE include)
    target_include_directories(rgn.c-api-ground-action-publication PRIVATE include)
    add_test(NAME rgn.c-api-ground-terminal-notifications COMMAND rgn.c-api-ground-action-publication --terminal-notifications)
    if(WIN32)
        set_tests_properties(rgn.c-api-ground-terminal-notifications PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
    endif()
    set_target_properties(rgn.c-api-ground-action-publication PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
    set_tests_properties(rgn.c-api-ground-action-publication rgn.c-api-ground-terminal-notifications PROPERTIES TIMEOUT 120 LABELS "ground;actions;bindings;regression")
    rgn_c_api_test(rgn.c-api-ground-replacement c_api_ground_replacement_tests.c)
    set_target_properties(rgn.c-api-ground-replacement PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
    set_tests_properties(rgn.c-api-ground-replacement PROPERTIES TIMEOUT 120 LABELS "ground;bindings;regression")
    set_target_properties(rgn.c-api-ground-jump-journey PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
    set_tests_properties(rgn.c-api-ground-jump-journey PROPERTIES TIMEOUT 120 LABELS "ground;actions;regression")
    add_executable(rgn.retained-load retained_load_tests.cpp ../benchmarks/allocation_probe.cpp)
    add_executable(rgn.compute-corpus compute_corpus_tests.cpp)
    add_executable(rgn.cbs-physical-corpus cbs_physical_corpus_tests.cpp)
    target_link_libraries(rgn.cbs-physical-corpus PRIVATE RGN::Native rgn_test_support)
    add_test(NAME rgn.cbs-physical-corpus.dungeon
        COMMAND rgn.cbs-physical-corpus "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" 12 "${PROJECT_BINARY_DIR}/cbs-dungeon.csv")
    add_test(NAME rgn.cbs-physical-corpus.undulating
        COMMAND rgn.cbs-physical-corpus "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/undulating.obj" 14 "${PROJECT_BINARY_DIR}/cbs-undulating.csv")
    set_tests_properties(rgn.cbs-physical-corpus.dungeon rgn.cbs-physical-corpus.undulating
        PROPERTIES LABELS "coordination;corpus;regression" TIMEOUT 300)
    foreach(corpus IN ITEMS dungeon undulating)
        if(corpus STREQUAL "dungeon")
            set(corpus_pair 12)
        else()
            set(corpus_pair 14)
        endif()
        foreach(group IN ITEMS 2 4 8 16)
            add_test(NAME rgn.cbs-physical-catalog.${corpus}-${group}
                COMMAND rgn.cbs-physical-corpus
                    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
                    "${corpus_pair}" "${PROJECT_BINARY_DIR}/cbs-${corpus}-catalog-${group}.csv" "${group}")
            set_tests_properties(rgn.cbs-physical-catalog.${corpus}-${group}
                PROPERTIES LABELS "coordination;corpus;regression;scale" TIMEOUT 300)
        endforeach()
    endforeach()
    target_link_libraries(rgn.compute-corpus PRIVATE RGN::Native)
    foreach(corpus IN ITEMS dungeon undulating)
        add_test(NAME rgn.compute-corpus.${corpus}
            COMMAND rgn.compute-corpus
                "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
                "${PROJECT_BINARY_DIR}/compute-${corpus}-cpu.csv"
                "${PROJECT_BINARY_DIR}/compute-field-${corpus}-cpu.csv")
        set_tests_properties(rgn.compute-corpus.${corpus} PROPERTIES LABELS "compute;corpus;regression" TIMEOUT 180)
        if(RGN_NATIVE_ENABLE_VULKAN)
            add_test(NAME rgn.compute-corpus-gpu.${corpus}
                COMMAND rgn.compute-corpus
                    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
                    "${PROJECT_BINARY_DIR}/compute-${corpus}-gpu.csv"
                    "${PROJECT_BINARY_DIR}/compute-field-${corpus}-gpu.csv" vulkan)
            set_tests_properties(rgn.compute-corpus-gpu.${corpus} PROPERTIES LABELS "gpu;compute;corpus;regression" TIMEOUT 180)
        endif()
    endforeach()
    target_link_libraries(rgn.retained-load PRIVATE RGN::Native)
    foreach(corpus dungeon undulating)
        add_test(NAME rgn.retained-load.${corpus}
            COMMAND rgn.retained-load
                "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${corpus}.obj"
                "${PROJECT_BINARY_DIR}/retained-load-${corpus}.csv" 64)
        set_tests_properties(rgn.retained-load.${corpus} PROPERTIES
            LABELS "corpus;regression;profiling" TIMEOUT 240 RUN_SERIAL TRUE)
    endforeach()
    rgn_native_test(rgn.ground-incremental ground_incremental_tests.cpp)
    target_include_directories(rgn.ground-incremental PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    foreach(mesh dungeon undulating)
        add_test(NAME rgn.ground-incremental.${mesh}
            COMMAND rgn.ground-incremental "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/${mesh}.obj")
        set_tests_properties(rgn.ground-incremental.${mesh} PROPERTIES LABELS "corpus;ground;regression" TIMEOUT 600)
    endforeach()
    rgn_native_test(rgn.ground-publication-failure ground_publication_failure_tests.cpp)
    rgn_native_test(rgn.ground-build-ownership ground_build_ownership_tests.cpp)
    target_include_directories(rgn.ground-build-ownership PRIVATE
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal/rgn/navigation/ground/query")
    rgn_native_test(rgn.ground-traversal-memory ground_traversal_memory_tests.cpp)
    target_include_directories(rgn.ground-traversal-memory PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    rgn_native_test(rgn.engine-ground-memory engine_ground_memory_tests.cpp)
    rgn_native_test(rgn.reservation-arrival-engine reservation_arrival_engine_tests.cpp)
    set(reserved_capsule_cases "${PROJECT_SOURCE_DIR}/modules/rgn-java/src/test/resources/reserved-capsules.csv")
    add_test(NAME rgn.reservation-capsule-engine
        COMMAND rgn.reservation-arrival-engine "${reserved_capsule_cases}")
    rgn_c_api_test(rgn.c-api-capsule-reservations c_api_capsule_reservations_tests.c
        "${reserved_capsule_cases}")
    target_include_directories(rgn.c-api-capsule-reservations PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    set_target_properties(rgn.c-api-capsule-reservations PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
    set_tests_properties(rgn.reservation-capsule-engine rgn.c-api-capsule-reservations
        PROPERTIES LABELS "coordination;ground;bindings;regression" TIMEOUT 120)
    rgn_native_test(rgn.ground ground_tests.cpp)
    rgn_native_test(rgn.ground-raster-encoding ground_raster_encoding_tests.cpp)
    rgn_native_test(rgn.ground-raster-clipping ground_raster_clipping_tests.cpp)
    target_include_directories(rgn.ground-raster-clipping PRIVATE
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal/rgn/navigation/ground/build")
    set_tests_properties(rgn.ground-raster-clipping PROPERTIES
        LABELS "ground;contracts;regression" TIMEOUT 120)
    target_include_directories(rgn.ground-raster-encoding PRIVATE
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal/rgn/navigation/ground/build")
    set_tests_properties(rgn.ground-raster-encoding PROPERTIES
        LABELS "ground;contracts;regression" TIMEOUT 120)
    rgn_native_test(rgn.ground-straight-capacity ground_straight_capacity_tests.cpp)
    target_include_directories(rgn.ground-straight-capacity PRIVATE
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal/rgn/navigation/ground/query")
    set_tests_properties(rgn.ground-straight-capacity PROPERTIES
        LABELS "ground;contracts;regression" TIMEOUT 120)
    rgn_native_test(rgn.ground-storage ground_storage_tests.cpp)
    rgn_native_test(rgn.ground-mesh-coordinates ground_mesh_coordinates_tests.cpp)
    target_include_directories(rgn.ground-mesh-coordinates PRIVATE
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal"
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal/rgn/navigation/ground/build"
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/src/navigation/ground/build")
    set_tests_properties(rgn.ground-mesh-coordinates PROPERTIES
        LABELS "ground;contracts;regression" TIMEOUT 180)
    target_include_directories(rgn.ground-storage PRIVATE
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal/rgn/navigation/ground/build")
    set_tests_properties(rgn.ground-storage PROPERTIES
        LABELS "ground;contracts;regression" TIMEOUT 120)
    rgn_native_test(rgn.ground-compact-capacity ground_compact_capacity_tests.cpp)
    target_include_directories(rgn.ground-compact-capacity PRIVATE
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal/rgn/navigation/ground/build")
    set_tests_properties(rgn.ground-compact-capacity PROPERTIES
        LABELS "ground;contracts;regression" TIMEOUT 120)
    rgn_native_test(rgn.ground-build-configuration ground_build_configuration_tests.cpp)
    target_include_directories(rgn.ground-build-configuration PRIVATE
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal"
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal/rgn/navigation/ground/build")
    set_tests_properties(rgn.ground-build-configuration PROPERTIES
        LABELS "ground;contracts;regression;configuration" TIMEOUT 120)
    rgn_native_test(rgn.ground-erosion ground_erosion_tests.cpp)
    target_include_directories(rgn.ground-erosion PRIVATE
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal/rgn/navigation/ground/build")
    set_tests_properties(rgn.ground-erosion PROPERTIES
        LABELS "ground;contracts;regression" TIMEOUT 120)
    rgn_native_test(rgn.ground-partition-contract ground_partition_tests.cpp
        "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
        "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/undulating.obj")
    target_include_directories(rgn.ground-partition-contract PRIVATE
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal"
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal/rgn/navigation/ground/build")
    set_tests_properties(rgn.ground-partition-contract PROPERTIES
        LABELS "ground;contracts;architecture;regression" TIMEOUT 120)
    target_include_directories(rgn.ground PRIVATE
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal/rgn/navigation/ground/query")
    rgn_native_test(rgn.ground-streaming ground_streaming_tests.cpp)
    rgn_native_test(rgn.ground-path-support ground_path_support_tests.cpp)
    rgn_native_test(rgn.ground-streaming-actions ground_streaming_action_tests.cpp)
    rgn_native_test(rgn.ground-obstacle-visual ground_obstacle_visual_tests.cpp)
    if(RGN_NATIVE_VISUAL_EVIDENCE)
        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        execute_process(COMMAND "${Python3_EXECUTABLE}" -c "import matplotlib, numpy"
            RESULT_VARIABLE visual_dependencies_result OUTPUT_QUIET ERROR_QUIET)
        if(NOT visual_dependencies_result EQUAL 0)
            message(FATAL_ERROR
                "Visual evidence needs matplotlib and numpy: ${Python3_EXECUTABLE} -m pip install -r ${PROJECT_SOURCE_DIR}/tools/visualization/requirements.txt")
        endif()
        set(visual_evidence_command "${Python3_EXECUTABLE}"
            "${PROJECT_SOURCE_DIR}/tools/visualization/run_obstacle_evidence.py"
            --executable "$<TARGET_FILE:rgn.ground-obstacle-visual>"
            --trajectory-executable "$<TARGET_FILE:rgn.ground-trajectory>"
            --output "${PROJECT_BINARY_DIR}/visual-evidence/$<CONFIG>"
            --configuration "$<CONFIG>")
        add_test(NAME rgn.ground-obstacle-images COMMAND ${visual_evidence_command})
        set_tests_properties(rgn.ground-obstacle-images PROPERTIES
            LABELS "ground;visual" TIMEOUT 360)
        add_custom_target(rgn.visual-evidence
            COMMAND ${visual_evidence_command}
            DEPENDS rgn.ground-obstacle-visual rgn.ground-trajectory
            USES_TERMINAL VERBATIM)
    endif()
    set_tests_properties(rgn.ground-streaming-actions PROPERTIES TIMEOUT 600)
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
    add_executable(rgn.ground-corpus ground_corpus_tests.cpp)
    target_link_libraries(rgn.ground-corpus PRIVATE rgn_test_support)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_test(NAME rgn.ground-reserved-inputs
        COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/test/check_reserved_corpus_cases.py"
            "$<TARGET_FILE:rgn.ground-corpus>"
            "${PROJECT_SOURCE_DIR}/test/fixtures/coordination/reserved-ground-20261028/dungeon.csv"
            --scratch "${CMAKE_CURRENT_BINARY_DIR}")
    set_tests_properties(rgn.ground-reserved-inputs PROPERTIES
        LABELS "ground;quality;regression" TIMEOUT 60)
    foreach(pinned IN ITEMS dungeon walk links)
        if(pinned STREQUAL "dungeon")
            set(pinned_mesh dungeon)
            set(pinned_mode walk)
        else()
            set(pinned_mesh undulating)
            set(pinned_mode "${pinned}")
        endif()
        add_test(NAME rgn.ground-reserved-pinned.${pinned}
            COMMAND rgn.ground-corpus "${recast_corpus}/${pinned_mesh}.obj" --reserved-cases
                "${PROJECT_SOURCE_DIR}/test/fixtures/coordination/reserved-ground-20261028/${pinned}.csv"
                "${pinned_mode}")
        set_tests_properties(rgn.ground-reserved-pinned.${pinned} PROPERTIES
            LABELS "corpus;ground;motion;regression" TIMEOUT 600)
    endforeach()
    add_executable(rgn.ground-regions ground_region_tests.cpp)
    target_link_libraries(rgn.ground-regions PRIVATE RGN::Native)
    target_include_directories(rgn.ground-regions PRIVATE
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal/rgn/navigation/ground/build")
    foreach(mesh dungeon nav_test undulating)
        add_test(NAME rgn.residency-corpus.${mesh}
            COMMAND rgn.residency "${recast_corpus}/${mesh}.obj")
        set_tests_properties(rgn.residency-corpus.${mesh} PROPERTIES
            LABELS "corpus;residency" TIMEOUT 600)
        add_test(NAME rgn.ground-regions.${mesh}
            COMMAND rgn.ground-regions "${recast_corpus}/${mesh}.obj")
        set_tests_properties(rgn.ground-regions.${mesh} PROPERTIES
            LABELS "corpus;ground" TIMEOUT 600)
    endforeach()
    add_test(NAME rgn.ground-corpus.dungeon
        COMMAND rgn.ground-corpus
            "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" 64)
    set_tests_properties(rgn.ground-corpus.dungeon PROPERTIES
            LABELS "corpus;ground" TIMEOUT 600)
    # Seed 42, pair 11 descends into a tight rounded bend. Both directions start on the
    # projected navigation surface; original off-support input refusals remain in ground-corpus.
    add_test(NAME rgn.ground-motion-corpus
        COMMAND rgn.ground-corpus
            "${recast_corpus}/dungeon.obj" 12 walk 42 "" --audit-motion)
    set_tests_properties(rgn.ground-motion-corpus PROPERTIES
        LABELS "corpus;ground;motion" TIMEOUT 120)
    # Seed 42, pair 13 starts on a nonplanar polygon boundary. The previous funnel height
    # caused an artificial vertical discontinuity; keep both traversal modes in regression.
    foreach(mode walk links)
        add_test(NAME rgn.ground-corpus.undulating-${mode}
            COMMAND rgn.ground-corpus
                "${recast_corpus}/undulating.obj" 14 "${mode}" 42)
        set_tests_properties(rgn.ground-corpus.undulating-${mode} PROPERTIES
            LABELS "corpus;ground" TIMEOUT 600)
    endforeach()
    rgn_native_test(rgn.ground-refinement-cache ground_refinement_cache_tests.cpp)
    target_include_directories(rgn.ground-refinement-cache PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    set_tests_properties(rgn.ground-refinement-cache PROPERTIES TIMEOUT 30)
    rgn_kernel_test(rgn.ground-portals ground_portal_tests.cpp
        rgn_framework rgn_foundation rgn_world rgn_planning rgn_ground rgn_ground_detail)
    target_include_directories(rgn.ground-portals PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    rgn_native_test(rgn.ground-contours ground_contour_tests.cpp)
    rgn_native_test(rgn.ground-vectors ground_vector_tests.cpp)
    rgn_native_test(rgn.packed-masks packed_masks_tests.cpp)
    target_include_directories(rgn.packed-masks PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    target_include_directories(rgn.ground-vectors PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
    target_include_directories(rgn.ground-contours PRIVATE
        "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal/rgn/navigation/ground/build")
endif()

rgn_enable_directory_owned_warnings()
rgn_enable_directory_clang_tidy()

rgn_native_test(rgn.provider-host-api provider_host_api_tests.cpp)
target_link_libraries(rgn.provider-host-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.provider-host-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.planner-host-api planner_host_api_tests.cpp)
target_link_libraries(rgn.planner-host-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.planner-host-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.query-services query_services_tests.cpp)
target_include_directories(rgn.query-services PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")

rgn_native_test(rgn.path-transfer path_transfer_tests.cpp)
target_include_directories(rgn.path-transfer PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.path-transfer PRIVATE RGN::CAPI)
set_tests_properties(rgn.path-transfer PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.query-observer query_observer_tests.cpp)
target_link_libraries(rgn.query-observer PRIVATE RGN::CAPI)
set_tests_properties(rgn.query-observer PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.query-pipeline-api query_pipeline_api_tests.cpp)
target_link_libraries(rgn.query-pipeline-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.query-pipeline-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.events-api events_api_tests.cpp)
target_include_directories(rgn.events-api PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.events-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.events-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.path-data path_data_tests.cpp)
target_include_directories(rgn.path-data PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.path-data PRIVATE RGN::CAPI)
set_tests_properties(rgn.path-data PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.streaming-api streaming_api_tests.cpp)
rgn_native_test(rgn.surface-streaming-api surface_streaming_api_tests.cpp)
target_link_libraries(rgn.surface-streaming-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.surface-streaming-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
target_link_libraries(rgn.streaming-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.streaming-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.archive-api archive_api_tests.cpp)
target_link_libraries(rgn.archive-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.archive-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.connectivity-api connectivity_api_tests.cpp)
rgn_native_test(rgn.connectivity-storage connectivity_storage_tests.cpp)
target_include_directories(rgn.connectivity-storage PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.connectivity-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.connectivity-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.immutable-provider-api immutable_provider_api_tests.cpp)
target_link_libraries(rgn.immutable-provider-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.immutable-provider-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.resolution-api resolution_api_tests.cpp)
target_link_libraries(rgn.resolution-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.resolution-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.modifier-api modifier_api_tests.cpp)
target_link_libraries(rgn.modifier-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.modifier-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.provider-services provider_services_tests.cpp)
target_include_directories(rgn.provider-services PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.provider-services PRIVATE RGN::CAPI)
set_tests_properties(rgn.provider-services PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.semantic-api semantic_api_tests.cpp)
target_include_directories(rgn.semantic-api PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.semantic-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.semantic-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.spatial-api spatial_api_tests.cpp)
target_include_directories(rgn.spatial-api PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.spatial-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.spatial-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.raycast-api raycast_api_tests.cpp)
target_include_directories(rgn.raycast-api PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.raycast-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.raycast-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.post-process-api post_process_api_tests.cpp)
target_include_directories(rgn.post-process-api PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.post-process-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.post-process-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.reachability-contracts reachability_contract_tests.cpp)
add_test(NAME rgn.reachability-sampling COMMAND rgn.reachability-contracts sampling)
set_tests_properties(rgn.reachability-sampling PROPERTIES TIMEOUT 5)

rgn_native_test(rgn.reachability-api reachability_api_tests.cpp)
target_include_directories(rgn.reachability-api PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.reachability-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.reachability-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.tactical-api tactical_api_tests.cpp)
target_include_directories(rgn.tactical-api PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.tactical-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.tactical-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.replan-api replan_api_tests.cpp)
target_include_directories(rgn.replan-api PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.replan-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.replan-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.occlusion-api occlusion_api_tests.cpp)
target_link_libraries(rgn.occlusion-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.occlusion-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
rgn_native_test(rgn.tracker-api tracker_api_tests.cpp)
target_include_directories(rgn.tracker-api PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.tracker-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.tracker-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.navigator-api navigator_api_tests.cpp)
target_include_directories(rgn.navigator-api PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.navigator-api PRIVATE RGN::CAPI)
set_tests_properties(rgn.navigator-api PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")

rgn_native_test(rgn.engine-action-execution engine_action_execution_tests.cpp)
