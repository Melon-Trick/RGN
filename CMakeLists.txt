cmake_minimum_required(VERSION 3.26)
project(BeyondTheStars VERSION 0.2.0 LANGUAGES C CXX)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/clang_tidy.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/clang_format.cmake")

# The repository exposes one product root with native, C ABI and plugin targets.
if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
    enable_testing()

    add_test(NAME beyond-the-stars.package-ownership
        COMMAND "${CMAKE_COMMAND}"
            "-DBTS_SOURCE_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
            "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/package_ownership_tests"
            "-DTEST_GENERATOR=${CMAKE_GENERATOR}"
            "-DTEST_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/native/tests/cmake/package_ownership_test.cmake")
    set_tests_properties(beyond-the-stars.package-ownership PROPERTIES LABELS architecture)

    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME beyond-the-stars.compute-shader
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/gpu/generate_compute_shader.py" --check)
        set_tests_properties(beyond-the-stars.compute-shader PROPERTIES LABELS "compute;regression")
        add_test(NAME beyond-the-stars.java-parity-guard
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/test/test_java_api_parity.py")
        set_tests_properties(beyond-the-stars.java-parity-guard PROPERTIES LABELS "bindings;regression" TIMEOUT 60)
        add_test(NAME beyond-the-stars.java-transport-boundaries
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/test/test_java_transport.py")
        set_tests_properties(beyond-the-stars.java-transport-boundaries PROPERTIES LABELS "architecture;bindings")
        if(WIN32)
            add_test(NAME beyond-the-stars.java-output-safety
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/test/test_java_runner_output.py")
            set_tests_properties(beyond-the-stars.java-output-safety PROPERTIES LABELS "bindings;regression" TIMEOUT 60)
        endif()
        add_test(NAME beyond-the-stars.java-api-parity
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/test/check_java_api_parity.py")
        set_tests_properties(beyond-the-stars.java-api-parity PROPERTIES LABELS "architecture;bindings")
        add_test(NAME beyond-the-stars.configuration-contract
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/config/generate_navigation_config.py"
                --check)
        set_tests_properties(beyond-the-stars.configuration-contract PROPERTIES
            LABELS "architecture;configuration")
        add_test(NAME beyond-the-stars.numeric-default-baseline
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/config/audit_numeric_defaults.py")
        set_tests_properties(beyond-the-stars.numeric-default-baseline PROPERTIES
            LABELS "architecture;configuration")
        add_test(NAME beyond-the-stars.production-debt-contract
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/lint/check_production_debt.py")
        set_tests_properties(beyond-the-stars.production-debt-contract PROPERTIES
            LABELS "architecture;quality")
    endif()
endif()
set(BEYONDTHESTARS_NATIVE_STANDALONE ${PROJECT_IS_TOP_LEVEL})
add_subdirectory(native)

option(BEYONDTHESTARS_BUILD_EDITOR "Build the native desktop navigation editor" OFF)
option(BEYONDTHESTARS_BUILD_EDITOR_HEADLESS "Build the shared editor runner without graphics" OFF)
if(BEYONDTHESTARS_BUILD_EDITOR OR BEYONDTHESTARS_BUILD_EDITOR_HEADLESS)
    add_subdirectory(tools/editor)
endif()

option(BEYONDTHESTARS_BUILD_LAB
    "Build the isolated closed-loop validation laboratory" OFF)
if(BEYONDTHESTARS_BUILD_LAB)
    add_subdirectory(test)
endif()

option(BEYONDTHESTARS_BUILD_DOCUMENTATION
    "Build the public native SDK reference with Doxygen" OFF)
if(BEYONDTHESTARS_BUILD_DOCUMENTATION)
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/documentation.cmake")
endif()
