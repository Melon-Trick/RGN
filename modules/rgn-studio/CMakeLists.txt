cmake_minimum_required(VERSION 3.23)
project(RGNStudio LANGUAGES CXX)
find_package(RGNKernel CONFIG REQUIRED)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/config/settings.json" studioSettings)
foreach(setting windowWidth windowHeight fontSize inspectorShare maximumFrames maximumCaptureBytes)
    string(JSON ${setting} GET "${studioSettings}" ${setting})
endforeach()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/config/settings.json")
configure_file(config/defaults.cpp.in generated/defaults.cpp @ONLY)
add_library(rgn_studio_settings STATIC src/application/settings.cpp "${CMAKE_CURRENT_BINARY_DIR}/generated/defaults.cpp")
target_include_directories(rgn_studio_settings PUBLIC src)
target_link_libraries(rgn_studio_settings PUBLIC RGN::Kernel)

# Retained immutable snapshots, one copy each. The adapter owns implementation
# macros; no generated or rewritten code is placed in vendored headers.
add_library(rgn_studio_graphics STATIC src/graphics/backend.cpp
    vendor/imgui/imgui.cpp vendor/imgui/imgui_draw.cpp
    vendor/imgui/imgui_tables.cpp vendor/imgui/imgui_widgets.cpp)
target_include_directories(rgn_studio_graphics SYSTEM PUBLIC vendor/imgui vendor/sokol)
target_compile_features(rgn_studio_graphics PUBLIC cxx_std_20)
target_compile_definitions(rgn_studio_graphics PUBLIC SOKOL_NO_ENTRY)
if(WIN32)
    target_compile_definitions(rgn_studio_graphics PUBLIC SOKOL_D3D11)
    target_link_libraries(rgn_studio_graphics PUBLIC d3d11 dxgi dxguid user32 gdi32 shell32 ole32)
elseif(UNIX AND NOT APPLE)
    find_package(X11 REQUIRED)
    find_package(OpenGL REQUIRED)
    target_compile_definitions(rgn_studio_graphics PUBLIC SOKOL_GLCORE)
    target_link_libraries(rgn_studio_graphics PUBLIC X11::X11 X11::Xi X11::Xcursor OpenGL::GL dl pthread)
else()
    message(FATAL_ERROR "This first Studio slice supports Windows/Linux desktop only")
endif()

add_executable(rgn.studio src/main.cpp src/application/view.cpp
    src/graphics/window.cpp src/graphics/capture.cpp)
target_link_libraries(rgn.studio PRIVATE rgn_studio_settings rgn_studio_graphics)
if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # Windows must be able to load the graphical executable before main, also
    # outside Gradle/CTest. Resolve the exact compiler's runtime, never another
    # project/toolchain; copy once beside the executable, not a full SDK.
    get_filename_component(compilerRuntimeDirectory "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(runtime libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll)
        execute_process(COMMAND "${CMAKE_CXX_COMPILER}" "-print-file-name=${runtime}"
            OUTPUT_VARIABLE runtimePath OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
        if(NOT IS_ABSOLUTE "${runtimePath}")
            set(runtimePath "${compilerRuntimeDirectory}/${runtime}")
        endif()
        if(NOT EXISTS "${runtimePath}")
            message(FATAL_ERROR "Missing compiler runtime: ${runtime}")
        endif()
        add_custom_command(TARGET rgn.studio POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${runtimePath}" "$<TARGET_FILE_DIR:rgn.studio>")
    endforeach()
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(rgn.studio-settings tests/settings_tests.cpp)
    target_link_libraries(rgn.studio-settings PRIVATE rgn_studio_settings)
    add_test(NAME rgn.studio-settings COMMAND rgn.studio-settings)
    add_test(NAME rgn.studio-help COMMAND rgn.studio --help)
    set_tests_properties(rgn.studio-help PROPERTIES PASS_REGULAR_EXPRESSION "RGN Studio")
    set(RGN_STUDIO_TEST_TIMEOUT 30 CACHE STRING "Seconds allowed for each non-graphical Studio contract")
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_test(NAME rgn.studio-vendor COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/verify_vendor.py")
    set_tests_properties(rgn.studio-settings rgn.studio-help rgn.studio-vendor
        PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
endif()
