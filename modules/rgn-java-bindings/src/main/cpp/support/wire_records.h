// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <stdint.h>

/* Shared x64 compatibility records. JNI measures the existing wire charges
 * from these layouts. The private C contract uses the same definitions.
 * The binding entry points and their statuses live in the C test transport. */

#ifdef __cplusplus
extern "C" {
#endif

typedef uint32_t RgnStatus;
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
typedef struct RgnSteeringKey {
    const char* data;
    uint64_t bytes;
} RgnSteeringKey;
typedef struct RgnSteeringPredictionSettings {
    double maximumTime;
    const double* maximumAcceleration;
} RgnSteeringPredictionSettings;
typedef struct RgnSteeringRangeSettings {
    double minimumDistance, preferredDistance, maximumDistance, responseTime;
} RgnSteeringRangeSettings;
typedef struct RgnSteeringFacingSettings {
    double responseTime, maximumSpeed, maximumAcceleration;
} RgnSteeringFacingSettings;
typedef struct RgnSteeringSpringSettings {
    double stiffness, damping, maximumInterval;
    const double* preferredDistance;
} RgnSteeringSpringSettings;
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
typedef struct RgnSessionRevisions {
    RgnRevision source, graph;
} RgnSessionRevisions;
typedef struct RgnVolumeInput {
    RgnRevision world, request;
    RgnVec3 origin, gravity;
    RgnBounds localBounds;
    RgnState initial, terminal;
    uint64_t body;
    uint32_t maximumDepth, strategy;
    double positionError, velocityError, timeError, maximumStep;
    uint64_t work, inputBytes, volumeTemporaryBytes, volumeRetainedBytes, volumeCells;
    uint64_t sourceBytes, sourceScratchBytes, proposalsPerState;
    uint64_t searchStates, queueEntries, searchBytes;
    uint64_t pathBytes, checkBytes, sequencePhases, sequenceScratchBytes, sequenceBytes;
    uint64_t samplingBytes, movementChoices;
} RgnVolumeInput;
typedef struct RgnVolumeMove {
    RgnMove movement;
    double maximumControlAcceleration;
} RgnVolumeMove;
typedef struct RgnVolumeVariant {
    RgnVec3 velocity;
    uint64_t hostState;
} RgnVolumeVariant;
typedef struct RgnPhase {
    RgnState initial, terminal;
    RgnRevision model;
    double duration, cost;
    uint32_t contact, reserved;
    RgnVec3 initialVelocityChange, terminalVelocityChange;
    uint64_t extension;
} RgnPhase;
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
typedef RgnStatus (*RgnVolumeClassify)(
    void* user, const RgnBounds* bounds, uint32_t* region, uint64_t available, uint64_t* work);
typedef struct RgnVolumeHost {
    RgnVolumeClassify classify;
    RgnValidatePhase validate;
    void* user;
} RgnVolumeHost;
typedef struct RgnObservation {
    RgnRevision source, owner;
    RgnState state;
    uint64_t body, version;
    double time;
    uint32_t hasOwner, reserved;
} RgnObservation;
typedef struct RgnNavigationSmoothingInfo {
    uint64_t strategyCount, maximumPasses, maximumAttempts, maximumSpan;
    uint64_t maximumModels, maximumFixedJunctions, scratchBytes, outputBytes;
    uint64_t maximumGradientIterations;
    double gradientFidelity, gradientStep, maximumDisplacement, convergenceDistance;
    uint32_t hasGradient, reserved;
    double naturalMaximumDisplacement, maximumAccelerationError;
    uint32_t hasNatural, naturalReserved;
} RgnNavigationSmoothingInfo;
typedef struct RgnSearchLimits {
    uint64_t maximumStates, maximumQueuedEntries, maximumBytes;
} RgnSearchLimits;
typedef struct RgnSearchStatistics {
    uint64_t work, sourceCalls, expansions, generated, staleEntries;
    uint64_t states, queued, residentBytes, peakBytes, controlBytes;
} RgnSearchStatistics;
typedef RgnRevision (*RgnSearchRevision)(void*);
typedef uint32_t (*RgnSearchExhaustion)(void*);
typedef struct RgnSearchPresence {
    uint32_t status, present;
} RgnSearchPresence;
typedef struct RgnSearchBound {
    uint32_t status, reserved;
    double value;
} RgnSearchBound;
typedef struct RgnSearchArc {
    uint64_t from, target, action;
    double cost;
    int32_t priority;
    uint32_t reserved;
} RgnSearchArc;
typedef RgnStatus (*RgnGraphPresence)(void*, uint64_t token, uint64_t state, RgnSearchPresence*);
typedef RgnStatus (*RgnGraphArcs)(
    void*, uint64_t token, uint64_t state, uint32_t adjacency, uint32_t* sourceStatus);
typedef RgnStatus (*RgnGraphEstimate)(
    void*, uint64_t token, uint64_t from, uint64_t to, RgnSearchBound*);
typedef struct RgnRevisableGraph {
    void* user;
    RgnSearchRevision revision;
    RgnGraphPresence presence;
    RgnGraphArcs arcs;
    RgnGraphEstimate estimate;
    RgnSearchExhaustion exhaustion;
} RgnRevisableGraph;

#ifdef __cplusplus
}
#endif
