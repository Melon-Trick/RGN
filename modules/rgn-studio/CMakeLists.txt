cmake_minimum_required(VERSION 3.23)
project(RGNStudio LANGUAGES CXX)
find_package(RGNKernel CONFIG REQUIRED)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/config/settings.json" studioSettings)
foreach(setting windowWidth windowHeight fontSize inspectorShare maximumFrames maximumCaptureBytes
    yaw pitch fieldOfView nearPlane farPlane frameMargin maximumDimension maximumVertices maximumCommands maximumTargetBytes)
    string(JSON ${setting} GET "${studioSettings}" ${setting})
endforeach()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/config/settings.json")
configure_file(config/defaults.cpp.in generated/defaults.cpp @ONLY)
include(config/preview.cmake)
include(config/journey.cmake)
set(studioModelSources src/application/settings.cpp src/presentation/camera.cpp
    src/graphics/viewport_limits.cpp src/scene/preview.cpp src/navigation/journey.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/generated/defaults.cpp" "${CMAKE_CURRENT_BINARY_DIR}/generated/preview.cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/journey.cpp")
add_library(rgn_studio_model STATIC ${studioModelSources})
target_include_directories(rgn_studio_model PUBLIC src)
target_link_libraries(rgn_studio_model PUBLIC RGN::Kernel)

# Retained immutable snapshots, one copy each. The adapter owns implementation
# macros; no generated or rewritten code is placed in vendored headers.
option(RGN_STUDIO_BUILD_DESKTOP "Build desktop application (OFF: explicit development contracts only)" ON)
if(RGN_STUDIO_BUILD_DESKTOP)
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
    src/graphics/window.cpp src/graphics/capture.cpp src/graphics/viewport.cpp)
target_link_libraries(rgn.studio PRIVATE rgn_studio_model rgn_studio_graphics)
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
endif() # RGN_STUDIO_BUILD_DESKTOP

include(CTest)
if(BUILD_TESTING)
    set(RGN_STUDIO_TEST_TIMEOUT 30 CACHE STRING "Seconds allowed for each non-graphical Studio contract")
    add_executable(rgn.studio-settings tests/settings_tests.cpp)
    target_link_libraries(rgn.studio-settings PRIVATE rgn_studio_model)
    add_test(NAME rgn.studio-settings COMMAND rgn.studio-settings)
    add_executable(rgn.studio-preview tests/preview_tests.cpp)
    target_link_libraries(rgn.studio-preview PRIVATE rgn_studio_model)
    add_executable(rgn.studio-journey tests/journey_tests.cpp)
    target_link_libraries(rgn.studio-journey PRIVATE rgn_studio_model)
    foreach(category journeys controls clock profiles resources)
        add_test(NAME "rgn.studio-journey-${category}" COMMAND rgn.studio-journey "${category}")
    endforeach()
    foreach(category geometry camera precision admission resources)
        add_test(NAME "rgn.studio-preview-${category}" COMMAND rgn.studio-preview "${category}")
    endforeach()
    foreach(category journeys controls clock profiles resources)
        set_tests_properties("rgn.studio-journey-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    if(RGN_STUDIO_BUILD_DESKTOP)
        add_test(NAME rgn.studio-help COMMAND rgn.studio --help)
        set_tests_properties(rgn.studio-help PROPERTIES PASS_REGULAR_EXPRESSION "RGN Studio" TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endif()
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_test(NAME rgn.studio-vendor COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/verify_vendor.py")
    set_tests_properties(rgn.studio-settings rgn.studio-vendor
        PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    foreach(category geometry camera precision admission resources)
        set_tests_properties("rgn.studio-preview-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    if(UNIX AND NOT APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_executable(rgn.studio-journey-sanitized EXCLUDE_FROM_ALL tests/journey_tests.cpp ${studioModelSources})
        target_include_directories(rgn.studio-journey-sanitized PRIVATE src)
        target_link_libraries(rgn.studio-journey-sanitized PRIVATE RGN::Kernel)
        target_compile_options(rgn.studio-journey-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(rgn.studio-journey-sanitized PRIVATE -fsanitize=address,undefined)
    endif()
endif()
