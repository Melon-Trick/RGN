cmake_minimum_required(VERSION 3.23)
project(RGNStudio LANGUAGES CXX)
find_package(RGNKernel CONFIG REQUIRED)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/config/settings.json" studioSettings)
foreach(setting domain windowWidth windowHeight fontSize inspectorShare maximumFrames maximumCaptureBytes
    yaw pitch fieldOfView nearPlane farPlane frameMargin maximumDimension maximumVertices maximumCommands maximumTargetBytes)
    string(JSON ${setting} GET "${studioSettings}" ${setting})
endforeach()
if(NOT domain STREQUAL "ground" AND NOT domain STREQUAL "volume" AND NOT domain STREQUAL "mixed")
    message(FATAL_ERROR "Unknown configured Studio scene domain")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/config/settings.json")
configure_file(config/defaults.cpp.in generated/defaults.cpp @ONLY)
include(config/journey.cmake)
include(config/preview.cmake)
function(configureLocalSteering)
    set(path "${CMAKE_CURRENT_SOURCE_DIR}/config/local_steering.json")
    file(READ "${path}" previewSettings)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
    previewVector(localHalf bodyHalf)
    previewVector(localVelocity peerVelocity)
    previewBox(localPlatform ground platform)
    foreach(domain ground volume)
        foreach(field spawn target retargetOffset peer)
            previewVector(local_${domain}_${field} ${domain} ${field})
        endforeach()
        previewBox(local_${domain}_bounds ${domain} bounds)
    endforeach()
    foreach(field peerCutoff actorSpeedBound populationHorizon physicalStep phaseDuration
        maximumBrakeDuration brakingAcceleration maximumSpeed maximumAcceleration markerRadius)
        string(JSON local_${field} GET "${previewSettings}" ${field})
    endforeach()
    configure_file(config/local_steering.cpp.in generated/local_steering.cpp @ONLY)
endfunction()
configureLocalSteering()
function(configureRegionalRecovery)
    set(path "${CMAKE_CURRENT_SOURCE_DIR}/config/regional_recovery.json")
    file(READ "${path}" previewSettings)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
    foreach(field spawn frontier destination alternate departureVelocity)
        previewVector(regional_${field} ${field})
    endforeach()
    previewBox(regional_bounds bounds)
    previewBox(regional_obstacle obstacle)
    foreach(field physicalStep maximumBrakeDuration stopMarkerRadius maximumLookupBytes maximumWindowBytes maximumJointBytes availabilityWaitFrames)
        string(JSON regional_${field} GET "${previewSettings}" ${field})
    endforeach()
    configure_file(config/regional_recovery.cpp.in generated/regional_recovery.cpp @ONLY)
endfunction()
configureRegionalRecovery()
function(configureRegionalPassage)
    set(path "${CMAKE_CURRENT_SOURCE_DIR}/config/regional_passage.json")
    file(READ "${path}" previewSettings)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
    foreach(index RANGE 0 1)
        foreach(field spawn frontier goal alternateFrontier)
            previewVector(passage_${index}_${field} lanes ${index} ${field})
            previewVector(passage_ground_${index}_${field} ground lanes ${index} ${field})
        endforeach()
        previewVector(passage_parallel_ground_${index} parallel groundSpawns ${index})
        previewVector(passage_parallel_volume_${index} parallel volumeSpawns ${index})
    endforeach()
    previewVector(passage_parallel_stride parallel passageStride)
    previewVector(passage_parallel_alternate parallel alternateOffset)
    foreach(field passages faultPassage)
        string(JSON passage_parallel_${field} GET "${previewSettings}" parallel ${field})
    endforeach()
    previewVector(passage_bodyHalf bodyHalf)
    previewVector(passage_passageStride passageStride)
    previewBox(passage_bounds bounds)
    previewBox(passage_obstacle obstacle)
    previewVector(passage_ground_stride ground passageStride)
    previewBox(passage_ground_bounds ground bounds)
    previewBox(passage_ground_platform ground platform)
    foreach(field phaseDuration passages faultPassage)
        string(JSON passage_ground_${field} GET "${previewSettings}" ground ${field})
    endforeach()
    foreach(field phaseDuration physicalStep maximumBrakeDuration maximumWindowBytes maximumJointBytes fallbackWork passages faultPassage maximumDetailBytes maximumRegionalBytes maximumIndexBytes availabilityWaitFrames)
        string(JSON passage_${field} GET "${previewSettings}" ${field})
    endforeach()
    configure_file(config/regional_passage.cpp.in generated/regional_passage.cpp @ONLY)
