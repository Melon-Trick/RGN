if(NOT BEYONDTHESTARS_NATIVE_ENABLE_GROUND OR NOT BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
    message(FATAL_ERROR "The editor requires Ground and avoidance")
endif()

# View configuration is usable without Engine, physics, ImGui or a renderer.
add_library(bts_editor_view STATIC src/view/view_options.cpp)
target_include_directories(bts_editor_view PUBLIC include)
target_compile_features(bts_editor_view PUBLIC cxx_std_20)
bts_enable_clang_tidy(bts_editor_view)
add_executable(beyond-the-stars.editor-view-tests tests/view_options_tests.cpp)
target_link_libraries(beyond-the-stars.editor-view-tests PRIVATE bts_editor_view)
bts_enable_clang_tidy(beyond-the-stars.editor-view-tests)
add_test(NAME beyond-the-stars.editor-view COMMAND beyond-the-stars.editor-view-tests)
set_tests_properties(beyond-the-stars.editor-view PROPERTIES LABELS "editor;architecture" TIMEOUT 30)

# Timeline reads actor snapshots; it does not own a Runner or physics scene.
add_library(bts_editor_timeline STATIC src/timeline/run_timeline.cpp src/motion_preview.cpp)
target_include_directories(bts_editor_timeline PUBLIC include)
target_link_libraries(bts_editor_timeline PUBLIC BeyondTheStars::Native)
bts_enable_clang_tidy(bts_editor_timeline)
add_executable(beyond-the-stars.editor-timeline-tests tests/timeline_tests.cpp)
target_link_libraries(beyond-the-stars.editor-timeline-tests PRIVATE bts_editor_timeline)
bts_enable_clang_tidy(beyond-the-stars.editor-timeline-tests)
add_test(NAME beyond-the-stars.editor-timeline COMMAND beyond-the-stars.editor-timeline-tests)
set_tests_properties(beyond-the-stars.editor-timeline PROPERTIES LABELS "editor;architecture" TIMEOUT 30)

# Actor motion publication consumes solver interfaces without Runner, scene or Jolt.
add_library(bts_editor_avoidance_runtime STATIC src/avoidance/orca_runtime.cpp)
target_include_directories(bts_editor_avoidance_runtime PUBLIC include)
target_link_libraries(bts_editor_avoidance_runtime PUBLIC BeyondTheStars::Native)
bts_enable_clang_tidy(bts_editor_avoidance_runtime)
add_executable(beyond-the-stars.editor-avoidance-runtime-tests tests/avoidance_runtime_tests.cpp)
target_link_libraries(beyond-the-stars.editor-avoidance-runtime-tests PRIVATE bts_editor_avoidance_runtime)
bts_enable_clang_tidy(beyond-the-stars.editor-avoidance-runtime-tests)
add_test(NAME beyond-the-stars.editor-avoidance-runtime COMMAND beyond-the-stars.editor-avoidance-runtime-tests)
set_tests_properties(beyond-the-stars.editor-avoidance-runtime PROPERTIES LABELS "editor;architecture;avoidance" TIMEOUT 30)
add_library(bts_editor_actor_motion STATIC src/actors/runtime/motion_support.cpp
    src/actors/runtime/motion_publication.cpp)
target_include_directories(bts_editor_actor_motion PUBLIC include)
target_link_libraries(bts_editor_actor_motion PUBLIC BeyondTheStars::Native)
bts_enable_clang_tidy(bts_editor_actor_motion)
add_executable(beyond-the-stars.editor-actor-motion-tests tests/actor_motion_tests.cpp)
target_link_libraries(beyond-the-stars.editor-actor-motion-tests PRIVATE bts_editor_actor_motion)
bts_enable_clang_tidy(beyond-the-stars.editor-actor-motion-tests)
add_test(NAME beyond-the-stars.editor-actor-motion COMMAND beyond-the-stars.editor-actor-motion-tests)
set_tests_properties(beyond-the-stars.editor-actor-motion PROPERTIES LABELS "editor;architecture;motion" TIMEOUT 30)

# File transport has no model dependency; report values have no scene/runner dependency.
add_library(bts_editor_io STATIC src/framework/io/json_file.cpp)
target_include_directories(bts_editor_io PUBLIC include)
target_include_directories(bts_editor_io SYSTEM PUBLIC "${PROJECT_SOURCE_DIR}/test/integrations/json/single_include")
target_compile_features(bts_editor_io PUBLIC cxx_std_20)
bts_enable_clang_tidy(bts_editor_io)
add_library(bts_editor_reporting STATIC src/reporting/run_report.cpp)
target_include_directories(bts_editor_reporting PUBLIC include)
target_link_libraries(bts_editor_reporting PUBLIC BeyondTheStars::Native)
bts_enable_clang_tidy(bts_editor_reporting)
add_executable(beyond-the-stars.editor-reporting-tests tests/reporting_values_tests.cpp)
target_link_libraries(beyond-the-stars.editor-reporting-tests PRIVATE bts_editor_reporting bts_editor_io)
bts_enable_clang_tidy(beyond-the-stars.editor-reporting-tests)
add_test(NAME beyond-the-stars.editor-reporting COMMAND beyond-the-stars.editor-reporting-tests
    "${CMAKE_CURRENT_BINARY_DIR}/reporting-values")
set_tests_properties(beyond-the-stars.editor-reporting PROPERTIES LABELS "editor;architecture" TIMEOUT 30)

# Geometry is shared by actor bodies and scene objects, without a scene/runner.
add_library(bts_editor_geometry STATIC src/geometry/scene_object.cpp
    src/geometry/primitives/registry.cpp src/geometry/primitives/box.cpp src/geometry/primitives/ramp.cpp
    src/geometry/primitives/stairs.cpp src/geometry/primitives/ladder.cpp src/geometry/primitives/column.cpp
    src/geometry/primitives/bridge.cpp "${PROJECT_SOURCE_DIR}/test/lab/src/geometry/box.cpp")
target_include_directories(bts_editor_geometry PUBLIC include
    PRIVATE "${PROJECT_SOURCE_DIR}/native/internal" "${PROJECT_SOURCE_DIR}/test/lab/include")
target_link_libraries(bts_editor_geometry PUBLIC BeyondTheStars::Native)
bts_enable_clang_tidy(bts_editor_geometry)

# Actor definitions, capabilities and behavior contracts are independent of a scene/runner.
add_library(bts_editor_actors STATIC src/actors/body.cpp src/actors/dynamics.cpp src/actors/capabilities.cpp src/actors/behavior/behavior.cpp src/actors/runtime/admission.cpp)
target_include_directories(bts_editor_actors PUBLIC include PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(bts_editor_actors PUBLIC BeyondTheStars::Native PRIVATE bts_editor_geometry)
bts_enable_clang_tidy(bts_editor_actors)
add_library(bts_editor_navigation_build STATIC src/navigation/build/native_builder.cpp
    src/navigation/build/ground.cpp src/navigation/build/ground_variants.cpp src/navigation/build/volume.cpp)
target_include_directories(bts_editor_navigation_build PUBLIC include)
target_link_libraries(bts_editor_navigation_build PUBLIC BeyondTheStars::Native bts_editor_actors)
bts_enable_clang_tidy(bts_editor_navigation_build)
add_executable(beyond-the-stars.editor-navigation-build-tests tests/navigation_build_tests.cpp)
target_link_libraries(beyond-the-stars.editor-navigation-build-tests PRIVATE bts_editor_navigation_build)
bts_enable_clang_tidy(beyond-the-stars.editor-navigation-build-tests)
add_test(NAME beyond-the-stars.editor-navigation-build COMMAND beyond-the-stars.editor-navigation-build-tests)
set_tests_properties(beyond-the-stars.editor-navigation-build PROPERTIES LABELS "editor;architecture;build" TIMEOUT 60)
add_executable(beyond-the-stars.editor-actor-admission-tests tests/actor_admission_tests.cpp)
target_link_libraries(beyond-the-stars.editor-actor-admission-tests PRIVATE bts_editor_actors)
bts_enable_clang_tidy(beyond-the-stars.editor-actor-admission-tests)
add_test(NAME beyond-the-stars.editor-actor-admission COMMAND beyond-the-stars.editor-actor-admission-tests)

add_executable(beyond-the-stars.editor-actor-body-tests tests/actor_body_tests.cpp)
target_link_libraries(beyond-the-stars.editor-actor-body-tests PRIVATE bts_editor_actors)
bts_enable_clang_tidy(beyond-the-stars.editor-actor-body-tests)
add_test(NAME beyond-the-stars.editor-actor-body COMMAND beyond-the-stars.editor-actor-body-tests)
set_tests_properties(beyond-the-stars.editor-actor-body PROPERTIES LABELS "editor;architecture" TIMEOUT 30)
add_library(bts_editor_actor_codec STATIC src/actors/serialization/actor_codec.cpp)
target_include_directories(bts_editor_actor_codec PUBLIC include)
target_include_directories(bts_editor_actor_codec SYSTEM PUBLIC "${PROJECT_SOURCE_DIR}/test/integrations/json/single_include")
target_link_libraries(bts_editor_actor_codec PUBLIC bts_editor_actors)
bts_enable_clang_tidy(bts_editor_actor_codec)
add_executable(beyond-the-stars.editor-actor-codec-tests tests/actor_codec_tests.cpp)
target_link_libraries(beyond-the-stars.editor-actor-codec-tests PRIVATE bts_editor_actor_codec)
bts_enable_clang_tidy(beyond-the-stars.editor-actor-codec-tests)
add_test(NAME beyond-the-stars.editor-actor-codec COMMAND beyond-the-stars.editor-actor-codec-tests)
set_tests_properties(beyond-the-stars.editor-actor-codec PROPERTIES LABELS "editor;architecture" TIMEOUT 30)

# Brush algorithms share admission and deformation without owning a document.
add_library(bts_editor_terrain_brush STATIC src/scene/terrain/terrain_brush.cpp
    src/scene/terrain/brush/registry.cpp src/scene/terrain/brush/elevate.cpp
    src/scene/terrain/brush/flatten.cpp src/scene/terrain/brush/smooth.cpp)
target_include_directories(bts_editor_terrain_brush PUBLIC include
    PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(bts_editor_terrain_brush PUBLIC BeyondTheStars::Native)
bts_enable_clang_tidy(bts_editor_terrain_brush)

# Scene editing and serialization do not link the runner or physics world.
add_library(bts_editor_scene STATIC
    src/scene/document.cpp src/scene/editing/scene_edit.cpp src/scene/scene_io.cpp src/scene/editing/scene_history.cpp
    src/scene/serialization/scene_decode.cpp src/scene/serialization/scene_encode.cpp
    "${PROJECT_SOURCE_DIR}/test/lab/src/terrain.cpp"
    "${PROJECT_SOURCE_DIR}/test/lab/src/scenario.cpp")
target_include_directories(bts_editor_scene PUBLIC include "${PROJECT_SOURCE_DIR}/test/lab/include"
    PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_link_libraries(bts_editor_scene PUBLIC bts_editor_actor_codec bts_editor_view bts_editor_io bts_editor_geometry bts_editor_terrain_brush)
bts_enable_clang_tidy(bts_editor_scene)
add_executable(beyond-the-stars.editor-terrain-brush-tests tests/terrain_brush_tests.cpp)
target_link_libraries(beyond-the-stars.editor-terrain-brush-tests PRIVATE bts_editor_terrain_brush)
bts_enable_clang_tidy(beyond-the-stars.editor-terrain-brush-tests)
add_test(NAME beyond-the-stars.editor-terrain-brush COMMAND beyond-the-stars.editor-terrain-brush-tests)
set_tests_properties(beyond-the-stars.editor-terrain-brush PROPERTIES LABELS "editor;architecture" TIMEOUT 30)
add_executable(beyond-the-stars.editor-scene-edit-tests tests/scene_edit_tests.cpp)
target_link_libraries(beyond-the-stars.editor-scene-edit-tests PRIVATE bts_editor_scene)
bts_enable_clang_tidy(beyond-the-stars.editor-scene-edit-tests)
add_test(NAME beyond-the-stars.editor-scene-edit COMMAND beyond-the-stars.editor-scene-edit-tests)
set_tests_properties(beyond-the-stars.editor-scene-edit PROPERTIES LABELS "editor;architecture;regression" TIMEOUT 30)

# Camera math is usable without a window or graphics backend.
add_library(bts_editor_camera STATIC src/presentation/camera.cpp)
target_include_directories(bts_editor_camera PUBLIC include)
target_link_libraries(bts_editor_camera PUBLIC BeyondTheStars::Native)
bts_enable_clang_tidy(bts_editor_camera)
add_executable(beyond-the-stars.editor-camera-tests tests/camera_tests.cpp)
target_link_libraries(beyond-the-stars.editor-camera-tests PRIVATE bts_editor_camera)
bts_enable_clang_tidy(beyond-the-stars.editor-camera-tests)
add_test(NAME beyond-the-stars.editor-camera COMMAND beyond-the-stars.editor-camera-tests)
set_tests_properties(beyond-the-stars.editor-camera PROPERTIES LABELS "editor;architecture" TIMEOUT 30)

# Draw recipes consume a read-only scene port and an immediate sink, without GUI/Runner.
add_library(bts_editor_rendering STATIC src/rendering/scene_renderer.cpp src/rendering/primitives.cpp
    src/rendering/terrain.cpp src/rendering/navigation.cpp src/rendering/actors.cpp src/rendering/coordination.cpp)
target_include_directories(bts_editor_rendering PUBLIC include)
target_link_libraries(bts_editor_rendering PUBLIC bts_editor_actors bts_editor_view)
bts_enable_clang_tidy(bts_editor_rendering)
add_executable(beyond-the-stars.editor-rendering-tests tests/scene_rendering_tests.cpp)
target_link_libraries(beyond-the-stars.editor-rendering-tests PRIVATE bts_editor_rendering)
bts_enable_clang_tidy(beyond-the-stars.editor-rendering-tests)
add_test(NAME beyond-the-stars.editor-rendering COMMAND beyond-the-stars.editor-rendering-tests)
set_tests_properties(beyond-the-stars.editor-rendering PROPERTIES LABELS "editor;architecture;rendering" TIMEOUT 30)

include("${PROJECT_SOURCE_DIR}/cmake/jolt.cmake")
add_library(bts_editor_simulation STATIC src/action_session.cpp src/action_session_preview.cpp src/action_session_driven.cpp src/action_trajectory.cpp src/runner_capabilities.cpp src/body_audit.cpp src/reporting/report_io.cpp src/runner_audit.cpp src/runner.cpp src/runner_commands.cpp src/runner_action_commands.cpp src/runner_command_admission.cpp src/runner_frame.cpp src/runner_behavior.cpp src/runner_routing.cpp
)
target_include_directories(bts_editor_simulation PUBLIC include
    "${PROJECT_SOURCE_DIR}/test/lab/include")
target_include_directories(bts_editor_simulation SYSTEM PUBLIC
    "${PROJECT_SOURCE_DIR}/test/integrations/json/single_include")
target_link_libraries(bts_editor_simulation PUBLIC BeyondTheStars::Native bts_editor_view bts_editor_timeline bts_editor_reporting bts_editor_io bts_editor_actor_codec bts_editor_scene bts_editor_actor_motion bts_editor_avoidance_runtime bts_editor_navigation_build PRIVATE Jolt)
target_sources(bts_editor_actors PRIVATE
    src/actors/behavior/registry.cpp src/actors/behavior/once.cpp src/actors/behavior/ping_pong.cpp
    src/actors/behavior/patrol.cpp src/actors/behavior/loop.cpp src/actors/behavior/circle.cpp src/actors/behavior/idle.cpp)
target_include_directories(bts_editor_simulation PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
target_sources(bts_editor_simulation PRIVATE src/ground_motion.cpp src/runner_dynamics.cpp src/runner_traffic.cpp src/runner_reserved_traffic.cpp)
target_sources(bts_editor_simulation PRIVATE src/runner_reservations.cpp src/runner_continuation.cpp)
target_sources(bts_editor_simulation PRIVATE src/runner_formation.cpp
    src/runner_formation_costs.cpp)
target_sources(bts_editor_simulation PRIVATE src/runner_avoidance.cpp src/runner_intent_preparation.cpp)
target_sources(bts_editor_simulation PRIVATE src/runner/preparation/build.cpp src/runner/preparation/build_state.cpp src/runner/preparation/reset.cpp src/runner/preparation/actors.cpp src/runner/preparation/group.cpp src/runner/frame_publication.cpp src/runner/intent_step.cpp)
target_sources(bts_editor_simulation PRIVATE src/runner_moving_formation.cpp)
target_sources(bts_editor_simulation PRIVATE src/runner_reservation_catalog.cpp)
target_include_directories(bts_editor_simulation SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/test/integrations/jolt")
bts_enable_clang_tidy(bts_editor_simulation)

# Async lifetime is independent of simulation; scene preparation is its consumer.
find_package(Threads REQUIRED)
add_library(bts_editor_tasks INTERFACE)
target_include_directories(bts_editor_tasks INTERFACE include)
target_compile_features(bts_editor_tasks INTERFACE cxx_std_20)
target_link_libraries(bts_editor_tasks INTERFACE Threads::Threads)
add_library(bts_editor_jobs STATIC src/jobs/scene_job.cpp src/jobs/scene_preparation.cpp)
target_include_directories(bts_editor_jobs PUBLIC include)
target_link_libraries(bts_editor_jobs PUBLIC bts_editor_simulation bts_editor_tasks)
bts_enable_clang_tidy(bts_editor_jobs)
add_library(bts_editor_model INTERFACE)
target_link_libraries(bts_editor_model INTERFACE bts_editor_simulation bts_editor_jobs)
add_executable(beyond-the-stars.editor-task-tests tests/single_task_tests.cpp)
target_link_libraries(beyond-the-stars.editor-task-tests PRIVATE bts_editor_tasks)
bts_enable_clang_tidy(beyond-the-stars.editor-task-tests)
add_test(NAME beyond-the-stars.editor-tasks COMMAND beyond-the-stars.editor-task-tests)
set_tests_properties(beyond-the-stars.editor-tasks PROPERTIES LABELS "editor;architecture" TIMEOUT 30)

if(BEYONDTHESTARS_BUILD_EDITOR)
add_library(bts_editor_graphics STATIC src/graphics_backend.cpp
    vendor/imgui/imgui.cpp vendor/imgui/imgui_draw.cpp
    vendor/imgui/imgui_tables.cpp vendor/imgui/imgui_widgets.cpp vendor/imguizmo/ImGuizmo.cpp)
target_include_directories(bts_editor_graphics SYSTEM PUBLIC vendor/imgui vendor/sokol vendor/imguizmo)
target_compile_features(bts_editor_graphics PUBLIC cxx_std_20)
if(WIN32)
    target_compile_definitions(bts_editor_graphics PUBLIC SOKOL_D3D11)
    target_link_libraries(bts_editor_graphics PUBLIC d3d11 dxgi dxguid user32 gdi32 shell32 ole32)
elseif(APPLE)
    enable_language(OBJCXX)
    set_target_properties(bts_editor_graphics PROPERTIES OBJCXX_STANDARD 20 OBJCXX_STANDARD_REQUIRED YES)
    set_source_files_properties(src/graphics_backend.cpp PROPERTIES LANGUAGE OBJCXX)
    target_compile_definitions(bts_editor_graphics PUBLIC SOKOL_METAL)
    target_link_libraries(bts_editor_graphics PUBLIC "-framework Cocoa" "-framework Metal" "-framework MetalKit" "-framework QuartzCore")
elseif(UNIX)
    find_package(X11 REQUIRED)
    find_package(OpenGL REQUIRED)
    target_compile_definitions(bts_editor_graphics PUBLIC SOKOL_GLCORE)
    target_link_libraries(bts_editor_graphics PUBLIC X11::X11 X11::Xi X11::Xcursor OpenGL::GL dl pthread)
else()
    message(FATAL_ERROR "Supported editor hosts: Windows, Linux, macOS")
endif()

add_library(bts_editor_viewport_backend STATIC src/viewport/sokol/renderer.cpp src/viewport/sokol/render_target.cpp)
target_include_directories(bts_editor_viewport_backend PUBLIC include)
target_link_libraries(bts_editor_viewport_backend PUBLIC bts_editor_rendering bts_editor_graphics)
bts_enable_clang_tidy(bts_editor_viewport_backend)

add_library(bts_editor_selection STATIC src/viewport/selection/controller.cpp src/viewport/selection/picking.cpp src/viewport/selection/selection.cpp src/viewport/selection/placement.cpp)
target_link_libraries(bts_editor_selection PUBLIC bts_editor_scene)
bts_enable_clang_tidy(bts_editor_selection)

add_executable(beyond-the-stars.editor-selection-tests tests/selection_tests.cpp)
target_link_libraries(beyond-the-stars.editor-selection-tests PRIVATE bts_editor_selection)
bts_enable_clang_tidy(beyond-the-stars.editor-selection-tests)
add_test(NAME beyond-the-stars.editor-selection COMMAND beyond-the-stars.editor-selection-tests)

add_library(bts_editor_interaction STATIC src/application_state.cpp src/application_jobs.cpp src/viewport/input/selection.cpp src/file_dialog.cpp src/agent_capability_panel.cpp src/dynamics_panel.cpp src/runner_panel.cpp src/timeline_panel.cpp)
target_sources(bts_editor_interaction PRIVATE src/formation_panel.cpp)
target_sources(bts_editor_interaction PRIVATE src/avoidance_panel.cpp)
target_link_libraries(bts_editor_interaction PUBLIC bts_editor_model bts_editor_graphics bts_editor_camera bts_editor_selection)
target_include_directories(bts_editor_interaction SYSTEM PRIVATE vendor/portable-file-dialogs)
if(WIN32)
    target_link_libraries(bts_editor_interaction PUBLIC comdlg32)
endif()
bts_enable_clang_tidy(bts_editor_interaction)
add_executable(beyond-the-stars.editor-input-tests tests/input_tests.cpp)
target_link_libraries(beyond-the-stars.editor-input-tests PRIVATE bts_editor_interaction)
bts_enable_clang_tidy(beyond-the-stars.editor-input-tests)
add_test(NAME beyond-the-stars.editor-input COMMAND beyond-the-stars.editor-input-tests)
set_tests_properties(beyond-the-stars.editor-input PROPERTIES LABELS "editor;interaction" TIMEOUT 30)

add_library(bts_editor_viewport_controls STATIC src/viewport/input/chrome.cpp src/viewport/input/gizmo.cpp src/viewport/input/pointer.cpp src/viewport/input/terrain.cpp src/viewport/input/presentation.cpp src/viewport/scene_view.cpp)
target_link_libraries(bts_editor_viewport_controls PUBLIC bts_editor_interaction)
bts_enable_clang_tidy(bts_editor_viewport_controls)
add_executable(beyond-the-stars.editor-viewport-input-tests tests/viewport_input_tests.cpp)
target_include_directories(beyond-the-stars.editor-viewport-input-tests PRIVATE src)
target_link_libraries(beyond-the-stars.editor-viewport-input-tests PRIVATE bts_editor_viewport_controls)
bts_enable_clang_tidy(beyond-the-stars.editor-viewport-input-tests)
add_test(NAME beyond-the-stars.editor-viewport-input COMMAND beyond-the-stars.editor-viewport-input-tests)
set_tests_properties(beyond-the-stars.editor-viewport-input PROPERTIES LABELS "editor;architecture;interaction" TIMEOUT 30)

add_executable(beyond-the-stars.editor src/main.cpp src/panels.cpp src/object_panel.cpp src/actor_panel.cpp src/viewport/window.cpp  src/viewport_annotations.cpp src/capture.cpp)
target_link_libraries(beyond-the-stars.editor PRIVATE bts_editor_interaction bts_editor_rendering bts_editor_viewport_backend bts_editor_viewport_controls)
bts_enable_clang_tidy(beyond-the-stars.editor)
endif()
add_executable(beyond-the-stars.editor-tests tests/editor_tests.cpp)
add_executable(beyond-the-stars.editor-behavior-tests tests/behavior_targets_tests.cpp)
target_link_libraries(beyond-the-stars.editor-behavior-tests PRIVATE bts_editor_actors)
bts_enable_clang_tidy(beyond-the-stars.editor-behavior-tests)
add_test(NAME beyond-the-stars.editor-behavior COMMAND beyond-the-stars.editor-behavior-tests)
set_tests_properties(beyond-the-stars.editor-behavior PROPERTIES LABELS "editor;architecture;regression" TIMEOUT 30)
add_executable(beyond-the-stars.editor-scene-geometry-tests tests/scene_geometry_tests.cpp)
target_link_libraries(beyond-the-stars.editor-scene-geometry-tests PRIVATE bts_editor_geometry)
bts_enable_clang_tidy(beyond-the-stars.editor-scene-geometry-tests)
add_test(NAME beyond-the-stars.editor-scene-geometry COMMAND beyond-the-stars.editor-scene-geometry-tests)
set_tests_properties(beyond-the-stars.editor-scene-geometry PROPERTIES LABELS "editor;architecture;regression" TIMEOUT 30)
add_executable(beyond-the-stars.editor-formation-tests tests/formation_tests.cpp)
target_link_libraries(beyond-the-stars.editor-formation-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-formation-tests)
add_test(NAME beyond-the-stars.editor-formations COMMAND beyond-the-stars.editor-formation-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json" "${CMAKE_CURRENT_BINARY_DIR}/formation-tests")
set_tests_properties(beyond-the-stars.editor-formations PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 240)
add_executable(beyond-the-stars.editor-reservation-tests tests/reservation_tests.cpp)
add_executable(beyond-the-stars.editor-action-reservation-tests tests/action_reservation_tests.cpp)
target_link_libraries(beyond-the-stars.editor-action-reservation-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-action-reservation-tests)
add_test(NAME beyond-the-stars.editor-action-reservations COMMAND beyond-the-stars.editor-action-reservation-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign" "${CMAKE_CURRENT_BINARY_DIR}/action-reservation-tests")
set_tests_properties(beyond-the-stars.editor-action-reservations PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)

add_executable(beyond-the-stars.editor-action-continuation-tests tests/action_continuation_tests.cpp)
target_link_libraries(beyond-the-stars.editor-action-continuation-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-action-continuation-tests)
add_test(NAME beyond-the-stars.editor-action-continuation COMMAND beyond-the-stars.editor-action-continuation-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign" "${CMAKE_CURRENT_BINARY_DIR}/action-continuation-tests")
set_tests_properties(beyond-the-stars.editor-action-continuation PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)

target_link_libraries(beyond-the-stars.editor-reservation-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-reservation-tests)
add_test(NAME beyond-the-stars.editor-reservations COMMAND beyond-the-stars.editor-reservation-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json" "${CMAKE_CURRENT_BINARY_DIR}/reservation-tests")
set_tests_properties(beyond-the-stars.editor-reservations PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)
add_executable(beyond-the-stars.editor-reserved-traffic-tests tests/reserved_traffic_tests.cpp)
target_link_libraries(beyond-the-stars.editor-reserved-traffic-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-reserved-traffic-tests)
add_test(NAME beyond-the-stars.editor-reserved-traffic COMMAND beyond-the-stars.editor-reserved-traffic-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json"
    "${PROJECT_BINARY_DIR}/editor-reserved-traffic")
set_tests_properties(beyond-the-stars.editor-reserved-traffic PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 180)
add_executable(beyond-the-stars.editor-traffic-tests tests/traffic_tests.cpp)
target_link_libraries(beyond-the-stars.editor-traffic-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-traffic-tests)
add_test(NAME beyond-the-stars.editor-traffic COMMAND beyond-the-stars.editor-traffic-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json" "${CMAKE_CURRENT_BINARY_DIR}/traffic-tests")
set_tests_properties(beyond-the-stars.editor-traffic PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)
target_link_libraries(beyond-the-stars.editor-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-tests)
add_test(NAME beyond-the-stars.editor-contracts COMMAND beyond-the-stars.editor-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json")
set_tests_properties(beyond-the-stars.editor-contracts PROPERTIES LABELS "editor;navigation;corpus" TIMEOUT 120)
if(Python3_Interpreter_FOUND)
    add_test(NAME beyond-the-stars.editor-formation-routing COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/formation_routing.py"
        "$<TARGET_FILE:beyond-the-stars.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/formation-routing")
    set_tests_properties(beyond-the-stars.editor-formation-routing PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 240)
    add_test(NAME beyond-the-stars.editor-coordination-variants COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_variants.py"
        "$<TARGET_FILE:beyond-the-stars.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/coordination-variants")
    set_tests_properties(beyond-the-stars.editor-coordination-variants PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 240)
    add_test(NAME beyond-the-stars.editor-catalog-slot COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_variants.py"
        "$<TARGET_FILE:beyond-the-stars.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/catalog-slot" --obstacles)
    set_tests_properties(beyond-the-stars.editor-catalog-slot PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)
    add_test(NAME beyond-the-stars.editor-catalog-occupancy-variants COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_variants.py"
        "$<TARGET_FILE:beyond-the-stars.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/catalog-occupancy-variants" --physical-variants)
    set_tests_properties(beyond-the-stars.editor-catalog-occupancy-variants PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)
    add_test(NAME beyond-the-stars.editor-catalog-12 COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_variants.py"
        "$<TARGET_FILE:beyond-the-stars.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/catalog-12" --large-catalog)
    set_tests_properties(beyond-the-stars.editor-catalog-12 PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 240)
    if(BEYONDTHESTARS_NATIVE_ENABLE_VULKAN)
      add_test(NAME beyond-the-stars.editor-coordination-variants-gpu COMMAND "${Python3_EXECUTABLE}"
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_variants.py"
          "$<TARGET_FILE:beyond-the-stars.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/coordination-variants-gpu" --gpu)
      set_tests_properties(beyond-the-stars.editor-coordination-variants-gpu PROPERTIES LABELS "editor;navigation;regression;gpu" TIMEOUT 120)
      add_test(NAME beyond-the-stars.editor-catalog-slot-gpu COMMAND "${Python3_EXECUTABLE}"
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/coordination_variants.py"
          "$<TARGET_FILE:beyond-the-stars.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/catalog-slot-gpu" --gpu --obstacles)
      set_tests_properties(beyond-the-stars.editor-catalog-slot-gpu PROPERTIES LABELS "editor;navigation;regression;gpu" TIMEOUT 120)
    endif()
    add_test(NAME beyond-the-stars.editor-boundaries COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/test/check_studio_boundaries.py")
    add_test(NAME beyond-the-stars.editor-boundaries-guard COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/test/test_studio_boundaries.py")
    set_tests_properties(beyond-the-stars.editor-boundaries beyond-the-stars.editor-boundaries-guard
        PROPERTIES LABELS "editor;architecture" TIMEOUT 30)
    add_test(NAME beyond-the-stars.editor-vendor COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/verify_vendor.py")
    set_tests_properties(beyond-the-stars.editor-vendor PROPERTIES LABELS "editor;quality")
endif()

add_executable(beyond-the-stars.editor-report src/report_main.cpp)
target_link_libraries(beyond-the-stars.editor-report PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-report)
if(Python3_Interpreter_FOUND)
    add_test(NAME beyond-the-stars.editor-crowd-stopping COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_stopping_contracts.py"
        "$<TARGET_FILE:beyond-the-stars.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-stopping-contracts")
    set_tests_properties(beyond-the-stars.editor-crowd-stopping PROPERTIES LABELS "editor;headless;avoidance;regression" TIMEOUT 180)
    foreach(crowd_variant reverse shuffle-19 shuffle-37)
        add_test(NAME beyond-the-stars.editor-crowd-stopping-${crowd_variant} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_stopping_contracts.py"
            "$<TARGET_FILE:beyond-the-stars.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-stopping-contracts" "${crowd_variant}")
        set_tests_properties(beyond-the-stars.editor-crowd-stopping-${crowd_variant} PROPERTIES LABELS "editor;headless;avoidance;regression" TIMEOUT 180)
    endforeach()
    add_test(NAME beyond-the-stars.editor-crowd-audit COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_matrix_contracts.py")
    set_tests_properties(beyond-the-stars.editor-crowd-audit PROPERTIES LABELS "editor;headless;regression" TIMEOUT 30)
    # Keep every established scene under all three input orders; the full diagnostic
    # matrix additionally retains three open congestion reproductions.
    foreach(crowd_order forward reverse shuffle-19)
        set(crowd_test beyond-the-stars.editor-crowd-diverse)
        if(NOT crowd_order STREQUAL "forward")
            string(APPEND crowd_test "-${crowd_order}")
        endif()
        add_test(NAME ${crowd_test} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_matrix.py"
            "$<TARGET_FILE:beyond-the-stars.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-diverse-contracts"
            --unique-run --order ${crowd_order} --case ring64 --case ellipse128 --case mixed128
            --case translated96 --case two-goals128 --case flight64)
        set_tests_properties(${crowd_test} PROPERTIES LABELS "editor;headless;avoidance;regression" TIMEOUT 180)
        add_test(NAME beyond-the-stars.editor-crowd-rotated-${crowd_order} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/crowd_matrix.py"
            "$<TARGET_FILE:beyond-the-stars.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/crowd-rotated-contracts"
            --unique-run --order ${crowd_order} --transform quarter-turn --case ellipse128)
        set_tests_properties(beyond-the-stars.editor-crowd-rotated-${crowd_order} PROPERTIES
            LABELS "editor;headless;avoidance;regression" TIMEOUT 180)
    endforeach()
    add_test(NAME beyond-the-stars.editor-headless-launcher COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/headless_contracts.py"
        "$<TARGET_FILE:beyond-the-stars.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/headless-contracts")
    set_tests_properties(beyond-the-stars.editor-headless-launcher PROPERTIES LABELS "editor;headless" TIMEOUT 120)
    add_test(NAME beyond-the-stars.editor-campaign COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/campaign_contracts.py"
        "$<TARGET_FILE:beyond-the-stars.editor-report>" "${CMAKE_CURRENT_BINARY_DIR}/campaign-contracts")
    set_tests_properties(beyond-the-stars.editor-campaign PROPERTIES
        LABELS "editor;headless;navigation;regression" TIMEOUT 300)
endif()
add_executable(beyond-the-stars.editor-dynamics-tests tests/dynamics_tests.cpp)
target_link_libraries(beyond-the-stars.editor-dynamics-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-dynamics-tests)
add_test(NAME beyond-the-stars.editor-dynamics COMMAND beyond-the-stars.editor-dynamics-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json"
    "${CMAKE_CURRENT_BINARY_DIR}/dynamics-contracts"
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign/jump-ravine.json")
set_tests_properties(beyond-the-stars.editor-dynamics PROPERTIES LABELS "editor;motion;regression" TIMEOUT 120)

add_executable(beyond-the-stars.editor-report-tests tests/report_tests.cpp)
target_link_libraries(beyond-the-stars.editor-report-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-report-tests)
add_test(NAME beyond-the-stars.editor-reports COMMAND beyond-the-stars.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/report-contracts")
set_tests_properties(beyond-the-stars.editor-reports PROPERTIES LABELS "editor;collision;corpus" TIMEOUT 120)
add_test(NAME beyond-the-stars.editor-reservation-corpus COMMAND beyond-the-stars.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/reservation-corpus" reservations)
set_tests_properties(beyond-the-stars.editor-reservation-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)
add_test(NAME beyond-the-stars.editor-traffic-corpus COMMAND beyond-the-stars.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/traffic-corpus" traffic)
set_tests_properties(beyond-the-stars.editor-traffic-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)
add_test(NAME beyond-the-stars.editor-reserved-traffic-corpus COMMAND beyond-the-stars.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/reserved-traffic-corpus" reserved-traffic)
set_tests_properties(beyond-the-stars.editor-reserved-traffic-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)
add_test(NAME beyond-the-stars.editor-formation-corpus COMMAND beyond-the-stars.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/formation-corpus" formation)
set_tests_properties(beyond-the-stars.editor-formation-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)
add_test(NAME beyond-the-stars.editor-replan-corpus COMMAND beyond-the-stars.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/replan-corpus" replan)
set_tests_properties(beyond-the-stars.editor-replan-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)

add_test(NAME beyond-the-stars.editor-recovery-corpus COMMAND beyond-the-stars.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/recovery-corpus" recovery)
set_tests_properties(beyond-the-stars.editor-recovery-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)
add_test(NAME beyond-the-stars.editor-braking-corpus COMMAND beyond-the-stars.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/braking-corpus" braking)
set_tests_properties(beyond-the-stars.editor-braking-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)
add_test(NAME beyond-the-stars.editor-temporal-corpus COMMAND beyond-the-stars.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/temporal-corpus" temporal)
set_tests_properties(beyond-the-stars.editor-temporal-corpus PROPERTIES LABELS "editor;navigation;collision;corpus" TIMEOUT 180)

add_executable(beyond-the-stars.editor-wall-tests tests/wall_tests.cpp)
add_executable(beyond-the-stars.editor-port-tests tests/port_tests.cpp)
target_link_libraries(beyond-the-stars.editor-port-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-port-tests)
add_test(NAME beyond-the-stars.editor-port COMMAND beyond-the-stars.editor-port-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/port-montagne.json"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/port-long-budget.json"
    "${CMAKE_CURRENT_BINARY_DIR}/port-contracts")
set_tests_properties(beyond-the-stars.editor-port PROPERTIES LABELS "editor;navigation;collision;regression" TIMEOUT 240)
add_executable(beyond-the-stars.editor-job-tests tests/scene_job_tests.cpp)
add_executable(beyond-the-stars.editor-intent-step-tests tests/runner_intent_step_tests.cpp)
target_link_libraries(beyond-the-stars.editor-intent-step-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-intent-step-tests)
add_test(NAME beyond-the-stars.editor-intent-step COMMAND beyond-the-stars.editor-intent-step-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
    "${CMAKE_CURRENT_BINARY_DIR}/intent-step-contracts")
set_tests_properties(beyond-the-stars.editor-intent-step PROPERTIES LABELS "editor;avoidance;async;regression" TIMEOUT 180)
add_test(NAME beyond-the-stars.editor-intent-step-stopping COMMAND beyond-the-stars.editor-intent-step-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
    "${CMAKE_CURRENT_BINARY_DIR}/intent-step-stopping-contracts" stopping)
set_tests_properties(beyond-the-stars.editor-intent-step-stopping PROPERTIES LABELS "editor;avoidance;async;regression" TIMEOUT 180 RUN_SERIAL TRUE)
add_executable(beyond-the-stars.editor-intent-job-tests tests/scene_job_intents_tests.cpp
    "${PROJECT_SOURCE_DIR}/native/tests/src/allocation_failure.cpp")
target_link_libraries(beyond-the-stars.editor-intent-job-tests PRIVATE bts_editor_model)
target_include_directories(beyond-the-stars.editor-intent-job-tests PRIVATE "${PROJECT_SOURCE_DIR}/native/tests/include")
bts_enable_clang_tidy(beyond-the-stars.editor-intent-job-tests)
add_test(NAME beyond-the-stars.editor-intent-job COMMAND beyond-the-stars.editor-intent-job-tests)
set_tests_properties(beyond-the-stars.editor-intent-job PROPERTIES LABELS "editor;avoidance;async;regression" TIMEOUT 60)
add_executable(beyond-the-stars.editor-fluidity-tests tests/fluidity_tests.cpp)
add_executable(beyond-the-stars.editor-smoothing-tests tests/smoothing_replay_tests.cpp)
target_link_libraries(beyond-the-stars.editor-smoothing-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-smoothing-tests)
add_test(NAME beyond-the-stars.editor-smoothing COMMAND beyond-the-stars.editor-smoothing-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
    "${CMAKE_CURRENT_BINARY_DIR}/smoothing-contracts")
set_tests_properties(beyond-the-stars.editor-smoothing PROPERTIES
    LABELS "editor;navigation;smoothing;collision;regression" TIMEOUT 240)
add_executable(beyond-the-stars.editor-incremental-tests tests/incremental_tests.cpp)
add_executable(beyond-the-stars.editor-crowd-routes-tests tests/crowd_routes_tests.cpp)
target_link_libraries(beyond-the-stars.editor-crowd-routes-tests PRIVATE bts_editor_model)
target_include_directories(beyond-the-stars.editor-crowd-routes-tests PRIVATE "${PROJECT_SOURCE_DIR}/native/internal")
bts_enable_clang_tidy(beyond-the-stars.editor-crowd-routes-tests)
add_test(NAME beyond-the-stars.editor-crowd-routes COMMAND beyond-the-stars.editor-crowd-routes-tests
    "${CMAKE_CURRENT_BINARY_DIR}/crowd-routes-tests")
set_tests_properties(beyond-the-stars.editor-crowd-routes PROPERTIES TIMEOUT 240 LABELS "editor;crowd;regression")
add_executable(beyond-the-stars.editor-moving-formation-tests tests/moving_formation_tests.cpp)
target_link_libraries(beyond-the-stars.editor-moving-formation-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-moving-formation-tests)
add_test(NAME beyond-the-stars.editor-moving-formations COMMAND beyond-the-stars.editor-moving-formation-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json"
    "${CMAKE_CURRENT_BINARY_DIR}/moving-formation-tests")
set_tests_properties(beyond-the-stars.editor-moving-formations PROPERTIES TIMEOUT 240 LABELS "editor;coordination;regression")
add_executable(beyond-the-stars.editor-moving-deformation-corpus-tests tests/moving_deformation_corpus_tests.cpp)
target_link_libraries(beyond-the-stars.editor-moving-deformation-corpus-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-moving-deformation-corpus-tests)
add_test(NAME beyond-the-stars.editor-moving-deformation-corpus COMMAND beyond-the-stars.editor-moving-deformation-corpus-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" "${CMAKE_CURRENT_BINARY_DIR}/moving-deformation-corpus")
set_tests_properties(beyond-the-stars.editor-moving-deformation-corpus PROPERTIES TIMEOUT 240 LABELS "editor;coordination;corpus;regression")
add_test(NAME beyond-the-stars.editor-moving-deformation-large COMMAND beyond-the-stars.editor-moving-deformation-corpus-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" "${CMAKE_CURRENT_BINARY_DIR}/moving-deformation-ground-large" --ground-large)
set_tests_properties(beyond-the-stars.editor-moving-deformation-large PROPERTIES TIMEOUT 240 LABELS "editor;coordination;corpus;scale;regression")
add_test(NAME beyond-the-stars.editor-moving-deformation-volume-large COMMAND beyond-the-stars.editor-moving-deformation-corpus-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" "${CMAKE_CURRENT_BINARY_DIR}/moving-deformation-volume-large" --volume-large)
# Full physical Volume replays exceed their unchanged deadline under competing corpus jobs.
# Keep the same workload and 240 s limit; isolate this memory/CPU-heavy validation in CTest.
set_tests_properties(beyond-the-stars.editor-moving-deformation-volume-large PROPERTIES TIMEOUT 240 RUN_SERIAL TRUE LABELS "editor;coordination;corpus;scale;regression")
add_test(NAME beyond-the-stars.editor-moving-deformation-diverse COMMAND beyond-the-stars.editor-moving-deformation-corpus-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" "${CMAKE_CURRENT_BINARY_DIR}/moving-deformation-diverse" --diverse)
set_tests_properties(beyond-the-stars.editor-moving-deformation-diverse PROPERTIES TIMEOUT 240 LABELS "editor;coordination;corpus;scale;regression")
add_executable(beyond-the-stars.editor-moving-formation-corpus-tests tests/moving_formation_corpus_tests.cpp)
target_link_libraries(beyond-the-stars.editor-moving-formation-corpus-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-moving-formation-corpus-tests)
add_test(NAME beyond-the-stars.editor-moving-formation-corpus COMMAND beyond-the-stars.editor-moving-formation-corpus-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/moving-formation-corpus")
set_tests_properties(beyond-the-stars.editor-moving-formation-corpus PROPERTIES TIMEOUT 240 LABELS "editor;coordination;corpus;regression")
add_executable(beyond-the-stars.editor-moving-formation-groups-tests tests/moving_formation_groups_tests.cpp)
target_link_libraries(beyond-the-stars.editor-moving-formation-groups-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-moving-formation-groups-tests)
add_test(NAME beyond-the-stars.editor-moving-formation-groups COMMAND beyond-the-stars.editor-moving-formation-groups-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" "${CMAKE_CURRENT_BINARY_DIR}/moving-formation-groups")
set_tests_properties(beyond-the-stars.editor-moving-formation-groups PROPERTIES TIMEOUT 240 LABELS "editor;coordination;regression")
add_executable(beyond-the-stars.editor-moving-formation-third-tests tests/moving_formation_third_tests.cpp)
target_link_libraries(beyond-the-stars.editor-moving-formation-third-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-moving-formation-third-tests)
add_test(NAME beyond-the-stars.editor-moving-formation-third COMMAND beyond-the-stars.editor-moving-formation-third-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj" "${CMAKE_CURRENT_BINARY_DIR}/moving-formation-third")
set_tests_properties(beyond-the-stars.editor-moving-formation-third PROPERTIES TIMEOUT 240 LABELS "editor;coordination;regression")

target_link_libraries(beyond-the-stars.editor-incremental-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-incremental-tests)
add_test(NAME beyond-the-stars.editor-incremental COMMAND beyond-the-stars.editor-incremental-tests
    "${CMAKE_CURRENT_BINARY_DIR}/incremental-contracts")
if(BEYONDTHESTARS_NATIVE_ENABLE_VULKAN)
    add_test(NAME beyond-the-stars.editor-incremental-gpu COMMAND beyond-the-stars.editor-incremental-tests
        "${CMAKE_CURRENT_BINARY_DIR}/incremental-gpu-contracts" --gpu)
    set_tests_properties(beyond-the-stars.editor-incremental-gpu PROPERTIES LABELS "gpu;editor;regression" TIMEOUT 240)
endif()
set_tests_properties(beyond-the-stars.editor-incremental PROPERTIES
    LABELS "editor;navigation;collision;regression" TIMEOUT 180)
add_executable(beyond-the-stars.editor-domain-tests tests/domain_tests.cpp)
target_link_libraries(beyond-the-stars.editor-domain-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-domain-tests)
add_test(NAME beyond-the-stars.editor-domains COMMAND beyond-the-stars.editor-domain-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
    "${CMAKE_CURRENT_BINARY_DIR}/domain-contracts")
set_tests_properties(beyond-the-stars.editor-domains PROPERTIES
    LABELS "editor;navigation;collision;regression" TIMEOUT 120)
target_link_libraries(beyond-the-stars.editor-fluidity-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-fluidity-tests)
add_test(NAME beyond-the-stars.editor-fluidity COMMAND beyond-the-stars.editor-fluidity-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
    "${CMAKE_CURRENT_BINARY_DIR}/fluidity-contracts")
set_tests_properties(beyond-the-stars.editor-fluidity PROPERTIES
    LABELS "editor;navigation;collision;regression" TIMEOUT 240)
# Separate maps retain all edited/reverse variants, with bounded reports per failure.
foreach(_comfort_case IN ITEMS stair-terrace ramp-catwalk avoidance-patrols
        flight-swarm flight-reactor-spiral city-blocks)
    add_test(NAME beyond-the-stars.editor-comfort-${_comfort_case}
        COMMAND beyond-the-stars.editor-fluidity-tests
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign"
        "${CMAKE_CURRENT_BINARY_DIR}/comfort-contracts/${_comfort_case}" comfort "${_comfort_case}")
    set_tests_properties(beyond-the-stars.editor-comfort-${_comfort_case} PROPERTIES
        LABELS "editor;navigation;smoothing;collision;regression" TIMEOUT 240)
endforeach()

target_link_libraries(beyond-the-stars.editor-job-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-job-tests)
add_test(NAME beyond-the-stars.editor-jobs COMMAND beyond-the-stars.editor-job-tests "${CMAKE_CURRENT_BINARY_DIR}/job-contracts")
set_tests_properties(beyond-the-stars.editor-jobs PROPERTIES LABELS "editor;async" TIMEOUT 90)
target_link_libraries(beyond-the-stars.editor-wall-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-wall-tests)
add_test(NAME beyond-the-stars.editor-wall COMMAND beyond-the-stars.editor-wall-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/wall-support-report.json"
    "${CMAKE_CURRENT_BINARY_DIR}/wall-contracts")
set_tests_properties(beyond-the-stars.editor-wall PROPERTIES LABELS "editor;navigation;collision" TIMEOUT 120)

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

add_executable(beyond-the-stars.editor-composed-dynamics-tests tests/composed_dynamics_tests.cpp)
target_link_libraries(beyond-the-stars.editor-composed-dynamics-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-composed-dynamics-tests)
add_test(NAME beyond-the-stars.editor-composed-dynamics COMMAND beyond-the-stars.editor-composed-dynamics-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/campaign" "${CMAKE_CURRENT_BINARY_DIR}/composed-dynamics-contracts")
set_tests_properties(beyond-the-stars.editor-composed-dynamics PROPERTIES LABELS "editor;motion;regression" TIMEOUT 180)
add_executable(beyond-the-stars.editor-cbs-reservation-tests tests/cbs_reservation_tests.cpp)
target_link_libraries(beyond-the-stars.editor-cbs-reservation-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-cbs-reservation-tests)
add_test(NAME beyond-the-stars.editor-cbs-reservations COMMAND beyond-the-stars.editor-cbs-reservation-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/imported-plane.json" "${CMAKE_CURRENT_BINARY_DIR}/cbs-reservation-tests")
set_tests_properties(beyond-the-stars.editor-cbs-reservations PROPERTIES LABELS "editor;navigation;regression" TIMEOUT 120)

# Compile every Studio consumer after internal contract/package migrations.
get_property(bts_editor_owned_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
add_custom_target(bts_editor_owned DEPENDS ${bts_editor_owned_targets})
