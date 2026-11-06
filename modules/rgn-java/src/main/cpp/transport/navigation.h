// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <stdint.h>

#if defined(_WIN32)
    #if defined(RGN_JAVA_BUILD)
        #define RGN_JAVA_API __declspec(dllexport)
    #else
        #define RGN_JAVA_API __declspec(dllimport)
    #endif
#else
    #define RGN_JAVA_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RgnPlan RgnPlan;
typedef uint32_t RgnStatus;
enum {
    rgnReady = 0,
    rgnPlanning = 1,
    rgnNoPath = 2,
    rgnInvalid = 3,
    rgnUnsupported = 4,
    rgnWorkLimit = 5,
    rgnMemoryLimit = 6,
    rgnStale = 7,
    rgnCallbackFailure = 8,
    rgnAllocationFailure = 9,
    rgnNativeFailure = 10,
    rgnWrongThread = 11,
    rgnReentrant = 12,
    rgnRefused = 13,
    rgnAbsent = 14,
    rgnCollision = 15,
    rgnMissingData = 16,
    rgnNumericRange = 17
};
enum {
    rgnPositiveX = 0,
    rgnPositiveY = 1,
    rgnPositiveZ = 2,
    rgnNegativeX = 3,
    rgnNegativeY = 4,
    rgnNegativeZ = 5
};
enum {
    rgnAStar = 0,
    rgnDijkstra = 1
};
enum {
    rgnSpatial = 0,
    rgnGravityPlane = 1
};
enum {
    rgnContinuousSupport = 0,
    rgnEndpointSupport = 1,
    rgnTakeoffAndLanding = 2
};
enum {
    rgnSupportAny = 0,
    rgnSupportRequired = 1,
    rgnSupportForbidden = 2
};

typedef struct RgnVec3 {
    double x, y, z;
} RgnVec3;
typedef struct RgnBounds {
    RgnVec3 minimum, maximum;
} RgnBounds;
typedef struct RgnTriangle {
    RgnVec3 a, b, c;
} RgnTriangle;
typedef struct RgnRevision {
    uint64_t identity, revision;
} RgnRevision;
typedef struct RgnState {
    RgnVec3 position, velocity;
    uint64_t support, hostState;
    uint32_t hasSupport, reserved;
} RgnState;
typedef struct RgnMove {
    RgnRevision model;
    double speed, acceleration, range, maximumDuration, generationDistance, duration;
    double costPerSecond, fixedCost;
    int32_t priority;
    uint32_t metric, contact, endpoints;
} RgnMove;
typedef struct RgnGroundInput {
    RgnRevision world, request;
    RgnVec3 origin, gravity;
    RgnBounds localBounds;
    RgnState initial, terminal;
    uint64_t body;
    uint32_t up, strategy;
    double cellSize, cellHeight, bodyHeight, bodyRadius, climb, inputError;
    float slopeDegrees, contourErrorCells;
    int32_t edgeLengthCells, minimumRegionCells, mergeRegionCells, verticesPerPolygon;
    double edgeSpacing, projectionDistance;
    double positionError, velocityError, timeError, maximumStep;
    uint64_t work, inputBytes, meshTemporaryBytes, meshRetainedBytes, meshCells;
    uint64_t sourceStates, sourceBytes, searchStates, queueEntries, searchBytes;
    uint64_t pathBytes, checkBytes, sequencePhases, sequenceScratchBytes, sequenceBytes;
    uint64_t samplingBytes, movementChoices;
} RgnGroundInput;
typedef struct RgnPhase {
    RgnState initial, terminal;
    RgnRevision model;
    double duration, cost;
    uint32_t contact, reserved;
} RgnPhase;
typedef struct RgnPlanReport {
    uint64_t work, phases;
    double cost, duration;
    RgnStatus status;
    uint32_t reserved;
} RgnPlanReport;

// Buffers borrowed for this invocation only. The sampler returns ready
// with a state, absent with none, or an explicit failure. Its point is
// already in the host's world frame. The phase validator checks the full
// body/contact trajectory. Its bounds enclose the reference point, not
// the body. A rejection can mean collision or another physical refusal.
// A callback may spend up to available credits and reports how many it used.
typedef RgnStatus (*RgnGroundSample)(void* user,
                                     uint32_t polygon,
                                     const RgnVec3* point,
                                     RgnState* state,
                                     uint64_t available,
                                     uint64_t* work);
typedef RgnStatus (*RgnValidatePhase)(void* user,
                                      uint64_t body,
                                      const RgnPhase* phase,
                                      const RgnBounds* bounds,
                                      uint64_t available,
                                      uint64_t* work);
typedef struct RgnGroundHost {
    RgnGroundSample sample;
    RgnValidatePhase validate;
    void* user;
} RgnGroundHost;

// ABI v1. Callbacks and user must remain valid until the plan is destroyed.
// The output handle is null on failure. Plan handles are uniquely owned and
// may only be used/destroyed on their creating thread, outside callbacks.
RGN_JAVA_API uint32_t rgnAbiVersion(void);
RGN_JAVA_API RgnStatus rgnGroundPlan(const RgnGroundInput* input,
                                     const RgnTriangle* triangles,
                                     uint64_t triangleCount,
                                     const RgnMove* moves,
                                     uint64_t moveCount,
                                     const RgnGroundHost* host,
                                     RgnPlan** plan,
                                     RgnPlanReport* report);
RGN_JAVA_API RgnStatus rgnPlanAdvance(RgnPlan* plan, uint64_t expansions, RgnPlanReport* report);
RGN_JAVA_API RgnStatus rgnPlanPhase(RgnPlan* plan, uint64_t index, RgnPhase* phase);
RGN_JAVA_API RgnStatus rgnPlanDestroy(RgnPlan* plan);

#ifdef __cplusplus
}
#endif