endfunction()
configureRegionalPassage()
set(studioModelSources src/application/settings.cpp src/presentation/camera.cpp src/presentation/player_gaze.cpp
    src/graphics/viewport_limits.cpp src/scene/preview.cpp src/scene/box_index.cpp src/navigation/journey.cpp
    src/simulation/player_input.cpp src/simulation/force_player_input.cpp src/simulation/yaw_boxes.cpp
    src/simulation/yaw_phase.cpp
    src/navigation/local_steering.cpp
    src/navigation/regional_journey.cpp src/navigation/regional_passage.cpp
    src/navigation/detail/passage_regions.cpp
    src/navigation/coordinated_journey.cpp src/navigation/coordinated_control.cpp
    src/navigation/detail/mixed_route.cpp src/navigation/detail/guide_preparation.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/generated/defaults.cpp" "${CMAKE_CURRENT_BINARY_DIR}/generated/preview.cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/journey.cpp" "${CMAKE_CURRENT_BINARY_DIR}/generated/volume.cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/mixed.cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/local_steering.cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/regional_recovery.cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/regional_passage.cpp")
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
    add_executable(rgn.studio-volume tests/volume_tests.cpp)
    target_link_libraries(rgn.studio-volume PRIVATE rgn_studio_model)
    add_executable(rgn.studio-smoothing tests/smoothing_tests.cpp)
    target_link_libraries(rgn.studio-smoothing PRIVATE rgn_studio_model)
    add_executable(rgn.studio-following tests/following_tests.cpp)
    target_link_libraries(rgn.studio-following PRIVATE rgn_studio_model)
    add_executable(rgn.studio-player-input tests/player_input_tests.cpp)
    target_link_libraries(rgn.studio-player-input PRIVATE rgn_studio_model)
    foreach(category directions observations arrival refusals trajectory)
        add_test(NAME "rgn.studio-player-input-${category}" COMMAND rgn.studio-player-input "${category}")
        set_tests_properties("rgn.studio-player-input-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    add_executable(rgn.studio-coordinated tests/coordinated_tests.cpp)
    target_link_libraries(rgn.studio-coordinated PRIVATE rgn_studio_model)
    foreach(category crossing blocked interruption resources planning controls
                     mixed-passage mixed-air-hold mixed-conflict mixed-support mixed-quota
                     mixed-smoothing mixed-smoothing-conflict mixed-smoothing-quota mixed-smoothing-horizon
                     mixed-itineraries mixed-itineraries-reorder mixed-itineraries-blocked
                     mixed-itineraries-slots mixed-itineraries-transaction
                     mixed-joint mixed-joint-crossing mixed-joint-timing mixed-joint-decimal
                     mixed-joint-profile
                     mixed-joint-transaction mixed-joint-edit mixed-joint-hold-conflict
                     timeline-junction timeline-conflict timeline-quota timeline-clock
                     ground-crossing ground-interruption ground-refusals ground-edits
                     recovery-ground recovery-volume recovery-cancelled recovery-refused recovery-quota
                     recovery-decimal simultaneous-crossing simultaneous-fallback simultaneous-blocked
                     rolling-ground rolling-volume rolling-boundary rolling-refused
                     three-ground three-volume three-contention three-refused three-quota subgroup larger-groups
                     larger-ground larger-ground-recovery larger-ground-refusals)
        add_test(NAME "rgn.studio-coordinated-${category}" COMMAND rgn.studio-coordinated "${category}")
        set_tests_properties("rgn.studio-coordinated-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    foreach(category journeys permissions authority edits resources recovery-ground recovery-volume
                     recovery-cancellation mixed-journeys mixed-permissions mixed-refusals mixed-edits
                     mixed-recovery-local mixed-recovery-replan mixed-recovery-cancellation
                     mixed-recovery-landing)
        add_test(NAME "rgn.studio-following-${category}" COMMAND rgn.studio-following "${category}")
        set_tests_properties("rgn.studio-following-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    add_test(NAME rgn.studio-smoothing-format
             COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/smoothing_format.cmake")
    foreach(category journeys permissions authority edits resources curves curve-permissions curve-edits
                     mixed-chain mixed-refusal mixed-permissions)
        add_test(NAME "rgn.studio-smoothing-${category}" COMMAND rgn.studio-smoothing "${category}")
        set_tests_properties("rgn.studio-smoothing-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    foreach(category geometry journeys interruption edits resources compound-body
                     external-passage external-conflict external-loss external-detour external-no-detour
                     external-transition-detour external-detour-cancel external-shifted-stop
                     external-shifted-stop-limits)
        add_test(NAME "rgn.studio-volume-${category}" COMMAND rgn.studio-volume "${category}")
        set_tests_properties("rgn.studio-volume-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    add_executable(rgn.studio-force tests/force_tests.cpp)
    add_executable(rgn.studio-force-regional tests/force_regional_tests.cpp)
    target_link_libraries(rgn.studio-force-regional PRIVATE rgn_studio_model)
    foreach(category handoff revoked brake-refusal drift restart coordinated coordinated-unknown
                     coordinated-refusals passage-order passage-unknown passage-revoked passage-quota
                     paired-refusals paired-unknown paired-frontier paired-decline paired-stop
                     passage-fallback passage-fallback-refused course-residence course-fallback course-quota
                     native-details course-locality course-index-quota box-index
                     ground-course-residence ground-course-unknown ground-course-fallback ground-course-quota
                     closure-ground closure-volume closure-unavailable closure-stale
                     joint-regional-ground joint-regional-volume joint-regional-conflict bound-regional-group
                     joint-course-ground joint-course-volume joint-course-conflict joint-course-quota joint-course-triple joint-course-partial
                     joint-course-scale-ground joint-course-scale-volume joint-course-scale-conflict
                     joint-course-long-ground joint-course-long-volume joint-course-long-ground-work-limit
                     joint-brake-ground joint-brake-volume joint-brake-quota joint-brake-coverage partial-brake-course
                     joint-edit-ground joint-edit-volume joint-edit-collision joint-edit-quota joint-edit-connector-refused
                     external-course
                     availability-wait availability-early availability-cancel availability-budget
                     rolling-detail-ground rolling-detail-volume rolling-detail-cancel rolling-detail-budget
                     handoff-detail-quota)
        add_test(NAME "rgn.studio-force-regional-${category}" COMMAND rgn.studio-force-regional "${category}")
        set_tests_properties("rgn.studio-force-regional-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    target_link_libraries(rgn.studio-force PRIVATE rgn_studio_model)
    add_executable(rgn.studio-yaw-journey tests/yaw_journey_tests.cpp)
    target_link_libraries(rgn.studio-yaw-journey PRIVATE rgn_studio_model)
    foreach(category ground volume refusals studio publication)
        add_test(NAME "rgn.studio-yaw-journey-${category}" COMMAND rgn.studio-yaw-journey "${category}")
        set_tests_properties("rgn.studio-yaw-journey-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    add_executable(rgn.studio-local-steering tests/local_steering_tests.cpp)
    target_link_libraries(rgn.studio-local-steering PRIVATE rgn_studio_model)
    foreach(category ground volume signal-loss revoked)
        add_test(NAME "rgn.studio-local-steering-${category}" COMMAND rgn.studio-local-steering "${category}")
        set_tests_properties("rgn.studio-local-steering-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    foreach(category stopping maintenance capabilities validity resources compound-body yaw-sweep-ground yaw-sweep-volume
                     yaw-execution-ground yaw-execution-volume yaw-execution-refusals
                     mixed-journey mixed-interruption mixed-refusals
                     trajectory-bounds trajectory-bounds-extremes
                     external-motion external-stopping external-limits external-fallback
                     local-ground local-volume local-fallback local-revoked local-brake-refusal
                     hover-stationary hover-recovery hover-freshness hover-refusals
                     hold-radius-recovery leash-continuous leash-interruption leash-refusals
                     avoid-point avoid-region-exit avoid-region-detour avoid-region-refusals
                     wander-motion roam-confinement flock-motion flock-admission
                     formation-motion formation-blocked queue-motion queue-blocked
                     yield-motion yield-blocked side-motion side-blocked
                     lane-motion corridor-handoff corridor-blocked
                     overtaking-motion merge-motion merge-blocked field-motion
                     surface-distance terrain-clearance climbing-motion)
        add_test(NAME "rgn.studio-force-${category}" COMMAND rgn.studio-force "${category}")
        set_tests_properties("rgn.studio-force-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    foreach(category journeys controls clock profiles resources compound-body)
        add_test(NAME "rgn.studio-journey-${category}" COMMAND rgn.studio-journey "${category}")
    endforeach()
    foreach(category journeys refusals publication)
        add_test(NAME "rgn.studio-mixed-${category}" COMMAND rgn.studio-journey "mixed-${category}")
        set_tests_properties("rgn.studio-mixed-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    foreach(category angles journeys lifecycle limits)
        add_test(NAME "rgn.studio-gaze-${category}" COMMAND rgn.studio-journey "gaze-${category}")
        set_tests_properties("rgn.studio-gaze-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    foreach(category flight entry refusals publication automatic-refusals)
        add_test(NAME "rgn.studio-resume-${category}" COMMAND rgn.studio-journey "resume-${category}")
        set_tests_properties("rgn.studio-resume-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    foreach(category admission publication cycle profiles resources)
        add_test(NAME "rgn.studio-edit-${category}" COMMAND rgn.studio-journey "edit-${category}")
        set_tests_properties("rgn.studio-edit-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    foreach(category geometry camera precision admission resources compound-body)
        add_test(NAME "rgn.studio-preview-${category}" COMMAND rgn.studio-preview "${category}")
    endforeach()
    foreach(category journeys controls clock profiles resources compound-body)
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
    foreach(category geometry camera precision admission resources compound-body)
        set_tests_properties("rgn.studio-preview-${category}" PROPERTIES TIMEOUT "${RGN_STUDIO_TEST_TIMEOUT}")
    endforeach()
    if(UNIX AND NOT APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        # For S model units and T test executables, compile/store O(S+T) object
        # units instead of O(S*T). One instrumented model owns those objects;
        # each final executable still links its code. Compiler/linker work and
        # final binary/allocator overhead are excluded, not a runtime speedup.
        add_library(rgn_studio_model_sanitized STATIC EXCLUDE_FROM_ALL ${studioModelSources})
        target_include_directories(rgn_studio_model_sanitized PUBLIC src)
        target_link_libraries(rgn_studio_model_sanitized PUBLIC RGN::Kernel)
        target_compile_options(rgn_studio_model_sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        foreach(suite force force_regional journey volume smoothing following coordinated local_steering player_input yaw_journey)
            add_executable(rgn.studio-${suite}-sanitized EXCLUDE_FROM_ALL "tests/${suite}_tests.cpp")
            target_link_libraries(rgn.studio-${suite}-sanitized PRIVATE rgn_studio_model_sanitized)
            target_compile_options(rgn.studio-${suite}-sanitized PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(rgn.studio-${suite}-sanitized PRIVATE -fsanitize=address,undefined)
        endforeach()
    endif()
endif()
