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
typedef struct RgnSteeringEpoch {
    RgnRevision frame;
    double time;
} RgnSteeringEpoch;
typedef struct RgnSteeringTargetMotion {
    RgnVec3 velocity;
    RgnRevision frame, observation;
    double sampledAt, validUntil;
    uint32_t timeModel, reserved;
} RgnSteeringTargetMotion;
typedef struct RgnSteeringTarget {
    RgnVec3 position;
    const RgnSteeringTargetMotion* motion;
} RgnSteeringTarget;
typedef struct RgnSteeringTerm {
    RgnSteeringKey strategy;
    RgnSteeringTarget target;
    double weight;
} RgnSteeringTerm;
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
typedef struct RgnSteeringInput {
    RgnState observed;
    RgnRevision configuration;
    const RgnSteeringEpoch* epoch;
    double interval, maximumSpeed, maximumAcceleration, arrivalRadius, slowingRadius;
    const double* fleeDistance;
    const RgnSteeringPredictionSettings* prediction;
    const RgnSteeringRangeSettings* range;
    const double* tangentialSpeed;
    const RgnSteeringFacingSettings* facing;
    uint64_t maximumTerms, maximumKeyBytes, maximumConversionBytes, maximumScratchBytes, work;
} RgnSteeringInput;
typedef struct RgnSteeringFacingObservation {
    RgnVec3 forward, angularVelocity;
    RgnSteeringEpoch epoch;
    const RgnVec3* upHint;
} RgnSteeringFacingObservation;
typedef struct RgnSteeringDisplacement {
    RgnVec3 displacement;
    double horizon;
    RgnSteeringEpoch epoch;
} RgnSteeringDisplacement;
typedef struct RgnSteeringFacing {
    RgnSteeringKey strategy;
    const RgnSteeringFacingObservation* observed;
    const RgnVec3 *planeNormal, *reversalAxis;
    const RgnSteeringTarget* target;
    const RgnSteeringDisplacement* prediction;
} RgnSteeringFacing;
typedef struct RgnSteeringComposition {
    RgnSteeringTarget target;
    RgnSteeringKey radial, tangential;
    const RgnVec3* tangentNormal;
    const RgnSteeringFacing* facing;
} RgnSteeringComposition;
typedef uint32_t RgnSteeringIssue;
typedef struct RgnSteeringReport {
    RgnVec3 velocity, angularVelocity;
    RgnRevision configuration;
    RgnSteeringEpoch epoch;
    uint64_t work, conversionPeakBytes, scratchPeakBytes;
    RgnSteeringIssue issue;
    uint32_t hasVelocity, hasAngularVelocity, hasEpoch;
} RgnSteeringReport;
typedef struct RgnSteeringDirection {
    RgnVec3 direction;
    double speed;
} RgnSteeringDirection;
typedef struct RgnSteeringDirectedAcceleration {
    RgnVec3 direction;
    double magnitude;
} RgnSteeringDirectedAcceleration;
typedef union RgnSteeringDriveValue {
    RgnSteeringDirection direction;
    RgnVec3 velocity;
    RgnSteeringDirectedAcceleration directedAcceleration;
    RgnVec3 acceleration;
    double deceleration;
} RgnSteeringDriveValue;
typedef struct RgnSteeringDrive {
    RgnSteeringKey strategy;
    RgnSteeringEpoch epoch;
    uint32_t kind, reserved;
    RgnSteeringDriveValue value;
} RgnSteeringDrive;
typedef struct RgnSteeringPlaneCorrection {
    RgnSteeringKey strategy;
    RgnVec3 origin, normal;
    double signedDistance;
    RgnSteeringEpoch epoch;
} RgnSteeringPlaneCorrection;
typedef struct RgnSteeringNormalVelocity {
    RgnVec3 normal;
    double signedSpeed;
    RgnSteeringEpoch epoch;
} RgnSteeringNormalVelocity;
typedef struct RgnSteeringAngularVelocity {
    RgnVec3 velocity;
    RgnSteeringEpoch epoch;
} RgnSteeringAngularVelocity;
typedef struct RgnSteeringRadiusProgram {
    RgnSteeringEpoch begin;
    double endTime, initialRadius, finalRadius;
} RgnSteeringRadiusProgram;
typedef struct RgnSteeringEllipse {
    RgnVec3 firstAxis;
    double firstRadius, secondRadius;
} RgnSteeringEllipse;
typedef struct RgnSteeringFrame {
    RgnVec3 origin, forward, upHint, linearVelocity, angularVelocity;
    RgnSteeringEpoch epoch;
    RgnRevision observation;
} RgnSteeringFrame;
typedef struct RgnSteeringLead {
    RgnVec3 acceleration;
    double anticipation, modelUntil;
} RgnSteeringLead;
typedef struct RgnSteeringExtendedComposition {
    RgnSteeringComposition axes;
    RgnSteeringKey linear;
    const RgnSteeringPlaneCorrection* normal;
    const RgnSteeringDrive* drive;
    const double* terminalSpeedLimit;
    const RgnSteeringNormalVelocity* normalVelocity;
    const RgnVec3* linearPlaneNormal;
    const RgnSteeringRadiusProgram* radiusProgram;
    const RgnSteeringEllipse* ellipse;
    const RgnSteeringFrame* orbitFrame;
    const RgnSteeringLead* lead;
    const RgnSteeringFacingObservation* attitudeTarget;
    const RgnSteeringAngularVelocity* angularVelocityTarget;
    const double *planeResponseTime, *rendezvousResponseTime;
} RgnSteeringExtendedComposition;
typedef struct RgnSteeringExtendedReport {
    RgnSteeringReport preference;
    double terminalSpeedLimit;
    uint32_t passiveTranslation, hasTerminalSpeedLimit;
} RgnSteeringExtendedReport;
typedef struct RgnSteeringCondition {
    uint32_t support, hasMaximumSpeed;
    double maximumSpeed;
} RgnSteeringCondition;
typedef struct RgnSteeringSelection {
    const RgnSteeringCondition* conditions;
    const RgnSteeringExtendedComposition* choices;
    uint64_t conditionCount, choiceCount, maximumConditions;
} RgnSteeringSelection;
typedef struct RgnSteeringGuardNode {
    uint64_t parent, end;
    RgnSteeringCondition predicate;
    uint32_t kind, reserved;
} RgnSteeringGuardNode;
/* Borrow a preorder forest. Each root is its own parent, end is exclusive,
   and root depth is one. Choices end with the explicit fallback. */
typedef struct RgnSteeringGuardSelection {
    const RgnSteeringGuardNode* nodes;
    const RgnSteeringExtendedComposition* choices;
    uint64_t nodeCount, choiceCount, maximumConditions, maximumNodes, maximumDepth;
} RgnSteeringGuardSelection;
typedef struct RgnSteeringSpringSettings {
    double stiffness, damping, maximumInterval;
    const double* preferredDistance;
} RgnSteeringSpringSettings;
// Exactly one intent. Settings are shared by all branches and copied by
// physical preparation. The existing composition and choice layouts apply.
typedef struct RgnSteeringSpringRequest {
    const RgnSteeringExtendedComposition* composition;
    const RgnSteeringSelection* selection;
    const RgnSteeringGuardSelection* guards;
    RgnSteeringSpringSettings settings;
} RgnSteeringSpringRequest;
typedef struct RgnSteeringSelectionReport {
    RgnSteeringExtendedReport selected;
    uint64_t branch;
    uint32_t hasBranch;
} RgnSteeringSelectionReport;
typedef struct RgnSteeringOwnedTarget {
    RgnVec3 position;
    RgnSteeringTargetMotion motion;
    uint32_t hasMotion, reserved;
} RgnSteeringOwnedTarget;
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
