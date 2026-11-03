if(NOT RGN_NATIVE_ENABLE_GROUND OR NOT RGN_NATIVE_ENABLE_AVOIDANCE)
    message(FATAL_ERROR "The editor requires Ground and avoidance")
endif()

# View configuration is usable without Engine, physics, ImGui or a renderer.
add_library(rgn_editor_view STATIC src/view/view_options.cpp)
target_include_directories(rgn_editor_view PUBLIC include)
target_compile_features(rgn_editor_view PUBLIC cxx_std_20)
rgn_enable_clang_tidy(rgn_editor_view)
add_executable(rgn.editor-view-tests tests/view_options_tests.cpp)
target_link_libraries(rgn.editor-view-tests PRIVATE rgn_editor_view)
rgn_enable_clang_tidy(rgn.editor-view-tests)
add_test(NAME rgn.editor-view COMMAND rgn.editor-view-tests)
set_tests_properties(rgn.editor-view PROPERTIES LABELS "editor;architecture" TIMEOUT 30)

# Timeline reads actor snapshots; it does not own a Runner or physics scene.
add_library(rgn_editor_timeline STATIC src/timeline/run_timeline.cpp src/motion_preview.cpp)
target_include_directories(rgn_editor_timeline PUBLIC include)
target_link_libraries(rgn_editor_timeline PUBLIC RGN::Native)
rgn_enable_clang_tidy(rgn_editor_timeline)
add_executable(rgn.editor-timeline-tests tests/timeline_tests.cpp)
target_link_libraries(rgn.editor-timeline-tests PRIVATE rgn_editor_timeline)
rgn_enable_clang_tidy(rgn.editor-timeline-tests)
add_test(NAME rgn.editor-timeline COMMAND rgn.editor-timeline-tests)
set_tests_properties(rgn.editor-timeline PROPERTIES LABELS "editor;architecture" TIMEOUT 30)

# Actor motion publication consumes solver interfaces without Runner, scene or Jolt.
add_library(rgn_editor_avoidance_runtime STATIC src/avoidance/orca_runtime.cpp)
target_include_directories(rgn_editor_avoidance_runtime PUBLIC include)
target_link_libraries(rgn_editor_avoidance_runtime PUBLIC RGN::Native)
rgn_enable_clang_tidy(rgn_editor_avoidance_runtime)
add_executable(rgn.editor-avoidance-runtime-tests tests/avoidance_runtime_tests.cpp)
target_link_libraries(rgn.editor-avoidance-runtime-tests PRIVATE rgn_editor_avoidance_runtime)
rgn_enable_clang_tidy(rgn.editor-avoidance-runtime-tests)
add_test(NAME rgn.editor-avoidance-runtime COMMAND rgn.editor-avoidance-runtime-tests)
set_tests_properties(rgn.editor-avoidance-runtime PROPERTIES LABELS "editor;architecture;avoidance" TIMEOUT 30)
add_library(rgn_editor_actor_motion STATIC src/actors/runtime/motion_support.cpp
    src/actors/runtime/motion_publication.cpp src/runner/frame_publication.cpp)
target_include_directories(rgn_editor_actor_motion PUBLIC include)
target_link_libraries(rgn_editor_actor_motion PUBLIC RGN::Native)
add_library(rgn_editor_actor_continuation STATIC src/coordination/reservations/actor_continuation.cpp)
target_include_directories(rgn_editor_actor_continuation PUBLIC include
    PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn_editor_actor_continuation PUBLIC RGN::Native)
rgn_enable_clang_tidy(rgn_editor_actor_continuation)
add_executable(rgn.editor-actor-continuation-tests tests/actor_continuation_tests.cpp)
target_include_directories(rgn.editor-actor-continuation-tests PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.editor-actor-continuation-tests PRIVATE rgn_editor_actor_continuation rgn_editor_actor_motion)
rgn_enable_clang_tidy(rgn.editor-actor-continuation-tests)
add_test(NAME rgn.editor-actor-continuation COMMAND rgn.editor-actor-continuation-tests)
set_tests_properties(rgn.editor-actor-continuation PROPERTIES LABELS "editor;architecture;reservations;motion" TIMEOUT 60)
rgn_enable_clang_tidy(rgn_editor_actor_motion)
add_executable(rgn.editor-actor-motion-tests tests/actor_motion_tests.cpp)
target_link_libraries(rgn.editor-actor-motion-tests PRIVATE rgn_editor_actor_motion)
rgn_enable_clang_tidy(rgn.editor-actor-motion-tests)
add_test(NAME rgn.editor-actor-motion COMMAND rgn.editor-actor-motion-tests)
set_tests_properties(rgn.editor-actor-motion PROPERTIES LABELS "editor;architecture;motion" TIMEOUT 30)
add_executable(rgn.editor-actor-frame-tests tests/actor_frame_publication_tests.cpp
    "${PROJECT_SOURCE_DIR}/modules/rgn-engine/tests/src/allocation_failure.cpp")
