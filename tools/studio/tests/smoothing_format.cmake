cmake_minimum_required(VERSION 3.23)
include("${CMAKE_CURRENT_LIST_DIR}/../config/journey_smoothing.cmake")
set(legacy [=[
{"smoothing":{"enabled":true,"strategy":"rgn.greedy-shortcut","models":["rgn.flight"],
 "maximumAttempts":8,"maximumSpan":16,"maximumModels":1,"maximumFixedJunctions":16,
 "maximumScratchBytes":16384,"maximumOutputBytes":8192}}
]=])
set(chain [=[
{"smoothing":{"enabled":true,"chain":["rgn.gradient-descent","rgn.catmull-rom"],
 "models":["rgn.flight"],"maximumPasses":2,"allowReshape":true,
 "maximumAttempts":8,"maximumSpan":16,"maximumModels":1,"maximumFixedJunctions":16,
 "maximumScratchBytes":16384,"maximumOutputBytes":8192,
 "gradient":{"fidelityWeight":1,"step":0.2,"maximumDisplacement":0.25,
             "convergenceDistance":0.001,"maximumIterations":12}}}
]=])
if(DEFINED probe)
    if(probe STREQUAL "ambiguous")
        string(JSON chain SET "${chain}" smoothing strategy [=["rgn.catmull-rom"]=])
    elseif(probe STREQUAL "cap")
        string(JSON chain SET "${chain}" smoothing maximumPasses 1)
    elseif(probe STREQUAL "key-type")
        string(JSON chain SET "${chain}" smoothing chain 1 42)
    elseif(probe STREQUAL "permission-type")
        string(JSON chain SET "${chain}" smoothing allowReshape [=["true"]=])
    elseif(probe STREQUAL "gradient-type")
        string(JSON chain SET "${chain}" smoothing gradient step [=["0.2"]=])
    else()
        message(FATAL_ERROR "Unknown smoothing format probe")
    endif()
    journeySmoothing("${chain}")
    return()
endif()
journeySmoothing("${legacy}")
if(NOT smoothing_strategy STREQUAL "rgn.greedy-shortcut" OR NOT smoothing_chain STREQUAL ""
   OR smoothing_allowReshape OR NOT smoothing_maximumPasses EQUAL 0
   OR NOT smoothing_gradient STREQUAL "std::nullopt")
    message(FATAL_ERROR "Invalid legacy smoothing output")
endif()
journeySmoothing("${chain}")
if(NOT smoothing_strategy STREQUAL "" OR NOT smoothing_allowReshape
   OR NOT smoothing_maximumPasses EQUAL 2
   OR NOT smoothing_chain STREQUAL [=["rgn.gradient-descent","rgn.catmull-rom"]=]
   OR NOT smoothing_gradient MATCHES "^SmoothingGradientSettings\\{[^}]+,12\\}$")
    message(FATAL_ERROR "Invalid ordered smoothing output")
endif()
foreach(probe ambiguous cap key-type permission-type gradient-type)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-Dprobe=${probe}" -P "${CMAKE_CURRENT_LIST_FILE}"
                    RESULT_VARIABLE status ERROR_VARIABLE diagnostic)
    if(status EQUAL 0 OR NOT diagnostic MATCHES "[Ss]moothing|Invalid key")
        message(FATAL_ERROR "Malformed smoothing probe ${probe} was not rejected")
    endif()
endforeach()
