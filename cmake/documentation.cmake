find_package(Doxygen 1.9 REQUIRED)
set(RGN_DOCUMENTATION_OUTPUT
    "${CMAKE_CURRENT_BINARY_DIR}/documentation")
configure_file(
    "${PROJECT_SOURCE_DIR}/docs/Doxyfile.in"
    "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
    @ONLY)

add_custom_target(rgn-docs
    COMMAND
        "${CMAKE_COMMAND}"
        "-DROOT=${PROJECT_SOURCE_DIR}/modules/rgn-engine/include/rgn"
        -P "${PROJECT_SOURCE_DIR}/tools/docs/check_public_header_docs.cmake"
    COMMAND
        "${DOXYGEN_EXECUTABLE}"
        "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "Generating the RGN native SDK reference"
    VERBATIM)
