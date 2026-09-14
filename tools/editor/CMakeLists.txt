if(NOT BEYONDTHESTARS_NATIVE_ENABLE_GROUND OR NOT BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE)
    message(FATAL_ERROR "The editor requires Ground and avoidance")
endif()

include("${PROJECT_SOURCE_DIR}/cmake/jolt.cmake")
add_library(bts_editor_model STATIC src/action_session.cpp src/action_trajectory.cpp src/agent_capabilities.cpp src/runner_capabilities.cpp src/body_audit.cpp src/run_report.cpp src/run_timeline.cpp src/runner_audit.cpp src/document.cpp src/runner.cpp src/runner_behavior.cpp src/region_mesh.cpp src/behavior.cpp src/actor_body.cpp src/scene_edit.cpp src/terrain_brush.cpp src/scene_io.cpp src/scene_object.cpp src/scene_history.cpp
    "${PROJECT_SOURCE_DIR}/test/lab/src/terrain.cpp"
    "${PROJECT_SOURCE_DIR}/test/lab/src/scenario.cpp")
target_include_directories(bts_editor_model PUBLIC include
    "${PROJECT_SOURCE_DIR}/test/lab/include")
target_include_directories(bts_editor_model SYSTEM PUBLIC
    "${PROJECT_SOURCE_DIR}/test/integrations/json/single_include")
target_link_libraries(bts_editor_model PUBLIC BeyondTheStars::Native PRIVATE Jolt)
target_include_directories(bts_editor_model SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/test/integrations/jolt")
bts_enable_clang_tidy(bts_editor_model)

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

add_library(bts_editor_interaction STATIC src/application_state.cpp src/scene_input.cpp src/file_dialog.cpp src/agent_capability_panel.cpp)
target_link_libraries(bts_editor_interaction PUBLIC bts_editor_model bts_editor_graphics)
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

add_executable(beyond-the-stars.editor src/main.cpp src/panels.cpp src/timeline_panel.cpp src/object_panel.cpp src/actor_panel.cpp src/viewport.cpp src/viewport_annotations.cpp src/capture.cpp src/render_target.cpp)
target_link_libraries(beyond-the-stars.editor PRIVATE bts_editor_interaction)
if(MINGW)
    get_filename_component(_editor_runtime_directory "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(_editor_runtime IN ITEMS libc++.dll libunwind.dll libwinpthread-1.dll)
        if(EXISTS "${_editor_runtime_directory}/${_editor_runtime}")
            add_custom_command(TARGET beyond-the-stars.editor POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${_editor_runtime_directory}/${_editor_runtime}"
                    "$<TARGET_FILE_DIR:beyond-the-stars.editor>")
        endif()
    endforeach()
endif()
bts_enable_clang_tidy(beyond-the-stars.editor)
add_executable(beyond-the-stars.editor-tests tests/editor_tests.cpp)
target_link_libraries(beyond-the-stars.editor-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-tests)
add_test(NAME beyond-the-stars.editor-contracts COMMAND beyond-the-stars.editor-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/codec-roundtrip.btscase")
set_tests_properties(beyond-the-stars.editor-contracts PROPERTIES LABELS "editor;navigation;corpus" TIMEOUT 120)
if(Python3_Interpreter_FOUND)
    add_test(NAME beyond-the-stars.editor-vendor COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/verify_vendor.py")
    set_tests_properties(beyond-the-stars.editor-vendor PROPERTIES LABELS "editor;quality")
endif()

file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/miniz_export.h" "#pragma once\n#define MINIZ_EXPORT\n")
add_library(bts_editor_inflate STATIC vendor/miniz/miniz.c vendor/miniz/miniz_tinfl.c)
target_include_directories(bts_editor_inflate SYSTEM PUBLIC vendor/miniz "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_definitions(bts_editor_inflate PUBLIC MINIZ_NO_DEFLATE_APIS MINIZ_NO_ARCHIVE_APIS MINIZ_NO_STDIO)
add_library(bts_editor_minecraft STATIC "${PROJECT_SOURCE_DIR}/platforms/minecraft/tools/editor/btscase_importer.cpp")
target_include_directories(bts_editor_minecraft PUBLIC "${PROJECT_SOURCE_DIR}/platforms/minecraft/tools/editor")
target_link_libraries(bts_editor_minecraft PUBLIC bts_editor_model PRIVATE bts_editor_inflate)
bts_enable_clang_tidy(bts_editor_minecraft)
target_link_libraries(beyond-the-stars.editor PRIVATE bts_editor_minecraft)
target_link_libraries(beyond-the-stars.editor-tests PRIVATE bts_editor_minecraft)
add_executable(beyond-the-stars.editor-report src/report_main.cpp)
target_link_libraries(beyond-the-stars.editor-report PRIVATE bts_editor_model bts_editor_minecraft)
bts_enable_clang_tidy(beyond-the-stars.editor-report)
add_executable(beyond-the-stars.editor-report-tests tests/report_tests.cpp)
target_link_libraries(beyond-the-stars.editor-report-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-report-tests)
add_test(NAME beyond-the-stars.editor-reports COMMAND beyond-the-stars.editor-report-tests
    "${PROJECT_SOURCE_DIR}/test/fixtures/recast-v1.6.0/dungeon.obj"
    "${CMAKE_CURRENT_BINARY_DIR}/report-contracts")
set_tests_properties(beyond-the-stars.editor-reports PROPERTIES LABELS "editor;collision;corpus" TIMEOUT 120)

add_executable(beyond-the-stars.editor-wall-tests tests/wall_tests.cpp)
target_link_libraries(beyond-the-stars.editor-wall-tests PRIVATE bts_editor_model)
bts_enable_clang_tidy(beyond-the-stars.editor-wall-tests)
add_test(NAME beyond-the-stars.editor-wall COMMAND beyond-the-stars.editor-wall-tests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/wall-support-report.json"
    "${CMAKE_CURRENT_BINARY_DIR}/wall-contracts")
set_tests_properties(beyond-the-stars.editor-wall PROPERTIES LABELS "editor;navigation;collision" TIMEOUT 120)
