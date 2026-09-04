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

# Strategy-owning public contracts are the code-level source of truth for behavior, invariants,
# resource policy and replacement criteria. Keep this list intentionally explicit: adding a new
# top-level strategy requires an architecture review instead of silently passing a broad glob.
set(strategy_contract_headers
    "navigation/avoidance/context_steering.h"
    "navigation/avoidance/local_avoidance.h"
    "navigation/engine/navigation_engine.h"
    "navigation/geometry/geometry_provider.h"
    "navigation/ground/ground_navigation_stream.h"
    "navigation/pathfinding/core/query_options.h"
    "navigation/pathfinding/dynamic/navigation_dynamic_replanner.h"
    "navigation/providers/multi_domain_planner.h"
    "navigation/providers/navigation_transition_generator.h"
    "navigation/streaming/navigation_chunk_builder.h"
    "navigation/surface/surface_navigation_provider.h"
    "navigation/trajectory/navigation_trajectory.h"
    "navigation/volume/volume.h"
    "navigation/volume/volume_builder.h")
set(missing_strategy_contracts)
foreach(relative_header IN LISTS strategy_contract_headers)
    set(header "${ROOT}/${relative_header}")
    if(NOT EXISTS "${header}")
        list(APPEND missing_strategy_contracts "${relative_header} (missing header)")
        continue()
    endif()
    file(READ "${header}" content)
    string(FIND "${content}" "@par Strategy" strategy_contract)
    if(strategy_contract EQUAL -1)
        list(APPEND missing_strategy_contracts "${relative_header}")
    endif()
endforeach()

if(missing_strategy_contracts)
    list(JOIN missing_strategy_contracts "\n  - " missing_strategy_list)
    message(FATAL_ERROR
        "Strategy-owning headers without a code-level strategy contract:\n  - ${missing_strategy_list}")
endif()

list(LENGTH public_headers header_count)
list(LENGTH strategy_contract_headers strategy_contract_count)
message(STATUS
    "Verified structured documentation in ${header_count} public headers and "
    "${strategy_contract_count} strategy contracts")
