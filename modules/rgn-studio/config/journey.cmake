# Owned development journey format. No runtime parser or new dependency.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/config/journey.json" journeySettings)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/config/journey.json")
foreach(model walk jump dash)
    set(values "")
    foreach(field speed acceleration range duration)
        string(JSON value GET "${journeySettings}" ${model} ${field})
        list(APPEND values "${value}")
    endforeach()
    string(JOIN "," ${model}Limits ${values})
    set(values "")
    foreach(field costRate fixedCost priority)
        string(JSON value GET "${journeySettings}" ${model} ${field})
        list(APPEND values "${value}")
    endforeach()
    string(JOIN "," ${model}Objective ${values})
endforeach()
string(JSON jumpDeparture GET "${journeySettings}" jump launch)
string(JSON jumpArrival GET "${journeySettings}" jump landing)
foreach(key walkDuration jumpDuration dashDuration edgeSpacing projectionDistance maximumSourceStates maximumSourceBytes
    preparationBytes positionTolerance velocityTolerance timeTolerance maximumSearchStates maximumQueuedEntries maximumSearchBytes
    physicalStep samplingBytes mass maximumForce maximumImpulseSpeed brakingAcceleration contactTimeTolerance contactPositionTolerance impulseSpeedTolerance settlingSpeedTolerance forceConstraint
    gravityX gravityY gravityZ maximumSubdivision navigationWork physicalWork searchExpansionsPerTick playbackRate maximumStepsPerFrame
    previewSamplesPerAction maximumPreviewBytes maximumPathBytes maximumSequencePhases maximumSequenceScratchBytes maximumSequenceRetainedBytes
    strategy maximumStrategyKeyLength)
    string(JSON ${key} GET "${journeySettings}" ${key})
endforeach()
if(NOT forceConstraint STREQUAL "support" AND NOT forceConstraint STREQUAL "freeSpace")
    message(FATAL_ERROR "Unknown forceConstraint in the owned Studio journey format")
endif()
if(NOT strategy MATCHES "^[a-zA-Z0-9_.-]+$")
    message(FATAL_ERROR "Invalid strategy token in the owned Studio journey format")
endif()
configure_file(config/journey.cpp.in generated/journey.cpp @ONLY)
