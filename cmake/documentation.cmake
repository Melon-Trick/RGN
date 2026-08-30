find_package(Doxygen 1.9 REQUIRED)
set(BEYONDTHESTARS_DOCUMENTATION_OUTPUT
    "${CMAKE_CURRENT_BINARY_DIR}/documentation")
configure_file(
    "${PROJECT_SOURCE_DIR}/docs/Doxyfile.in"
    "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
    @ONLY)

add_custom_target(beyond-the-stars-docs
    COMMAND
        "${CMAKE_COMMAND}"
        "-DROOT=${PROJECT_SOURCE_DIR}/native/include/beyond_the_stars"
        -P "${PROJECT_SOURCE_DIR}/tools/docs/check_public_header_docs.cmake"
    COMMAND
        "${DOXYGEN_EXECUTABLE}"
        "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "Generating the BeyondTheStars native SDK reference"
    VERBATIM)
