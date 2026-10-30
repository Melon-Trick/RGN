cmake_minimum_required(VERSION 3.26)
project(RGN VERSION 0.2.0 LANGUAGES C CXX)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/clang_tidy.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/clang_format.cmake")

# The repository exposes one product root with native, C ABI and plugin targets.
if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
    enable_testing()

    add_test(NAME rgn.package-ownership
        COMMAND "${CMAKE_COMMAND}"
            "-DRGN_SOURCE_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
            "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/package_ownership_tests"
            "-DTEST_GENERATOR=${CMAKE_GENERATOR}"
            "-DTEST_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/modules/rgn-engine/tests/cmake/package_ownership_test.cmake")
    set_tests_properties(rgn.package-ownership PROPERTIES LABELS architecture)

    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME rgn.motion-control-packages
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/test/test_motion_control_packages.py")
        set_tests_properties(rgn.motion-control-packages PROPERTIES LABELS "architecture;motion;cbs")
        add_test(NAME rgn.product-identity
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/lint/check_product_identity.py")
        set_tests_properties(rgn.product-identity PROPERTIES LABELS "architecture;packaging")
        add_test(NAME rgn.compute-shader
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/gpu/generate_compute_shader.py" --check)
        set_tests_properties(rgn.compute-shader PROPERTIES LABELS "compute;regression")
        add_test(NAME rgn.java-parity-guard
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/test/test_java_api_parity.py")
        set_tests_properties(rgn.java-parity-guard PROPERTIES LABELS "bindings;regression" TIMEOUT 60)
        add_test(NAME rgn.java-transport-boundaries
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/test/test_java_transport.py")
        set_tests_properties(rgn.java-transport-boundaries PROPERTIES LABELS "architecture;bindings")
        add_test(NAME rgn.java-import-style
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/lint/check_java_imports.py")
        set_tests_properties(rgn.java-import-style PROPERTIES LABELS "quality;bindings")
        if(WIN32)
            add_test(NAME rgn.java-output-safety
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/test/test_java_runner_output.py")
            set_tests_properties(rgn.java-output-safety PROPERTIES LABELS "bindings;regression" TIMEOUT 60)
        endif()
        add_test(NAME rgn.java-api-parity
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/test/check_java_api_parity.py")
        set_tests_properties(rgn.java-api-parity PROPERTIES LABELS "architecture;bindings")
        add_test(NAME rgn.configuration-contract
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/config/generate_navigation_config.py"
                --check)
        set_tests_properties(rgn.configuration-contract PROPERTIES
            LABELS "architecture;configuration")
        add_test(NAME rgn.numeric-default-baseline
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/config/audit_numeric_defaults.py")
        set_tests_properties(rgn.numeric-default-baseline PROPERTIES
            LABELS "architecture;configuration")
        add_test(NAME rgn.production-debt-contract
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/lint/check_production_debt.py")
        set_tests_properties(rgn.production-debt-contract PROPERTIES
            LABELS "architecture;quality")
    endif()
endif()
set(RGN_NATIVE_STANDALONE ${PROJECT_IS_TOP_LEVEL})
# Source ownership follows the product layout; the existing binary namespace
# remains stable for SDK consumers, probes and configured comparison trees.
add_subdirectory(modules/rgn-engine native)

option(RGN_BUILD_EDITOR "Build the native desktop navigation editor" OFF)
option(RGN_BUILD_EDITOR_HEADLESS "Build the shared editor runner without graphics" OFF)
if(RGN_BUILD_EDITOR OR RGN_BUILD_EDITOR_HEADLESS)
    # Keep the configured binary namespace used by launchers and consumers.
    add_subdirectory(modules/rgn-studio tools/editor)
endif()

option(RGN_BUILD_LAB
    "Build the isolated closed-loop validation laboratory" OFF)
if(RGN_BUILD_LAB)
    add_subdirectory(test)
endif()

if(BUILD_TESTING AND TARGET rgn_jolt_runtime)
    add_subdirectory(test/runtime/jolt/tests)
endif()

option(RGN_BUILD_DOCUMENTATION
    "Build the public native SDK reference with Doxygen" OFF)
if(RGN_BUILD_DOCUMENTATION)
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/documentation.cmake")
endif()