target_include_directories(rgn.editor-actor-frame-tests PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/tests/include")
target_link_libraries(rgn.editor-actor-frame-tests PRIVATE rgn_editor_actor_motion)
rgn_enable_clang_tidy(rgn.editor-actor-frame-tests)
add_test(NAME rgn.editor-actor-frame COMMAND rgn.editor-actor-frame-tests)
set_tests_properties(rgn.editor-actor-frame PROPERTIES LABELS "editor;architecture;motion;publication" TIMEOUT 30)
set(RGN_EDITOR_FRAME_TEST_OUTPUT "${CMAKE_CURRENT_BINARY_DIR}" CACHE PATH
    "Owned output root for frame publication and asynchronous regression fixtures")
add_executable(rgn.editor-frame-recording-tests tests/actor_frame_recording_tests.cpp)
target_link_libraries(rgn.editor-frame-recording-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-frame-recording-tests)
add_test(NAME rgn.editor-frame-recording COMMAND rgn.editor-frame-recording-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json"
    "${RGN_EDITOR_FRAME_TEST_OUTPUT}/frame-recording-contracts")
set_tests_properties(rgn.editor-frame-recording PROPERTIES LABELS "editor;configuration;publication" TIMEOUT 60)
add_executable(rgn.editor-reserved-execution-tests tests/reserved_execution_tests.cpp)
target_include_directories(rgn.editor-reserved-execution-tests PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.editor-reserved-execution-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-reserved-execution-tests)
add_test(NAME rgn.editor-reserved-execution COMMAND rgn.editor-reserved-execution-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json"
    "${CMAKE_CURRENT_BINARY_DIR}/reserved-execution-contracts")
set_tests_properties(rgn.editor-reserved-execution PROPERTIES LABELS "editor;reservations;motion" TIMEOUT 90)

# File transport has no model dependency; report values have no scene/runner dependency.
add_library(rgn_editor_io STATIC src/framework/io/json_file.cpp)
target_include_directories(rgn_editor_io PUBLIC include)
target_include_directories(rgn_editor_io SYSTEM PUBLIC "${PROJECT_SOURCE_DIR}/test/integrations/json/single_include")
target_compile_features(rgn_editor_io PUBLIC cxx_std_20)
rgn_enable_clang_tidy(rgn_editor_io)
add_library(rgn_editor_reporting STATIC src/reporting/run_report.cpp)
target_include_directories(rgn_editor_reporting PUBLIC include)
target_link_libraries(rgn_editor_reporting PUBLIC RGN::Native)
rgn_enable_clang_tidy(rgn_editor_reporting)
add_executable(rgn.editor-reporting-tests tests/reporting_values_tests.cpp)
target_link_libraries(rgn.editor-reporting-tests PRIVATE rgn_editor_reporting rgn_editor_io)
rgn_enable_clang_tidy(rgn.editor-reporting-tests)
add_test(NAME rgn.editor-reporting COMMAND rgn.editor-reporting-tests
    "${CMAKE_CURRENT_BINARY_DIR}/reporting-values")
set_tests_properties(rgn.editor-reporting PROPERTIES LABELS "editor;architecture" TIMEOUT 30)

# Geometry is shared by actor bodies and scene objects, without a scene/runner.
add_library(rgn_editor_geometry STATIC src/geometry/scene_object.cpp
    src/geometry/primitives/registry.cpp src/geometry/primitives/box.cpp src/geometry/primitives/ramp.cpp
    src/geometry/primitives/stairs.cpp src/geometry/primitives/ladder.cpp src/geometry/primitives/column.cpp
    src/geometry/primitives/bridge.cpp "${PROJECT_SOURCE_DIR}/test/lab/src/geometry/box.cpp")
target_include_directories(rgn_editor_geometry PUBLIC include
    PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal" "${PROJECT_SOURCE_DIR}/test/lab/include")
target_link_libraries(rgn_editor_geometry PUBLIC RGN::Native)
rgn_enable_clang_tidy(rgn_editor_geometry)

# Actor definitions, capabilities and behavior contracts are independent of a scene/runner.
add_library(rgn_editor_actors STATIC src/actors/body.cpp src/actors/dynamics.cpp src/actors/capabilities.cpp src/actors/behavior/behavior.cpp src/actors/runtime/admission.cpp)
target_include_directories(rgn_editor_actors PUBLIC include PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_sources(rgn_editor_actors PRIVATE src/actors/actions/settings.cpp)
target_link_libraries(rgn_editor_actors PUBLIC RGN::Native PRIVATE rgn_editor_geometry)
rgn_enable_clang_tidy(rgn_editor_actors)
add_library(rgn_editor_navigation_build STATIC src/navigation/build/native_builder.cpp
    src/navigation/build/ground.cpp src/navigation/build/ground_variants.cpp src/navigation/build/volume.cpp)
target_include_directories(rgn_editor_navigation_build PUBLIC include)
target_link_libraries(rgn_editor_navigation_build PUBLIC RGN::Native rgn_editor_actors)
rgn_enable_clang_tidy(rgn_editor_navigation_build)
add_executable(rgn.editor-navigation-build-tests tests/navigation_build_tests.cpp)
target_link_libraries(rgn.editor-navigation-build-tests PRIVATE rgn_editor_navigation_build)
rgn_enable_clang_tidy(rgn.editor-navigation-build-tests)
add_test(NAME rgn.editor-navigation-build COMMAND rgn.editor-navigation-build-tests)
set_tests_properties(rgn.editor-navigation-build PROPERTIES LABELS "editor;architecture;build" TIMEOUT 60)
add_executable(rgn.editor-actor-admission-tests tests/actor_admission_tests.cpp)
target_link_libraries(rgn.editor-actor-admission-tests PRIVATE rgn_editor_actors)
rgn_enable_clang_tidy(rgn.editor-actor-admission-tests)
add_test(NAME rgn.editor-actor-admission COMMAND rgn.editor-actor-admission-tests)

add_executable(rgn.editor-actor-body-tests tests/actor_body_tests.cpp)
target_link_libraries(rgn.editor-actor-body-tests PRIVATE rgn_editor_actors)
rgn_enable_clang_tidy(rgn.editor-actor-body-tests)
add_test(NAME rgn.editor-actor-body COMMAND rgn.editor-actor-body-tests)
set_tests_properties(rgn.editor-actor-body PROPERTIES LABELS "editor;architecture" TIMEOUT 30)
add_library(rgn_editor_actor_codec STATIC src/actors/serialization/actor_codec.cpp)
target_include_directories(rgn_editor_actor_codec PUBLIC include)
target_include_directories(rgn_editor_actor_codec SYSTEM PUBLIC "${PROJECT_SOURCE_DIR}/test/integrations/json/single_include")
target_link_libraries(rgn_editor_actor_codec PUBLIC rgn_editor_actors)
rgn_enable_clang_tidy(rgn_editor_actor_codec)
add_executable(rgn.editor-actor-codec-tests tests/actor_codec_tests.cpp)
target_link_libraries(rgn.editor-actor-codec-tests PRIVATE rgn_editor_actor_codec)
rgn_enable_clang_tidy(rgn.editor-actor-codec-tests)
add_test(NAME rgn.editor-actor-codec COMMAND rgn.editor-actor-codec-tests)
set_tests_properties(rgn.editor-actor-codec PROPERTIES LABELS "editor;architecture" TIMEOUT 30)

# Brush algorithms share admission and deformation without owning a document.
add_library(rgn_editor_terrain_brush STATIC src/scene/terrain/terrain_brush.cpp
    src/scene/terrain/brush/registry.cpp src/scene/terrain/brush/elevate.cpp
    src/scene/terrain/brush/flatten.cpp src/scene/terrain/brush/smooth.cpp)
target_include_directories(rgn_editor_terrain_brush PUBLIC include
    PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn_editor_terrain_brush PUBLIC RGN::Native)
rgn_enable_clang_tidy(rgn_editor_terrain_brush)

# Scene editing and serialization do not link the runner or physics world.
add_library(rgn_editor_scene STATIC
    src/scene/reservation_settings.cpp
    src/scene/document.cpp src/scene/editing/scene_edit.cpp src/scene/scene_io.cpp src/scene/editing/scene_history.cpp
    src/scene/serialization/scene_decode.cpp src/scene/serialization/scene_encode.cpp
    "${PROJECT_SOURCE_DIR}/test/lab/src/terrain.cpp"
    "${PROJECT_SOURCE_DIR}/test/lab/src/scenario.cpp")
target_include_directories(rgn_editor_scene PUBLIC include "${PROJECT_SOURCE_DIR}/test/lab/include"
    PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal" "${PROJECT_SOURCE_DIR}/tools/scene")
target_link_libraries(rgn_editor_scene PUBLIC rgn_editor_actor_codec rgn_editor_view rgn_editor_io rgn_editor_geometry rgn_editor_terrain_brush)
rgn_enable_clang_tidy(rgn_editor_scene)
add_executable(rgn.editor-reservation-timing-tests tests/reservation_timing_tests.cpp)
target_link_libraries(rgn.editor-reservation-timing-tests PRIVATE rgn_editor_scene)
rgn_enable_clang_tidy(rgn.editor-reservation-timing-tests)
add_test(NAME rgn.editor-reservation-timing COMMAND rgn.editor-reservation-timing-tests
    "${CMAKE_CURRENT_BINARY_DIR}/reservation-timing-contracts")
set_tests_properties(rgn.editor-reservation-timing PROPERTIES LABELS "editor;configuration;regression" TIMEOUT 30)

add_executable(rgn.editor-terrain-brush-tests tests/terrain_brush_tests.cpp)
target_link_libraries(rgn.editor-terrain-brush-tests PRIVATE rgn_editor_terrain_brush)
rgn_enable_clang_tidy(rgn.editor-terrain-brush-tests)
add_test(NAME rgn.editor-terrain-brush COMMAND rgn.editor-terrain-brush-tests)
set_tests_properties(rgn.editor-terrain-brush PROPERTIES LABELS "editor;architecture" TIMEOUT 30)
add_executable(rgn.editor-scene-edit-tests tests/scene_edit_tests.cpp)
target_link_libraries(rgn.editor-scene-edit-tests PRIVATE rgn_editor_scene)
rgn_enable_clang_tidy(rgn.editor-scene-edit-tests)
add_test(NAME rgn.editor-scene-edit COMMAND rgn.editor-scene-edit-tests)
set_tests_properties(rgn.editor-scene-edit PROPERTIES LABELS "editor;architecture;regression" TIMEOUT 30)

# Camera math is usable without a window or graphics backend.
add_library(rgn_editor_camera STATIC src/presentation/camera.cpp)
target_include_directories(rgn_editor_camera PUBLIC include)
target_link_libraries(rgn_editor_camera PUBLIC RGN::Native)
rgn_enable_clang_tidy(rgn_editor_camera)
add_executable(rgn.editor-camera-tests tests/camera_tests.cpp)
target_link_libraries(rgn.editor-camera-tests PRIVATE rgn_editor_camera)
rgn_enable_clang_tidy(rgn.editor-camera-tests)
add_test(NAME rgn.editor-camera COMMAND rgn.editor-camera-tests)
set_tests_properties(rgn.editor-camera PROPERTIES LABELS "editor;architecture" TIMEOUT 30)

# Draw recipes consume a read-only scene port and an immediate sink, without GUI/Runner.
add_library(rgn_editor_rendering STATIC src/rendering/scene_renderer.cpp src/rendering/primitives.cpp
    src/rendering/terrain.cpp src/rendering/navigation.cpp src/rendering/actors.cpp src/rendering/coordination.cpp)
target_include_directories(rgn_editor_rendering PUBLIC include)
target_link_libraries(rgn_editor_rendering PUBLIC rgn_editor_actors rgn_editor_view)
rgn_enable_clang_tidy(rgn_editor_rendering)
add_executable(rgn.editor-rendering-tests tests/scene_rendering_tests.cpp)
target_link_libraries(rgn.editor-rendering-tests PRIVATE rgn_editor_rendering)
rgn_enable_clang_tidy(rgn.editor-rendering-tests)
add_test(NAME rgn.editor-rendering COMMAND rgn.editor-rendering-tests)
set_tests_properties(rgn.editor-rendering PROPERTIES LABELS "editor;architecture;rendering" TIMEOUT 30)

include("${PROJECT_SOURCE_DIR}/cmake/jolt.cmake")
add_library(rgn_editor_simulation STATIC src/action_session.cpp src/action_session_preview.cpp src/action_session_driven.cpp src/action_trajectory.cpp src/runner_capabilities.cpp src/body_audit.cpp src/reporting/report_io.cpp src/runner_audit.cpp src/runner.cpp src/runner_commands.cpp src/runner_action_commands.cpp src/runner_command_admission.cpp src/runner_frame.cpp src/runner_behavior.cpp src/runner_routing.cpp
)
target_include_directories(rgn_editor_simulation PUBLIC include
    "${PROJECT_SOURCE_DIR}/test/lab/include")
target_include_directories(rgn_editor_simulation SYSTEM PUBLIC
    "${PROJECT_SOURCE_DIR}/test/integrations/json/single_include")
target_link_libraries(rgn_editor_simulation PUBLIC RGN::Native rgn_editor_view rgn_editor_timeline rgn_editor_reporting rgn_editor_io rgn_editor_actor_codec rgn_editor_scene rgn_editor_actor_motion rgn_editor_avoidance_runtime rgn_editor_navigation_build PRIVATE Jolt rgn_jolt_runtime)
target_sources(rgn_editor_actors PRIVATE
    src/actors/behavior/registry.cpp src/actors/behavior/once.cpp src/actors/behavior/ping_pong.cpp
    src/actors/behavior/patrol.cpp src/actors/behavior/loop.cpp src/actors/behavior/circle.cpp src/actors/behavior/idle.cpp)
target_include_directories(rgn_editor_simulation PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_sources(rgn_editor_simulation PRIVATE src/ground_motion.cpp src/runner_dynamics.cpp src/runner_traffic.cpp src/runner_reserved_traffic.cpp)
target_sources(rgn_editor_simulation PRIVATE src/runner_reservations.cpp src/runner_continuation.cpp)
target_sources(rgn_editor_simulation PRIVATE src/runner_reserved_continuation.cpp)
target_sources(rgn_editor_simulation PRIVATE src/runner_stationary_cohort.cpp
    src/coordination/cohorts/cohort_publication.cpp
    src/coordination/cohorts/publication_workspace.cpp
    src/coordination/cohorts/braking_cohort.cpp src/runner_initial_braking.cpp)
target_link_libraries(rgn_editor_simulation PRIVATE rgn_editor_actor_continuation)
target_sources(rgn_editor_simulation PRIVATE src/runner_formation.cpp
    src/runner_formation_costs.cpp)
target_sources(rgn_editor_simulation PRIVATE src/runner_avoidance.cpp src/runner_intent_preparation.cpp)
target_sources(rgn_editor_simulation PRIVATE src/runner/preparation/build.cpp src/runner/preparation/build_state.cpp src/runner/preparation/reset.cpp src/runner/preparation/actors.cpp src/runner/preparation/group.cpp src/runner/intent_step.cpp)
target_sources(rgn_editor_simulation PRIVATE src/runner_moving_formation.cpp)
target_sources(rgn_editor_simulation PRIVATE src/runner_reservation_catalog.cpp src/coordination/arrival/placement.cpp)
target_sources(rgn_editor_simulation PRIVATE src/coordination/arrival/rested_retarget.cpp
      src/coordination/arrival/rested_endpoint.cpp
      src/coordination/arrival/plan_preparation.cpp
      src/coordination/arrival/stationary_guidance.cpp)
target_include_directories(rgn_editor_simulation SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/test/integrations/jolt")
add_executable(rgn.editor-body-contact-tests tests/body_contact_tests.cpp)
target_link_libraries(rgn.editor-body-contact-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-body-contact-tests)
add_test(NAME rgn.editor-body-contact COMMAND rgn.editor-body-contact-tests)
set_tests_properties(rgn.editor-body-contact PROPERTIES TIMEOUT 30 LABELS "editor;collision;regression")

add_executable(rgn.editor-ground-support-tests tests/ground_support_tests.cpp)
target_link_libraries(rgn.editor-ground-support-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-ground-support-tests)
add_test(NAME rgn.editor-ground-support COMMAND rgn.editor-ground-support-tests)
set_tests_properties(rgn.editor-ground-support PROPERTIES TIMEOUT 30 LABELS "editor;ownership;regression")

rgn_enable_clang_tidy(rgn_editor_simulation)

# Async lifetime is independent of simulation; scene preparation is its consumer.
find_package(Threads REQUIRED)
add_library(rgn_editor_tasks INTERFACE)
target_include_directories(rgn_editor_tasks INTERFACE include)
target_compile_features(rgn_editor_tasks INTERFACE cxx_std_20)
target_link_libraries(rgn_editor_tasks INTERFACE Threads::Threads)
add_library(rgn_editor_jobs STATIC src/jobs/scene_job.cpp src/jobs/scene_preparation.cpp)
target_include_directories(rgn_editor_jobs PUBLIC include)
target_link_libraries(rgn_editor_jobs PUBLIC rgn_editor_simulation rgn_editor_tasks)
rgn_enable_clang_tidy(rgn_editor_jobs)
add_library(rgn_editor_model INTERFACE)
target_link_libraries(rgn_editor_model INTERFACE rgn_editor_simulation rgn_editor_jobs)
add_executable(rgn.editor-task-tests tests/single_task_tests.cpp)
target_link_libraries(rgn.editor-task-tests PRIVATE rgn_editor_tasks)
rgn_enable_clang_tidy(rgn.editor-task-tests)
add_test(NAME rgn.editor-tasks COMMAND rgn.editor-task-tests)
set_tests_properties(rgn.editor-tasks PROPERTIES LABELS "editor;architecture" TIMEOUT 30)

if(RGN_BUILD_EDITOR)
add_library(rgn_editor_graphics STATIC src/graphics_backend.cpp
    vendor/imgui/imgui.cpp vendor/imgui/imgui_draw.cpp
    vendor/imgui/imgui_tables.cpp vendor/imgui/imgui_widgets.cpp vendor/imguizmo/ImGuizmo.cpp)
target_include_directories(rgn_editor_graphics SYSTEM PUBLIC vendor/imgui vendor/sokol vendor/imguizmo)
target_compile_features(rgn_editor_graphics PUBLIC cxx_std_20)
if(WIN32)
    target_compile_definitions(rgn_editor_graphics PUBLIC SOKOL_D3D11)
    target_link_libraries(rgn_editor_graphics PUBLIC d3d11 dxgi dxguid user32 gdi32 shell32 ole32)
elseif(APPLE)
    enable_language(OBJCXX)
    set_target_properties(rgn_editor_graphics PROPERTIES OBJCXX_STANDARD 20 OBJCXX_STANDARD_REQUIRED YES)
    set_source_files_properties(src/graphics_backend.cpp PROPERTIES LANGUAGE OBJCXX)
    target_compile_definitions(rgn_editor_graphics PUBLIC SOKOL_METAL)
    target_link_libraries(rgn_editor_graphics PUBLIC "-framework Cocoa" "-framework Metal" "-framework MetalKit" "-framework QuartzCore")
elseif(UNIX)
    find_package(X11 REQUIRED)
    find_package(OpenGL REQUIRED)
    target_compile_definitions(rgn_editor_graphics PUBLIC SOKOL_GLCORE)
    target_link_libraries(rgn_editor_graphics PUBLIC X11::X11 X11::Xi X11::Xcursor OpenGL::GL dl pthread)
else()
    message(FATAL_ERROR "Supported editor hosts: Windows, Linux, macOS")
endif()

add_library(rgn_editor_viewport_backend STATIC src/viewport/sokol/renderer.cpp src/viewport/sokol/render_target.cpp)
target_include_directories(rgn_editor_viewport_backend PUBLIC include)
target_link_libraries(rgn_editor_viewport_backend PUBLIC rgn_editor_rendering rgn_editor_graphics)
rgn_enable_clang_tidy(rgn_editor_viewport_backend)

add_library(rgn_editor_selection STATIC src/viewport/selection/controller.cpp src/viewport/selection/picking.cpp src/viewport/selection/selection.cpp src/viewport/selection/placement.cpp)
target_link_libraries(rgn_editor_selection PUBLIC rgn_editor_scene)
rgn_enable_clang_tidy(rgn_editor_selection)

add_executable(rgn.editor-selection-tests tests/selection_tests.cpp)
target_link_libraries(rgn.editor-selection-tests PRIVATE rgn_editor_selection)
rgn_enable_clang_tidy(rgn.editor-selection-tests)
add_test(NAME rgn.editor-selection COMMAND rgn.editor-selection-tests)

add_library(rgn_editor_interaction STATIC src/application_state.cpp src/application_jobs.cpp src/viewport/input/selection.cpp src/file_dialog.cpp src/agent_capability_panel.cpp src/dynamics_panel.cpp src/runner_panel.cpp src/panels/reservation_cbs_controls.cpp src/panels/reservation_cbs_budget_controls.cpp src/timeline_panel.cpp)
target_sources(rgn_editor_interaction PRIVATE src/formation_panel.cpp)
target_sources(rgn_editor_interaction PRIVATE src/panels/action_controls.cpp)
target_sources(rgn_editor_interaction PRIVATE src/avoidance_panel.cpp src/coordination/arrival/panel.cpp src/panels/incremental_controls.cpp src/panels/cohort_controls.cpp src/panels/movement_prediction_controls.cpp)
target_link_libraries(rgn_editor_interaction PUBLIC rgn_editor_model rgn_editor_graphics rgn_editor_camera rgn_editor_selection)
target_include_directories(rgn_editor_interaction SYSTEM PRIVATE vendor/portable-file-dialogs)
if(WIN32)
    target_link_libraries(rgn_editor_interaction PUBLIC comdlg32)
endif()
rgn_enable_clang_tidy(rgn_editor_interaction)
add_executable(rgn.editor-cohort-controls-tests tests/cohort_controls_tests.cpp)
target_include_directories(rgn.editor-cohort-controls-tests PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.editor-cohort-controls-tests PRIVATE rgn_editor_interaction)
rgn_enable_clang_tidy(rgn.editor-cohort-controls-tests)
add_test(NAME rgn.editor-cohort-controls COMMAND rgn.editor-cohort-controls-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json")
set_tests_properties(rgn.editor-cohort-controls PROPERTIES LABELS "editor;interaction;coordination;reservations" TIMEOUT 120)

add_executable(rgn.editor-input-tests tests/input_tests.cpp)
target_link_libraries(rgn.editor-input-tests PRIVATE rgn_editor_interaction)
rgn_enable_clang_tidy(rgn.editor-input-tests)
add_test(NAME rgn.editor-input COMMAND rgn.editor-input-tests)
set_tests_properties(rgn.editor-input PROPERTIES LABELS "editor;interaction" TIMEOUT 30)
add_test(NAME rgn.editor-action-controls COMMAND rgn.editor-input-tests --action-settings)
set_tests_properties(rgn.editor-action-controls PROPERTIES LABELS "editor;interaction;configuration" TIMEOUT 30)

add_library(rgn_editor_viewport_controls STATIC src/viewport/input/chrome.cpp src/viewport/input/gizmo.cpp src/viewport/input/pointer.cpp src/viewport/input/terrain.cpp src/viewport/input/presentation.cpp src/viewport/scene_view.cpp)
target_link_libraries(rgn_editor_viewport_controls PUBLIC rgn_editor_interaction)
rgn_enable_clang_tidy(rgn_editor_viewport_controls)
add_executable(rgn.editor-viewport-input-tests tests/viewport_input_tests.cpp)
target_include_directories(rgn.editor-viewport-input-tests PRIVATE src)
target_link_libraries(rgn.editor-viewport-input-tests PRIVATE rgn_editor_viewport_controls)
rgn_enable_clang_tidy(rgn.editor-viewport-input-tests)
add_test(NAME rgn.editor-viewport-input COMMAND rgn.editor-viewport-input-tests)
set_tests_properties(rgn.editor-viewport-input PROPERTIES LABELS "editor;architecture;interaction" TIMEOUT 30)

add_executable(rgn.editor src/main.cpp src/panels.cpp src/object_panel.cpp src/actor_panel.cpp src/viewport/window.cpp  src/viewport_annotations.cpp src/capture.cpp)
target_link_libraries(rgn.editor PRIVATE rgn_editor_interaction rgn_editor_rendering rgn_editor_viewport_backend rgn_editor_viewport_controls)
rgn_enable_clang_tidy(rgn.editor)
endif()
add_executable(rgn.editor-tests tests/editor_tests.cpp)
add_executable(rgn.editor-behavior-tests tests/behavior_targets_tests.cpp)
target_link_libraries(rgn.editor-behavior-tests PRIVATE rgn_editor_actors)
rgn_enable_clang_tidy(rgn.editor-behavior-tests)
add_test(NAME rgn.editor-behavior COMMAND rgn.editor-behavior-tests)
set_tests_properties(rgn.editor-behavior PROPERTIES LABELS "editor;architecture;regression" TIMEOUT 30)
add_executable(rgn.editor-scene-geometry-tests tests/scene_geometry_tests.cpp)
target_link_libraries(rgn.editor-scene-geometry-tests PRIVATE rgn_editor_geometry)
rgn_enable_clang_tidy(rgn.editor-scene-geometry-tests)
add_test(NAME rgn.editor-scene-geometry COMMAND rgn.editor-scene-geometry-tests)
set_tests_properties(rgn.editor-scene-geometry PROPERTIES LABELS "editor;architecture;regression" TIMEOUT 30)
add_executable(rgn.editor-formation-tests tests/formation_tests.cpp)
target_link_libraries(rgn.editor-formation-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-formation-tests)
add_test(NAME rgn.editor-formations COMMAND rgn.editor-formation-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json" "${CMAKE_CURRENT_BINARY_DIR}/formation-tests")
set_tests_properties(rgn.editor-formations PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 240)
add_executable(rgn.editor-arrival-placement-tests tests/arrival_placement_tests.cpp)
target_link_libraries(rgn.editor-arrival-placement-tests PRIVATE rgn_editor_model)
add_executable(rgn.editor-rested-retarget-tests tests/rested_retarget_tests.cpp)
add_executable(rgn.editor-stationary-guidance-tests tests/stationary_guidance_tests.cpp)
add_executable(rgn.editor-stationary-preparation-tests tests/stationary_preparation_tests.cpp)
add_executable(rgn.editor-initial-braking-tests tests/initial_braking_tests.cpp)
target_include_directories(rgn.editor-initial-braking-tests PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
target_link_libraries(rgn.editor-initial-braking-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-initial-braking-tests)
add_test(NAME rgn.editor-initial-braking COMMAND rgn.editor-initial-braking-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json")
set_tests_properties(rgn.editor-initial-braking PROPERTIES LABELS "editor;coordination;reservations;motion" TIMEOUT 120)

add_executable(rgn.editor-cohort-publication-tests tests/cohort_publication_tests.cpp)
target_include_directories(rgn.editor-cohort-publication-tests PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal"
    "${PROJECT_SOURCE_DIR}/modules/rgn-engine/tests/include")
target_link_libraries(rgn.editor-cohort-publication-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-cohort-publication-tests)
add_test(NAME rgn.editor-cohort-publication COMMAND rgn.editor-cohort-publication-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json"
    "${PROJECT_SOURCE_DIR}/modules/rgn-java/src/test/resources/composition-capabilities.csv")
set_tests_properties(rgn.editor-cohort-publication PROPERTIES LABELS "editor;coordination;reservations;motion" TIMEOUT 120)
target_link_libraries(rgn.editor-stationary-preparation-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-stationary-preparation-tests)
add_test(NAME rgn.editor-stationary-preparation COMMAND rgn.editor-stationary-preparation-tests)
set_tests_properties(rgn.editor-stationary-preparation PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)
target_link_libraries(rgn.editor-stationary-guidance-tests PRIVATE rgn_editor_model)
target_include_directories(rgn.editor-stationary-guidance-tests PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_enable_clang_tidy(rgn.editor-stationary-guidance-tests)
add_test(NAME rgn.editor-stationary-guidance COMMAND rgn.editor-stationary-guidance-tests)
set_tests_properties(rgn.editor-stationary-guidance PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)
target_link_libraries(rgn.editor-rested-retarget-tests PRIVATE rgn_editor_model)
target_include_directories(rgn.editor-rested-retarget-tests PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_enable_clang_tidy(rgn.editor-rested-retarget-tests)
add_test(NAME rgn.editor-rested-retarget COMMAND rgn.editor-rested-retarget-tests)
rgn_enable_clang_tidy(rgn.editor-arrival-placement-tests)
add_test(NAME rgn.editor-arrival-placement COMMAND rgn.editor-arrival-placement-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json"
    "${CMAKE_CURRENT_BINARY_DIR}/arrival-placement-tests")
set_tests_properties(rgn.editor-arrival-placement PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)
add_executable(rgn.editor-reservation-tests tests/reservation_tests.cpp)
add_executable(rgn.editor-reservation-resume-tests tests/reservation_resume_tests.cpp)
target_link_libraries(rgn.editor-reservation-resume-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-reservation-resume-tests)
add_test(NAME rgn.editor-reservation-resume COMMAND rgn.editor-reservation-resume-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json"
    "${CMAKE_CURRENT_BINARY_DIR}/reservation-resume-tests")
set_tests_properties(rgn.editor-reservation-resume PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)
add_executable(rgn.editor-action-reservation-tests tests/action_reservation_tests.cpp)
target_link_libraries(rgn.editor-action-reservation-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-action-reservation-tests)
add_test(NAME rgn.editor-action-reservations COMMAND rgn.editor-action-reservation-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign" "${CMAKE_CURRENT_BINARY_DIR}/action-reservation-tests")
set_tests_properties(rgn.editor-action-reservations PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)

add_executable(rgn.editor-action-continuation-tests tests/action_continuation_tests.cpp)
add_executable(rgn.editor-action-settings-tests tests/action_settings_tests.cpp)
target_link_libraries(rgn.editor-action-settings-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-action-settings-tests)
add_test(NAME rgn.editor-action-settings COMMAND rgn.editor-action-settings-tests
    "${CMAKE_CURRENT_BINARY_DIR}/action-settings-tests")
set_tests_properties(rgn.editor-action-settings PROPERTIES LABELS "editor;actions;configuration;regression" TIMEOUT 120)
target_link_libraries(rgn.editor-action-continuation-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-action-continuation-tests)
add_test(NAME rgn.editor-action-continuation COMMAND rgn.editor-action-continuation-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign" "${CMAKE_CURRENT_BINARY_DIR}/action-continuation-tests")
set_tests_properties(rgn.editor-action-continuation PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)

target_link_libraries(rgn.editor-reservation-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-reservation-tests)
add_test(NAME rgn.editor-reservations COMMAND rgn.editor-reservation-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json" "${CMAKE_CURRENT_BINARY_DIR}/reservation-tests")
set_tests_properties(rgn.editor-reservations PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)
add_executable(rgn.editor-reserved-traffic-tests tests/reserved_traffic_tests.cpp)
target_link_libraries(rgn.editor-reserved-traffic-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-reserved-traffic-tests)
add_test(NAME rgn.editor-reserved-traffic COMMAND rgn.editor-reserved-traffic-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json"
    "${PROJECT_BINARY_DIR}/editor-reserved-traffic")
set_tests_properties(rgn.editor-reserved-traffic PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 180)
add_executable(rgn.editor-traffic-tests tests/traffic_tests.cpp)
target_link_libraries(rgn.editor-traffic-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-traffic-tests)
add_test(NAME rgn.editor-traffic COMMAND rgn.editor-traffic-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json" "${CMAKE_CURRENT_BINARY_DIR}/traffic-tests")
set_tests_properties(rgn.editor-traffic PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)
target_link_libraries(rgn.editor-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-tests)
add_test(NAME rgn.editor-contracts COMMAND rgn.editor-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json")
set_tests_properties(rgn.editor-contracts PROPERTIES LABELS "editor;navigation;corpus" TIMEOUT 120)
if(Python3_Interpreter_FOUND)
    add_test(NAME rgn.editor-formation-routing COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/formation_routing.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/formation-routing")
    set_tests_properties(rgn.editor-formation-routing PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 240)
    add_test(NAME rgn.editor-coordination-variants COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_variants.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/coordination-variants")
    set_tests_properties(rgn.editor-coordination-variants PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 240)
    add_test(NAME rgn.editor-catalog-slot COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_variants.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/catalog-slot" --obstacles)
    set_tests_properties(rgn.editor-catalog-slot PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)
    add_test(NAME rgn.editor-catalog-occupancy-variants COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_variants.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/catalog-occupancy-variants" --physical-variants)
    set_tests_properties(rgn.editor-catalog-occupancy-variants PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)
    add_test(NAME rgn.editor-catalog-12 COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_variants.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/catalog-12" --large-catalog)
    set_tests_properties(rgn.editor-catalog-12 PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 240)
    foreach(variation IN ITEMS standard order transform)
      add_test(NAME rgn.editor-cbs-arrival-${variation} COMMAND "${Python3_EXECUTABLE}"
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/cbs_conflict_arrivals.py"
          "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/cbs-arrivals"
          "${variation}")
      set_tests_properties(rgn.editor-cbs-arrival-${variation}
          PROPERTIES LABELS "editor;navigation;coordination;regression" TIMEOUT 120 RUN_SERIAL TRUE)
    endforeach()
    if(RGN_NATIVE_ENABLE_VULKAN)
      add_test(NAME rgn.editor-coordination-variants-gpu COMMAND "${Python3_EXECUTABLE}"
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_variants.py"
          "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/coordination-variants-gpu" --gpu)
      set_tests_properties(rgn.editor-coordination-variants-gpu PROPERTIES LABELS "editor;navigation;regression;gpu" TIMEOUT 120)
      add_test(NAME rgn.editor-catalog-slot-gpu COMMAND "${Python3_EXECUTABLE}"
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_variants.py"
          "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/catalog-slot-gpu" --gpu --obstacles)
      set_tests_properties(rgn.editor-catalog-slot-gpu PROPERTIES LABELS "editor;navigation;regression;gpu" TIMEOUT 120)
    endif()
    add_test(NAME rgn.editor-boundaries COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/test/check_studio_boundaries.py")
    add_test(NAME rgn.editor-boundaries-guard COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/test/test_studio_boundaries.py")
    set_tests_properties(rgn.editor-boundaries rgn.editor-boundaries-guard
        PROPERTIES LABELS "editor;architecture" TIMEOUT 30)
    add_test(NAME rgn.editor-serialization-keys COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/serialization/contracts.py")
    set_tests_properties(rgn.editor-serialization-keys
        PROPERTIES LABELS "editor;architecture;serialization" TIMEOUT 30)
    add_test(NAME rgn.editor-vendor COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/verify_vendor.py")
    set_tests_properties(rgn.editor-vendor PROPERTIES LABELS "editor;quality")
endif()

add_executable(rgn.editor-report src/report_main.cpp)
target_link_libraries(rgn.editor-report PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-report)
if(Python3_Interpreter_FOUND)
    add_test(NAME rgn.editor-crowd-stopping COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_stopping_contracts.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-stopping-contracts")
    set_tests_properties(rgn.editor-crowd-stopping PROPERTIES LABELS "editor;headless;avoidance;regression" TIMEOUT 180)
    foreach(crowd_variant reverse shuffle-19 shuffle-37)
        add_test(NAME rgn.editor-crowd-stopping-${crowd_variant} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_stopping_contracts.py"
            "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-stopping-contracts" "${crowd_variant}")
        set_tests_properties(rgn.editor-crowd-stopping-${crowd_variant} PROPERTIES LABELS "editor;headless;avoidance;regression" TIMEOUT 180)
    endforeach()
    add_test(NAME rgn.editor-crowd-audit COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_matrix_contracts.py")
    set_tests_properties(rgn.editor-crowd-audit PROPERTIES LABELS "editor;headless;regression" TIMEOUT 30)
    add_test(NAME rgn.editor-upright-capsule-audit COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/upright_capsule_contracts.py")
    set_tests_properties(rgn.editor-upright-capsule-audit PROPERTIES
        LABELS "editor;headless;regression" TIMEOUT 30)
    add_test(NAME rgn.editor-capsule-reservations COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/capsule_reservations.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/capsule-reservation-contracts")
    set_tests_properties(rgn.editor-capsule-reservations PROPERTIES
        LABELS "editor;headless;coordination;regression" TIMEOUT 180 RUN_SERIAL TRUE)
    add_test(NAME rgn.editor-reactive-capsules COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/reactive_capsules.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/reactive-capsule-contracts")
    set_tests_properties(rgn.editor-reactive-capsules PROPERTIES
        LABELS "editor;headless;avoidance;regression" TIMEOUT 180 RUN_SERIAL TRUE)
    add_test(NAME rgn.editor-crowd-arrival-region COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_arrival_region.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-arrival-region-contracts")
    set_tests_properties(rgn.editor-crowd-arrival-region PROPERTIES
        LABELS "editor;headless;avoidance;regression" TIMEOUT 120)
    add_test(NAME rgn.editor-crowd-route-rejoin COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_route_rejoin.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-route-rejoin-contracts")
    set_tests_properties(rgn.editor-crowd-route-rejoin PROPERTIES
        LABELS "editor;headless;avoidance;regression" TIMEOUT 180)
    foreach(crowd_policy local congestion)
        set(crowd_policy_options)
        if(crowd_policy STREQUAL "congestion")
            list(APPEND crowd_policy_options --traffic)
        endif()
        add_test(NAME rgn.editor-crowd-ground-${crowd_policy} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_matrix.py"
            "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-ground-${crowd_policy}"
            --unique-run --agents 4 --agents 8 --case doorway64 --case island64 --case counterflow64
            ${crowd_policy_options})
        set_tests_properties(rgn.editor-crowd-ground-${crowd_policy} PROPERTIES
            LABELS "editor;headless;avoidance;regression" TIMEOUT 180)
    endforeach()
    add_test(NAME rgn.editor-reservation-timing-replay COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/reservation_timing.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/reservation-timing-replays")
    set_tests_properties(rgn.editor-reservation-timing-replay PROPERTIES
        LABELS "editor;headless;coordination;regression" TIMEOUT 180)
    add_test(NAME rgn.editor-perimeter-arrival-placement COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/reactive_arrival_placement.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/perimeter-arrival-placement"
        --algorithm minimum_cost_perimeter)
    set_tests_properties(rgn.editor-perimeter-arrival-placement PROPERTIES
        LABELS "editor;headless;coordination;regression" TIMEOUT 180)
    add_test(NAME rgn.editor-rested-retarget-replay COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/rested_retarget_replay.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/rested-retarget-replay")
    set_tests_properties(rgn.editor-rested-retarget-replay PROPERTIES
        LABELS "editor;headless;coordination;regression" TIMEOUT 120)
    add_test(NAME rgn.editor-reactive-arrival-placement COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/reactive_arrival_placement.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/reactive-arrival-placement")
    set_tests_properties(rgn.editor-reactive-arrival-placement PROPERTIES
        LABELS "editor;headless;coordination;regression" TIMEOUT 180)
    add_test(NAME rgn.editor-arrival-subregions COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/arrival_subregions.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/arrival-subregion-contracts")
    set_tests_properties(rgn.editor-arrival-subregions PROPERTIES
        LABELS "editor;headless;coordination;regression" TIMEOUT 180)
    add_test(NAME rgn.editor-crowd-targets COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_matrix.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-target-contracts"
        --unique-run --agents 4 --separate-targets --case doorway64 --case island64 --case counterflow64
        --order forward --order reverse --order shuffle-19 --transform identity --transform quarter-turn)
    set_tests_properties(rgn.editor-crowd-targets PROPERTIES
        LABELS "editor;headless;avoidance;regression" TIMEOUT 180)
    # Keep every established scene under all three input orders; the full diagnostic
    # matrix additionally retains three open congestion reproductions.
    foreach(crowd_order forward reverse shuffle-19)
        set(crowd_test rgn.editor-crowd-diverse)
        if(NOT crowd_order STREQUAL "forward")
            string(APPEND crowd_test "-${crowd_order}")
        endif()
        add_test(NAME ${crowd_test} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_matrix.py"
            "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-diverse-contracts"
            --unique-run --order ${crowd_order} --case ring64 --case ellipse128 --case mixed128
            --case translated96 --case two-goals128 --case flight64)
        set_tests_properties(${crowd_test} PROPERTIES LABELS "editor;headless;avoidance;regression" TIMEOUT 180)
        add_test(NAME rgn.editor-crowd-rotated-${crowd_order} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_matrix.py"
            "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-rotated-contracts"
            --unique-run --order ${crowd_order} --transform quarter-turn --case ellipse128)
        set_tests_properties(rgn.editor-crowd-rotated-${crowd_order} PROPERTIES
            LABELS "editor;headless;avoidance;regression" TIMEOUT 180)
    endforeach()
    add_test(NAME rgn.editor-headless-launcher COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/headless_contracts.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/headless-contracts")
    set_tests_properties(rgn.editor-headless-launcher PROPERTIES LABELS "editor;headless" TIMEOUT 120)
    add_test(NAME rgn.editor-stall-observation COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/stall_observation.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/stall-observation")
    set_tests_properties(rgn.editor-stall-observation PROPERTIES LABELS "editor;headless;reporting" TIMEOUT 120)
    foreach(smoothing_mode 2 3 9)
        add_test(NAME rgn.editor-crowd-smoothing-${smoothing_mode} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_arrival_region.py"
            "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-smoothing-${smoothing_mode}"
            --agents 8 --agents 16 --dynamics original --dynamics slower --dynamics faster
            --smoothing-mode ${smoothing_mode})
        set_tests_properties(rgn.editor-crowd-smoothing-${smoothing_mode} PROPERTIES
            LABELS "editor;headless;avoidance;regression" TIMEOUT 180 RUN_SERIAL TRUE)
    endforeach()
    foreach(topology doorway64 counterflow64)
        add_test(NAME rgn.editor-crowd-topology-${topology} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_arrival_region.py"
            "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-topology-${topology}"
            --case ${topology} --agents 8 --dynamics original --dynamics slower --dynamics faster
            --smoothing-mode 3)
        set_tests_properties(rgn.editor-crowd-topology-${topology} PROPERTIES
            LABELS "editor;headless;avoidance;regression" TIMEOUT 180 RUN_SERIAL TRUE)
    endforeach()
    add_test(NAME rgn.editor-nearby-arrivals COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_arrival_region.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/nearby-arrivals"
        --case counterflow64 --agents 4 --dynamics original --dynamics slower --dynamics faster
        --smoothing-mode 1 --exact-targets)
    set_tests_properties(rgn.editor-nearby-arrivals PROPERTIES
        LABELS "editor;headless;avoidance;regression" TIMEOUT 180 RUN_SERIAL TRUE)
    add_test(NAME rgn.editor-arrival-storage COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/arrival_storage.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/arrival-storage")
    set_tests_properties(rgn.editor-arrival-storage PROPERTIES
        LABELS "editor;headless;memory;regression" TIMEOUT 180 RUN_SERIAL TRUE)
    add_test(NAME rgn.editor-crowd-smoothing-inputs COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_arrival_contracts.py"
        "${CMAKE_CURRENT_BINARY_DIR}/crowd-smoothing-inputs")
    set_tests_properties(rgn.editor-crowd-smoothing-inputs PROPERTIES
        LABELS "editor;headless;regression" TIMEOUT 30)
    add_test(NAME rgn.editor-campaign COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/campaign_contracts.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/campaign-contracts")
    set_tests_properties(rgn.editor-campaign PROPERTIES
        LABELS "editor;headless;navigation;regression" TIMEOUT 300)
endif()
add_executable(rgn.editor-dynamics-tests tests/dynamics_tests.cpp)
target_include_directories(rgn.editor-dynamics-tests PRIVATE src)
target_link_libraries(rgn.editor-dynamics-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-dynamics-tests)
add_test(NAME rgn.editor-dynamics COMMAND rgn.editor-dynamics-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json"
    "${CMAKE_CURRENT_BINARY_DIR}/dynamics-contracts"
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign/jump-ravine.json")
set_tests_properties(rgn.editor-dynamics PROPERTIES LABELS "editor;motion;regression" TIMEOUT 120)

add_executable(rgn.editor-report-tests tests/report_tests.cpp)
target_link_libraries(rgn.editor-report-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-report-tests)
add_test(NAME rgn.editor-reports COMMAND rgn.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/report-contracts")
set_tests_properties(rgn.editor-reports PROPERTIES LABELS "editor;collision;corpus" TIMEOUT 120)
add_test(NAME rgn.editor-route-trace COMMAND rgn.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/route-trace-contracts" trace)
set_tests_properties(rgn.editor-route-trace PROPERTIES LABELS "editor;regression;diagnostic" TIMEOUT 120)
add_test(NAME rgn.editor-reservation-corpus COMMAND rgn.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/reservation-corpus" reservations)
set_tests_properties(rgn.editor-reservation-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)
add_test(NAME rgn.editor-traffic-corpus COMMAND rgn.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/traffic-corpus" traffic)
set_tests_properties(rgn.editor-traffic-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)
add_test(NAME rgn.editor-reserved-traffic-corpus COMMAND rgn.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/reserved-traffic-corpus" reserved-traffic)
set_tests_properties(rgn.editor-reserved-traffic-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)
add_test(NAME rgn.editor-formation-corpus COMMAND rgn.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/formation-corpus" formation)
set_tests_properties(rgn.editor-formation-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)
add_test(NAME rgn.editor-replan-corpus COMMAND rgn.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/replan-corpus" replan)
set_tests_properties(rgn.editor-replan-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)

add_test(NAME rgn.editor-recovery-corpus COMMAND rgn.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/recovery-corpus" recovery)
set_tests_properties(rgn.editor-recovery-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)
add_test(NAME rgn.editor-braking-corpus COMMAND rgn.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/braking-corpus" braking)
set_tests_properties(rgn.editor-braking-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)
add_test(NAME rgn.editor-temporal-corpus COMMAND rgn.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/temporal-corpus" temporal)
set_tests_properties(rgn.editor-temporal-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)

add_executable(rgn.editor-wall-tests tests/wall_tests.cpp)
add_executable(rgn.editor-port-tests tests/port_tests.cpp)
target_link_libraries(rgn.editor-port-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-port-tests)
add_test(NAME rgn.editor-port COMMAND rgn.editor-port-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/port-montagne.json"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/port-long-budget.json"
    "${CMAKE_CURRENT_BINARY_DIR}/port-contracts")
set_tests_properties(rgn.editor-port PROPERTIES LABELS "editor;navigation;collision;regression" TIMEOUT 240)
add_executable(rgn.editor-job-tests tests/scene_job_tests.cpp)
add_executable(rgn.editor-intent-step-tests tests/runner_intent_step_tests.cpp)
target_link_libraries(rgn.editor-intent-step-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-intent-step-tests)
add_test(NAME rgn.editor-intent-step COMMAND rgn.editor-intent-step-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
    "${RGN_EDITOR_FRAME_TEST_OUTPUT}/intent-step-contracts")
set_tests_properties(rgn.editor-intent-step PROPERTIES LABELS "editor;avoidance;async;regression" TIMEOUT 180)
add_test(NAME rgn.editor-intent-step-stopping COMMAND rgn.editor-intent-step-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
    "${RGN_EDITOR_FRAME_TEST_OUTPUT}/intent-step-stopping-contracts" stopping)
set_tests_properties(rgn.editor-intent-step-stopping PROPERTIES LABELS "editor;avoidance;async;regression" TIMEOUT 180 RUN_SERIAL TRUE)
add_executable(rgn.editor-intent-job-tests tests/scene_job_intents_tests.cpp
    "${PROJECT_SOURCE_DIR}/modules/rgn-engine/tests/src/allocation_failure.cpp")
target_link_libraries(rgn.editor-intent-job-tests PRIVATE rgn_editor_model)
target_include_directories(rgn.editor-intent-job-tests PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/tests/include")
rgn_enable_clang_tidy(rgn.editor-intent-job-tests)
add_test(NAME rgn.editor-intent-job COMMAND rgn.editor-intent-job-tests)
set_tests_properties(rgn.editor-intent-job PROPERTIES LABELS "editor;avoidance;async;regression" TIMEOUT 60)
add_executable(rgn.editor-fluidity-tests tests/fluidity_tests.cpp)
add_executable(rgn.editor-smoothing-tests tests/smoothing_replay_tests.cpp)
target_link_libraries(rgn.editor-smoothing-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-smoothing-tests)
add_test(NAME rgn.editor-smoothing COMMAND rgn.editor-smoothing-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
    "${CMAKE_CURRENT_BINARY_DIR}/smoothing-contracts")
set_tests_properties(rgn.editor-smoothing PROPERTIES
    LABELS "editor;navigation;smoothing;collision;regression" TIMEOUT 240)
add_executable(rgn.editor-incremental-tests tests/incremental_tests.cpp)
add_executable(rgn.editor-crowd-routes-tests tests/crowd_routes_tests.cpp)
target_link_libraries(rgn.editor-crowd-routes-tests PRIVATE rgn_editor_model)
target_include_directories(rgn.editor-crowd-routes-tests PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_enable_clang_tidy(rgn.editor-crowd-routes-tests)
add_test(NAME rgn.editor-crowd-routes COMMAND rgn.editor-crowd-routes-tests
    "${CMAKE_CURRENT_BINARY_DIR}/crowd-routes-tests")
set_tests_properties(rgn.editor-crowd-routes PROPERTIES TIMEOUT 240 LABELS "editor;crowd;regression")
add_executable(rgn.editor-moving-formation-tests tests/moving_formation_tests.cpp
    "${PROJECT_SOURCE_DIR}/modules/rgn-engine/tests/src/allocation_failure.cpp")
target_include_directories(rgn.editor-moving-formation-tests PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/tests/include")
target_link_libraries(rgn.editor-moving-formation-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-moving-formation-tests)
set(RGN_EDITOR_MOVING_FORMATION_TEST_OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/moving-formation-tests" CACHE PATH
    "Owned output directory for the moving formation regression fixture")
add_test(NAME rgn.editor-moving-formations COMMAND rgn.editor-moving-formation-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json"
    "${RGN_EDITOR_MOVING_FORMATION_TEST_OUTPUT}")
set_tests_properties(rgn.editor-moving-formations PROPERTIES TIMEOUT 240 LABELS "editor;coordination;regression")
add_executable(rgn.editor-moving-deformation-corpus-tests tests/moving_deformation_corpus_tests.cpp)
target_link_libraries(rgn.editor-moving-deformation-corpus-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-moving-deformation-corpus-tests)
add_test(NAME rgn.editor-moving-deformation-corpus COMMAND rgn.editor-moving-deformation-corpus-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" "${CMAKE_CURRENT_BINARY_DIR}/moving-deformation-corpus")
set_tests_properties(rgn.editor-moving-deformation-corpus PROPERTIES TIMEOUT 240 LABELS "editor;coordination;corpus;regression")
add_test(NAME rgn.editor-moving-deformation-large COMMAND rgn.editor-moving-deformation-corpus-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" "${CMAKE_CURRENT_BINARY_DIR}/moving-deformation-ground-large" --ground-large)
set_tests_properties(rgn.editor-moving-deformation-large PROPERTIES TIMEOUT 240 LABELS "editor;coordination;corpus;scale;regression")
add_test(NAME rgn.editor-moving-deformation-volume-large COMMAND rgn.editor-moving-deformation-corpus-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" "${CMAKE_CURRENT_BINARY_DIR}/moving-deformation-volume-large" --volume-large)
# Full physical Volume replays exceed their unchanged deadline under competing corpus jobs.
# Keep the same workload and 240 s limit; isolate this memory/CPU-heavy validation in CTest.
set_tests_properties(rgn.editor-moving-deformation-volume-large PROPERTIES TIMEOUT 240 RUN_SERIAL TRUE LABELS "editor;coordination;corpus;scale;regression")
add_test(NAME rgn.editor-moving-deformation-diverse COMMAND rgn.editor-moving-deformation-corpus-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" "${CMAKE_CURRENT_BINARY_DIR}/moving-deformation-diverse" --diverse)
set_tests_properties(rgn.editor-moving-deformation-diverse PROPERTIES TIMEOUT 240 LABELS "editor;coordination;corpus;scale;regression")
add_executable(rgn.editor-moving-formation-corpus-tests tests/moving_formation_corpus_tests.cpp)
target_link_libraries(rgn.editor-moving-formation-corpus-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-moving-formation-corpus-tests)
add_test(NAME rgn.editor-moving-formation-corpus COMMAND rgn.editor-moving-formation-corpus-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${RGN_EDITOR_FRAME_TEST_OUTPUT}/moving-formation-corpus")
set_tests_properties(rgn.editor-moving-formation-corpus PROPERTIES TIMEOUT 240 LABELS "editor;coordination;corpus;regression")
add_executable(rgn.editor-moving-formation-groups-tests tests/moving_formation_groups_tests.cpp)
target_link_libraries(rgn.editor-moving-formation-groups-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-moving-formation-groups-tests)
add_test(NAME rgn.editor-moving-formation-groups COMMAND rgn.editor-moving-formation-groups-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" "${CMAKE_CURRENT_BINARY_DIR}/moving-formation-groups")
set_tests_properties(rgn.editor-moving-formation-groups PROPERTIES TIMEOUT 240 LABELS "editor;coordination;regression")
add_executable(rgn.editor-moving-formation-third-tests tests/moving_formation_third_tests.cpp)
target_link_libraries(rgn.editor-moving-formation-third-tests PRIVATE rgn_editor_model)
target_include_directories(rgn.editor-moving-formation-third-tests PRIVATE "${PROJECT_SOURCE_DIR}/modules/rgn-engine/internal")
rgn_enable_clang_tidy(rgn.editor-moving-formation-third-tests)
add_test(NAME rgn.editor-moving-formation-third COMMAND rgn.editor-moving-formation-third-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" "${CMAKE_CURRENT_BINARY_DIR}/moving-formation-third")
set_tests_properties(rgn.editor-moving-formation-third PROPERTIES TIMEOUT 240 LABELS "editor;coordination;regression")

target_link_libraries(rgn.editor-incremental-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-incremental-tests)
add_test(NAME rgn.editor-incremental COMMAND rgn.editor-incremental-tests
    "${CMAKE_CURRENT_BINARY_DIR}/incremental-contracts")
if(RGN_NATIVE_ENABLE_VULKAN)
    add_test(NAME rgn.editor-incremental-gpu COMMAND rgn.editor-incremental-tests
        "${CMAKE_CURRENT_BINARY_DIR}/incremental-gpu-contracts" --gpu)
    set_tests_properties(rgn.editor-incremental-gpu PROPERTIES LABELS "gpu;editor;regression" TIMEOUT 240)
endif()
set_tests_properties(rgn.editor-incremental PROPERTIES
    LABELS "editor;navigation;collision;regression" TIMEOUT 180)
add_executable(rgn.editor-domain-tests tests/domain_tests.cpp)
target_link_libraries(rgn.editor-domain-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-domain-tests)
add_test(NAME rgn.editor-domains COMMAND rgn.editor-domain-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
    "${CMAKE_CURRENT_BINARY_DIR}/domain-contracts")
set_tests_properties(rgn.editor-domains PROPERTIES
    LABELS "editor;navigation;collision;regression" TIMEOUT 120)
target_link_libraries(rgn.editor-fluidity-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-fluidity-tests)
add_test(NAME rgn.editor-fluidity COMMAND rgn.editor-fluidity-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
    "${CMAKE_CURRENT_BINARY_DIR}/fluidity-contracts")
set_tests_properties(rgn.editor-fluidity PROPERTIES
    LABELS "editor;navigation;collision;regression" TIMEOUT 240)
# Separate maps retain all edited/reverse variants, with bounded reports per failure.
foreach(_comfort_case IN ITEMS stair-terrace ramp-catwalk avoidance-patrols
        flight-swarm flight-reactor-spiral city-blocks)
    add_test(NAME rgn.editor-comfort-${_comfort_case}
        COMMAND rgn.editor-fluidity-tests
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
        "${CMAKE_CURRENT_BINARY_DIR}/comfort-contracts/${_comfort_case}" comfort "${_comfort_case}")
    set_tests_properties(rgn.editor-comfort-${_comfort_case} PROPERTIES
        LABELS "editor;navigation;smoothing;collision;regression" TIMEOUT 240)
endforeach()

if(Python3_Interpreter_FOUND)
    add_test(NAME rgn.editor-coordination-maps-ground COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_maps.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
        "${CMAKE_CURRENT_BINARY_DIR}/coordination-maps-ground"
        --case warehouse-chicanes --case canyon-ledge)
    add_test(NAME rgn.editor-coordination-maps-volume COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_maps.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
        "${CMAKE_CURRENT_BINARY_DIR}/coordination-maps-volume"
        --ordinary-volume --case flight-offset-rings --case flight-shaft)
    add_test(NAME rgn.editor-coordination-map-contracts COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_map_contracts.py")
    add_test(NAME rgn.editor-coordination-map-capacity COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_capacity_contracts.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
        "${CMAKE_CURRENT_BINARY_DIR}/coordination-map-capacity")
    set_tests_properties(rgn.editor-coordination-maps-ground rgn.editor-coordination-maps-volume
        PROPERTIES LABELS "editor;navigation;reservations;regression" TIMEOUT 240)
    # Volume's bounded native replay needs an isolated worker; concurrent formation
    # replay can exhaust its wall deadline without changing simulation feasibility.
    set_tests_properties(rgn.editor-coordination-maps-volume PROPERTIES RUN_SERIAL TRUE)
    add_test(NAME rgn.editor-cbs-bounded-maps-ground COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_maps.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
        "${CMAKE_CURRENT_BINARY_DIR}/cbs-bounded-maps-ground"
        --case warehouse-chicanes --case canyon-ledge
        --cbs-search bounded_arrival --objective-factor 1.25)
    add_test(NAME rgn.editor-cbs-bounded-maps-volume COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_maps.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
        "${CMAKE_CURRENT_BINARY_DIR}/cbs-bounded-maps-volume"
        --ordinary-volume --case flight-offset-rings --case flight-shaft
        --cbs-search bounded_arrival --objective-factor 1.25)
    set_tests_properties(rgn.editor-cbs-bounded-maps-ground rgn.editor-cbs-bounded-maps-volume PROPERTIES
        LABELS "editor;navigation;reservations;regression" TIMEOUT 240 RUN_SERIAL TRUE)
    foreach(search IN ITEMS exact bounded_arrival)
        if(search STREQUAL "exact")
            set(objective_factor 1)
        else()
            set(objective_factor 1.25)
        endif()
        add_test(NAME rgn.editor-cbs-generalization-ground-${search} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_maps.py"
            "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
            "${CMAKE_CURRENT_BINARY_DIR}/cbs-generalization-ground-${search}"
            --case serpentine-walls --case slalom-gates
            --cbs-search ${search} --objective-factor ${objective_factor})
        add_test(NAME rgn.editor-cbs-generalization-city-${search} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_maps.py"
            "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
            "${CMAKE_CURRENT_BINARY_DIR}/cbs-generalization-city-${search}"
            --case city-blocks --direction return
            --cbs-search ${search} --objective-factor ${objective_factor})
        add_test(NAME rgn.editor-cbs-generalization-volume-${search} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_maps.py"
            "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
            "${CMAKE_CURRENT_BINARY_DIR}/cbs-generalization-volume-${search}"
            --case flight-asteroids --ordinary-volume
            --cbs-search ${search} --objective-factor ${objective_factor})
        set_tests_properties(rgn.editor-cbs-generalization-ground-${search}
            rgn.editor-cbs-generalization-city-${search} rgn.editor-cbs-generalization-volume-${search}
            PROPERTIES LABELS "editor;navigation;reservations;regression" TIMEOUT 240 RUN_SERIAL TRUE)
    endforeach()
    add_test(NAME rgn.editor-cbs-generalization-refusals COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_map_refusals.py"
        "$<TARGET_FILE:rgn.editor-report>" "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign/city-blocks.json"
        "${CMAKE_CURRENT_BINARY_DIR}/cbs-generalization-refusals")
    set_tests_properties(rgn.editor-cbs-generalization-refusals PROPERTIES
        LABELS "editor;navigation;reservations;contracts" TIMEOUT 120 RUN_SERIAL TRUE)
    set_tests_properties(rgn.editor-coordination-map-contracts PROPERTIES
        LABELS "editor;contracts" TIMEOUT 30)
    set_tests_properties(rgn.editor-coordination-map-capacity PROPERTIES
        LABELS "editor;navigation;memory;regression" TIMEOUT 120)
    add_test(NAME rgn.editor-support-forecast-generality COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/support_forecast_generality.py"
        "$<TARGET_FILE:rgn.editor-report>"
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign/stair-terrace.json"
        "${CMAKE_CURRENT_BINARY_DIR}/support-forecast-generality")
    set_tests_properties(rgn.editor-support-forecast-generality PROPERTIES
        LABELS "editor;navigation;smoothing;collision;regression" TIMEOUT 240)
endif()

target_link_libraries(rgn.editor-job-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-job-tests)
add_test(NAME rgn.editor-jobs COMMAND rgn.editor-job-tests "${CMAKE_CURRENT_BINARY_DIR}/job-contracts")
set_tests_properties(rgn.editor-jobs PROPERTIES LABELS "editor;async" TIMEOUT 90)
target_link_libraries(rgn.editor-wall-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-wall-tests)
add_test(NAME rgn.editor-wall COMMAND rgn.editor-wall-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/wall-support-report.json"
    "${CMAKE_CURRENT_BINARY_DIR}/wall-contracts")
set_tests_properties(rgn.editor-wall PROPERTIES LABELS "editor;navigation;collision" TIMEOUT 120)

# Every executable can be built and launched independently, including headless-only builds.
if(MINGW)
    get_filename_component(_editor_runtime_directory "${CMAKE_CXX_COMPILER}" DIRECTORY)
    get_property(_editor_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    foreach(_editor_target IN LISTS _editor_targets)
        get_target_property(_editor_target_type "${_editor_target}" TYPE)
        if(NOT _editor_target_type STREQUAL "EXECUTABLE")
            continue()
        endif()
        foreach(_editor_runtime IN ITEMS libc++.dll libunwind.dll libwinpthread-1.dll)
            if(EXISTS "${_editor_runtime_directory}/${_editor_runtime}")
                add_custom_command(TARGET "${_editor_target}" POST_BUILD
                    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                        "${_editor_runtime_directory}/${_editor_runtime}"
                        "$<TARGET_FILE_DIR:${_editor_target}>")
            endif()
        endforeach()
    endforeach()
endif()

add_executable(rgn.editor-composed-dynamics-tests tests/composed_dynamics_tests.cpp)
target_link_libraries(rgn.editor-composed-dynamics-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-composed-dynamics-tests)
add_test(NAME rgn.editor-composed-dynamics COMMAND rgn.editor-composed-dynamics-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign" "${CMAKE_CURRENT_BINARY_DIR}/composed-dynamics-contracts")
set_tests_properties(rgn.editor-composed-dynamics PROPERTIES LABELS "editor;motion;regression" TIMEOUT 180)
add_executable(rgn.editor-cbs-reservation-tests tests/cbs_reservation_tests.cpp)
target_link_libraries(rgn.editor-cbs-reservation-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-cbs-reservation-tests)
add_test(NAME rgn.editor-cbs-reservations COMMAND rgn.editor-cbs-reservation-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json" "${CMAKE_CURRENT_BINARY_DIR}/cbs-reservation-tests")
set_tests_properties(rgn.editor-cbs-reservations PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)
add_executable(rgn.editor-cbs-bounded-tests tests/cbs_bounded_tests.cpp)
target_link_libraries(rgn.editor-cbs-bounded-tests PRIVATE rgn_editor_model)
rgn_enable_clang_tidy(rgn.editor-cbs-bounded-tests)
add_test(NAME rgn.editor-cbs-bounded COMMAND rgn.editor-cbs-bounded-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json" "${CMAKE_CURRENT_BINARY_DIR}/cbs-bounded-tests")
set_tests_properties(rgn.editor-cbs-bounded PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)

# Compile every Studio consumer after internal contract/package migrations.
get_property(rgn_editor_owned_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
add_custom_target(rgn_editor_owned DEPENDS ${rgn_editor_owned_targets})
