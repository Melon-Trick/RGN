if(NOT DEFINED ROOT OR NOT IS_DIRECTORY "${ROOT}")
    message(FATAL_ERROR "ROOT must name the public include directory")
endif()

file(GLOB_RECURSE public_headers "${ROOT}/*.h")
list(SORT public_headers)
set(missing_documentation)

foreach(header IN LISTS public_headers)
    file(READ "${header}" content)
    string(FIND "${content}" "/**" block_comment)
    string(FIND "${content}" "///" line_comment)
    if(block_comment EQUAL -1 AND line_comment EQUAL -1)
        file(RELATIVE_PATH relative_header "${ROOT}" "${header}")
        list(APPEND missing_documentation "${relative_header}")
    endif()
endforeach()

if(missing_documentation)
    list(JOIN missing_documentation "\n  - " missing_list)
    message(FATAL_ERROR
        "Public headers without Doxygen documentation:\n  - ${missing_list}")
endif()

list(LENGTH public_headers header_count)
message(STATUS
    "Verified structured documentation in ${header_count} public headers")
