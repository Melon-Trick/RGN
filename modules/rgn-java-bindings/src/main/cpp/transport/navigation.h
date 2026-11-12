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

/* DTO layouts below belong to this ABI. Check rgnAbiVersion before using
   them; C clients must rebuild when this value changes. */
enum {
    rgnAbiCurrent = 25
};

typedef struct RgnPlan RgnPlan;
typedef struct RgnMovementEngagement RgnMovementEngagement;

typedef struct RgnSnapshotPoseHost RgnSnapshotPoseHost;
typedef struct RgnNavigationStop RgnNavigationStop;
typedef struct RgnGroundProfile RgnGroundProfile;
typedef struct RgnNavigationProfile RgnNavigationProfile;
typedef struct RgnRegionalRoute RgnRegionalRoute;
typedef struct RgnRegionalWorld RgnRegionalWorld;
typedef struct RgnOrientedFollowingOptions RgnOrientedFollowingOptions;
typedef struct RgnAvoidingFollowingOptions RgnAvoidingFollowingOptions;
typedef struct RgnAvoidanceSnapshot RgnAvoidanceSnapshot;
typedef struct RgnPermitProtection RgnPermitProtection;

typedef struct RgnDestinationField RgnDestinationField;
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
    rgnNumericRange = 17,
    rgnAuthorityUnresolved = 18,
    rgnCancelled = 19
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
    rgnLpaStar = 0,
    rgnDStarLite = 1,
    rgnDStar = 2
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
typedef struct RgnPlanarControlInput {
    RgnVec3 desired, viewForward, up;
    double minimumPlanarFraction, tieTolerance;
    uint32_t diagonal, reserved;
} RgnPlanarControlInput;
typedef struct RgnPlanarControlAxes {
    int32_t longitudinal, lateral;
} RgnPlanarControlAxes;
/* Fixed-width tags, independent of C++ enum ordinals. Unavailable means the
 * transport rejected the wire without running the native selection. */
enum {
    rgnPlanarUnavailable = 0,
    rgnPlanarReady = 1,
    rgnPlanarNeutral = 2,
    rgnPlanarInvalidView = 3,
    rgnPlanarInvalidInput = 4,
    rgnPlanarInvalidSettings = 5
};
typedef struct RgnPlanarControlSelection {
    uint32_t selection;
    RgnPlanarControlAxes axes;
    RgnVec3 forward, right;
} RgnPlanarControlSelection;
typedef struct RgnBounds {
    RgnVec3 minimum, maximum;
} RgnBounds;
typedef struct RgnTriangle {
    RgnVec3 a, b, c;
} RgnTriangle;
/* Closed value operations. Inactive operands must be zero/null. READY means
 * evaluated: hasValue distinguishes a native optional absence from a value.
 * IEEE results (including non-finite arithmetic) are preserved. */
enum {
    rgnVecFinite = 0,
    rgnVecLength,
    rgnVecUnit,
    rgnVecEqual,
    rgnVecAdd,
    rgnVecSubtract,
    rgnVecMultiply,
    rgnVecDivide,
    rgnVecDot,
    rgnVecCross
};
enum {
    rgnBoxCorners = 0,
    rgnBoxTriangle,
    rgnBoxCenter,
    rgnBoxClassify,
    rgnBoxOverlaps,
    rgnBoxMerged
};
enum {
    rgnPointInside = 0,
    rgnPointOutside,
    rgnPointInvalid
};
typedef struct RgnVectorResult {
    RgnVec3 vector;
    double scalar;
    uint32_t hasValue, value;
} RgnVectorResult;
typedef struct RgnBoundsResult {
    RgnBounds bounds;
    RgnVec3 point;
    uint32_t hasValue, value;
} RgnBoundsResult;
RGN_JAVA_API RgnStatus
rgnVectorEvaluate(uint32_t operation, RgnVec3 a, RgnVec3 b, double scalar, RgnVectorResult*);
/* first is required except for BoxTriangle; second only for Overlaps/Merged;
 * triangle only for BoxTriangle; point only for BoxClassify. Input values may
 * alias output storage: active inputs are captured before clearing output. */
RGN_JAVA_API RgnStatus rgnBoundsEvaluate(uint32_t operation,
                                         const RgnBounds* first,
                                         const RgnBounds* second,
                                         const RgnTriangle* triangle,
                                         RgnVec3 point,
                                         RgnBoundsResult*);
RGN_JAVA_API RgnStatus
rgnGroundFrameApply(RgnVec3 origin, uint32_t up, RgnVec3 point, uint32_t inverse, RgnVectorResult*);
RGN_JAVA_API RgnStatus rgnPlanarSettingsValid(const RgnPlanarControlInput*, uint32_t*);
RGN_JAVA_API RgnStatus rgnPlanarFrameDirection(
    RgnVec3 forward, RgnVec3 right, int32_t longitudinal, int32_t lateral, RgnVec3*);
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
enum {
    rgnSteeringLinearTarget = 0,
    rgnSteeringInstantaneousTarget = 1
};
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
enum {
    rgnSteeringNoIssue = 0,
    rgnSteeringInvalidInput = 1,
    rgnSteeringInvalidSettings = 2,
    rgnSteeringUnknownStrategy = 3,
    rgnSteeringTermLimit = 4,
    rgnSteeringMissingTargetMotion = 5,
    rgnSteeringStaleTarget = 6,
    rgnSteeringIncompatibleFrame = 7,
    rgnSteeringIncompatibleInterval = 8,
    rgnSteeringUndefinedDirection = 9,
    rgnSteeringMissingPlane = 10,
    rgnSteeringMissingFacingObservation = 11,
    rgnSteeringStaleFacing = 12,
    rgnSteeringIncompatibleAxis = 13,
    rgnSteeringMissingDisplacement = 14,
    rgnSteeringStaleDisplacement = 15,
    rgnSteeringPredictionHorizonExceeded = 16,
    rgnSteeringOtherIssue = 17,
    rgnSteeringNoInterception = 18,
    rgnSteeringTrailSampleLimit = 19,
    rgnSteeringDiscontinuousTrail = 20,
    rgnSteeringInsufficientTrail = 21,
    rgnSteeringMissingRegionCandidate = 22,
    rgnSteeringMissingFieldSample = 23
};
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
enum {
    rgnSteeringDriveDirection = 0,
    rgnSteeringDriveVelocity = 1,
    rgnSteeringDriveDirectedAcceleration = 2,
    rgnSteeringDriveAcceleration = 3,
    rgnSteeringDriveBrake = 4,
    rgnSteeringDriveCoast = 5
};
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
/* Immutable axis recipe; no observation or authority retained.
 * All handle operations are confined to its creating thread. No use after destroy.
 * maximumBytes bounds native payload allocations; fixed owner/control bytes are
 * reported separately. Inspect keys borrow the live handle, never free them. */
typedef struct RgnSteeringRecipe RgnSteeringRecipe;
typedef struct RgnSteeringRecipeInput {
    const RgnSteeringKey *radial, *tangential, *linear, *normal, *facing, *drive;
    uint32_t normalVelocity, reserved;
    uint64_t maximumKeyBytes, maximumBytes, work;
} RgnSteeringRecipeInput;
typedef struct RgnSteeringRecipeReport {
    uint64_t work, keyBytes, residentBytes, peakBytes, quotaControlBytes, handleBytes;
    RgnSteeringIssue issue;
    uint32_t reserved;
} RgnSteeringRecipeReport;
typedef struct RgnSteeringRecipeInfo {
    RgnSteeringKey radial, tangential, linear, normal, facing, drive;
    uint32_t normalVelocity, reserved;
} RgnSteeringRecipeInfo;

typedef struct RgnSteeringExtendedReport {
    RgnSteeringReport preference;
    double terminalSpeedLimit;
    uint32_t passiveTranslation, hasTerminalSpeedLimit;
} RgnSteeringExtendedReport;
enum {
    rgnSteeringSupportAny = 0,
    rgnSteeringSupportPresent = 1,
    rgnSteeringSupportAbsent = 2
};
typedef struct RgnSteeringCondition {
    uint32_t support, hasMaximumSpeed;
    double maximumSpeed;
} RgnSteeringCondition;
typedef struct RgnSteeringSelection {
    const RgnSteeringCondition* conditions;
    const RgnSteeringExtendedComposition* choices;
    uint64_t conditionCount, choiceCount, maximumConditions;
} RgnSteeringSelection;
enum {
    rgnSteeringGuardPredicate,
    rgnSteeringGuardAll,
    rgnSteeringGuardAny,
    rgnSteeringGuardNot
};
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
/* Additional, fixed physical responses for a standalone program phase.
 * Complements SteeringInput without repeating its speeds/resources. Null fields
 * mean absent. Selected observations may inherit, never override these values. */
typedef struct RgnSteeringResponseSettings {
    const RgnSteeringSpringSettings* spring;
    const double *planeResponseTime, *rendezvousResponseTime;
} RgnSteeringResponseSettings;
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

/* Immutable native program; creating-thread access and no use after destroy.
 * Inputs borrow until Create returns. Recipes are shared, never copied by key.
 * The final choice is the explicit fallback. Limits are independent requested
 * allocation caps; inherited recipes and fixed handle/controller bytes are separate. */
typedef struct RgnSteeringProgram RgnSteeringProgram;
/* Borrowed whole native choice: exactly one typed handle is required.
 * A null pointer to this record inherits; an empty/double record is invalid. */
typedef struct RgnSteeringChoice {
    const RgnSteeringRecipe* recipe;
    const RgnSteeringProgram* program;
} RgnSteeringChoice;
typedef struct RgnSteeringProgramInput {
    const RgnSteeringGuardNode* nodes;
    const RgnSteeringRecipe* const* choices;
    uint64_t nodeCount, choiceCount, maximumConditions, maximumNodes, maximumDepth;
    uint64_t maximumGuardBytes, maximumChoices, maximumBytes, maximumConversionBytes, work;
} RgnSteeringProgramInput;
typedef struct RgnSteeringProgramReport {
    uint64_t work, guardResidentBytes, guardPeakBytes, programResidentBytes, programPeakBytes;
    uint64_t conversionPeakBytes, quotaControlBytes, handleBytes;
    RgnSteeringIssue issue;
    uint32_t reserved;
} RgnSteeringProgramReport;
typedef struct RgnSteeringProgramInfo {
    uint64_t choices, conditions, nodes, maximumKeyBytes;
} RgnSteeringProgramInfo;
/* Called only for the kernel-selected branch. Fill spent even on failure.
 * status/issue use the same pairs as steering reports; unknown pairs refuse.
 * Do not throw across a foreign upcall. Output pointers stay valid until the
 * enclosing Compose/phase call returns, not merely until this callback returns.
 * The host reports its external work honestly; overspend latches exhaustion. */
typedef RgnStatus (*RgnAcquireSteeringObservation)(void* user,
                                                   uint64_t branch,
                                                   uint64_t remainingWork,
                                                   uint64_t* spent,
                                                   RgnSteeringIssue* issue,
                                                   RgnSteeringExtendedComposition* output);
typedef struct RgnSteeringProgramObservations {
    void* user;
    RgnAcquireSteeringObservation acquire;
    uint64_t choiceCount;
} RgnSteeringProgramObservations;
/* Additive source contract: no caller table/cardinality. The configured native
 * program supplies its actual choice count. selectedRecipe is a borrowed view
 * valid only through acquire; copy any metadata that must outlive that scope.
 * Output buffers/context still live through the enclosing downcall. */
typedef RgnStatus (*RgnAcquireSteeringData)(void* user,
                                            uint64_t branch,
                                            const RgnSteeringRecipeInfo* selectedRecipe,
                                            uint64_t remainingWork,
                                            uint64_t* spent,
                                            RgnSteeringIssue* issue,
                                            RgnSteeringExtendedComposition* output);
typedef struct RgnSteeringDataSource {
    void* user;
    RgnAcquireSteeringData acquire;
} RgnSteeringDataSource;
typedef struct RgnSteeringTargetLimits {
    uint64_t maximumEntries, maximumConversionBytes, work;
} RgnSteeringTargetLimits;
typedef struct RgnSteeringTargetDiagnostics {
    uint64_t work, conversionPeakBytes;
    RgnSteeringIssue issue;
    uint32_t hasTarget;
} RgnSteeringTargetDiagnostics;
typedef struct RgnSteeringOwnedTarget {
    RgnVec3 position;
    RgnSteeringTargetMotion motion;
    uint32_t hasMotion, reserved;
} RgnSteeringOwnedTarget;
typedef struct RgnSteeringTargetReport {
    RgnSteeringTargetDiagnostics diagnostics;
    RgnSteeringOwnedTarget target;
} RgnSteeringTargetReport;
typedef struct RgnSteeringLaneSection {
    RgnSteeringFrame frame;
    double minimumOffset, maximumOffset, length;
} RgnSteeringLaneSection;
typedef struct RgnSteeringCorridorSection {
    RgnBounds bounds;
    RgnVec3 target;
    RgnSteeringEpoch epoch;
    RgnRevision revision;
} RgnSteeringCorridorSection;
typedef struct RgnSteeringSectionQuery {
    RgnSteeringEpoch expected;
    RgnRevision expectedGuide;
    RgnVec3 position;
    double lookAhead;
    uint64_t work;
} RgnSteeringSectionQuery;
typedef struct RgnSteeringSectionReport {
    RgnSteeringTargetDiagnostics diagnostics;
    RgnSteeringOwnedTarget target;
    RgnSteeringKey linear;
    RgnSteeringPlaneCorrection normal;
    uint32_t hasNormal, reserved;
} RgnSteeringSectionReport;
typedef struct RgnSteeringLeadReport {
    RgnSteeringTargetDiagnostics diagnostics;
    RgnVec3 position, velocity;
    double anticipation;
} RgnSteeringLeadReport;
typedef struct RgnSteeringInterceptionReport {
    RgnSteeringTargetDiagnostics diagnostics;
    RgnVec3 position;
    double duration;
} RgnSteeringInterceptionReport;
typedef struct RgnSteeringLocalPose {
    RgnVec3 offset, forward, upHint;
} RgnSteeringLocalPose;
typedef struct RgnSteeringPoseReport {
    RgnSteeringTargetDiagnostics diagnostics;
    RgnSteeringOwnedTarget translation;
    RgnVec3 forward, angularVelocity, upHint;
    RgnSteeringEpoch epoch;
    uint32_t hasUpHint, reserved;
} RgnSteeringPoseReport;
typedef struct RgnSteeringTrailSample {
    RgnVec3 position;
    double time;
} RgnSteeringTrailSample;
typedef struct RgnSteeringTrailInput {
    RgnRevision frame, observation;
    double advanceSpeed, distanceBehind, maximumAge, maximumSegmentLength;
    RgnSteeringEpoch expected;
    RgnSteeringTargetLimits limits;
} RgnSteeringTrailInput;
enum {
    rgnSteeringRegionInside = 0,
    rgnSteeringRegionOutside = 1
};
typedef struct RgnSteeringRegionInput {
    RgnVec3 position, observedPosition;
    RgnSteeringEpoch epoch, expected;
    RgnRevision observation;
    RgnSteeringTargetLimits limits;
    uint32_t relation, reserved;
} RgnSteeringRegionInput;
typedef struct RgnSteeringExplorationSample {
    uint64_t seed, offset;
} RgnSteeringExplorationSample;
typedef struct RgnSteeringWanderInput {
    RgnVec3 previousHeading;
    const RgnVec3* planeNormal;
    double speed, maximumTurn;
    RgnSteeringExplorationSample sample;
    uint64_t work;
} RgnSteeringWanderInput;
typedef struct RgnSteeringWanderReport {
    RgnSteeringTargetDiagnostics diagnostics;
    RgnSteeringDirection target;
    uint64_t nextOffset;
} RgnSteeringWanderReport;
typedef struct RgnSteeringDestinationInput {
    RgnSteeringEpoch epoch, expected;
    RgnRevision observation;
    RgnSteeringExplorationSample sample;
    RgnSteeringTargetLimits limits;
} RgnSteeringDestinationInput;
typedef struct RgnSteeringRandomPointReport {
    RgnSteeringTargetDiagnostics diagnostics;
    RgnSteeringOwnedTarget target;
    uint64_t index, nextOffset;
} RgnSteeringRandomPointReport;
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
typedef struct RgnNamedGroundMove {
    RgnSteeringKey key;
    RgnMove movement;
} RgnNamedGroundMove;
typedef struct RgnGroundProfileInput {
    RgnRevision profile, catalogue;
    uint32_t strategy, reserved;
    double edgeSpacing, projectionDistance;
    double positionError, velocityError, timeError, maximumStep;
    uint64_t sourceStates, sourceBytes, searchStates, queueEntries, searchBytes;
    uint64_t pathBytes, checkBytes, sequencePhases, sequenceScratchBytes, sequenceBytes;
    uint64_t samplingBytes;
    uint64_t work, inputBytes, movementEntries, movementKeyBytes, catalogueBytes, selectionBytes;
} RgnGroundProfileInput;
typedef struct RgnGroundProfileRequest {
    RgnRevision world, request;
    RgnVec3 origin, gravity;
    RgnBounds localBounds;
    RgnState initial, terminal;
    uint64_t body;
    uint32_t up, reserved;
    double cellSize, cellHeight, bodyHeight, bodyRadius, climb, inputError;
    float slopeDegrees, contourErrorCells;
    int32_t edgeLengthCells, minimumRegionCells, mergeRegionCells, verticesPerPolygon;
    uint64_t work, inputBytes, meshTemporaryBytes, meshRetainedBytes, meshCells;
} RgnGroundProfileRequest;
typedef struct RgnGroundProfileSource {
    double edgeSpacing, projectionDistance;
    uint64_t sourceStates, sourceBytes;
} RgnGroundProfileSource;
typedef struct RgnNamedNavigationMove {
    RgnSteeringKey key;
    RgnMove movement;
    double maximumControlAcceleration;
    uint32_t hasMaximumControlAcceleration, reserved;
} RgnNamedNavigationMove;
typedef struct RgnNamedProfileMove {
    RgnNamedNavigationMove entry;
    uint32_t poseFromWorld, reserved;
} RgnNamedProfileMove;
typedef struct RgnNavigationProfileInput {
    RgnRevision profile, catalogue;
    uint32_t strategy, reserved;
    double positionError, velocityError, timeError, maximumStep;
    uint64_t searchStates, queueEntries, searchBytes;
    uint64_t pathBytes, checkBytes, sequencePhases, sequenceScratchBytes, sequenceBytes;
    uint64_t samplingBytes;
    uint64_t work, inputBytes, movementEntries, movementKeyBytes, catalogueBytes, selectionBytes;
} RgnNavigationProfileInput;
typedef struct RgnNavigationRepairSettings {
    RgnRevision revision;
    uint32_t strategy, reserved;
    uint64_t searchScratchBytes, changedStates;
} RgnNavigationRepairSettings;
typedef struct RgnSessionRevisions {
    RgnRevision source, graph;
} RgnSessionRevisions;
typedef struct RgnGroundSessionInput {
    RgnGroundInput ground;
    RgnRevision source, graph;
    uint64_t searchScratchBytes, changedStates;
} RgnGroundSessionInput;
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
typedef struct RgnVolumeProfileRequest {
    RgnRevision world, request;
    RgnVec3 origin, gravity;
    RgnBounds localBounds;
    RgnState initial, terminal;
    uint64_t body;
    uint32_t maximumDepth, reserved;
    uint64_t work, inputBytes, volumeTemporaryBytes, volumeRetainedBytes, volumeCells;
    uint64_t sourceBytes, sourceScratchBytes, proposalsPerState;
} RgnVolumeProfileRequest;
typedef struct RgnVolumeSessionInput {
    RgnVolumeInput volume;
    RgnRevision source, graph;
    uint64_t searchScratchBytes, changedStates;
} RgnVolumeSessionInput;
typedef struct RgnVolumeMove {
    RgnMove movement;
    double maximumControlAcceleration;
} RgnVolumeMove;
typedef struct RgnVolumeVariant {
    RgnVec3 velocity;
    uint64_t hostState;
} RgnVolumeVariant;
typedef struct RgnDeclaredPhase {
    RgnState terminal;
    double duration;
    uint64_t moveIndex;
} RgnDeclaredPhase;
typedef struct RgnSampledStep {
    RgnState terminal;
    RgnBounds sweep;
} RgnSampledStep;
typedef struct RgnSampledMove {
    RgnRevision model;
    RgnState initial;
    uint64_t firstStep, stepCount, maximumBytes;
    double cost;
    int32_t priority;
    uint32_t contact;
} RgnSampledMove;
typedef struct RgnSampledNode {
    RgnState state;
    uint64_t firstEdge, edgeCount;
} RgnSampledNode;
typedef struct RgnSampledEdge {
    uint64_t target, moveIndex;
} RgnSampledEdge;
typedef struct RgnPhase {
    RgnState initial, terminal;
    RgnRevision model;
    double duration, cost;
    uint32_t contact, reserved;
    RgnVec3 initialVelocityChange, terminalVelocityChange;
    uint64_t extension;
} RgnPhase;

typedef struct RgnMovementModel RgnMovementModel;
/* One model owner for declarations, host callbacks and sampled traces. The
   handle excludes previously shared model/program storage and allocator metadata.
   Initial host owners close after their dependents to preserve callbacks; other
   captures release independently. Owner-thread, non-reentrant. */
typedef struct RgnMovementModelReport {
    RgnRevision model;
    uint64_t work, conversionPeakBytes, handleBytes;
    uint32_t detail, reserved;
} RgnMovementModelReport;
RGN_JAVA_API RgnStatus rgnMovementModelInspect(const RgnMovementModel*, RgnMovementModelReport*);
/* Same synchronous loan as an engagement: ABSENT only for autonomous models. */
RGN_JAVA_API RgnStatus rgnMovementModelBorrowCallbacks(const RgnMovementModel*);
/* Standalone trace: firstStep must be zero and stepCount match the full input.
   move.maximumBytes bounds native trace/model storage. Other caps bound scratch
   conversion and the fixed owner separately; work is cumulative, never reset. */
RGN_JAVA_API RgnStatus rgnSampledMovementModelCreate(const RgnSampledMove*,
                                                     const RgnSampledStep*,
                                                     uint64_t stepCount,
                                                     RgnRevision source,
                                                     uint64_t body,
                                                     uint64_t work,
                                                     uint64_t conversionBytes,
                                                     uint64_t maximumHandleBytes,
                                                     RgnMovementModel**,
                                                     RgnMovementModelReport*);

typedef struct RgnHostMovementRequest {
    RgnState initial, terminal;
    uint64_t body;
    double duration;
} RgnHostMovementRequest;
typedef struct RgnHostMovementPrediction {
    RgnVec3 initialVelocityChange, terminalVelocityChange;
    double cost;
    uint64_t extension;
    int32_t priority;
    uint32_t contact;
} RgnHostMovementPrediction;
typedef struct RgnHostMovementCandidate {
    RgnPhase phase;
    RgnRevision source;
    uint64_t body;
    int32_t priority;
    uint32_t reserved;
} RgnHostMovementCandidate;
typedef struct RgnHostMovementSample {
    RgnState state;
    RgnVec3 acceleration;
    uint32_t hasContact, reserved;
} RgnHostMovementSample;
/* Borrowed during one validation callback. Tokens never escape their scope. */
typedef struct RgnTrajectoryInfo {
    RgnRevision source, model;
    uint64_t body;
    double duration;
} RgnTrajectoryInfo;
typedef struct RgnAnchorBoundary {
    RgnVec3 center;
    double radius;
    uint64_t maximumSubdivision;
    RgnRevision source;
} RgnAnchorBoundary;
enum {
    rgnTrajectoryUnavailable = 0,
    rgnTrajectoryReady,
    rgnTrajectoryRefused,
    rgnTrajectoryUnsupported,
    rgnTrajectoryInvalidInput,
    rgnTrajectoryInvalidSettings,
    rgnTrajectoryStale,
    rgnTrajectoryWorkLimit,
    rgnTrajectoryMemoryLimit,
    rgnTrajectoryAllocationFailure,
    rgnTrajectoryCallbackFailure,
    rgnTrajectoryNumericRange,
    rgnTrajectoryMissingData,
    rgnTrajectoryPhaseLimit
};
enum {
    rgnMovementRefusalNone = 0,
    rgnMovementRefusalDuration,
    rgnMovementRefusalRange,
    rgnMovementRefusalVelocity,
    rgnMovementRefusalAcceleration,
    rgnMovementRefusalLaunch,
    rgnMovementRefusalLanding,
    rgnMovementRefusalSupport,
    rgnMovementRefusalCollision,
    rgnMovementRefusalCapability,
    rgnMovementRefusalCoverage,
    rgnMovementRefusalEndpoint
};
enum {
    rgnMovementEndpoints = 0,
    rgnMovementWhole
};
typedef struct RgnMovementCheck {
    RgnRevision source;
    uint32_t detail, refusal, coverage, hasCheck;
} RgnMovementCheck;
/* Live, coherent physical view. Metadata is O(1), pure and non-actuating.
   Validate uses the ordinary trajectory/work/scratch token for this callback
   only. READY dispatch requires a complete RgnMovementCheck, including the
   real coverage/source/refusal; it does not imply a successful body check. */
typedef RgnStatus (*RgnReadMovementWorld)(void*, RgnRevision*, RgnVec3* gravity);
typedef RgnStatus (*RgnValidateMovement)(void*,
                                         uint64_t trajectory,
                                         const RgnHostMovementCandidate*,
                                         RgnMovementCheck*);
typedef struct RgnMovementWorldHost {
    void* user;
    RgnReadMovementWorld read;
    RgnValidateMovement validate;
    const RgnSnapshotPoseHost* pose;
} RgnMovementWorldHost;
typedef struct RgnMovementPreparationInput {
    const RgnMovementModel* model;
    RgnHostMovementRequest request;
    double positionError, velocityError;
    uint64_t work, scratchBytes, maximumHandleBytes;
} RgnMovementPreparationInput;
typedef struct RgnMovementPreparationReport {
    RgnHostMovementCandidate candidate;
    RgnMovementCheck bodyCheck;
    uint64_t work, peakBytes, handleBytes;
    uint32_t detail, refusal, hasCandidate, reserved;
} RgnMovementPreparationReport;
typedef struct RgnMovementSamplingReport {
    RgnHostMovementSample sample;
    uint64_t work, peakBytes;
    uint32_t detail, hasSample;
} RgnMovementSamplingReport;
typedef struct RgnPreparedMovement RgnPreparedMovement;
/* Copies the native candidate and model reference, plus world callback/pose
   descriptors. Host user/program/stubs outlive Destroy; input handles/records
   may close after success. No plan, execution authority, actuation or retry.
   Handle bytes exclude shared model/host/allocator storage. Owner-thread and
   non-reentrant; sampling has explicit per-attempt grants and checks live epochs. */
RGN_JAVA_API RgnStatus rgnPrepareMovement(const RgnMovementPreparationInput*,
                                          const RgnMovementWorldHost*,
                                          RgnPreparedMovement**,
                                          RgnMovementPreparationReport*);
RGN_JAVA_API RgnStatus rgnPreparedMovementInspect(const RgnPreparedMovement*,
                                                  RgnMovementPreparationReport*);
RGN_JAVA_API RgnStatus rgnPreparedMovementSample(RgnPreparedMovement*,
                                                 double elapsed,
                                                 uint64_t maximumWork,
                                                 uint64_t scratchBytes,
                                                 RgnMovementSamplingReport*);
RGN_JAVA_API RgnStatus rgnPreparedMovementBorrowCallbacks(const RgnPreparedMovement*);
RGN_JAVA_API RgnStatus rgnPreparedMovementDestroy(RgnPreparedMovement*);
/* detail preserves MovementStatus independently of the projected RgnStatus.
 * Sample/bounds values exist only on READY. A boundary check preserves a native
 * diagnostic on refusals too (hasCheck); it certifies only the reference point. */
RGN_JAVA_API RgnStatus rgnTrajectoryInspect(uint64_t, RgnTrajectoryInfo*);
RGN_JAVA_API RgnStatus rgnTrajectorySample(uint64_t,
                                           double,
                                           RgnHostMovementSample*,
                                           uint32_t* detail);
RGN_JAVA_API RgnStatus rgnTrajectoryBounds(uint64_t, double, double, RgnBounds*, uint32_t* detail);
RGN_JAVA_API RgnStatus rgnTrajectoryCheckBoundary(uint64_t,
                                                  const RgnAnchorBoundary*,
                                                  RgnMovementCheck*);
/* Callback records and the work/scratch token expire on return. Consume actual
   work through rgnSearchConsume; allocate bounded callback-local scratch through
   rgnSearchScratchAllocate. One dispatch is charged separately. No reported-work
   output or second budget exists. Bounds enclose the whole inclusive interval. */
typedef RgnStatus (*RgnHostMovementPredict)(void*,
                                            const RgnHostMovementRequest*,
                                            const RgnVec3*,
                                            uint64_t context,
                                            RgnHostMovementPrediction*);
typedef RgnStatus (*RgnHostMovementEvaluate)(void*,
                                             const RgnHostMovementCandidate*,
                                             double elapsed,
                                             uint64_t context,
                                             RgnHostMovementSample*);
typedef RgnStatus (*RgnHostMovementEnclose)(
    void*, const RgnHostMovementCandidate*, double begin, double end, uint64_t context, RgnBounds*);
/* World observation is available only in evaluateInWorld. The scope binds the
   current model/candidate; no preparation, validation or actuation is exposed.
   Metadata is O(1) and pure. Pose uses the same work/scratch grant. Fatal query
   failures are latched even if ignored; Unsupported pose is an explicit decline. */
RGN_JAVA_API RgnStatus rgnMovementModelWorld(uint64_t, RgnRevision*, RgnVec3*);
RGN_JAVA_API RgnStatus rgnMovementModelPose(uint64_t,
                                            double elapsed,
                                            uint64_t* hostState,
                                            uint32_t* detail);
/* Optional constant-time predicate. Return 1 to accept an advance interval. */
typedef uint32_t (*RgnHostMovementAdvance)(void*, double begin, double end);
typedef struct RgnHostMovementCubicReference {
    RgnVec3 controls[4];
} RgnHostMovementCubicReference;
/* Optional pure, constant-time queries. Return exactly 1 to attest a capability.
   Controls are finite Bézier offsets from the candidate's initial position
   along the request axes, from zero to the terminal displacement. The model
   uses the same curve in sampling and interval bounds. Retarget permits only
   a compatible suffix under the existing authority. Pointers are call-local. */
typedef uint32_t (*RgnHostMovementCubic)(void*,
                                         const RgnHostMovementCandidate*,
                                         RgnHostMovementCubicReference*);
typedef uint32_t (*RgnHostMovementRetarget)(void*,
                                            const RgnHostMovementCandidate* active,
                                            double elapsed,
                                            const RgnHostMovementCandidate* replacement);
/* Optional synchronous binding-root loan. No physics or ownership mutation.
   The caller owns the retained root; this callback does not extend authority. */
typedef RgnStatus (*RgnBorrowHostMovementCallbacks)(void* user);
typedef struct RgnHostMovementDefinition {
    RgnRevision model;
    RgnHostMovementPredict predict;
    RgnHostMovementEvaluate evaluate;
    RgnHostMovementEnclose enclose;
    RgnHostMovementAdvance advance;
    void* user;
    uint32_t passiveTranslation, reserved;
    RgnHostMovementCubic cubic;
    RgnHostMovementRetarget retarget;
    RgnBorrowHostMovementCallbacks borrowCallbacks;
    /* Optional world-dependent sample; null delegates to evaluate exactly once. */
    RgnHostMovementEvaluate evaluateInWorld;
} RgnHostMovementDefinition;
/* Copies the definition. Functions and user data remain valid through successful
   destruction. Owner-thread calls only. The byte count excludes allocator metadata. */
RGN_JAVA_API RgnStatus rgnHostMovementModelCreate(const RgnHostMovementDefinition*,
                                                  uint64_t maximumBytes,
                                                  RgnMovementModel**,
                                                  uint64_t* retainedBytes);
RGN_JAVA_API RgnStatus rgnMovementModelDestroy(RgnMovementModel*);

typedef struct RgnPlanReport {
    uint64_t work, phases;
    double cost, duration;
    RgnStatus status;
    uint32_t reserved;
} RgnPlanReport;
enum {
    rgnSmoothGreedyShortcut,
    rgnSmoothCatmullRom,
    rgnSmoothGradientDescent,
    rgnSmoothHost,
    rgnSmoothNaturalCubic
};
typedef struct RgnSmoothingSettings {
    const uint32_t* strategies;
    uint64_t strategyCount, maximumPasses, maximumConfigurationBytes;
    uint64_t maximumAttempts, maximumSpan, maximumModels, maximumFixedJunctions;
    uint64_t maximumScratchBytes, maximumOutputBytes, maximumGradientIterations;
    double gradientFidelity, gradientStep, maximumDisplacement, convergenceDistance;
    uint32_t hasGradient, reserved;
    double naturalMaximumDisplacement, maximumAccelerationError;
    uint32_t hasNatural, naturalReserved;
} RgnSmoothingSettings;
typedef struct RgnFollowingSettings {
    RgnSteeringKey strategy;
    const double* weights;
    const double* fleeDistance;
    double lookAheadDistance, maximumPhaseCost;
    double maximumSpeed, maximumAcceleration, arrivalRadius, slowingRadius;
    uint64_t weightCount, maximumLookAheadPhases, maximumModels, maximumFixedJunctions;
    uint64_t maximumCandidates, maximumKeyBytes, maximumScratchBytes, maximumRecoveryPhases;
    uint64_t maximumPolicyBytes, maximumConfigurationBytes;
    uint64_t maximumSteeringTerms, maximumSteeringScratchBytes;
} RgnFollowingSettings;
typedef struct RgnNavigationOptions {
    const RgnSmoothingSettings* smoothing;
    const RgnFollowingSettings* following;
} RgnNavigationOptions;
typedef struct RgnSmoothingInput {
    RgnRevision sequence, permissions, output;
    // A phase index selects its exact model object. Fixed junctions are
    // strictly increasing boundaries in [1, phaseCount).
    const uint64_t* modelPhases;
    const uint64_t* fixedJunctions;
    uint64_t modelCount, junctionCount, work, maximumInputBytes;
    uint32_t allowReshape, reserved;
} RgnSmoothingInput;
typedef struct RgnSmoothingReport {
    RgnPlanReport plan;
    uint64_t work, attempts, completedPasses, peakScratchBytes, outputBytes;
    RgnStatus status;
    uint32_t changed, committed, hasPlanReport;
} RgnSmoothingReport;
typedef struct RgnSessionSmoothingRevision {
    RgnRevision sequence;
    uint64_t episode;
} RgnSessionSmoothingRevision;
typedef struct RgnSmoothingPassInfo {
    uint64_t phases, position, windowEnd, attemptsRemaining, availableWork, maximumScratchBytes;
    uint32_t allowReshape, reserved;
} RgnSmoothingPassInfo;
typedef struct RgnSmoothingPhase {
    RgnPhase phase;
    double begin, end;
} RgnSmoothingPhase;
typedef struct RgnSmoothingKnot {
    RgnVec3 position, velocity;
    double time;
} RgnSmoothingKnot;
typedef struct RgnSmoothingTrial {
    RgnStatus status;
    uint32_t accepted;
} RgnSmoothingTrial;
// The token belongs to this synchronous call and the calling thread.
// Report only host work outside the pass operations, which charge separately.
typedef RgnStatus (*RgnSmoothingCallback)(void* user,
                                          uint64_t token,
                                          uint64_t available,
                                          uint64_t* work);
/* Reusable owner-thread registry. Keys and callback/user records are retained;
 * callback/user payloads remain host-owned until destroy. No replacement/removal.
 * maximumBytes/logicalBytes count string/function records and key payload only,
 * excluding map nodes, allocator metadata, integrated entries and host payloads.
 * N custom entries and K key bytes bound retained standard storage to O(N+K).
 * Setup work is cumulative; refused additions spend their examined credits.
 * Calls are synchronous: no plan/session retains the registry after smooth. */
typedef struct RgnSmoothingRegistry RgnSmoothingRegistry;
typedef struct RgnSmoothingRegistryInput {
    uint64_t maximumStrategies, maximumKeyBytes, maximumBytes, work;
} RgnSmoothingRegistryInput;
typedef struct RgnSmoothingRegistryReport {
    uint64_t strategies, keyBytes, logicalBytes, work;
} RgnSmoothingRegistryReport;
RGN_JAVA_API RgnStatus rgnSmoothingRegistryCreate(const RgnSmoothingRegistryInput*,
                                                  RgnSmoothingRegistry**,
                                                  RgnSmoothingRegistryReport*);
RGN_JAVA_API RgnStatus rgnSmoothingRegistryAdd(RgnSmoothingRegistry*,
                                               RgnSteeringKey,
                                               RgnSmoothingCallback,
                                               void*,
                                               RgnSmoothingRegistryReport*);
RGN_JAVA_API RgnStatus rgnSmoothingRegistryInspect(const RgnSmoothingRegistry*,
                                                   RgnSmoothingRegistryReport*);
RGN_JAVA_API RgnStatus rgnSmoothingRegistryDestroy(RgnSmoothingRegistry*);
RGN_JAVA_API RgnStatus rgnPlanSmoothWithRegistry(RgnPlan*,
                                                 const RgnSmoothingInput*,
                                                 const RgnSmoothingRegistry*,
                                                 RgnSmoothingReport*);
RGN_JAVA_API RgnStatus rgnSessionSmoothWithRegistry(RgnPlan*,
                                                    uint64_t episode,
                                                    const RgnSmoothingInput*,
                                                    const RgnSmoothingRegistry*,
                                                    RgnSmoothingReport*);

RGN_JAVA_API RgnStatus rgnSmoothingPassRead(uint64_t token, RgnSmoothingPassInfo* output);
RGN_JAVA_API RgnStatus rgnSmoothingPassPhase(uint64_t token,
                                             uint64_t index,
                                             RgnSmoothingPhase* output);
RGN_JAVA_API RgnStatus rgnSmoothingPassKeep(uint64_t token);
RGN_JAVA_API RgnStatus rgnSmoothingPassShortcut(uint64_t token,
                                                uint64_t end,
                                                RgnSmoothingTrial* output);
typedef struct RgnSmoothingCurveConstraints {
    double maximumAccelerationError;
    uint32_t zeroBoundaryAcceleration, reserved;
} RgnSmoothingCurveConstraints;
/* Exact realized cubic checks; absent model attestation refuses the trial. */
RGN_JAVA_API RgnStatus
rgnSmoothingPassReshapeConstrained(uint64_t token,
                                   const RgnSmoothingKnot* knots,
                                   uint64_t count,
                                   const RgnSmoothingCurveConstraints* constraints,
                                   RgnSmoothingTrial* output);
RGN_JAVA_API RgnStatus rgnSmoothingPassReshape(uint64_t token,
                                               const RgnSmoothingKnot* knots,
                                               uint64_t count,
                                               RgnSmoothingTrial* output);
RGN_JAVA_API RgnStatus rgnPlanSmoothWithHost(RgnPlan* plan,
                                             const RgnSmoothingInput* input,
                                             RgnSmoothingCallback callback,
                                             void* user,
                                             RgnSmoothingReport* report);
RGN_JAVA_API RgnStatus rgnSessionSmoothWithHost(RgnPlan* plan,
                                                uint64_t episode,
                                                const RgnSmoothingInput* input,
                                                RgnSmoothingCallback callback,
                                                void* user,
                                                RgnSmoothingReport* report);
typedef struct RgnSessionReport {
    RgnPlanReport plan;
    RgnRevision source, graph, request, snapshotWorld, liveWorld;
    uint64_t episode, totalSearchWork;
} RgnSessionReport;
enum {
    rgnRepairAccepted = 0,
    rgnRepairBusy = 1,
    rgnRepairTerminal = 2,
    rgnRepairInvalid = 3,
    rgnRepairRestartRequired = 4,
    rgnRepairRefused = 5
};
typedef struct RgnGroundChange {
    RgnRevision source, fromGraph, toGraph, request, world;
    uint64_t work, inputBytes;
} RgnGroundChange;
typedef RgnGroundChange RgnSessionChange;
typedef struct RgnRepairReport {
    RgnSessionReport session;
    uint64_t updateWork;
    uint32_t disposition, committed;
} RgnRepairReport;
typedef struct RgnSessionPath {
    RgnRevision source, graph, request;
    uint64_t states;
} RgnSessionPath;
typedef struct RgnSessionCanonicalRange {
    RgnRevision source;
    uint64_t states;
} RgnSessionCanonicalRange;
typedef struct RgnSessionPathStep {
    uint64_t state, action;
    uint32_t hasAction, reserved;
} RgnSessionPathStep;
typedef struct RgnRegionalRouteInput {
    RgnRevision topology;
    uint64_t start, goal, body, work;
    uint64_t maximumStates, maximumQueuedEntries, maximumSearchBytes;
    uint64_t maximumEdgesPerExpansion, maximumEdgeBytes, maximumPathBytes;
    uint32_t strategy, complete;
} RgnRegionalRouteInput;
typedef struct RgnRegionalRouteEdge {
    uint64_t target, action;
    double cost;
    int32_t priority;
    uint32_t reserved;
} RgnRegionalRouteEdge;
typedef struct RgnRegionalAnchor {
    RgnRevision region;
    uint64_t local;
} RgnRegionalAnchor;
typedef struct RgnRegionalPort {
    uint64_t departure, arrival;
    RgnMove move;
    uint32_t present, reserved;
} RgnRegionalPort;
typedef struct RgnRegionalRouteReport {
    RgnRevision topology;
    uint64_t pathSteps, work, sourceCalls, expansions, peakSearchBytes;
    double cost;
    RgnStatus status;
    uint32_t reserved;
} RgnRegionalRouteReport;
typedef struct RgnRegionalRouteStep {
    RgnRegionalAnchor initial, terminal;
    RgnRevision window, model;
    uint64_t departure, arrival;
    double duration;
    uint32_t hasPort, reserved;
} RgnRegionalRouteStep;
typedef RgnStatus (*RgnRegionalEvaluate)(
    void* user, uint64_t state, double* heuristic, uint64_t available, uint64_t* work);
// READY promises complete enumeration. Return a limit status rather than
// truncating the expansion to capacity.
typedef RgnStatus (*RgnRegionalExpand)(void* user,
                                       uint64_t state,
                                       RgnRegionalRouteEdge* edges,
                                       uint64_t capacity,
                                       uint64_t* count,
                                       uint64_t available,
                                       uint64_t* work);
typedef RgnStatus (*RgnRegionalLookupAnchor)(
    void* user, uint64_t state, RgnRegionalAnchor* anchor, uint64_t available, uint64_t* work);
typedef RgnStatus (*RgnRegionalLookupPort)(void* user,
                                           uint64_t from,
                                           uint64_t target,
                                           uint64_t action,
                                           RgnRegionalPort* port,
                                           uint64_t available,
                                           uint64_t* work);
typedef struct RgnRegionalRouteHost {
    RgnRegionalEvaluate evaluate;
    RgnRegionalExpand expand;
    RgnRegionalLookupAnchor anchor;
    RgnRegionalLookupPort port;
    void* user;
} RgnRegionalRouteHost;
// The callbacks and user are borrowed until destruction, on the opening
// thread. Topology data remain immutable under their declared revision.
RGN_JAVA_API RgnStatus rgnRegionalRouteOpen(const RgnRegionalRouteInput* input,
                                            const RgnRegionalRouteHost* host,
                                            RgnRegionalRoute** route,
                                            RgnRegionalRouteReport* report);
RGN_JAVA_API RgnStatus rgnRegionalRouteAdvance(RgnRegionalRoute* route,
                                               uint64_t expansions,
                                               RgnRegionalRouteReport* report);
// A complete path or no writes. The copied IDs carry the report's topology.
RGN_JAVA_API RgnStatus rgnRegionalRouteCopy(RgnRegionalRoute* route,
                                            RgnSessionPathStep* path,
                                            uint64_t capacity,
                                            RgnRegionalRouteReport* report);
// Resolve metadata for one selected step, without loading region detail.
RGN_JAVA_API RgnStatus rgnRegionalRouteResolve(RgnRegionalRoute* route,
                                               uint64_t index,
                                               const RgnRevision* window,
                                               uint64_t maximumLookupBytes,
                                               RgnRegionalRouteStep* step,
                                               RgnRegionalRouteReport* report);
// Publish a newer revision of the same topology. The old route becomes stale.
RGN_JAVA_API RgnStatus rgnRegionalRoutePublishRevision(RgnRegionalRoute* route,
                                                       const RgnRevision* topology);
RGN_JAVA_API RgnStatus rgnRegionalRouteDestroy(RgnRegionalRoute* route);

typedef struct RgnRegionalPlanInput {
    RgnRevision world, window;
    RgnVec3 gravity;
    double positionError, velocityError, timeError, maximumStep;
    uint64_t work, maximumLookupBytes, maximumTransferBytes, maximumLoadBytes;
    uint64_t searchStates, queueEntries, searchBytes, pathBytes, checkBytes;
    uint64_t sequencePhases, sequenceScratchBytes, sequenceBytes, samplingBytes;
    uint32_t strategy, reserved;
} RgnRegionalPlanInput;
typedef struct RgnRegionalLocalNode {
    RgnState state;
    uint64_t firstEdge, edgeCount;
} RgnRegionalLocalNode;
typedef struct RgnRegionalLocalEdge {
    uint64_t target;
    RgnMove movement;
} RgnRegionalLocalEdge;
typedef struct RgnRegionalLocalView {
    RgnRevision region;
    RgnBounds bounds;
    const RgnRegionalLocalNode* nodes;
    const RgnRegionalLocalEdge* edges;
    uint64_t nodeCount, edgeCount;
    uint32_t complete, reserved;
} RgnRegionalLocalView;
// Ordinals identify states and actions within region. Node ranges partition
// the edges in order. The callback lends the arrays until the next load call
// or return from refine. Only the currently requested region is transferred.
typedef RgnStatus (*RgnRegionalLoad)(void* user,
                                     const RgnRevision* region,
                                     RgnRegionalLocalView* view,
                                     uint64_t transferBytes,
                                     uint64_t availableWork,
                                     uint64_t* work);
typedef struct RgnRegionalPlanReport {
    RgnRegionalRouteReport route;
    RgnPlanReport plan;
    uint64_t detailResidentBytes, detailPeakBytes;
    uint32_t finalStep, reserved;
} RgnRegionalPlanReport;
typedef struct RgnSessionDeparture {
    RgnRevision source, graph, fromRequest, request;
    uint64_t initial, work;
} RgnSessionDeparture;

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
                                      uint64_t trajectory,
                                      uint64_t available,
                                      uint64_t* work);
typedef struct RgnGroundHost {
    RgnGroundSample sample;
    RgnValidatePhase validate;
    void* user;
} RgnGroundHost;

/* Domain-independent preparation. All settings/grants are explicit. */
typedef struct RgnMovementSequenceInput {
    RgnRevision world, request;
    RgnState initial, terminal;
    RgnVec3 gravity;
    uint64_t body;
    double positionError, velocityError, timeError, maximumStep;
    uint64_t work, conversionBytes, checkBytes, maximumPhases;
    uint64_t sequenceScratchBytes, sequenceBytes, samplingBytes, maximumPlanBytes;
    const RgnSnapshotPoseHost* pose;
} RgnMovementSequenceInput;
enum {
    rgnMovementGoal = 0,
    rgnMovementEndpoint = 1,
    rgnMovementQuery = 2
};
typedef struct RgnMovementSequencePhase {
    const RgnMovementModel* model;
    RgnState endpoint;
    double duration;
    uint64_t query;
    uint32_t target, reserved;
} RgnMovementSequencePhase;
typedef struct RgnMovementEndpointContext {
    RgnState start, goal, initial;
    uint64_t body, phase;
    double elapsed, duration;
} RgnMovementEndpointContext;
typedef struct RgnMovementEndpointResult {
    RgnState state;
    uint32_t detail, refusal, hasState, reserved;
} RgnMovementEndpointResult;
typedef RgnRevision (*RgnMovementEndpointRevision)(void*);
/* READY dispatch requires a complete native result (rgnTrajectory* detail).
   Other dispatch errors ignore the output. Tokens/context expire on return;
   rgnSearchRemaining/Consume/ScratchAllocate use this same bounded scope. */
typedef RgnStatus (*RgnResolveMovementEndpoint)(void* user,
                                                uint64_t token,
                                                uint64_t query,
                                                const RgnMovementEndpointContext*,
                                                RgnMovementEndpointResult*);
typedef struct RgnMovementEndpointHost {
    void* user;
    RgnMovementEndpointRevision revision;
    RgnResolveMovementEndpoint resolve;
} RgnMovementEndpointHost;
typedef struct RgnMovementSequenceReport {
    RgnRevision request, source, queries;
    uint64_t totalWork, work, preparedPhases, peakScratchBytes, residentBytes;
    uint64_t peakRetainedBytes, controlBytes, conversionPeakBytes, planBytes;
    double duration, cost;
    uint32_t detail, refusal, hasSequence, hasQueries;
} RgnMovementSequenceReport;
/* Copies phase/model references and endpoint callbacks, never input arrays or
   handles. Host callback/program data outlive the returned plan/execution.
   Uses the ordinary plan/admission/commands/receipts; never actuates here.
   A refusal publishes no plan; the report preserves native attempt statistics.
   Plan bytes include its fixed owner/endpoint adapter, not shared model storage
   or allocator metadata. All operations are owner-thread/non-reentrant. */
RGN_JAVA_API RgnStatus rgnPrepareMovementSequence(const RgnMovementSequenceInput*,
                                                  const RgnMovementSequencePhase*,
                                                  uint64_t phaseCount,
                                                  const RgnGroundHost*,
                                                  const RgnMovementEndpointHost*,
                                                  RgnPlan**,
                                                  RgnMovementSequenceReport*);
/* Immutable preparation facts; ABSENT for entry points that do not produce it.
   Remains available after ordinary execution admission, without revalidation. */
RGN_JAVA_API RgnStatus rgnPlanMovementPreparation(const RgnPlan*, RgnMovementSequenceReport*);

// Loads at most two immutable local views under one native window quota.
// The validator remains borrowed for the returned plan's full lifetime.
// finalStep describes the guide only. Arrival is observed by the ordinary
// execution protocol of the returned plan, which owns the loaded window.
RGN_JAVA_API RgnStatus rgnRegionalRouteRefine(RgnRegionalRoute* route,
                                              uint64_t index,
                                              const RgnRegionalPlanInput* input,
                                              RgnRegionalLoad load,
                                              void* loadUser,
                                              const RgnGroundHost* host,
                                              RgnPlan** plan,
                                              RgnRegionalPlanReport* report);
// The world borrows the validator until destruction. Destruction returns
// rgnAuthorityUnresolved while any plan still holds this exact world.
RGN_JAVA_API RgnStatus rgnRegionalWorldCreate(const RgnRevision* revision,
                                              const RgnVec3* gravity,
                                              const RgnGroundHost* host,
                                              RgnRegionalWorld** world);
RGN_JAVA_API RgnStatus rgnRegionalWorldDestroy(RgnRegionalWorld* world);
RGN_JAVA_API RgnStatus rgnRegionalRouteRefineInWorld(RgnRegionalRoute* route,
                                                     uint64_t index,
                                                     const RgnRegionalPlanInput* input,
                                                     RgnRegionalLoad load,
                                                     void* loadUser,
                                                     RgnRegionalWorld* world,
                                                     RgnPlan** plan,
                                                     RgnRegionalPlanReport* report);
typedef RgnStatus (*RgnValidateGroundAnchor)(
    void* user, uint64_t body, const RgnState* state, uint64_t available, uint64_t* work);
enum {
    rgnVolumeFree = 0,
    rgnVolumeBlocked = 1,
    rgnVolumeMixed = 2,
    rgnVolumeUnknown = 3,
    rgnVolumeMixedUnknown = 4
};
typedef RgnStatus (*RgnVolumeClassify)(
    void* user, const RgnBounds* bounds, uint32_t* region, uint64_t available, uint64_t* work);
typedef struct RgnVolumeHost {
    RgnVolumeClassify classify;
    RgnValidatePhase validate;
    void* user;
} RgnVolumeHost;
typedef struct RgnVolumeRegionInput {
    RgnVec3 origin;
    RgnBounds localBounds;
    uint32_t maximumDepth, reserved;
    uint64_t temporaryBytes, retainedBytes, cells;
    uint64_t sourceBytes, sourceScratchBytes, proposalsPerState;
} RgnVolumeRegionInput;
typedef struct RgnMixedPort {
    RgnState ground, volume;
    RgnMove transfer;
} RgnMixedPort;
typedef struct RgnMixedInput {
    RgnGroundInput ground;
    RgnVolumeRegionInput volume;
    RgnMixedPort departure, arrival;
} RgnMixedInput;
typedef struct RgnMixedProfilePort {
    RgnState ground, volume;
    RgnSteeringKey movement;
    double duration;
} RgnMixedProfilePort;
typedef struct RgnMixedProfileRequest {
    RgnGroundProfileRequest ground;
    RgnGroundProfileSource groundSource;
    RgnVolumeRegionInput volume;
    RgnMixedProfilePort departure, arrival;
    const RgnSteeringKey* groundMovements;
    const RgnSteeringKey* volumeMovements;
    uint64_t groundMovementCount, volumeMovementCount;
} RgnMixedProfileRequest;
enum {
    rgnRotationCardinal = 1,
    rgnRotationQuaternion = 2,
    rgnAxisPositiveX = 0,
    rgnAxisNegativeX = 1,
    rgnAxisPositiveY = 2,
    rgnAxisNegativeY = 3,
    rgnAxisPositiveZ = 4,
    rgnAxisNegativeZ = 5
};
/* Inactive fields must be zero. Cardinal axes are named tags, not C++ ordinals. */
typedef struct RgnRotationInput {
    uint32_t kind, x, y, z;
    double scalar;
    RgnVec3 vector;
} RgnRotationInput;
typedef struct RgnPlacementRotation {
    RgnRotationInput rotation;
    double maximumPositionError, maximumVelocityError;
} RgnPlacementRotation;
RGN_JAVA_API RgnStatus rgnRotationInspect(const RgnRotationInput*, uint32_t* cardinal);
RGN_JAVA_API RgnStatus rgnRotationApply(const RgnRotationInput*,
                                        RgnVec3,
                                        uint32_t inverse,
                                        RgnVec3*);
typedef struct RgnRegionalGroundView {
    // Only mesh, frame, sampling settings and their limits are read.
    const RgnGroundInput* geometry;
    const RgnTriangle* triangles;
    const RgnState* anchors;
    const RgnMove* moves;
    uint64_t triangleCount, anchorCount, moveCount;
    RgnGroundSample sample;
    void* user;
} RgnRegionalGroundView;
typedef struct RgnRegionalVolumeView {
    RgnVolumeRegionInput geometry;
    RgnState entry, exit;
    const RgnVolumeVariant* variants;
    const RgnVolumeMove* moves;
    uint64_t variantCount, moveCount;
    RgnVolumeClassify classify;
    void* user;
} RgnRegionalVolumeView;
typedef struct RgnRegionalNativeView {
    RgnRevision region;
    RgnBounds bounds; // Anchor bounds in the common world frame.
    RgnVec3 translation;
    const RgnPlacementRotation* frame;
    const RgnRegionalGroundView* ground;
    const RgnRegionalVolumeView* volume;
} RgnRegionalNativeView;
// READY lends exactly one source descriptor and its inputs until the next
// load or return from refine. Geometry callbacks are used during build only.
typedef RgnStatus (*RgnRegionalNativeLoad)(void* user,
                                           const RgnRevision* region,
                                           RgnRegionalNativeView* view,
                                           uint64_t transferBytes,
                                           uint64_t availableWork,
                                           uint64_t* work);
typedef struct RgnRegionalRepairInput {
    RgnRevision query, configuration;
    RgnRegionalPlanInput physical; // Window is selected per attempt. Work equals the route grant.
    uint64_t maximumExclusions, maximumExclusionBytes;
} RgnRegionalRepairInput;
RGN_JAVA_API RgnStatus rgnRegionalRepairOpen(const RgnRegionalRouteInput* route,
                                             const RgnRegionalRouteHost* host,
                                             const RgnRegionalRepairInput* input,
                                             RgnRegionalWorld* world,
                                             RgnRegionalRoute** output,
                                             RgnRegionalRouteReport* report);
RGN_JAVA_API RgnStatus rgnRegionalRepairRestart(RgnRegionalRoute* route,
                                                uint64_t start,
                                                RgnRegionalRouteReport* report);
RGN_JAVA_API RgnStatus rgnRegionalRepairExclude(RgnRegionalRoute* route,
                                                const RgnPlan* attempt,
                                                RgnRegionalRouteReport* report);
// Exactly one load callback. A retained noPath attempt is eligible for
// exclusion only if the native refinement proves complete search exhaustion.
RGN_JAVA_API RgnStatus rgnRegionalRepairRefine(RgnRegionalRoute* route,
                                               uint64_t index,
                                               const RgnRevision* window,
                                               RgnRegionalLoad load,
                                               RgnRegionalNativeLoad loadGeometry,
                                               void* user,
                                               RgnPlan** attempt,
                                               RgnRegionalPlanReport* report);
RGN_JAVA_API RgnStatus rgnRegionalRouteRefineGeometry(RgnRegionalRoute* route,
                                                      uint64_t index,
                                                      const RgnRegionalPlanInput* input,
                                                      RgnRegionalNativeLoad load,
                                                      void* loadUser,
                                                      RgnRegionalWorld* world,
                                                      RgnPlan** plan,
                                                      RgnRegionalPlanReport* report);
typedef struct RgnMixedHost {
    RgnGroundSample sample;
    RgnVolumeClassify classify;
    RgnValidatePhase validate;
    void* user;
} RgnMixedHost;

// Triangles are world-space; localBounds uses the mesh frame.
// Callbacks and user must remain valid until the plan is destroyed.
// The output handle is null on failure. Plan handles are uniquely owned and
// may only be used/destroyed on their creating thread, outside callbacks.
RGN_JAVA_API uint32_t rgnAbiVersion(void);
// The caller owns view freshness and action application. Outputs are zero on
// every refusal and on rgnAbsent (a valid direction with no planar intent).
RGN_JAVA_API RgnStatus rgnSelectPlanarControls(const RgnPlanarControlInput* input,
                                               RgnPlanarControlAxes* axes);
/* Same native calculation; preserves its complete result. Every rejection clears
 * output. Neutral/algorithm failures preserve the kernel's zero axes/frame. */
RGN_JAVA_API RgnStatus rgnSelectPlanarControlsDetailed(const RgnPlanarControlInput*,
                                                       RgnPlanarControlSelection*);
// Synchronous preferences only. Input records, keys and arrays are borrowed.
// Absent optional keys use {NULL, 0}; all other keys are counted byte spans.
// The output must not overlap inputs. A refusal never returns a vector.
RGN_JAVA_API RgnStatus rgnSteeringEvaluate(const RgnSteeringInput* input,
                                           const RgnSteeringTerm* terms,
                                           uint64_t termCount,
                                           RgnSteeringReport* output);
RGN_JAVA_API RgnStatus rgnSteeringCompose(const RgnSteeringInput* input,
                                          const RgnSteeringComposition* composition,
                                          RgnSteeringReport* output);
// The drive tag selects one union member. Coast reads no payload.
// Optional scalar pointers distinguish an absent value from a literal zero.
RGN_JAVA_API RgnStatus rgnSteeringRecipeCreate(const RgnSteeringRecipeInput*,
                                               RgnSteeringRecipe**,
                                               RgnSteeringRecipeReport*);
RGN_JAVA_API RgnStatus rgnSteeringRecipeInspect(const RgnSteeringRecipe*, RgnSteeringRecipeInfo*);
/* One independent owner-thread handle, same immutable C++ payload. Fixed handle
   allocation only; no new key/table, work grant or execution authority. */
RGN_JAVA_API RgnStatus rgnSteeringRecipeShare(const RgnSteeringRecipe*, RgnSteeringRecipe**);
/* Additive ABI 5 program operations. Reentrant refusal leaves outputs untouched.
 * Inspect/Choice keys borrow the live program; Guard copies its node by value.
 * Out-of-range inspections return rgnAbsent. Compose creates no movement authority. */
RGN_JAVA_API RgnStatus rgnSteeringProgramCreate(const RgnSteeringProgramInput*,
                                                RgnSteeringProgram**,
                                                RgnSteeringProgramReport*);
RGN_JAVA_API RgnStatus rgnSteeringProgramInspect(const RgnSteeringProgram*,
                                                 RgnSteeringProgramInfo*);
RGN_JAVA_API RgnStatus rgnSteeringProgramChoice(const RgnSteeringProgram*,
                                                uint64_t,
                                                RgnSteeringRecipeInfo*);
RGN_JAVA_API RgnStatus rgnSteeringProgramGuard(const RgnSteeringProgram*,
                                               uint64_t,
                                               RgnSteeringGuardNode*);
RGN_JAVA_API RgnStatus rgnSteeringProgramShare(const RgnSteeringProgram*, RgnSteeringProgram**);
RGN_JAVA_API RgnStatus rgnSteeringProgramDestroy(RgnSteeringProgram*);
RGN_JAVA_API RgnStatus rgnSteeringProgramCompose(const RgnSteeringProgram*,
                                                 const RgnSteeringInput*,
                                                 const RgnSteeringProgramObservations*,
                                                 const RgnSteeringSpringSettings*,
                                                 RgnSteeringSelectionReport*);
RGN_JAVA_API RgnStatus rgnSteeringProgramComposeSource(const RgnSteeringProgram*,
                                                       const RgnSteeringInput*,
                                                       const RgnSteeringDataSource*,
                                                       const RgnSteeringSpringSettings*,
                                                       RgnSteeringSelectionReport*);
RGN_JAVA_API RgnStatus rgnSteeringRecipeDestroy(RgnSteeringRecipe*);
/* Only canonical absent keys {NULL,0} inherit from the recipe. Explicit keys
 * must match it; normal/facing/drive observation blocks are never fabricated.
 * Uses the call's one grant through decode, native bind and native evaluation. */
RGN_JAVA_API RgnStatus rgnSteeringRecipeCompose(const RgnSteeringRecipe*,
                                                const RgnSteeringInput*,
                                                const RgnSteeringExtendedComposition*,
                                                const RgnSteeringSpringSettings*,
                                                RgnSteeringExtendedReport*);
RGN_JAVA_API RgnStatus rgnSteeringComposeExtended(const RgnSteeringInput* input,
                                                  const RgnSteeringExtendedComposition* composition,
                                                  RgnSteeringExtendedReport* output);
// Choices contains one composition per condition, then the explicit fallback.
// The selected index is retained on a composition refusal.
RGN_JAVA_API RgnStatus rgnSteeringComposeSelection(const RgnSteeringInput* input,
                                                   const RgnSteeringSelection* selection,
                                                   RgnSteeringSelectionReport* output);
RGN_JAVA_API RgnStatus rgnSteeringComposeGuardSelection(const RgnSteeringInput* input,
                                                        const RgnSteeringGuardSelection* selection,
                                                        RgnSteeringSelectionReport* output);
RGN_JAVA_API RgnStatus rgnSteeringEvaluateWithSpring(const RgnSteeringInput*,
                                                     const RgnSteeringTerm*,
                                                     uint64_t termCount,
                                                     const RgnSteeringSpringSettings*,
                                                     RgnSteeringReport*);
RGN_JAVA_API RgnStatus rgnSteeringComposeWithSpring(const RgnSteeringInput*,
                                                    const RgnSteeringSpringRequest*,
                                                    RgnSteeringSelectionReport*);
// Inputs and arrays are borrowed. The reports own their values. Epoch may
// be absent only for interception. Failed exploration preserves the input offset.
RGN_JAVA_API RgnStatus rgnSteeringPredictLead(const RgnSteeringTarget* target,
                                              const RgnSteeringEpoch* epoch,
                                              const RgnSteeringLead* lead,
                                              const RgnSteeringPredictionSettings* settings,
                                              uint64_t work,
                                              RgnSteeringLeadReport* output);
RGN_JAVA_API RgnStatus rgnSteeringPredictInterception(const RgnVec3* observer,
                                                      const RgnSteeringTarget* target,
                                                      const RgnSteeringEpoch* epoch,
                                                      double maximumSpeed,
                                                      double horizon,
                                                      uint64_t work,
                                                      RgnSteeringInterceptionReport* output);
RGN_JAVA_API RgnStatus rgnSteeringResolveOffset(const RgnSteeringFrame* frame,
                                                const RgnVec3* offset,
                                                const RgnSteeringEpoch* expected,
                                                uint64_t work,
                                                RgnSteeringTargetReport* output);
RGN_JAVA_API RgnStatus rgnSteeringResolvePose(const RgnSteeringFrame* frame,
                                              const RgnSteeringLocalPose* pose,
                                              const RgnSteeringEpoch* expected,
                                              uint64_t work,
                                              RgnSteeringPoseReport* output);
// Results own their dated target and geometry. Strategy keys are immutable
// library storage. The host proves whole-body movement and section handoffs.
RGN_JAVA_API RgnStatus rgnSteeringFollowLane(const RgnSteeringLaneSection* section,
                                             const RgnSteeringSectionQuery* query,
                                             RgnSteeringSectionReport* output);
RGN_JAVA_API RgnStatus rgnSteeringCenterLane(const RgnSteeringLaneSection* section,
                                             const RgnSteeringSectionQuery* query,
                                             RgnSteeringSectionReport* output);
RGN_JAVA_API RgnStatus rgnSteeringFollowCorridor(const RgnSteeringCorridorSection* section,
                                                 const RgnSteeringSectionQuery* query,
                                                 RgnSteeringSectionReport* output);
RGN_JAVA_API RgnStatus rgnSteeringResolveTrail(const RgnSteeringTrailInput* input,
                                               const RgnSteeringTrailSample* samples,
                                               uint64_t count,
                                               RgnSteeringTargetReport* output);
RGN_JAVA_API RgnStatus rgnSteeringResolveRegion(const RgnSteeringRegionInput* input,
                                                const RgnVec3* candidates,
                                                uint64_t count,
                                                RgnSteeringTargetReport* output);
RGN_JAVA_API RgnStatus rgnSteeringProposeWander(const RgnSteeringWanderInput* input,
                                                RgnSteeringWanderReport* output);
RGN_JAVA_API RgnStatus rgnSteeringSelectRandomPoint(const RgnSteeringDestinationInput* input,
                                                    const RgnVec3* points,
                                                    uint64_t count,
                                                    RgnSteeringRandomPointReport* output);
RGN_JAVA_API RgnStatus rgnGroundPlan(const RgnGroundInput* input,
                                     const RgnTriangle* triangles,
                                     uint64_t triangleCount,
                                     const RgnMove* moves,
                                     uint64_t moveCount,
                                     const RgnGroundHost* host,
                                     RgnPlan** plan,
                                     RgnPlanReport* report);
// Before constructing the source, validate each distinct requested anchor
// in world coordinates under the plan's work grant. The anchor callback and
// state are borrowed for this call. Phase validation retains its usual scope.
RGN_JAVA_API RgnStatus rgnGroundPlanChecked(const RgnGroundInput* input,
                                            const RgnTriangle* triangles,
                                            uint64_t triangleCount,
                                            const RgnMove* moves,
                                            uint64_t moveCount,
                                            const RgnGroundHost* host,
                                            RgnValidateGroundAnchor anchor,
                                            RgnPlan** plan,
                                            RgnPlanReport* report);
// Both callbacks receive local data. Classify the entire closed AABB, writing
// a region on rgnReady. Classifier and input arrays are borrowed only for this
// call. Validator and user remain valid for the lifetime of the returned plan.
// Initial and terminal states have no support. Origin is domain metadata.
RGN_JAVA_API RgnStatus rgnVolumePlan(const RgnVolumeInput* input,
                                     const RgnVolumeVariant* variants,
                                     uint64_t variantCount,
                                     const RgnVolumeMove* moves,
                                     uint64_t moveCount,
                                     const RgnVolumeHost* host,
                                     RgnPlan** plan,
                                     RgnPlanReport* report);
// Settings and strategy IDs are borrowed at open. Null anchor selects the
// usual Ground opening without an additional anchor callback.
RGN_JAVA_API RgnStatus rgnGroundPlanWithSmoothing(const RgnGroundInput* input,
                                                  const RgnTriangle* triangles,
                                                  uint64_t triangleCount,
                                                  const RgnMove* moves,
                                                  uint64_t moveCount,
                                                  const RgnGroundHost* host,
                                                  RgnValidateGroundAnchor anchor,
                                                  const RgnSmoothingSettings* smoothing,
                                                  RgnPlan** plan,
                                                  RgnPlanReport* report);
RGN_JAVA_API RgnStatus rgnGroundPlanWithOptions(const RgnGroundInput* input,
                                                const RgnTriangle* triangles,
                                                uint64_t triangleCount,
                                                const RgnMove* moves,
                                                uint64_t moveCount,
                                                const RgnGroundHost* host,
                                                RgnValidateGroundAnchor anchor,
                                                const RgnNavigationOptions* options,
                                                RgnPlan** plan,
                                                RgnPlanReport* report);
/* Creation borrows all inputs through the call. The handle is owner-thread confined.
   The catalogue and selected keys are distinct. Each RgnMove declares one duration. */
RGN_JAVA_API RgnStatus rgnGroundProfileCreate(const RgnGroundProfileInput* input,
                                              const RgnNamedGroundMove* catalogue,
                                              uint64_t catalogueCount,
                                              const RgnSteeringKey* selection,
                                              uint64_t selectionCount,
                                              const RgnNavigationOptions* options,
                                              RgnGroundProfile** profile,
                                              uint64_t* workUsed);
RGN_JAVA_API RgnStatus rgnGroundProfileDestroy(RgnGroundProfile* profile);
/* Domain-independent resolved profile. Geometry, source options and callbacks
   belong to each open. Input arrays are borrowed through create only. A zero
   acceleration presence flag delegates that bound to the host's validator. */
RGN_JAVA_API RgnStatus rgnNavigationProfileCreate(const RgnNavigationProfileInput* input,
                                                  const RgnNamedNavigationMove* catalogue,
                                                  uint64_t catalogueCount,
                                                  const RgnSteeringKey* selection,
                                                  uint64_t selectionCount,
                                                  const RgnNavigationOptions* options,
                                                  RgnNavigationProfile** profile,
                                                  uint64_t* workUsed);
RGN_JAVA_API RgnStatus rgnNavigationProfileDestroy(RgnNavigationProfile* profile);
/* Resolve a second immutable configuration for incremental sessions at profile setup. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileCreateWithRepair(const RgnNavigationProfileInput* input,
                                     const RgnNamedNavigationMove* catalogue,
                                     uint64_t catalogueCount,
                                     const RgnSteeringKey* selection,
                                     uint64_t selectionCount,
                                     const RgnNavigationOptions* options,
                                     const RgnNavigationRepairSettings* repair,
                                     RgnNavigationProfile** profile,
                                     uint64_t* workUsed);
RGN_JAVA_API RgnStatus rgnNavigationProfileOpenGround(const RgnNavigationProfile* profile,
                                                      const RgnGroundProfileSource* source,
                                                      const RgnGroundProfileRequest* input,
                                                      const RgnTriangle* triangles,
                                                      uint64_t triangleCount,
                                                      const RgnGroundHost* host,
                                                      RgnValidateGroundAnchor anchor,
                                                      RgnPlan** plan,
                                                      RgnPlanReport* report);
RGN_JAVA_API RgnStatus rgnNavigationProfileOpenVolume(const RgnNavigationProfile* profile,
                                                      const RgnVolumeProfileRequest* input,
                                                      const RgnVolumeVariant* variants,
                                                      uint64_t variantCount,
                                                      const RgnVolumeHost* host,
                                                      RgnPlan** plan,
                                                      RgnPlanReport* report);
/* A successful plan retains the resolved settings and models independently. */
RGN_JAVA_API RgnStatus rgnGroundProfileOpen(const RgnGroundProfile* profile,
                                            const RgnGroundProfileRequest* input,
                                            const RgnTriangle* triangles,
                                            uint64_t triangleCount,
                                            const RgnGroundHost* host,
                                            RgnValidateGroundAnchor anchor,
                                            RgnPlan** plan,
                                            RgnPlanReport* report);
RGN_JAVA_API RgnStatus
rgnGroundPlanWithOrientedFollowing(const RgnGroundInput* input,
                                   const RgnTriangle* triangles,
                                   uint64_t triangleCount,
                                   const RgnMove* moves,
                                   uint64_t moveCount,
                                   const RgnGroundHost* host,
                                   RgnValidateGroundAnchor anchor,
                                   const RgnOrientedFollowingOptions* options,
                                   RgnPlan** plan,
                                   RgnPlanReport* report);
RGN_JAVA_API RgnStatus
rgnGroundPlanWithAvoidingFollowing(const RgnGroundInput* input,
                                   const RgnTriangle* triangles,
                                   uint64_t triangleCount,
                                   const RgnMove* moves,
                                   uint64_t moveCount,
                                   const RgnGroundHost* host,
                                   RgnValidateGroundAnchor anchor,
                                   const RgnAvoidingFollowingOptions* options,
                                   RgnPlan** plan,
                                   RgnPlanReport* report);
RGN_JAVA_API RgnStatus rgnVolumePlanWithSmoothing(const RgnVolumeInput* input,
                                                  const RgnVolumeVariant* variants,
                                                  uint64_t variantCount,
                                                  const RgnVolumeMove* moves,
                                                  uint64_t moveCount,
                                                  const RgnVolumeHost* host,
                                                  const RgnSmoothingSettings* smoothing,
                                                  RgnPlan** plan,
                                                  RgnPlanReport* report);
RGN_JAVA_API RgnStatus rgnVolumePlanWithOptions(const RgnVolumeInput* input,
                                                const RgnVolumeVariant* variants,
                                                uint64_t variantCount,
                                                const RgnVolumeMove* moves,
                                                uint64_t moveCount,
                                                const RgnVolumeHost* host,
                                                const RgnNavigationOptions* options,
                                                RgnPlan** plan,
                                                RgnPlanReport* report);
RGN_JAVA_API RgnStatus
rgnVolumePlanWithOrientedFollowing(const RgnVolumeInput* input,
                                   const RgnVolumeVariant* variants,
                                   uint64_t variantCount,
                                   const RgnVolumeMove* moves,
                                   uint64_t moveCount,
                                   const RgnVolumeHost* host,
                                   const RgnOrientedFollowingOptions* options,
                                   RgnPlan** plan,
                                   RgnPlanReport* report);
RGN_JAVA_API RgnStatus
rgnVolumePlanWithAvoidingFollowing(const RgnVolumeInput* input,
                                   const RgnVolumeVariant* variants,
                                   uint64_t variantCount,
                                   const RgnVolumeMove* moves,
                                   uint64_t moveCount,
                                   const RgnVolumeHost* host,
                                   const RgnAvoidingFollowingOptions* options,
                                   RgnPlan** plan,
                                   RgnPlanReport* report);
// Only a prepared and untransferred configured plan has a smoothing revision.
RGN_JAVA_API RgnStatus rgnPlanSmoothingRevision(RgnPlan* plan, RgnRevision* sequence);
// Borrow permissions and input arrays synchronously. The output revision
// advances the same sequence identity. This never issues a command.
RGN_JAVA_API RgnStatus rgnPlanSmooth(RgnPlan* plan,
                                     const RgnSmoothingInput* input,
                                     RgnSmoothingReport* report);
// Ground supplies the shared world, request, body, work and planning settings.
// Ground states, sampling and phase validation use world coordinates; Volume
// anchors and classification use local coordinates. Gravity and axes are shared.
// Only the declared directed ports join domains. Each transfer uses its declared
// duration (generationDistance is unused). The validator covers every phase.
// Arrays, sampler and classifier are borrowed for construction. The validator
// and its user remain live until destruction. The usual plan/receipt API applies.
RGN_JAVA_API RgnStatus rgnMixedPlan(const RgnMixedInput* input,
                                    const RgnTriangle* triangles,
                                    uint64_t triangleCount,
                                    const RgnMove* groundMoves,
                                    uint64_t groundMoveCount,
                                    const RgnVolumeVariant* variants,
                                    uint64_t variantCount,
                                    const RgnVolumeMove* volumeMoves,
                                    uint64_t volumeMoveCount,
                                    const RgnMixedHost* host,
                                    RgnPlan** plan,
                                    RgnPlanReport* report);
// A finite nonzero scalar-first quaternion rotates Volume-local axes into
// the shared world frame. Origin still comes from input->volume. Error
// bounds apply per component to position and velocity round trips.
// A null frame selects the translated rgnMixedPlan contract. Otherwise
// inputBytes also covers the borrowed descriptor, copied during opening.
RGN_JAVA_API RgnStatus rgnMixedPlanInFrame(const RgnMixedInput* input,
                                           const RgnPlacementRotation* frame,
                                           const RgnTriangle* triangles,
                                           uint64_t triangleCount,
                                           const RgnMove* groundMoves,
                                           uint64_t groundMoveCount,
                                           const RgnVolumeVariant* variants,
                                           uint64_t variantCount,
                                           const RgnVolumeMove* volumeMoves,
                                           uint64_t volumeMoveCount,
                                           const RgnMixedHost* host,
                                           RgnPlan** plan,
                                           RgnPlanReport* report);
// A null frame selects the translated contract. Transfer phases cannot be
// selected as smoothing models. Their boundaries count towards the fixed
// junction and input memory limits, even if omitted from the caller's list.
/* Each key names an entry in the resolved profile selection. A port duration
   must be among that entry's declared durations. Source roles are ordered. */
RGN_JAVA_API RgnStatus rgnNavigationProfileOpenMixed(const RgnNavigationProfile* profile,
                                                     const RgnMixedProfileRequest* input,
                                                     const RgnPlacementRotation* frame,
                                                     const RgnTriangle* triangles,
                                                     uint64_t triangleCount,
                                                     const RgnVolumeVariant* variants,
                                                     uint64_t variantCount,
                                                     const RgnMixedHost* host,
                                                     RgnPlan** plan,
                                                     RgnPlanReport* report);
RGN_JAVA_API RgnStatus rgnMixedPlanWithSmoothing(const RgnMixedInput* input,
                                                 const RgnPlacementRotation* frame,
                                                 const RgnTriangle* triangles,
                                                 uint64_t triangleCount,
                                                 const RgnMove* groundMoves,
                                                 uint64_t groundMoveCount,
                                                 const RgnVolumeVariant* variants,
                                                 uint64_t variantCount,
                                                 const RgnVolumeMove* volumeMoves,
                                                 uint64_t volumeMoveCount,
                                                 const RgnMixedHost* host,
                                                 const RgnSmoothingSettings* smoothing,
                                                 RgnPlan** plan,
                                                 RgnPlanReport* report);
// Fixed canonical Ground source. The nested strategy field uses the
// incremental strategy catalogue for this entry point.
// The initial planning snapshot supplies both callbacks; the live world only
// supplies validation. The initial sampler is called during construction.
// Snapshot data must be immutable while retained; live data remain valid
// until the session is destroyed.
RGN_JAVA_API RgnStatus rgnNavigationProfileOpenGroundSession(const RgnNavigationProfile* profile,
                                                             const RgnGroundProfileRequest* request,
                                                             const RgnGroundProfileSource* source,
                                                             const RgnSessionRevisions* revisions,
                                                             const RgnTriangle* triangles,
                                                             uint64_t triangleCount,
                                                             const RgnGroundHost* snapshot,
                                                             const RgnGroundHost* live,
                                                             RgnPlan** plan,
                                                             RgnSessionReport* report);
RGN_JAVA_API RgnStatus rgnNavigationProfileOpenVolumeSession(const RgnNavigationProfile* profile,
                                                             const RgnVolumeProfileRequest* request,
                                                             const RgnSessionRevisions* revisions,
                                                             const RgnVolumeVariant* variants,
                                                             uint64_t variantCount,
                                                             const RgnVolumeHost* snapshot,
                                                             RgnValidatePhase live,
                                                             void* liveUser,
                                                             RgnPlan** plan,
                                                             RgnSessionReport* report);
RGN_JAVA_API RgnStatus rgnGroundSession(const RgnGroundSessionInput* input,
                                        const RgnTriangle* triangles,
                                        uint64_t triangleCount,
                                        const RgnMove* moves,
                                        uint64_t moveCount,
                                        const RgnGroundHost* snapshot,
                                        const RgnGroundHost* live,
                                        RgnPlan** plan,
                                        RgnSessionReport* report);
RGN_JAVA_API RgnStatus rgnSessionReport(RgnPlan* plan, RgnSessionReport* report);
// O(1) metadata. IDs [0, states) belong to source and survive same-source
// repairs. Providers without a dense range return rgnUnsupported.
RGN_JAVA_API RgnStatus rgnSessionCanonicalRange(RgnPlan* plan, RgnSessionCanonicalRange* range);
// The classifier is borrowed during open. The initial and live validators
// receive Volume-local data. The source tree and variant identities stay fixed.
RGN_JAVA_API RgnStatus rgnVolumeSession(const RgnVolumeSessionInput* input,
                                        const RgnVolumeVariant* variants,
                                        uint64_t variantCount,
                                        const RgnVolumeMove* moves,
                                        uint64_t moveCount,
                                        const RgnVolumeHost* snapshot,
                                        RgnValidatePhase live,
                                        void* liveUser,
                                        RgnPlan** plan,
                                        RgnSessionReport* report);
RGN_JAVA_API RgnStatus rgnGroundSessionWithSmoothing(const RgnGroundSessionInput* input,
                                                     const RgnTriangle* triangles,
                                                     uint64_t triangleCount,
                                                     const RgnMove* moves,
                                                     uint64_t moveCount,
                                                     const RgnGroundHost* snapshot,
                                                     const RgnGroundHost* live,
                                                     const RgnSmoothingSettings* smoothing,
                                                     RgnPlan** plan,
                                                     RgnSessionReport* report);
RGN_JAVA_API RgnStatus rgnGroundSessionWithOptions(const RgnGroundSessionInput* input,
                                                   const RgnTriangle* triangles,
                                                   uint64_t triangleCount,
                                                   const RgnMove* moves,
                                                   uint64_t moveCount,
                                                   const RgnGroundHost* snapshot,
                                                   const RgnGroundHost* live,
                                                   const RgnNavigationOptions* options,
                                                   RgnPlan** plan,
                                                   RgnSessionReport* report);
RGN_JAVA_API RgnStatus
rgnGroundSessionWithOrientedFollowing(const RgnGroundSessionInput* input,
                                      const RgnTriangle* triangles,
                                      uint64_t triangleCount,
                                      const RgnMove* moves,
                                      uint64_t moveCount,
                                      const RgnGroundHost* snapshot,
                                      const RgnGroundHost* live,
                                      const RgnOrientedFollowingOptions* options,
                                      RgnPlan** plan,
                                      RgnSessionReport* report);
RGN_JAVA_API RgnStatus
rgnGroundSessionWithAvoidingFollowing(const RgnGroundSessionInput* input,
                                      const RgnTriangle* triangles,
                                      uint64_t triangleCount,
                                      const RgnMove* moves,
                                      uint64_t moveCount,
                                      const RgnGroundHost* snapshot,
                                      const RgnGroundHost* live,
                                      const RgnAvoidingFollowingOptions* options,
                                      RgnPlan** plan,
                                      RgnSessionReport* report);
RGN_JAVA_API RgnStatus rgnVolumeSessionWithSmoothing(const RgnVolumeSessionInput* input,
                                                     const RgnVolumeVariant* variants,
                                                     uint64_t variantCount,
                                                     const RgnVolumeMove* moves,
                                                     uint64_t moveCount,
                                                     const RgnVolumeHost* snapshot,
                                                     RgnValidatePhase live,
                                                     void* liveUser,
                                                     const RgnSmoothingSettings* smoothing,
                                                     RgnPlan** plan,
                                                     RgnSessionReport* report);
RGN_JAVA_API RgnStatus rgnVolumeSessionWithOptions(const RgnVolumeSessionInput* input,
                                                   const RgnVolumeVariant* variants,
                                                   uint64_t variantCount,
                                                   const RgnVolumeMove* moves,
                                                   uint64_t moveCount,
                                                   const RgnVolumeHost* snapshot,
                                                   RgnValidatePhase live,
                                                   void* liveUser,
                                                   const RgnNavigationOptions* options,
                                                   RgnPlan** plan,
                                                   RgnSessionReport* report);
RGN_JAVA_API RgnStatus
rgnVolumeSessionWithOrientedFollowing(const RgnVolumeSessionInput* input,
                                      const RgnVolumeVariant* variants,
                                      uint64_t variantCount,
                                      const RgnVolumeMove* moves,
                                      uint64_t moveCount,
                                      const RgnVolumeHost* snapshot,
                                      RgnValidatePhase live,
                                      void* liveUser,
                                      const RgnOrientedFollowingOptions* options,
                                      RgnPlan** plan,
                                      RgnSessionReport* report);
RGN_JAVA_API RgnStatus
rgnVolumeSessionWithAvoidingFollowing(const RgnVolumeSessionInput* input,
                                      const RgnVolumeVariant* variants,
                                      uint64_t variantCount,
                                      const RgnVolumeMove* moves,
                                      uint64_t moveCount,
                                      const RgnVolumeHost* snapshot,
                                      RgnValidatePhase live,
                                      void* liveUser,
                                      const RgnAvoidingFollowingOptions* options,
                                      RgnPlan** plan,
                                      RgnSessionReport* report);
// Read both the proposal revision and the current search episode. Both must
// match at smoothing. Only the future proposal is eligible for replacement.
RGN_JAVA_API RgnStatus rgnSessionSmoothingRevision(RgnPlan* plan,
                                                   RgnSessionSmoothingRevision* revision);
RGN_JAVA_API RgnStatus rgnSessionSmooth(RgnPlan* plan,
                                        uint64_t episode,
                                        const RgnSmoothingInput* input,
                                        RgnSmoothingReport* report);
// Publish a newer revision of the same live world once the live callback's
// data reflect it. This neither adopts a planning snapshot nor repairs a plan.
RGN_JAVA_API RgnStatus rgnGroundSessionPublishWorld(RgnPlan* plan, RgnRevision revision);
RGN_JAVA_API RgnStatus rgnSessionPublishWorld(RgnPlan* plan, RgnRevision revision);
// IDs belong to change.source. List both endpoints of every affected arc;
// an explicit bounded conservative superset is permitted. The input list
// is borrowed for this call. Only committed changes retain the snapshot and
// grant; if refused the old snapshot remains retained. A committed terminal
// disposition is still committed. Current-world observation is separate.
RGN_JAVA_API RgnStatus rgnGroundSessionRepair(RgnPlan* plan,
                                              const RgnGroundChange* change,
                                              const uint64_t* changed,
                                              uint64_t changedCount,
                                              const RgnGroundHost* snapshot,
                                              RgnRepairReport* report);
RGN_JAVA_API RgnStatus rgnSessionRepair(RgnPlan* plan,
                                        const RgnSessionChange* change,
                                        const uint64_t* changed,
                                        uint64_t changedCount,
                                        RgnValidatePhase validate,
                                        void* user,
                                        RgnRepairReport* report);
// Adopt the changes and resolve initial in change.source in one episode.
// The snapshot and grant follow the same adoption rules as rgnSessionRepair.
RGN_JAVA_API RgnStatus rgnSessionRepairFrom(RgnPlan* plan,
                                            const RgnSessionChange* change,
                                            uint64_t initial,
                                            const uint64_t* changed,
                                            uint64_t changedCount,
                                            RgnValidatePhase validate,
                                            void* user,
                                            RgnRepairReport* report);
// Copies the complete canonical path IDs under the current planning grant.
// A short output or temporary-byte limit leaves the array untouched and
// reports its required count and revisions. No new work grant is created.
RGN_JAVA_API RgnStatus rgnSessionCopyPath(RgnPlan* plan,
                                          uint64_t* states,
                                          uint64_t capacity,
                                          uint64_t temporaryBytes,
                                          RgnSessionPath* report);
// Same complete-copy and quota contract. The action enters this state and
// is absent at the root. The path revisions qualify both IDs and actions.
RGN_JAVA_API RgnStatus rgnSessionCopyPathSteps(RgnPlan* plan,
                                               RgnSessionPathStep* steps,
                                               uint64_t capacity,
                                               uint64_t temporaryBytes,
                                               RgnSessionPath* report);
// Same graph and snapshot, with an explicit new request and work grant.
// The selected strategy resolves the canonical state and may require restart.
RGN_JAVA_API RgnStatus rgnSessionReanchor(RgnPlan* plan,
                                          const RgnSessionDeparture* departure,
                                          RgnRepairReport* report);
// Prepare explicit phase endpoints under the existing whole-body validator.
// Uses world/request/body/gravity, states, execution settings, and sequence,
// sampling, input, work and movement-choice limits from input. No mesh or sampler.
// Uses the phase duration rather than the generation distance or duration in RgnMove.
// The phase array is borrowed only for this call; the validator lives with the plan.
RGN_JAVA_API RgnStatus rgnPrepareGroundSequence(const RgnGroundInput* input,
                                                const RgnMove* moves,
                                                uint64_t moveCount,
                                                const RgnDeclaredPhase* phases,
                                                uint64_t phaseCount,
                                                const RgnGroundHost* host,
                                                RgnPlan** plan,
                                                RgnPlanReport* report);
// Sampled choices follow the ordinary moves in the phase index space. Their
// intervals partition the borrowed steps array in order. Each step is one
// tick in the sequence clock. inputBytes also bounds transfer, conversion
// and the sum of the sampled choices' maximumBytes allowances.
RGN_JAVA_API RgnStatus rgnPrepareGroundSequenceWithSamples(const RgnGroundInput* input,
                                                           const RgnMove* moves,
                                                           uint64_t moveCount,
                                                           const RgnSampledMove* sampled,
                                                           uint64_t sampledCount,
                                                           const RgnSampledStep* steps,
                                                           uint64_t stepCount,
                                                           const RgnDeclaredPhase* phases,
                                                           uint64_t phaseCount,
                                                           const RgnGroundHost* host,
                                                           RgnPlan** plan,
                                                           RgnPlanReport* report);
// A finite sampled graph. Node ranges partition edges in order. Targets and
// move indexes refer to the supplied arrays. Node/edge ordinals identify
// states/actions within the request revision. Each edge must agree with both
// canonical states. Uses the sequence and search limits from input, plus
// sourceStates/sourceBytes for the owned graph. No mesh or sampler is needed.
// Input arrays are borrowed for this call. The validator lives with the plan.
RGN_JAVA_API RgnStatus rgnOpenSampledSearch(const RgnGroundInput* input,
                                            const RgnSampledNode* nodes,
                                            uint64_t nodeCount,
                                            uint64_t start,
                                            uint64_t goal,
                                            const RgnSampledEdge* edges,
                                            uint64_t edgeCount,
                                            const RgnSampledMove* moves,
                                            uint64_t moveCount,
                                            const RgnSampledStep* steps,
                                            uint64_t stepCount,
                                            const RgnGroundHost* host,
                                            RgnPlan** plan,
                                            RgnPlanReport* report);
RGN_JAVA_API RgnStatus rgnPlanAdvance(RgnPlan* plan, uint64_t expansions, RgnPlanReport* report);
// Static plans before admission. On rgnReady the report describes the resulting
// phase; repeated cancellation is safe. The caller still owns the handle.
RGN_JAVA_API RgnStatus rgnPlanCancel(RgnPlan* plan, RgnPlanReport* report);
RGN_JAVA_API RgnStatus rgnPlanPhase(RgnPlan* plan, uint64_t index, RgnPhase* phase);
RGN_JAVA_API RgnStatus rgnPlanDestroy(RgnPlan* plan);

enum {
    rgnExecReady = 0,
    rgnExecActive = 1,
    rgnExecAwaitingReceipt = 2,
    rgnExecNeedsInterruption = 3,
    rgnExecCompleted = 4,
    rgnExecInterrupted = 5,
    rgnExecFailed = 6
};
enum {
    rgnAuthorityFree = 0,
    rgnAuthorityOwned = 1,
    rgnAuthorityUnknown = 2
};
enum {
    rgnCommandBegin = 0,
    rgnCommandAdvance = 1,
    rgnCommandInterrupt = 2,
    rgnCommandTransition = 3,
    rgnCommandRetarget = 4
};
enum {
    rgnReceiptApplied = 0,
    rgnReceiptDeclined = 1,
    rgnReceiptUnknown = 2
};
enum {
    rgnIssueNone = 0,
    rgnIssueInvalidSettings = 1,
    rgnIssueInvalidInput = 2,
    rgnIssueStaleObservation = 3,
    rgnIssueDeviation = 4,
    rgnIssueOwnership = 5,
    rgnIssueOutcomeUnknown = 6,
    rgnIssueInvalidReceipt = 7,
    rgnIssueMovementFailure = 8,
    rgnIssueDeclined = 9
};
enum {
    rgnEventNone = 0,
    rgnEventCommandReady = 1,
    rgnEventAwaitingReceipt = 2,
    rgnEventBegan = 3,
    rgnEventAdvanced = 4,
    rgnEventCompleted = 5,
    rgnEventInterruptionRequested = 6,
    rgnEventInterrupted = 7,
    rgnEventDeclined = 8,
    rgnEventFailed = 9,
    rgnEventIgnored = 10
};

typedef struct RgnObservation {
    RgnRevision source, owner;
    RgnState state;
    uint64_t body, version;
    double time;
    uint32_t hasOwner, reserved;
} RgnObservation;
/* A receipt-backed native snapshot, not an execution authority. remaining and
   bounds use times relative to the applied observation, in the model's frame.
   The host keeps external callbacks/program data alive for retained models. */
typedef struct RgnEngagementInfo {
    RgnObservation observation;
    uint64_t receiptSequence;
    double remaining;
    uint64_t retainedBytes;
} RgnEngagementInfo;
typedef struct RgnEngagementBoundsReport {
    RgnBounds bounds;
    uint64_t work, peakBytes;
    uint32_t detail, hasBounds;
} RgnEngagementBoundsReport;
/* ABSENT clears both outputs. maximumBytes covers the fixed owner only,
   excluding allocator metadata and the model's already-shared resources. */
RGN_JAVA_API RgnStatus rgnExecutionEngagementCapture(RgnPlan*,
                                                     uint64_t maximumBytes,
                                                     RgnMovementEngagement**,
                                                     RgnEngagementInfo*);
RGN_JAVA_API RgnStatus rgnEngagementInspect(const RgnMovementEngagement*, RgnEngagementInfo*);
/* ABSENT: native model has no external callbacks. A host model without a loan
   hook returns UNSUPPORTED. READY means the hook ran; no root is stored here. */
RGN_JAVA_API RgnStatus rgnEngagementBorrowCallbacks(const RgnMovementEngagement*);

/* Bounds exist only on READY; work/peak and exact native detail remain on refusal.
   Grants belong to this query and never renew the execution grant. */
RGN_JAVA_API RgnStatus rgnEngagementBounds(RgnMovementEngagement*,
                                           double begin,
                                           double end,
                                           uint64_t work,
                                           uint64_t maximumBytes,
                                           RgnEngagementBoundsReport*);
/* NULL destruction is harmless. Never reuse a non-null pointer after destruction. */
RGN_JAVA_API RgnStatus rgnEngagementDestroy(RgnMovementEngagement*);

typedef uint32_t RgnSteeringSide;
enum {
    rgnSteeringSideLeft = 0,
    rgnSteeringSideRight = 1
};
typedef struct RgnSteeringSideGuide {
    RgnSteeringFrame frame;
    RgnSteeringEpoch expected;
    RgnRevision expectedGuide;
    double minimumOffset, maximumOffset;
    RgnSteeringSide side;
    uint32_t reserved;
} RgnSteeringSideGuide;
typedef struct RgnSteeringPassingInput {
    RgnObservation current, sampled;
    RgnBounds bodyEnvelope, obstacleEnvelope;
    RgnSteeringEpoch epoch;
    double minimumOffset, clearance;
} RgnSteeringPassingInput;
typedef struct RgnSteeringSideReport {
    RgnSteeringPlaneCorrection normal;
    uint64_t work;
    RgnSteeringIssue issue;
    uint32_t hasNormal;
} RgnSteeringSideReport;
// Offsets are in world units along the guide's left axis. Inputs are borrowed
// for the call. On READY the correction key is immutable library storage and
// can be used directly in a composition while the native library is loaded.
RGN_JAVA_API RgnStatus rgnSteeringResolveKeepSide(const RgnSteeringSideGuide* guide,
                                                  double offset,
                                                  uint64_t work,
                                                  RgnSteeringSideReport* output);
RGN_JAVA_API RgnStatus rgnSteeringResolvePassingSide(const RgnSteeringSideGuide* guide,
                                                     const RgnSteeringPassingInput* input,
                                                     uint64_t work,
                                                     RgnSteeringSideReport* output);
typedef struct RgnSessionStoppedDeparture {
    RgnSessionDeparture departure;
    RgnObservation observation;
    uint64_t connector;
    uint32_t hasConnector, reserved;
} RgnSessionStoppedDeparture;
// Confirm a released stop under the current planning and live revision.
// A newer world epoch requires a fresh sample of the exact stopped state and
// an incident action whose connector is validated under that epoch.
RGN_JAVA_API RgnStatus rgnSessionReanchorFromStop(RgnPlan* plan,
                                                  const RgnSessionStoppedDeparture* departure,
                                                  RgnRepairReport* report);
typedef struct RgnExecutionCommand {
    // kind uses the rgnCommand* catalogue above.
    // Retarget's begin is old phase time, end=0 in the new suffix. Hosts that
    // do not implement it must decline before effects, retaining the old motion.
    RgnObservation before;
    RgnPhase phase;
    RgnRevision execution;
    uint64_t sequence;
    double begin, end;
    uint32_t kind, phaseFinal, releasesAtPhaseEnd, reserved;
    RgnRevision regionalRevision;     // {0, 0} for a nonregional command.
    RgnRevision regionalContinuation; // {0, 0} outside a transfer.
} RgnExecutionCommand;
typedef struct RgnExecutionReceipt {
    RgnObservation observation;
    RgnRevision execution;
    uint64_t sequence;
    uint32_t disposition, hasObservation, issue;
    RgnStatus movement;
    RgnRevision regionalRevision;     // Applied effects echo the checked window revision.
    RgnRevision regionalContinuation; // Applied transfers echo the checked permit.
} RgnExecutionReceipt;
/* ABI 6. Continuations describe intent after a proved stop, not a new plan. */
enum {
    rgnRecoveryStop,
    rgnRecoveryReplan,
    rgnRecoveryWaitForObservation
};
enum {
    rgnRecoveryRejoinPath,
    rgnRecoveryActionStop,
    rgnRecoveryStopThenReplan,
    rgnRecoveryActionWaitForObservation
};
typedef struct RgnNavigationRecovery {
    uint32_t hasRejoin, afterDeviation, afterStaleInput, rejoinDuringPhase;
    double maximumPositionError, maximumVelocityError;
} RgnNavigationRecovery;
typedef struct RgnExecutionRecoveryReport {
    uint32_t present, action, stopObserved, reserved;
} RgnExecutionRecoveryReport;
typedef struct RgnExecutionReport {
    RgnObservation arrival;
    uint64_t work, movementIndex, pendingSequence;
    double elapsed, movementElapsed;
    uint32_t event, phase, authority, issue;
    RgnStatus movement;
    uint32_t interruptionRequested, hasArrival, reserved;
    RgnExecutionRecoveryReport recovery;
} RgnExecutionReport;
typedef struct RgnRegionalExecutionFrontier {
    RgnRevision permit;
    uint32_t recoveryNeeded, reserved;
} RgnRegionalExecutionFrontier;
typedef struct RgnRegionalStopped {
    RgnObservation observation;
    uint64_t topologyIdentity, destination;
} RgnRegionalStopped;
typedef struct RgnRegionalStoppedInput {
    const RgnPlan* previous;
    RgnObservation observation;
    const RgnMove* connector;
} RgnRegionalStoppedInput;
typedef struct RgnSessionAdmissionReport {
    RgnExecutionReport execution;
    uint32_t committed, hasExecution;
} RgnSessionAdmissionReport;
typedef struct RgnFollowingGuide {
    RgnRevision revision;
    uint64_t phaseCount, episode;
} RgnFollowingGuide;
typedef struct RgnFollowingAdmissionInput {
    RgnRevision guide, permissions, policy, execution;
    uint64_t episode;
    const uint64_t *modelPhases, *fixedJunctions;
    uint64_t modelCount, junctionCount, maximumPermissionBytes, work;
} RgnFollowingAdmissionInput;
typedef struct RgnFollowingAdmissionReport {
    RgnSessionAdmissionReport admission;
    RgnRevision guide, permissions, policy, configuration;
    uint64_t work, policyWork, residentBytes, peakBytes, quotaControlBytes;
    RgnStatus policyStatus;
    uint32_t hasPolicyReport;
} RgnFollowingAdmissionReport;
// Model phases are zero-based representatives of distinct guide models.
// Fixed junctions are strictly increasing boundary indices in [1, phaseCount).
// Plans report episode 0. Sessions require the exact current search episode.
RGN_JAVA_API RgnStatus rgnFollowingGuide(RgnPlan* plan, RgnFollowingGuide* output);
RGN_JAVA_API RgnStatus rgnFollowingAdmit(RgnPlan* plan,
                                         const RgnFollowingAdmissionInput* input,
                                         RgnFollowingAdmissionReport* output);
typedef struct RgnFollowingProgramQuery {
    RgnObservation observed;
    RgnSteeringEpoch epoch;
    RgnVec3 guidePoint;
    double duration;
    uint64_t phase, branch;
} RgnFollowingProgramQuery;
typedef struct RgnFollowingProgramObservation {
    RgnSteeringExtendedComposition composition;
    RgnRevision source;
    RgnSteeringEpoch epoch;
    uint64_t body, version;
} RgnFollowingProgramObservation;
typedef void (*RgnFollowingProgramFrame)(void* user, RgnRevision* output);
typedef RgnStatus (*RgnAcquireFollowingProgram)(void* user,
                                                const RgnFollowingProgramQuery*,
                                                const RgnSteeringRecipeInfo*,
                                                uint64_t remainingWork,
                                                uint64_t* spent,
                                                RgnSteeringIssue*,
                                                RgnFollowingProgramObservation*);
typedef struct RgnFollowingProgramSource {
    void* user;
    RgnFollowingProgramFrame frame;
    RgnAcquireFollowingProgram acquire;
} RgnFollowingProgramSource;
/* The descriptor is copied. Callback/context survive until replacement is
 * committed or the plan/session is destroyed. Query and recipe are borrowed
 * during acquire. Observation buffers survive the enclosing downcall. */
RGN_JAVA_API RgnStatus rgnFollowingAdmitWithProgramSource(RgnPlan*,
                                                          const RgnFollowingAdmissionInput*,
                                                          const RgnFollowingProgramSource*,
                                                          RgnFollowingAdmissionReport*);
typedef struct RgnReferenceSample {
    RgnVec3 position, velocity, acceleration;
    uint64_t hostState;
} RgnReferenceSample;
typedef struct RgnExecutionSamples {
    RgnReferenceSample begin, end;
    uint64_t work;
} RgnExecutionSamples;

typedef struct RgnSteeringPhaseInput {
    RgnSteeringInput steering;
    RgnRevision world, frame, execution, observedSource, observedOwner;
    RgnVec3 gravity;
    uint64_t body, observedBody, observationVersion;
    double positionError, velocityError, timeError, maximumStep;
    uint64_t checkBytes, samplingBytes;
    const RgnMove* model;
    const double* maximumControlAcceleration;
    const RgnSampledMove* sampledModel;
    const RgnSampledStep* sampledSteps;
    uint64_t sampledStepCount, maximumModelBytes;
} RgnSteeringPhaseInput;
typedef struct RgnSteeringLocomotion {
    RgnObservation observed;
    RgnRevision frame;
    const RgnSteeringFacingObservation* facing;
    const RgnVec3 *velocity, *angularVelocity;
    const double* terminalSpeedLimit;
    double duration, maximumSpeed, maximumAcceleration, maximumAngularSpeed,
        maximumAngularAcceleration;
} RgnSteeringLocomotion;
enum {
    rgnSteeringEndpointsOnly = 0,
    rgnSteeringWholeMovement = 1
};
typedef struct RgnSteeringPhaseProof {
    RgnRevision source;
    uint32_t coverage, reserved;
} RgnSteeringPhaseProof;
typedef RgnStatus (*RgnResolveSteeringPhase)(void* user,
                                             const RgnSteeringLocomotion* input,
                                             RgnState* endpoint,
                                             uint64_t availableWork,
                                             uint64_t* work);
typedef RgnStatus (*RgnValidateSteeringPhase)(void* user,
                                              const RgnSteeringLocomotion* input,
                                              const RgnPhase* phase,
                                              uint64_t trajectory,
                                              RgnSteeringPhaseProof* proof,
                                              uint64_t availableWork,
                                              uint64_t* work);
typedef struct RgnSteeringPhaseHost {
    RgnResolveSteeringPhase resolve;
    RgnValidateSteeringPhase validate;
    void* user;
} RgnSteeringPhaseHost;
// Certify the candidate and a bounded physical fallback at its endpoint.
// The trajectory is borrowed only for this callback, like a phase sweep.
typedef RgnStatus (*RgnValidateSteeringBoundary)(void* user,
                                                 const RgnSteeringLocomotion* input,
                                                 const RgnPhase* phase,
                                                 uint64_t trajectory,
                                                 const RgnRevision* permit,
                                                 uint64_t availableWork,
                                                 uint64_t* work);
typedef struct RgnSteeringBoundary {
    RgnRevision permit;
    RgnValidateSteeringBoundary validate;
} RgnSteeringBoundary;
typedef struct RgnFollowingObservation {
    uint64_t body, version;
    RgnRevision source;
    RgnVec3 forward, angularVelocity, upHint;
    RgnSteeringEpoch epoch;
    RgnSteeringOwnedTarget target, facingTarget;
    RgnSteeringDisplacement prediction;
    uint32_t hasUpHint, hasFacingTarget, hasPrediction, reserved;
} RgnFollowingObservation;
typedef struct RgnFollowingPoseRequest {
    RgnRevision model;
    RgnState initial, terminal;
    uint64_t body;
    double duration;
} RgnFollowingPoseRequest;
typedef RgnStatus (*RgnObserveFollowing)(void* user,
                                         const RgnObservation* body,
                                         RgnFollowingObservation* output,
                                         uint64_t availableWork,
                                         uint64_t* work);
typedef RgnStatus (*RgnResolveFollowingPhase)(void* user,
                                              const RgnSteeringLocomotion* input,
                                              const RgnState* guideEndpoint,
                                              RgnState* endpoint,
                                              uint64_t availableWork,
                                              uint64_t* work);
typedef RgnStatus (*RgnSampleFollowingPose)(void* user,
                                            const RgnFollowingPoseRequest* request,
                                            double time,
                                            uint64_t* hostState,
                                            uint64_t availableWork,
                                            uint64_t* work);
typedef struct RgnOrientedFollowingHost {
    RgnRevision frame;
    RgnObserveFollowing observe;
    RgnResolveFollowingPhase resolve;
    RgnValidateSteeringPhase validate;
    RgnSampleFollowingPose samplePose;
    void *user, *poseUser;
} RgnOrientedFollowingHost;
typedef struct RgnSnapshotPoseHost {
    RgnSampleFollowingPose sample;
    void* user;
} RgnSnapshotPoseHost;
typedef struct RgnProfileSessionOrientation {
    RgnOrientedFollowingHost live;
    RgnSnapshotPoseHost snapshot;
} RgnProfileSessionOrientation;
enum {
    rgnFollowingFaceTranslation = 0,
    rgnFollowingFaceIndependent = 1
};
typedef struct RgnOrientedFollowingAxes {
    RgnSteeringKey radial, tangential, facing;
    const RgnVec3 *tangentNormal, *facingNormal, *reversalAxis;
    const RgnSteeringPredictionSettings* prediction;
    const RgnSteeringRangeSettings* range;
    const double* tangentialSpeed;
    RgnSteeringFacingSettings angular;
    uint32_t facingTarget, reserved;
} RgnOrientedFollowingAxes;
// Borrowed during opening. The callbacks and user pointers are copied and
// remain callable until plan/session destruction. samplePose is a pure
// model query and may run while either planning or executing the same model.
struct RgnOrientedFollowingOptions {
    RgnNavigationOptions common;
    RgnOrientedFollowingAxes axes;
    RgnOrientedFollowingHost live;
};
typedef struct RgnFollowingAvoidanceSettings {
    double trackingError;
    uint64_t maximumNeighbors;
    uint32_t maximumSubdivision, reserved;
} RgnFollowingAvoidanceSettings;
struct RgnAvoidingFollowingOptions {
    RgnOrientedFollowingOptions oriented;
    RgnFollowingAvoidanceSettings avoidance;
};
/* Profile data is borrowed through resolution. The frame binds the axes and
   avoidance policy to an explicit host coordinate system. */
typedef struct RgnProfileOrientation {
    RgnRevision frame;
    RgnOrientedFollowingAxes axes;
    const RgnFollowingAvoidanceSettings* avoidance;
} RgnProfileOrientation;
/* Additive profile configuration API. Existing creation functions deny external
   request overrides. Unknown section bits are invalid; absence inherits and an
   explicit zero keeps its resource semantics. The legacy request below exposes
   search/path only; the other bits require ResolveSections. These grants do
   not authorize a physical model definition replacement. */
enum {
    rgnProfileRequestSearch = 1,
    rgnProfileRequestPath = 2,
    rgnProfileRequestStrategy = 4,
    rgnProfileRequestChecks = 8,
    rgnProfileRequestSequence = 16,
    rgnProfileRequestExecution = 32,
    rgnProfileRequestIncremental = 64,
    rgnProfileRequestSteering = 128,
    rgnProfileRequestSmoothing = 256,
    rgnProfileRequestFollowing = 512,
    rgnProfileRequestSteeringAvoidance = 1024,
    rgnProfileRequestSteeringRecipe = 2048,
    rgnProfileRequestAll = 4095
};
typedef struct RgnNavigationProfileOptions {
    const RgnNavigationOptions* navigation;
    const RgnNavigationRepairSettings* repair;
    const RgnProfileOrientation* orientation;
    uint32_t allowedRequestSections, reserved;
    const struct RgnNavigationProfileSections* configuration;
} RgnNavigationProfileOptions;

/* Native profile subchains. All pointers are borrowed only during Compose.
   Keys are extensible byte strings, not the closed legacy strategy IDs. */
typedef struct RgnNavigationCaptureLimits {
    uint64_t maximumKeyBytes, maximumPasses, maximumWeights, maximumMovementItems;
    uint64_t maximumDurations, maximumBytes;
} RgnNavigationCaptureLimits;
typedef struct RgnNavigationCompositionLimits {
    uint64_t maximumKeyBytes, maximumPasses, maximumBytes;
    uint64_t maximumFollowingWeights;
} RgnNavigationCompositionLimits;
typedef struct RgnNavigationSearchSelection {
    RgnSteeringKey strategy;
    uint64_t maximumStates, maximumQueueEntries, maximumBytes;
} RgnNavigationSearchSelection;
typedef struct RgnNavigationRepairSelection {
    RgnSteeringKey strategy;
    RgnRevision revision;
    uint64_t maximumScratchBytes, maximumChangedStates;
} RgnNavigationRepairSelection;
typedef struct RgnNavigationSmoothingSelection {
    /* No strategies/strategyCount here. maximumConfigurationBytes bounds
       the pass key descriptors and characters, independently from setup PMR. */
    const RgnSmoothingSettings* parameters;
    const RgnSteeringKey* passes;
    uint64_t passCount;
} RgnNavigationSmoothingSelection;
typedef struct RgnNavigationProfileComposition {
    /* No fallback to input.profile. Common provenance may be zero, as in C++;
       effective is a valid publication revision. */
    RgnRevision common, effective;
    RgnNavigationCaptureLimits capture;
    RgnNavigationCompositionLimits setup;
    uint64_t maximumStrategyKeyBytes;
    const RgnNavigationSearchSelection* search;
    const RgnNavigationRepairSelection* repair;
    const RgnNavigationSmoothingSelection* smoothing;
} RgnNavigationProfileComposition;
typedef struct RgnNavigationCompositionReport {
    uint64_t work, conversionPeakBytes;
    uint64_t captureWork, captureKeyBytes, capturePasses, captureWeights, captureMovementItems;
    uint64_t captureDurations, captureResidentBytes, capturePeakBytes, captureQuotaControlBytes;
    uint64_t compositionWork, keyBytes, passes, compositionResidentBytes, compositionPeakBytes;
    uint64_t compositionQuotaControlBytes, followingWeights;
    uint64_t movementResidentBytes, movementPeakBytes, followingResidentBytes, followingPeakBytes;
    RgnStatus status;
    uint32_t movementIssue; /* rgnMovementIssue*, no implicit conversion to status. */
} RgnNavigationCompositionReport;

enum {
    rgnAlgorithmSearch,
    rgnAlgorithmIncremental,
    rgnAlgorithmSmoothing
};
/* Read a built-in C++ catalogue key. The returned bytes have static lifetime;
   an unknown family/ID is unsupported, with a cleared output. No allocation. */
RGN_JAVA_API RgnStatus rgnNavigationBuiltinKey(uint32_t family, uint32_t id, RgnSteeringKey*);
typedef struct RgnNavigationRequest {
    RgnRevision revision, repairRevision;
    uint32_t sections, reserved;
    uint64_t searchStates, queueEntries, searchBytes, pathBytes;
} RgnNavigationRequest;
/* Legacy ResolveRequest inherits table payloads. This record has no new-table
   byte caps; the movement/section limit DTOs provide those separately.
   Navigation key/value/control allocations remain separate from table bytes. */
typedef struct RgnNavigationResolutionLimits {
    uint64_t work, maximumStrategyKeyBytes, movementEntries, movementKeyBytes;
    uint64_t movementDurations, followingCandidates;
} RgnNavigationResolutionLimits;
enum {
    rgnOriginCommon = 0,
    rgnOriginProfile = 1,
    rgnOriginRequest = 2
};
typedef struct RgnNavigationConfigurationInfo {
    RgnRevision effective, common, profile, request;
    uint32_t hasProfile, hasRequest, searchOrigin, pathOrigin;
    uint64_t searchStates, queueEntries, searchBytes, pathBytes, sharedEntries;
    uint32_t sharedMovementTable, sharedFollowingTable;
} RgnNavigationConfigurationInfo;
typedef struct RgnNavigationRequestReport {
    RgnStatus status;
    uint32_t hasRepair;
    uint64_t work;
    RgnNavigationConfigurationInfo configuration, repair;
} RgnNavigationRequestReport;
RGN_JAVA_API RgnStatus
rgnNavigationProfileCreateConfigured(const RgnNavigationProfileInput* input,
                                     const RgnNamedProfileMove* catalogue,
                                     uint64_t catalogueCount,
                                     const RgnSteeringKey* selection,
                                     uint64_t selectionCount,
                                     const RgnNavigationProfileOptions* options,
                                     RgnNavigationProfile** profile,
                                     uint64_t* workUsed);
/* Borrow parent through resolution only. Owner-thread confined; parent and child
   close independently. A request-derived child cannot be another request's base.
   With repair enabled, supply TWO fresh distinct revisions; without it, use a
   zero repairRevision. One work budget covers both native resolutions. On failure
   no new handle escapes. With valid output pointers, non-reentrant failures clear
   report fields other than status/work. Reentrant calls leave outputs untouched. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileResolveRequest(const RgnNavigationProfile* parent,
                                   const RgnNavigationRequest* request,
                                   const RgnNavigationResolutionLimits* limits,
                                   RgnNavigationProfile** profile,
                                   RgnNavigationRequestReport* report);
RGN_JAVA_API RgnStatus
rgnNavigationProfileCreateWithOrientation(const RgnNavigationProfileInput* input,
                                          const RgnNamedProfileMove* catalogue,
                                          uint64_t catalogueCount,
                                          const RgnSteeringKey* selection,
                                          uint64_t selectionCount,
                                          const RgnNavigationOptions* options,
                                          const RgnNavigationRepairSettings* repair,
                                          const RgnProfileOrientation* orientation,
                                          RgnNavigationProfile** profile,
                                          uint64_t* workUsed);
/* Movement overrides are borrowed through resolution. Null selection means
   inherit ONLY when hasSelection is zero; an explicitly empty selection removes
   all movements. No physical definition replacement is part of this contract. */
typedef struct RgnMovementRequestPolicy {
    uint32_t selection, objective, generation, reserved;
} RgnMovementRequestPolicy;
typedef struct RgnMovementObjective {
    RgnRevision model;
    double costPerSecond, fixedCost;
    int32_t priority;
    uint32_t reserved;
} RgnMovementObjective;
typedef struct RgnMovementGeneration {
    double maximumDistance;
    const double* durations;
    uint64_t durationCount;
} RgnMovementGeneration;
typedef struct RgnMovementOverride {
    RgnSteeringKey key;
    const RgnMovementObjective* objective;
    const RgnMovementGeneration* generation;
} RgnMovementOverride;
typedef struct RgnMovementRequest {
    uint32_t hasSelection, reserved;
    const RgnSteeringKey* selection;
    uint64_t selectionCount;
    const RgnMovementOverride* overrides;
    uint64_t overrideCount;
} RgnMovementRequest;
typedef struct RgnMovementResolutionLimits {
    RgnNavigationResolutionLimits navigation;
    uint64_t inputBytes, movementBytes;
} RgnMovementResolutionLimits;
enum {
    rgnMovementIssueNone,
    rgnMovementIssueInvalid,
    rgnMovementIssueDuplicateKey,
    rgnMovementIssueUnknownKey,
    rgnMovementIssueRevisionConflict,
    rgnMovementIssueStale,
    rgnMovementIssueUnsupported,
    rgnMovementIssueEntryLimit,
    rgnMovementIssueKeyLimit,
    rgnMovementIssueDurationLimit,
    rgnMovementIssueWorkLimit,
    rgnMovementIssueMemoryLimit,
    rgnMovementIssueAllocationFailure
};
typedef struct RgnMovementConfigurationReport {
    RgnRevision effective, catalogue, profile, request;
    uint32_t hasRequest, selectionOrigin, sharedTable, reserved;
    uint64_t selected, sharedEntries, changedEntries, residentBytes, peakBytes, quotaControlBytes;
} RgnMovementConfigurationReport;
typedef struct RgnMovementRequestReport {
    RgnNavigationRequestReport navigation;
    RgnMovementConfigurationReport configuration, repair;
    uint32_t movementIssue, reserved;
    uint64_t inputPeakBytes, tablesResidentBytes, tablesPeakBytes;
} RgnMovementRequestReport;
/* Null policy denies movement overrides. Existing navigation permissions and
   repair/orientation options use their unchanged DTO. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileCreateWithMovementPolicy(const RgnNavigationProfileInput* input,
                                             const RgnNamedProfileMove* catalogue,
                                             uint64_t catalogueCount,
                                             const RgnSteeringKey* selection,
                                             uint64_t selectionCount,
                                             const RgnNavigationProfileOptions* options,
                                             const RgnMovementRequestPolicy* policy,
                                             RgnNavigationProfile** profile,
                                             uint64_t* workUsed);
/* One work budget covers conversion and both snapshots. movementBytes bounds
   the combined NEW movement-table payload peak (including native scratch).
   Controls, navigation values/keys, inherited payloads, allocators and host
   storage are separate. No builder-local resource backs retained allocations.
   A failure publishes no child; counters on failure describe work/conversion
   only, and movementIssue is set when the native resolver reports one.
   Thread/lifetime/base restrictions are the same as ResolveRequest. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileResolveMovementRequest(const RgnNavigationProfile* parent,
                                           const RgnNavigationRequest* navigation,
                                           const RgnMovementRequest* movements,
                                           const RgnMovementResolutionLimits* limits,
                                           RgnNavigationProfile** profile,
                                           RgnMovementRequestReport* report);
/* Whole typed sections: null inherits, zero is literal. Inputs are borrowed
   through resolve only. These DTOs contain no observations or callbacks. */
typedef struct RgnNavigationChecks {
    uint64_t bytes;
    double positionError, velocityError;
} RgnNavigationChecks;
typedef struct RgnNavigationSequence {
    uint64_t phases, scratchBytes, bytes;
} RgnNavigationSequence;
typedef struct RgnNavigationExecution {
    double positionError, velocityError, timeError, maximumStep;
    uint64_t samplingBytes;
    uint32_t hasRecovery, reserved;
    RgnNavigationRecovery recovery;
} RgnNavigationExecution;
/* Replaces the existing repair choice and resources; never creates a repair
   mode on a static root. strategy uses rgnLpaStar/rgnDStarLite/rgnDStar. */
typedef struct RgnNavigationIncremental {
    uint32_t strategy, reserved;
    uint64_t scratchBytes, changedStates;
} RgnNavigationIncremental;
typedef struct RgnNavigationSteering {
    double maximumSpeed, maximumAcceleration, arrivalRadius, slowingRadius;
    uint64_t maximumTerms, scratchBytes;
    const double* fleeDistance;
    const RgnSteeringPredictionSettings* prediction;
    const RgnSteeringRangeSettings* range;
    const double* tangentialSpeed;
    const RgnSteeringFacingSettings* facing;
    const double *planeResponseTime, *rendezvousResponseTime;
    const RgnSteeringSpringSettings* spring;
} RgnNavigationSteering;
typedef struct RgnNavigationAvoidance {
    RgnRevision frame;
    RgnFollowingAvoidanceSettings settings;
} RgnNavigationAvoidance;
/* Only axis selection; steering parameters belong to their own section. */
typedef struct RgnNavigationFollowingAxes {
    RgnSteeringKey radial, tangential, facing;
    const RgnVec3 *tangentNormal, *facingNormal, *reversalAxis;
    uint32_t facingTarget, reserved;
} RgnNavigationFollowingAxes;
typedef struct RgnNavigationFollowing {
    RgnSteeringKey strategy;
    const double* weights;
    uint64_t weightCount;
    double lookAheadDistance, maximumPhaseCost;
    uint64_t maximumLookAheadPhases, maximumModels, maximumFixedJunctions;
    uint64_t maximumCandidates, maximumKeyBytes, scratchBytes, policyBytes, maximumRecoveryPhases;
    const RgnNavigationFollowingAxes* axes;
    const RgnNavigationAvoidance* avoidance;
} RgnNavigationFollowing;
typedef struct RgnNavigationSections {
    const uint32_t* strategy; /* Static family: rgnAStar/rgnDijkstra. */
    const RgnNavigationChecks* checks;
    const RgnNavigationSequence* sequence;
    const RgnNavigationExecution* execution;
    const RgnNavigationIncremental* incremental;
    const RgnNavigationSteering* steering;
    const RgnSmoothingSettings* smoothing;
    const RgnNavigationFollowing* following;
    const RgnNavigationAvoidance* steeringAvoidance;
    const RgnSteeringRecipe* steeringRecipe; /* Borrowed until resolution; absence inherits. */
} RgnNavigationSections;
/* Typed values for a common or profile role in the same atomic assembly.
   Uses input.work/inputBytes. These caps bound this role's conversion and its
   selected following publication; assembly resolution caps remain independent.
   Incremental repair and oriented frame context are supplied explicitly. */
typedef struct RgnNavigationProfileSections {
    const RgnNavigationSections* values;
    uint64_t maximumKeyBytes, maximumFollowingCandidates, maximumFollowingBytes;
} RgnNavigationProfileSections;
/* ABI 7: one owned native assembly path. Inputs are borrowed synchronously;
 * published profiles own their data. Common blocks replace the corresponding
 * legacy input block before native common capture; profile/request priorities
 * and permissions are still resolved only by the kernel. Incremental and static
 * common strategies are exclusive; neither creates a missing algorithm.
 * Explicit resolution caps apply to every supplied layer; publication also
 * respects the selected block's following byte cap. Zero never grows a grant. */
typedef struct RgnNavigationProfileAssembly {
    const RgnNavigationProfileInput* input;
    const RgnNamedProfileMove* catalogue;
    uint64_t catalogueCount;
    const RgnSteeringKey* selection;
    uint64_t selectionCount;
    const RgnNavigationProfileOptions* options;
    const RgnMovementRequestPolicy* policy;
    const RgnNavigationProfileComposition* composition;
    const RgnNavigationProfileSections* common;
    const RgnNavigationSections* additions;
    const RgnSteeringChoice *commonChoice, *profileChoice, *compositionChoice;
    uint64_t maximumFollowingCandidates, maximumFollowingBytes;
} RgnNavigationProfileAssembly;
RGN_JAVA_API RgnStatus rgnNavigationProfileAssemble(const RgnNavigationProfileAssembly*,
                                                    RgnNavigationProfile**,
                                                    RgnNavigationCompositionReport*);

typedef struct RgnVelocityInterval {
    double minimum, maximum;
} RgnVelocityInterval;
typedef struct RgnProfileGravityTransfer {
    uint64_t catalogueIndex;
    RgnVelocityInterval departureVelocity, arrivalVelocity, initialChange, terminalChange;
} RgnProfileGravityTransfer;
/* Borrowed for this call. Entries are strictly ordered by catalogueIndex.
 * Velocities and their changes are signed along the axis opposite gravity.
 * The table consumes inputBytes and one setup credit per entry. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileAssembleWithGravityTransfers(const RgnNavigationProfileAssembly*,
                                                 const RgnProfileGravityTransfer*,
                                                 uint64_t transferCount,
                                                 RgnNavigationProfile**,
                                                 RgnNavigationCompositionReport*);

/* Ordered by catalogueIndex. A hosted row of the base catalogue supplies its key.
   Its revision and generation come from the handle and this record. A hosted row
   cannot also carry a gravity transfer. Both tables are borrowed for assembly. */
typedef struct RgnProfileHostMovement {
    uint64_t catalogueIndex;
    const RgnMovementModel* model;
    double generationDistance, duration;
} RgnProfileHostMovement;
typedef struct RgnProfileMovementExtensions {
    const RgnProfileGravityTransfer* transfers;
    const RgnProfileHostMovement* models;
    uint64_t transferCount, modelCount;
} RgnProfileMovementExtensions;
RGN_JAVA_API RgnStatus
rgnNavigationProfileAssembleWithMovementModels(const RgnNavigationProfileAssembly*,
                                               const RgnProfileMovementExtensions*,
                                               RgnNavigationProfile**,
                                               RgnNavigationCompositionReport*);
enum {
    rgnRoutingGround = 1,
    rgnRoutingVolume = 2,
    rgnRoutingBoth = 3
};
/* Zero leaves the corresponding layer unspecified. Other values are one of
   the three declared nonempty provider sets. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileAssembleWithRoutingDomains(const RgnNavigationProfileAssembly*,
                                               const RgnProfileMovementExtensions*,
                                               uint32_t commonDomains,
                                               uint32_t profileDomains,
                                               RgnNavigationProfile**,
                                               RgnNavigationCompositionReport*);
RGN_JAVA_API RgnStatus rgnNavigationProfileRoutingDomains(const RgnNavigationProfile*,
                                                          uint32_t* domains);
enum {
    rgnFollowingProgramCommon = 1,
    rgnFollowingProgramProfile = 2,
    rgnFollowingProgramComposition = 4
};
/* The flag for each layer requires a following section at that layer.
   It selects the effective native steering program instead of a fixed key. */
typedef struct RgnNavigationProfilePolicies {
    uint32_t commonDomains, profileDomains, followingProgramLayers, reserved;
} RgnNavigationProfilePolicies;
RGN_JAVA_API RgnStatus rgnNavigationProfileAssembleWithPolicies(const RgnNavigationProfileAssembly*,
                                                                const RgnProfileMovementExtensions*,
                                                                const RgnNavigationProfilePolicies*,
                                                                RgnNavigationProfile**,
                                                                RgnNavigationCompositionReport*);

typedef struct RgnNavigationSectionLimits {
    RgnMovementResolutionLimits movement;
    uint64_t followingBytes; /* Combined new following-table payload peak. */
} RgnNavigationSectionLimits;
typedef struct RgnFollowingConfigurationReport {
    uint64_t candidates, residentBytes, peakBytes, quotaControlBytes;
    uint32_t sharedTable, reserved;
} RgnFollowingConfigurationReport;
typedef struct RgnNavigationSectionOrigins {
    uint32_t present, request, profile, reserved;
} RgnNavigationSectionOrigins;
typedef struct RgnNavigationSectionReport {
    RgnMovementRequestReport movement;
    RgnNavigationSectionOrigins configuration, repair;
    RgnFollowingConfigurationReport following, repairFollowing;
    uint64_t followingResidentBytes, followingPeakBytes;
} RgnNavigationSectionReport;
/* Navigation revisions/search/path use the unchanged request. Other sections
   use explicit root permissions, including static vs repair family separation.
   movements may be null (inherit). One work budget covers all conversion and
   both snapshots. Unchanged tables share, changed following/movement tables
   use separate combined peak quotas. Navigation values/keys, fixed controls,
   allocator/VM/host storage and smoothing conversion are separate costs.
   Failure publishes no handle; reentrant calls leave all outputs untouched. */
RGN_JAVA_API RgnStatus rgnNavigationProfileResolveSections(const RgnNavigationProfile* parent,
                                                           const RgnNavigationRequest* navigation,
                                                           const RgnNavigationSections* sections,
                                                           const RgnMovementRequest* movements,
                                                           const RgnNavigationSectionLimits* limits,
                                                           RgnNavigationProfile** profile,
                                                           RgnNavigationSectionReport* report);
/* Same resolver, atomic replacement of the whole choice under the existing
 * steeringRecipe permission bit. Null choice inherits; sections is required. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileResolveSectionsWithChoice(const RgnNavigationProfile*,
                                              const RgnNavigationRequest*,
                                              const RgnNavigationSections*,
                                              const RgnMovementRequest*,
                                              const RgnNavigationSectionLimits*,
                                              const RgnSteeringChoice*,
                                              RgnNavigationProfile**,
                                              RgnNavigationSectionReport*);
/* useFollowingProgram is 0 or 1 for this request's following section.
   An absent following section inherits its existing selection. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileResolveSectionsWithPolicies(const RgnNavigationProfile*,
                                                const RgnNavigationRequest*,
                                                const RgnNavigationSections*,
                                                const RgnMovementRequest*,
                                                const RgnNavigationSectionLimits*,
                                                const RgnSteeringChoice*,
                                                uint32_t useFollowingProgram,
                                                RgnNavigationProfile**,
                                                RgnNavigationSectionReport*);
RGN_JAVA_API RgnStatus rgnNavigationProfileFollowingProgram(const RgnNavigationProfile*,
                                                            uint32_t repair,
                                                            uint32_t* enabled);
/* Inspection values are not inputs. Scalar fields are copied. Keys/weights
   borrow the immutable profile until its destruction on the owner thread.
   Java must copy those views before releasing the profile. No self-referential
   output pointers and no report arena is retained by the profile. */
enum {
    rgnNavigationSteeringFlee = 1,
    rgnNavigationSteeringPrediction = 2,
    rgnNavigationSteeringTargetAcceleration = 4,
    rgnNavigationSteeringRange = 8,
    rgnNavigationSteeringTangential = 16,
    rgnNavigationSteeringFacing = 32,
    rgnNavigationSteeringPlane = 64,
    rgnNavigationSteeringRendezvous = 128,
    rgnNavigationSteeringSpring = 256,
    rgnNavigationSteeringSpringDistance = 512,
    rgnNavigationFollowingAxes = 1,
    rgnNavigationFollowingTangentNormal = 2,
    rgnNavigationFollowingFacingNormal = 4,
    rgnNavigationFollowingReversalAxis = 8
};
typedef struct RgnNavigationSteeringInfo {
    uint32_t present, reserved;
    double maximumSpeed, maximumAcceleration, arrivalRadius, slowingRadius;
    uint64_t maximumTerms, scratchBytes;
    double fleeDistance, maximumPredictionTime, maximumTargetAcceleration;
    RgnSteeringRangeSettings range;
    double tangentialSpeed;
    RgnSteeringFacingSettings facing;
    double planeResponseTime, rendezvousResponseTime;
    double springStiffness, springDamping, springMaximumInterval, springPreferredDistance;
} RgnNavigationSteeringInfo;
typedef struct RgnNavigationSmoothingInfo {
    uint64_t strategyCount, maximumPasses, maximumAttempts, maximumSpan;
    uint64_t maximumModels, maximumFixedJunctions, scratchBytes, outputBytes;
    uint64_t maximumGradientIterations;
    double gradientFidelity, gradientStep, maximumDisplacement, convergenceDistance;
    uint32_t hasGradient, reserved;
    double naturalMaximumDisplacement, maximumAccelerationError;
    uint32_t hasNatural, naturalReserved;
} RgnNavigationSmoothingInfo;
/* Immutable callback-local settings. Indexed keys borrow the active pass;
 * no allocation or implicit grant. Each successful access consumes one credit.
 * Conversion-only maximumConfigurationBytes has no native value here. */
RGN_JAVA_API RgnStatus rgnSmoothingPassSettings(uint64_t token, RgnNavigationSmoothingInfo*);
RGN_JAVA_API RgnStatus rgnSmoothingPassKey(uint64_t token, uint64_t index, RgnSteeringKey*);

typedef struct RgnNavigationFollowingInfo {
    RgnSteeringKey strategy;
    const double* weights;
    uint64_t weightCount;
    double lookAheadDistance, maximumPhaseCost;
    uint64_t maximumLookAheadPhases, maximumModels, maximumFixedJunctions;
    uint64_t maximumCandidates, maximumKeyBytes, scratchBytes, policyBytes, maximumRecoveryPhases;
    uint32_t axesPresent, facingTarget, hasAvoidance, reserved;
    RgnSteeringKey radial, tangential, facing;
    RgnVec3 tangentNormal, facingNormal, reversalAxis;
    RgnNavigationAvoidance avoidance;
} RgnNavigationFollowingInfo;
typedef struct RgnNavigationSectionInfo {
    RgnNavigationSectionOrigins origins;
    RgnSteeringKey strategy; /* Actual family's immutable key. */
    RgnNavigationChecks checks;
    RgnNavigationSequence sequence;
    RgnNavigationExecution execution;
    uint64_t incrementalScratchBytes, incrementalChangedStates;
    RgnNavigationSteeringInfo steering;
    RgnNavigationSmoothingInfo smoothing;
    RgnNavigationFollowingInfo following;
    RgnNavigationAvoidance steeringAvoidance;
    RgnSteeringRecipeInfo steeringRecipe;
} RgnNavigationSectionInfo;
/* O(1) borrowed view, no allocation/callback. Optional fields use origins.present.
   On non-reentrant failure output is cleared. repair is 0 or 1; absent repair
   returns rgnAbsent. A separate indexed view avoids allocating a key array. */
RGN_JAVA_API RgnStatus rgnNavigationProfileInspectSections(const RgnNavigationProfile* profile,
                                                           uint32_t repair,
                                                           RgnNavigationSectionInfo* output);
/* Scalars/views have InspectSections' lifetime. A present choice additionally
 * returns exactly one OWNED handle, independent of the profile; use its existing
 * Destroy/Share. A single fixed handle allocation is outside payload quotas.
 * Failure clears all outputs except reentrant refusal, which touches none.
 * Legacy InspectSections refuses programs with a fully cleared output. */
RGN_JAVA_API RgnStatus rgnNavigationProfileInspectSectionsWithChoice(const RgnNavigationProfile*,
                                                                     uint32_t repair,
                                                                     RgnNavigationSectionInfo*,
                                                                     RgnSteeringRecipe**,
                                                                     RgnSteeringProgram**);
RGN_JAVA_API RgnStatus rgnNavigationProfileSmoothingKey(const RgnNavigationProfile* profile,
                                                        uint32_t repair,
                                                        uint64_t index,
                                                        RgnSteeringKey* output);
/* Each static plan borrows a separate callback context until destruction. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileOpenGroundWithOrientation(const RgnNavigationProfile* profile,
                                              const RgnGroundProfileSource* source,
                                              const RgnGroundProfileRequest* input,
                                              const RgnTriangle* triangles,
                                              uint64_t triangleCount,
                                              const RgnGroundHost* host,
                                              RgnValidateGroundAnchor anchor,
                                              const RgnOrientedFollowingHost* following,
                                              RgnPlan** plan,
                                              RgnPlanReport* report);
RGN_JAVA_API RgnStatus
rgnNavigationProfileOpenVolumeWithOrientation(const RgnNavigationProfile* profile,
                                              const RgnVolumeProfileRequest* input,
                                              const RgnVolumeVariant* variants,
                                              uint64_t variantCount,
                                              const RgnVolumeHost* host,
                                              const RgnOrientedFollowingHost* following,
                                              RgnPlan** plan,
                                              RgnPlanReport* report);
/* The classifier uses Volume-local bounds. Following and pose callbacks use
   the joined plan's world coordinates, including during Volume phases. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileOpenMixedWithOrientation(const RgnNavigationProfile* profile,
                                             const RgnMixedProfileRequest* input,
                                             const RgnPlacementRotation* frame,
                                             const RgnTriangle* triangles,
                                             uint64_t triangleCount,
                                             const RgnVolumeVariant* variants,
                                             uint64_t variantCount,
                                             const RgnMixedHost* host,
                                             const RgnOrientedFollowingHost* following,
                                             RgnPlan** plan,
                                             RgnPlanReport* report);
typedef struct RgnMixedSessionPorts {
    RgnRevision source;
    uint64_t departureFrom, departureTarget, arrivalFrom, arrivalTarget;
} RgnMixedSessionPorts;
/* Geometry callbacks are borrowed during opening. The snapshot validator
   and pose are retained until replacement. Live callbacks last until close.
   The returned IDs are qualified by source and keep directed order. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileOpenMixedSession(const RgnNavigationProfile* profile,
                                     const RgnMixedProfileRequest* input,
                                     const RgnSessionRevisions* revisions,
                                     const RgnPlacementRotation* frame,
                                     const RgnTriangle* triangles,
                                     uint64_t triangleCount,
                                     const RgnVolumeVariant* variants,
                                     uint64_t variantCount,
                                     const RgnMixedHost* snapshot,
                                     RgnValidatePhase live,
                                     void* liveUser,
                                     const RgnProfileSessionOrientation* following,
                                     RgnPlan** plan,
                                     RgnSessionReport* report,
                                     RgnMixedSessionPorts* ports);
/* Snapshot pose and validation belong to request.world. Live callbacks remain
   callable until destruction and must track the published world revision. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileOpenGroundSessionWithOrientation(const RgnNavigationProfile* profile,
                                                     const RgnGroundProfileRequest* request,
                                                     const RgnGroundProfileSource* source,
                                                     const RgnSessionRevisions* revisions,
                                                     const RgnTriangle* triangles,
                                                     uint64_t triangleCount,
                                                     const RgnGroundHost* snapshot,
                                                     const RgnGroundHost* live,
                                                     const RgnProfileSessionOrientation* following,
                                                     RgnPlan** plan,
                                                     RgnSessionReport* report);
RGN_JAVA_API RgnStatus
rgnNavigationProfileOpenVolumeSessionWithOrientation(const RgnNavigationProfile* profile,
                                                     const RgnVolumeProfileRequest* request,
                                                     const RgnSessionRevisions* revisions,
                                                     const RgnVolumeVariant* variants,
                                                     uint64_t variantCount,
                                                     const RgnVolumeHost* snapshot,
                                                     RgnValidatePhase live,
                                                     void* liveUser,
                                                     const RgnProfileSessionOrientation* following,
                                                     RgnPlan** plan,
                                                     RgnSessionReport* report);
/* Optional initial is a canonical ID. Only a committed repair retains the new
   snapshot's validator and pose callback, both scoped to change.world. */
RGN_JAVA_API RgnStatus rgnSessionRepairWithPose(RgnPlan* plan,
                                                const RgnSessionChange* change,
                                                const uint64_t* initial,
                                                const uint64_t* changed,
                                                uint64_t changedCount,
                                                RgnValidatePhase validate,
                                                void* user,
                                                const RgnSnapshotPoseHost* pose,
                                                RgnRepairReport* report);
typedef struct RgnSteeringPhaseReport {
    RgnSteeringExtendedReport preference;
    RgnExecutionReport execution;
    uint64_t work, preparationWork, preparationPeakBytes;
    RgnStatus preferenceStatus;
    uint32_t hasExecution;
} RgnSteeringPhaseReport;
typedef struct RgnSteeringSelectedPhaseReport {
    RgnSteeringPhaseReport phase;
    uint64_t branch;
    uint32_t hasBranch;
} RgnSteeringSelectedPhaseReport;
typedef struct RgnSteeringFrontier {
    RgnObservation observed;
    RgnRevision frame;
    uint64_t remainingWork;
} RgnSteeringFrontier;
typedef struct RgnSteeringNextPhase {
    RgnRevision frame, execution;
    uint64_t observationVersion;
    double duration;
    const RgnMove* model;
    const double* maximumControlAcceleration;
    const RgnSampledMove* sampledModel;
    const RgnSampledStep* sampledSteps;
    uint64_t sampledStepCount;
} RgnSteeringNextPhase;
// The epoch in steering supplies observed time/frame. The interval supplies
// phase duration. {0,0} is the free observed owner. Callbacks are borrowed
// through preparation only. Use the returned plan with the execution API.
RGN_JAVA_API RgnStatus rgnSteeringPreparePhase(const RgnSteeringPhaseInput* input,
                                               const RgnSteeringExtendedComposition* composition,
                                               const RgnSteeringPhaseHost* host,
                                               RgnPlan** plan,
                                               RgnSteeringPhaseReport* output);
RGN_JAVA_API RgnStatus rgnSteeringPrepareSelectedPhase(const RgnSteeringPhaseInput* input,
                                                       const RgnSteeringSelection* selection,
                                                       const RgnSteeringPhaseHost* host,
                                                       RgnPlan** plan,
                                                       RgnSteeringSelectedPhaseReport* output);
// Supply exactly one composition or selection, with a host-certified boundary.
RGN_JAVA_API RgnStatus
rgnSteeringPrepareRetainedPhase(const RgnSteeringPhaseInput* input,
                                const RgnSteeringExtendedComposition* composition,
                                const RgnSteeringSelection* selection,
                                const RgnSteeringPhaseHost* host,
                                const RgnSteeringBoundary* boundary,
                                RgnPlan** plan,
                                RgnSteeringSelectedPhaseReport* output);
/* A null boundary releases at the end of the selected phase. */
RGN_JAVA_API RgnStatus rgnSteeringPrepareGuardPhase(const RgnSteeringPhaseInput*,
                                                    const RgnSteeringGuardSelection*,
                                                    const RgnSteeringPhaseHost*,
                                                    const RgnSteeringBoundary*,
                                                    RgnPlan**,
                                                    RgnSteeringSelectedPhaseReport*);
// A null boundary releases at the endpoint. A retained phase reuses the
// copied spring settings through the existing continuation entry points.
RGN_JAVA_API RgnStatus rgnSteeringPreparePhaseWithSpring(const RgnSteeringPhaseInput*,
                                                         const RgnSteeringSpringRequest*,
                                                         const RgnSteeringPhaseHost*,
                                                         const RgnSteeringBoundary*,
                                                         RgnPlan**,
                                                         RgnSteeringSelectedPhaseReport*);
// No callbacks or work debit. An unsettled frontier has no observation.
RGN_JAVA_API RgnStatus rgnSteeringReadFrontier(const RgnPlan*, RgnSteeringFrontier*);
// Continue a settled retained phase with exactly one composition or selection.
// The opening limits still apply. A null boundary makes the next phase final.
RGN_JAVA_API RgnStatus rgnSteeringContinuePhase(RgnPlan*,
                                                const RgnSteeringNextPhase*,
                                                const RgnSteeringExtendedComposition*,
                                                const RgnSteeringSelection*,
                                                const RgnSteeringPhaseHost*,
                                                const RgnSteeringBoundary*,
                                                RgnExecutionCommand*,
                                                RgnRevision* steeringBoundary,
                                                RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus rgnSteeringContinueGuardPhase(RgnPlan*,
                                                     const RgnSteeringNextPhase*,
                                                     const RgnSteeringGuardSelection*,
                                                     const RgnSteeringPhaseHost*,
                                                     const RgnSteeringBoundary*,
                                                     RgnExecutionCommand*,
                                                     RgnRevision* steeringBoundary,
                                                     RgnSteeringSelectedPhaseReport*);
// Publish a newer physical world/frame before proposing further commands.
RGN_JAVA_API RgnStatus rgnSteeringPublishWorld(RgnPlan* plan, RgnRevision world, RgnRevision frame);
// Tokens are usable only inside their validator callback on the owner thread.
RGN_JAVA_API RgnStatus rgnSteeringTrajectorySample(uint64_t trajectory,
                                                   double time,
                                                   RgnReferenceSample* output);
RGN_JAVA_API RgnStatus rgnSteeringTrajectoryBounds(uint64_t trajectory,
                                                   double begin,
                                                   double end,
                                                   RgnBounds* output);

typedef struct RgnGroupStartActor {
    RgnObservation observation;
    RgnBounds envelope;
    uint32_t hasVelocity, reserved;
} RgnGroupStartActor;
// Complete sampled observations in one revision and frame. Throughout the
// horizon all actors stay inside the stated speed and radius bounds.
typedef struct RgnAvoidanceSnapshotInput {
    RgnRevision world, population, frame;
    RgnBounds coverage;
    double sampledAt, validUntil, horizon, maximumActorSpeed, maximumActorRadius, clearance;
    RgnVec3 sideAxis;
    double perpendicularTolerance, normalInset, maximumViolation;
    uint64_t work, maximumBytes, maximumActors, maximumLeafActors;
} RgnAvoidanceSnapshotInput;
typedef struct RgnAvoidanceSnapshotReport {
    uint64_t work, residentBytes, peakBytes;
    RgnStatus status;
    uint32_t reserved;
} RgnAvoidanceSnapshotReport;
// Inputs are borrowed through construction. The immutable handle belongs to
// the calling thread and can be reused by multiple execution owners there.
RGN_JAVA_API RgnStatus rgnAvoidanceSnapshotBuild(const RgnAvoidanceSnapshotInput* input,
                                                 const RgnGroupStartActor* actors,
                                                 uint64_t actorCount,
                                                 RgnAvoidanceSnapshot** snapshot,
                                                 RgnAvoidanceSnapshotReport* report);
RGN_JAVA_API RgnStatus rgnAvoidanceSnapshotDestroy(RgnAvoidanceSnapshot* snapshot);
typedef struct RgnQueueSettings {
    double minimumGap, timeHeadway, responseTime, maximumSpeed, brakingDeceleration;
} RgnQueueSettings;
typedef struct RgnQueueInput {
    RgnObservation observed;
    RgnSteeringEpoch epoch;
    RgnRevision order, expectedOrder, population;
    RgnVec3 forward;
    RgnQueueSettings settings;
    uint64_t rank, count, selfIndex, predecessorIndex, work;
} RgnQueueInput;
typedef struct RgnQueueReport {
    RgnVec3 velocity;
    RgnSteeringEpoch epoch;
    double gap, terminalSpeedLimit;
    uint64_t predecessor, work;
    RgnSteeringIssue issue;
    uint32_t hasPreference;
} RgnQueueReport;
// The host supplies two entries of the declared order. For rank zero the
// predecessor index is ignored and READY leaves hasPreference clear.
// Use both velocity and terminalSpeedLimit at the returned epoch.
RGN_JAVA_API RgnStatus rgnSteeringEvaluateQueue(const RgnAvoidanceSnapshot* snapshot,
                                                const RgnQueueInput* input,
                                                RgnQueueReport* output);
typedef uint32_t RgnYieldMode;
enum {
    rgnYieldModeApproach = 0,
    rgnYieldModeGiveWay = 1,
    rgnYieldModeUntilClear = 2
};
typedef uint32_t RgnYieldAction;
enum {
    rgnYieldActionApproach = 0,
    rgnYieldActionGiveWay = 1,
    rgnYieldActionHold = 2,
    rgnYieldActionResume = 3
};
typedef uint32_t RgnYieldGuidance;
enum {
    rgnYieldGuidanceNone = 0,
    rgnYieldGuidanceArrive = 1,
    rgnYieldGuidanceStop = 2
};
typedef struct RgnYieldInput {
    RgnObservation observed;
    RgnSteeringEpoch epoch;
    RgnRevision interaction, expectedInteraction, population;
    RgnBounds conflict;
    RgnVec3 waitingPoint;
    uint64_t selfIndex, yielding, priority, work;
    double holdRadius, clearanceHorizon;
    RgnYieldMode mode;
    uint32_t released, hasWaitingPoint, reserved;
} RgnYieldInput;
typedef struct RgnYieldReport {
    RgnVec3 target;
    RgnSteeringEpoch epoch;
    double terminalSpeedLimit;
    uint64_t possibleBlockers, work;
    RgnYieldAction action;
    RgnYieldGuidance guidance;
} RgnYieldReport;
// Read the action and guidance only on READY. Arrive uses target; stop uses
// terminalSpeedLimit. Resume grants no execution authority. The owner must
// still settle its phase and prove the next motion with a current observation.
RGN_JAVA_API RgnStatus rgnSteeringEvaluateYield(const RgnAvoidanceSnapshot* snapshot,
                                                const RgnYieldInput* input,
                                                RgnYieldReport* output);
typedef struct RgnSteeringFieldObservation {
    RgnObservation body;
    RgnSteeringEpoch epoch;
    RgnRevision field;
} RgnSteeringFieldObservation;
typedef struct RgnSteeringVectorSample {
    RgnSteeringFieldObservation observed;
    RgnVec3 velocity;
    uint32_t hasVelocity, reserved;
} RgnSteeringVectorSample;
typedef struct RgnSteeringSurfaceSample {
    RgnSteeringFieldObservation observed;
    uint64_t support;
    RgnVec3 normal;
} RgnSteeringSurfaceSample;
typedef struct RgnSteeringSurfaceReference {
    RgnSteeringFieldObservation observed;
    RgnVec3 point, normal;
    uint32_t hasPlane, reserved;
} RgnSteeringSurfaceReference;
typedef struct RgnSteeringClimbSupport {
    RgnSteeringSurfaceSample surface;
    RgnRevision movement;
    uint32_t hasMovement, reserved;
} RgnSteeringClimbSupport;
typedef struct RgnSteeringTerrainSettings {
    RgnVec3 elevationAxis;
    double clearance, minimumAlignment;
} RgnSteeringTerrainSettings;
typedef union RgnSteeringSampleValue {
    RgnSteeringDrive drive;
    RgnSteeringPlaneCorrection normal;
} RgnSteeringSampleValue;
typedef struct RgnSteeringSampleReport {
    RgnSteeringSampleValue value;
    uint64_t work;
    RgnSteeringIssue issue;
    uint32_t hasPreference;
} RgnSteeringSampleReport;

typedef struct RgnDestinationFieldReport {
    RgnRevision source, graph, world;
    uint64_t initial, destination, work, states;
    uint64_t tableBytes, tablePeakBytes, tableControlBytes;
    uint64_t sourceBytes, sourcePeakBytes, sourceControlBytes;
    uint64_t geometryBytes, geometryPeakBytes, geometryControlBytes;
    uint64_t ownerBytes;
} RgnDestinationFieldReport;

typedef struct RgnDestinationLookupReport {
    uint64_t target, action, work;
    uint32_t hasStep, reserved;
} RgnDestinationLookupReport;

typedef struct RgnDestinationStateReport {
    RgnState state;
    uint64_t work, scratchPeakBytes;
    uint32_t hasState, reserved;
} RgnDestinationStateReport;

// Native reverse field over ORIGINAL physical arcs, destination = terminal
// anchor. Uses geometry/source/check/search/input/work quotas. Static strategy,
// path/sequence/execution settings are unused. No partial field is published.
// Source/graph revisions cover profile/body/sampling semantics. Host callbacks
// outlive the LAST handle; arrays/classifier are borrowed only during build.
RGN_JAVA_API RgnStatus rgnDestinationFieldGround(const RgnGroundInput*,
                                                 const RgnSessionRevisions*,
                                                 const RgnTriangle*,
                                                 uint64_t triangleCount,
                                                 const RgnMove*,
                                                 uint64_t moveCount,
                                                 const RgnGroundHost*,
                                                 RgnDestinationField**,
                                                 RgnDestinationFieldReport*);
RGN_JAVA_API RgnStatus rgnDestinationFieldVolume(const RgnVolumeInput*,
                                                 const RgnSessionRevisions*,
                                                 const RgnVolumeVariant*,
                                                 uint64_t variantCount,
                                                 const RgnVolumeMove*,
                                                 uint64_t moveCount,
                                                 const RgnVolumeHost*,
                                                 RgnDestinationField**,
                                                 RgnDestinationFieldReport*);
// Handles share source/table. Owner-thread, non-reentrant.
RGN_JAVA_API RgnStatus rgnDestinationFieldShare(const RgnDestinationField*, RgnDestinationField**);
RGN_JAVA_API RgnStatus rgnDestinationFieldDestroy(RgnDestinationField*);
RGN_JAVA_API RgnStatus rgnDestinationFieldLookup(const RgnDestinationField*,
                                                 uint64_t state,
                                                 RgnRevision expectedGraph,
                                                 uint64_t work,
                                                 RgnDestinationLookupReport*);
// Explicit localization, without nearest-state snapping or profile inference.
RGN_JAVA_API RgnStatus rgnDestinationFieldState(const RgnDestinationField*,
                                                uint64_t state,
                                                uint64_t work,
                                                uint64_t scratchBytes,
                                                RgnDestinationStateReport*);
// Location must match this observation and a compatible profile. Original
// action displacement gives a dated preference only. Zero at root is not an
// arrival certificate. Prepare/admit the body's movement through steering.
RGN_JAVA_API RgnStatus rgnDestinationFieldFollow(const RgnDestinationField*,
                                                 uint64_t state,
                                                 const RgnSteeringFieldObservation* location,
                                                 const RgnSteeringFieldObservation* current,
                                                 double speed,
                                                 uint64_t work,
                                                 uint64_t scratchBytes,
                                                 RgnSteeringSampleReport*);

// Vector, surface-flow and climb results use value.drive. Surface and terrain
// results use value.normal. Keys point to immutable library storage. Inputs
// are borrowed only for the call. Every physical phase still needs admission.
RGN_JAVA_API RgnStatus rgnSteeringFollowVectorField(const RgnSteeringVectorSample* sample,
                                                    const RgnSteeringFieldObservation* current,
                                                    uint64_t work,
                                                    RgnSteeringSampleReport* output);
RGN_JAVA_API RgnStatus rgnSteeringFollowSurfaceFlow(const RgnSteeringVectorSample* sample,
                                                    const RgnSteeringSurfaceSample* surface,
                                                    const RgnSteeringFieldObservation* current,
                                                    uint64_t work,
                                                    RgnSteeringSampleReport* output);
RGN_JAVA_API RgnStatus rgnSteeringFollowSurface(const RgnSteeringSurfaceReference* sample,
                                                const RgnSteeringFieldObservation* current,
                                                double signedDistance,
                                                uint64_t work,
                                                RgnSteeringSampleReport* output);
RGN_JAVA_API RgnStatus rgnSteeringFollowTerrain(const RgnSteeringSurfaceReference* sample,
                                                const RgnSteeringFieldObservation* current,
                                                const RgnSteeringTerrainSettings* settings,
                                                uint64_t work,
                                                RgnSteeringSampleReport* output);
RGN_JAVA_API RgnStatus rgnSteeringClimbDirection(const RgnSteeringVectorSample* sample,
                                                 const RgnSteeringClimbSupport* support,
                                                 const RgnSteeringFieldObservation* current,
                                                 RgnRevision movement,
                                                 uint64_t work,
                                                 RgnSteeringSampleReport* output);
typedef uint32_t RgnTrafficStage;
enum {
    rgnTrafficShiftToPass = 0,
    rgnTrafficPass = 1,
    rgnTrafficReturnToLane = 2,
    rgnTrafficMatchFlow = 3,
    rgnTrafficJoinFlow = 4
};
typedef struct RgnTrafficInput {
    RgnSteeringFrame frame;
    RgnObservation observed;
    RgnSteeringEpoch expected;
    RgnRevision expectedGuide, population;
    double minimumOffset, maximumOffset;
    uint64_t selfIndex, work;
} RgnTrafficInput;
typedef struct RgnOvertakeInput {
    uint64_t slower;
    double cruiseSpeed, minimumSpeedAdvantage, returnGap, minimumOffset, clearance;
    RgnSteeringSide side;
    uint32_t reserved;
} RgnOvertakeInput;
typedef struct RgnMergeInput {
    uint64_t front, rear;
    double minimumGap, maximumSpeed, speedTolerance, horizon;
} RgnMergeInput;
typedef struct RgnTrafficReport {
    RgnSteeringDrive drive;
    RgnSteeringPlaneCorrection normal;
    uint64_t work;
    RgnSteeringIssue issue;
    RgnTrafficStage stage;
    uint32_t hasPreference, hasNormal;
} RgnTrafficReport;
// READY without a preference means no usable maneuver at this observation.
// Keys in the returned drive and normal are immutable library storage.
// Re-evaluate at phase boundaries and prove motion against the complete
// population. A merge phase must fit inside the configured horizon.
RGN_JAVA_API RgnStatus rgnSteeringEvaluateOvertake(const RgnAvoidanceSnapshot* snapshot,
                                                   const RgnTrafficInput* input,
                                                   const RgnOvertakeInput* maneuver,
                                                   RgnTrafficReport* output);
RGN_JAVA_API RgnStatus rgnSteeringEvaluateMerge(const RgnAvoidanceSnapshot* snapshot,
                                                const RgnTrafficInput* input,
                                                const RgnMergeInput* maneuver,
                                                RgnTrafficReport* output);
typedef struct RgnFlockInfluence {
    double radius, weight;
} RgnFlockInfluence;
typedef struct RgnFlockInput {
    RgnObservation observed;
    RgnRevision frame, population;
    RgnFlockInfluence separation, cohesion, alignment;
    double separationSpeed, cohesionSpeed;
    uint64_t actorIndex, work, maximumGroupBytes, maximumScratchBytes, maximumCandidates;
} RgnFlockInput;
typedef struct RgnFlockReport {
    RgnVec3 separation, cohesion, alignment, velocity;
    uint64_t candidates, work, scratchPeakBytes;
    uint32_t hasSeparation, hasCohesion, hasAlignment, hasVelocity;
} RgnFlockReport;
// The group table is borrowed in snapshot order. Zero denotes no group.
// A candidate cap refusal reports the required count with no preferences.
// Returned velocities are preferences; the host still proves physical motion.
RGN_JAVA_API RgnStatus rgnSteeringEvaluateFlock(const RgnAvoidanceSnapshot* snapshot,
                                                const RgnFlockInput* input,
                                                const uint64_t* groups,
                                                uint64_t groupCount,
                                                RgnFlockReport* output);
typedef struct RgnFormationCenterInput {
    RgnSteeringEpoch epoch;
    RgnRevision formation, rosterFormation, population;
    RgnSteeringTargetLimits limits;
} RgnFormationCenterInput;
// Indices are strictly increasing within the shared snapshot. An empty
// roster yields rgnAbsent. The target is instantaneous and owns its values.
RGN_JAVA_API RgnStatus rgnSteeringResolveFormationCenter(const RgnAvoidanceSnapshot* snapshot,
                                                         const RgnFormationCenterInput* input,
                                                         const uint64_t* indices,
                                                         uint64_t count,
                                                         RgnSteeringTargetReport* output);
typedef struct RgnFormationSlot {
    uint64_t identity;
    RgnVec3 offset;
} RgnFormationSlot;
typedef struct RgnFormationInput {
    RgnSteeringFrame frame;
    RgnSteeringEpoch epoch;
    RgnRevision formation, assignmentFormation, population;
    uint64_t bodyIndex;
    RgnSteeringTargetLimits limits;
} RgnFormationInput;
typedef struct RgnFormationPlacementReport {
    RgnSteeringTargetDiagnostics diagnostics;
    RgnSteeringOwnedTarget target;
    RgnSteeringEpoch epoch;
    RgnRevision formation, population, world;
    uint64_t slot, body, observationVersion;
} RgnFormationPlacementReport;
// Slots follow snapshot order for assignments, and strictly increasing nonzero
// identity order for candidates. The shared conversion limits cover both arrays.
// rgnAbsent means every candidate was unavailable. A result certifies sampled
// endpoint occupancy only. The host owns assignment publication and admission.
RGN_JAVA_API RgnStatus rgnSteeringSelectFormationSlot(const RgnAvoidanceSnapshot* snapshot,
                                                      const RgnFormationInput* input,
                                                      const RgnObservation* observed,
                                                      const RgnFormationSlot* assignments,
                                                      uint64_t assignmentCount,
                                                      const RgnFormationSlot* candidates,
                                                      uint64_t candidateCount,
                                                      double clearance,
                                                      RgnFormationPlacementReport* output);
// rgnAbsent means the current body is unassigned. Only the indexed slot is
// read. maximumEntries still caps the logical table size. No input is retained.
RGN_JAVA_API RgnStatus rgnSteeringResolveAssignedFormationSlot(const RgnAvoidanceSnapshot* snapshot,
                                                               const RgnFormationInput* input,
                                                               uint64_t body,
                                                               const RgnFormationSlot* assignments,
                                                               uint64_t assignmentCount,
                                                               RgnSteeringTargetReport* output);
// Like the table call, but slot points only to its entry at input->bodyIndex.
// assignmentCount still describes the complete snapshot-ordered table.
RGN_JAVA_API RgnStatus
rgnSteeringResolveAssignedFormationMember(const RgnAvoidanceSnapshot* snapshot,
                                          const RgnFormationInput* input,
                                          uint64_t body,
                                          const RgnFormationSlot* slot,
                                          uint64_t assignmentCount,
                                          RgnSteeringTargetReport* output);
typedef struct RgnGroupStartMember {
    RgnPlan* plan;
    RgnRevision execution;
    uint64_t sequence, actorIndex;
    double trackingError;
} RgnGroupStartMember;
typedef struct RgnGroupStartInput {
    RgnRevision world, population, frame;
    RgnBounds coverage;
    double sampledAt, validUntil, horizon, maximumActorSpeed, maximumActorRadius, clearance;
    uint64_t work, maximumBytes, maximumActors, maximumLeafActors, maximumMembers, maximumNeighbors;
    uint32_t maximumSubdivision, reserved;
} RgnGroupStartInput;
typedef struct RgnGroupStartReport {
    uint64_t work, peakBytes;
    RgnStatus status;
    uint32_t reserved;
} RgnGroupStartReport;

// Epoch expected by the host and scratch limits for one proof. Population
// construction and resident storage are charged by the snapshot owner.
typedef struct RgnGroupProofInput {
    RgnRevision world, population, frame;
    uint64_t work, maximumBytes, maximumMembers, maximumNeighbors;
    uint32_t maximumSubdivision, reserved;
} RgnGroupProofInput;

// Verify the complete closed snapshot and single-phase pending begins in actor
// order. All data is borrowed synchronously on the plans' owner thread. A
// successful proof covers the native reference paths within the declared
// tracking error and the displacement bound for outside actors. The host
// atomically compares exact observations and publishes only the proved commands.
// Insufficient continuous clearance or coverage reports rgnUnsupported.
// No command is issued, changed or acknowledged by this call.
RGN_JAVA_API RgnStatus rgnVerifyGroupStart(const RgnGroupStartInput* input,
                                           const RgnGroupStartActor* actors,
                                           uint64_t actorCount,
                                           const RgnGroupStartMember* members,
                                           uint64_t memberCount,
                                           RgnGroupStartReport* report);
// Same proof with an immutable snapshot borrowed on its owner thread.
RGN_JAVA_API RgnStatus rgnVerifyGroupStartWithSnapshot(const RgnGroupProofInput* input,
                                                       const RgnAvoidanceSnapshot* snapshot,
                                                       const RgnGroupStartMember* members,
                                                       uint64_t memberCount,
                                                       RgnGroupStartReport* report);

// Bounds enclose the reference point over the entire closed interval in world
// coordinates, including the hold. Times are relative to the applied receipt.
// Callback data are borrowed synchronously. READY writes the complete bounds.
typedef RgnStatus (*RgnGroupStopBounds)(
    void* user, double begin, double end, RgnBounds* bounds, uint64_t available, uint64_t* work);
typedef struct RgnGroupStopMember {
    RgnPlan* plan;
    RgnRevision execution;
    uint64_t receiptSequence, actorIndex;
    double trackingError;
    RgnState terminal;
    RgnGroupStopBounds bounds;
    void* user;
} RgnGroupStopMember;
// Verify at a settled boundary, before requesting interruption. The host
// validates static physics and publishes only the proved traces atomically.
// Each interrupt must name the same execution, exact observation and
// receiptSequence + 1. The host also compares the snapshot and deadline.
RGN_JAVA_API RgnStatus rgnVerifyGroupStop(const RgnGroupStartInput* input,
                                          const RgnGroupStartActor* actors,
                                          uint64_t actorCount,
                                          const RgnGroupStopMember* members,
                                          uint64_t memberCount,
                                          double duration,
                                          RgnGroupStartReport* report);
RGN_JAVA_API RgnStatus rgnVerifyGroupStopWithSnapshot(const RgnGroupProofInput* input,
                                                      const RgnAvoidanceSnapshot* snapshot,
                                                      const RgnGroupStopMember* members,
                                                      uint64_t memberCount,
                                                      double duration,
                                                      RgnGroupStartReport* report);

typedef struct RgnAvoidanceTrace {
    RgnObservation observation;
    RgnRevision frame;
    RgnState terminal;
    uint64_t actorIndex;
    double duration, trackingError;
    RgnGroupStopBounds bounds;
    void* user;
} RgnAvoidanceTrace;
// Verify one host trace against a complete snapshot. Every peer is independent.
// maximumActorSpeed bounds displacement throughout the horizon, including for
// peers outside coverage. Hull radii remain bounded and new peers cannot appear
// within the queried region. Bounds use closed intervals relative to observation.
// The host validates world physics and compares the exact snapshot, observation
// and clock before publishing the proved trace under its existing authority.
RGN_JAVA_API RgnStatus rgnVerifyAvoidanceTrace(const RgnGroupStartInput* input,
                                               const RgnGroupStartActor* actors,
                                               uint64_t actorCount,
                                               const RgnAvoidanceTrace* trace,
                                               RgnGroupStartReport* report);
// Borrow the same immutable population for multiple independent traces of one epoch.
RGN_JAVA_API RgnStatus rgnVerifyAvoidanceTraceWithSnapshot(const RgnGroupProofInput* input,
                                                           const RgnAvoidanceSnapshot* snapshot,
                                                           const RgnAvoidanceTrace* trace,
                                                           RgnGroupStartReport* report);

// Static plans admit once. Planning advance and phase inspection close after
// transfer. Both plan kinds refuse destruction with unresolved authority.
RGN_JAVA_API RgnStatus rgnExecutionAdmit(RgnPlan* plan,
                                         const RgnRevision* execution,
                                         RgnExecutionReport* report);
// Session admission retains a separate execution grant only on adoption.
// committed remains set if the native authority was installed before failure.
// hasExecution indicates a report, including the old authority on a refusal.
// The session may keep repairing a future plan while the authority settles.
RGN_JAVA_API RgnStatus rgnSessionAdmit(RgnPlan* plan,
                                       const RgnRevision* execution,
                                       uint64_t executionWork,
                                       RgnSessionAdmissionReport* report);
// sequence == 0 means no NEW command was issued. Waiting never republishes a
// pending command. The host applies it at most once and submits actual receipts.
RGN_JAVA_API RgnStatus rgnExecutionPropose(RgnPlan* plan,
                                           const RgnObservation* observation,
                                           double step,
                                           RgnExecutionCommand* command,
                                           RgnExecutionReport* report);
typedef struct RgnAvoidanceVelocityPlane {
    RgnVec3 normal;
    double offset, maximumResidual;
} RgnAvoidanceVelocityPlane;
// The population is borrowed for this call. The attestation covers the self
// envelope throughout any phase prepared from this observation, including rotation.
RGN_JAVA_API RgnStatus rgnExecutionProposeAvoiding(RgnPlan* plan,
                                                   const RgnObservation* observation,
                                                   double step,
                                                   const RgnAvoidanceSnapshot* snapshot,
                                                   uint64_t selfIndex,
                                                   uint32_t selfHullCoversPhase,
                                                   const RgnAvoidanceVelocityPlane* velocityPlane,
                                                   RgnExecutionCommand* command,
                                                   RgnExecutionReport* report);
typedef struct RgnPhasePermitPeer {
    RgnPlan* owner;
    RgnRevision execution;
    uint64_t actorIndex, body, observationVersion, receiptSequence;
    double trackingError;
} RgnPhasePermitPeer;
typedef struct RgnPhasePermitInput {
    RgnRevision revision, population, frame;
    uint64_t body, observationVersion;
    double sampledAt, duration;
    const RgnPhasePermitPeer* peers;
    uint64_t peerCount, work, maximumBytes;
} RgnPhasePermitInput;
typedef struct RgnAvoidanceAttempt {
    const RgnAvoidanceSnapshot* snapshot;
    const RgnAvoidanceVelocityPlane* velocityPlane;
    const RgnPhasePermitInput* permit;
    uint64_t selfIndex;
    uint32_t selfHullCoversPhase, reserved;
} RgnAvoidanceAttempt;
// No independent model/settings: the immutable profile owns them. The key and
// population are borrowed through this attempt; pose callbacks outlive the plan.
typedef struct RgnProfileSteeringPhaseInput {
    RgnRevision world, frame, execution;
    RgnObservation observed;
    RgnVec3 gravity;
    RgnSteeringKey movement;
    double duration;
    uint64_t work, maximumKeyBytes, maximumMovementKeyBytes, maximumConversionBytes;
} RgnProfileSteeringPhaseInput;
typedef struct RgnProfileSteeringNextPhase {
    RgnRevision frame, execution;
    uint64_t observationVersion;
    RgnSteeringKey movement;
    double duration;
} RgnProfileSteeringNextPhase;
/* Additive ABI 5 program phases. One configured program selects/acquires once
 * inside the existing native physical builder. Callback data/context live until
 * return; no source is retained by the resulting execution. Reentrant refusal
 * leaves all outputs untouched. The standalone shares the program into its
 * configuration; profile and continuations use only their configured choice.
 * A continuation consumes the original grant and never accepts a new program.
 * Null responses means no additional standalone response settings. */
RGN_JAVA_API RgnStatus rgnSteeringProgramPreparePhase(const RgnSteeringProgram*,
                                                      const RgnSteeringPhaseInput*,
                                                      const RgnSteeringProgramObservations*,
                                                      const RgnSteeringResponseSettings*,
                                                      const RgnSteeringPhaseHost*,
                                                      const RgnSteeringBoundary*,
                                                      RgnPlan**,
                                                      RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus rgnSteeringProgramPrepareSourcePhase(const RgnSteeringProgram*,
                                                            const RgnSteeringPhaseInput*,
                                                            const RgnSteeringDataSource*,
                                                            const RgnSteeringResponseSettings*,
                                                            const RgnSteeringPhaseHost*,
                                                            const RgnSteeringBoundary*,
                                                            RgnPlan**,
                                                            RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus
rgnNavigationProfilePrepareSteeringProgramPhase(const RgnNavigationProfile*,
                                                const RgnProfileSteeringPhaseInput*,
                                                const RgnSteeringProgramObservations*,
                                                const RgnSteeringPhaseHost*,
                                                const RgnSnapshotPoseHost*,
                                                const RgnAvoidanceAttempt*,
                                                const RgnSteeringBoundary*,
                                                RgnPlan**,
                                                RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus
rgnNavigationProfilePrepareSteeringProgramSourcePhase(const RgnNavigationProfile*,
                                                      const RgnProfileSteeringPhaseInput*,
                                                      const RgnSteeringDataSource*,
                                                      const RgnSteeringPhaseHost*,
                                                      const RgnSnapshotPoseHost*,
                                                      const RgnAvoidanceAttempt*,
                                                      const RgnSteeringBoundary*,
                                                      RgnPlan**,
                                                      RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus rgnSteeringProgramContinuePhase(RgnPlan*,
                                                       const RgnSteeringNextPhase*,
                                                       const RgnSteeringProgramObservations*,
                                                       const RgnSteeringPhaseHost*,
                                                       const RgnSteeringBoundary*,
                                                       RgnExecutionCommand*,
                                                       RgnRevision* permit,
                                                       RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus rgnSteeringProgramContinueSourcePhase(RgnPlan*,
                                                             const RgnSteeringNextPhase*,
                                                             const RgnSteeringDataSource*,
                                                             const RgnSteeringPhaseHost*,
                                                             const RgnSteeringBoundary*,
                                                             RgnExecutionCommand*,
                                                             RgnRevision* permit,
                                                             RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus rgnSteeringProgramContinueProfilePhase(RgnPlan*,
                                                              const RgnProfileSteeringNextPhase*,
                                                              const RgnSteeringProgramObservations*,
                                                              const RgnSteeringPhaseHost*,
                                                              const RgnAvoidanceAttempt*,
                                                              const RgnSteeringBoundary*,
                                                              RgnExecutionCommand*,
                                                              RgnRevision* permit,
                                                              RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus
rgnSteeringProgramContinueSourceProfilePhase(RgnPlan*,
                                             const RgnProfileSteeringNextPhase*,
                                             const RgnSteeringDataSource*,
                                             const RgnSteeringPhaseHost*,
                                             const RgnAvoidanceAttempt*,
                                             const RgnSteeringBoundary*,
                                             RgnExecutionCommand*,
                                             RgnRevision* permit,
                                             RgnSteeringSelectedPhaseReport*);
// Exactly one intent. Null boundary makes the phase final. Missing avoidance
// input when configured fails; peer permits currently return UNSUPPORTED.
RGN_JAVA_API RgnStatus
rgnNavigationProfilePrepareSteeringPhase(const RgnNavigationProfile*,
                                         const RgnProfileSteeringPhaseInput*,
                                         const RgnSteeringExtendedComposition*,
                                         const RgnSteeringSelection*,
                                         const RgnSteeringGuardSelection*,
                                         const RgnSteeringPhaseHost*,
                                         const RgnSnapshotPoseHost*,
                                         const RgnAvoidanceAttempt*,
                                         const RgnSteeringBoundary*,
                                         RgnPlan**,
                                         RgnSteeringSelectedPhaseReport*);
// Uses the retained profile, original work grant, and a fresh population.
// Pending effects refuse before decoding. Legacy free models cannot substitute.
RGN_JAVA_API RgnStatus rgnSteeringContinueProfilePhase(RgnPlan*,
                                                       const RgnProfileSteeringNextPhase*,
                                                       const RgnSteeringExtendedComposition*,
                                                       const RgnSteeringSelection*,
                                                       const RgnSteeringGuardSelection*,
                                                       const RgnSteeringPhaseHost*,
                                                       const RgnAvoidanceAttempt*,
                                                       const RgnSteeringBoundary*,
                                                       RgnExecutionCommand*,
                                                       RgnRevision*,
                                                       RgnSteeringSelectedPhaseReport*);

typedef struct RgnExecutionProposalDetails {
    RgnExecutionCommand command;
    RgnRevision coordination; // {0, 0} for commands without a phase permit.
    uint64_t conversionWork, conversionPeakBytes;
} RgnExecutionProposalDetails;
// An absent attempt proposes the next ordinary effect, including an advance
// or stop of a phase already using a permit. A permit and peer owner handles
// are borrowed for phase preparation only, in strictly increasing actor order.
RGN_JAVA_API RgnStatus rgnExecutionProposeDetailed(RgnPlan* plan,
                                                   const RgnObservation* observation,
                                                   double step,
                                                   const RgnAvoidanceAttempt* attempt,
                                                   RgnExecutionProposalDetails* details,
                                                   RgnExecutionReport* report);
// The extra output receives the local steering permit for the emitted command.
// Zero denotes an ordinary command or a call that emits no command.
RGN_JAVA_API RgnStatus rgnExecutionProposeWithBoundary(RgnPlan* plan,
                                                       const RgnObservation* observation,
                                                       double step,
                                                       const RgnAvoidanceAttempt* attempt,
                                                       RgnExecutionProposalDetails* details,
                                                       RgnRevision* steeringBoundary,
                                                       RgnExecutionReport* report);
RGN_JAVA_API RgnStatus rgnExecutionAcknowledge(RgnPlan* plan,
                                               const RgnExecutionReceipt* receipt,
                                               RgnExecutionReport* report);
// Echo the host-confirmed phase permit of an applied effect, independent of
// regional proofs. Null has the same meaning as an uncoordinated receipt.
RGN_JAVA_API RgnStatus rgnExecutionAcknowledgeCoordinated(RgnPlan* plan,
                                                          const RgnExecutionReceipt* receipt,
                                                          const RgnRevision* coordination,
                                                          RgnExecutionReport* report);
RGN_JAVA_API RgnStatus rgnExecutionAcknowledgeWithBoundary(RgnPlan* plan,
                                                           const RgnExecutionReceipt* receipt,
                                                           const RgnRevision* coordination,
                                                           const RgnRevision* steeringBoundary,
                                                           RgnExecutionReport* report);
enum {
    rgnPermitIdle = 0,
    rgnPermitOffered = 1,
    rgnPermitCommitted = 2,
    rgnPermitRetiring = 3
};
typedef struct RgnPermitProtectionReport {
    double protectedUntil;
    uint64_t work;
    uint32_t state, hasProtection;
} RgnPermitProtectionReport;
typedef struct RgnPermitEffectKey {
    RgnRevision execution;
    uint64_t sequence;
} RgnPermitEffectKey;
// The identity is unique for this registration's lifetime. The byte limit
// bounds its fixed native object. The handle is confined to the calling thread.
RGN_JAVA_API RgnStatus rgnPermitProtectionCreate(uint64_t identity,
                                                 uint64_t maximumBytes,
                                                 RgnPermitProtection** protection);
// Close only while idle. Revoke an unused offer before closing it.
RGN_JAVA_API RgnStatus rgnPermitProtectionDestroy(RgnPermitProtection* protection);
RGN_JAVA_API RgnStatus rgnPermitProtectionRead(const RgnPermitProtection* protection,
                                               RgnPermitProtectionReport* report);
// Only the permit metadata is used here. The peer proofs remain with the host.
RGN_JAVA_API RgnStatus rgnPermitProtectionOffer(RgnPermitProtection* protection,
                                                const RgnPhasePermitInput* permit,
                                                const RgnObservation* before,
                                                RgnPermitProtectionReport* report);
RGN_JAVA_API RgnStatus rgnPermitProtectionRevoke(RgnPermitProtection* protection,
                                                 const RgnRevision* permit,
                                                 RgnPermitProtectionReport* report);
// After checking the peers and all other fallible host conditions, commit in
// the same host transaction as applying the pending begin or transition.
RGN_JAVA_API RgnStatus rgnPermitProtectionCommit(RgnPermitProtection* protection,
                                                 RgnPlan* plan,
                                                 const RgnPermitEffectKey* effect,
                                                 const RgnObservation* before,
                                                 uint64_t work,
                                                 RgnPermitProtectionReport* report);
// Use the pending final advance and the observed endpoint before releasing the
// body or acknowledging the advance. Tolerances are explicit host settings.
RGN_JAVA_API RgnStatus rgnPermitProtectionComplete(RgnPermitProtection* protection,
                                                   RgnPlan* plan,
                                                   const RgnPermitEffectKey* effect,
                                                   const RgnObservation* endpoint,
                                                   double positionTolerance,
                                                   double velocityTolerance,
                                                   RgnPermitProtectionReport* report);
// The host must first certify and apply the joint fallback. Submit its exact
// observed stop before acknowledging the pending interruption.
RGN_JAVA_API RgnStatus rgnPermitProtectionCompleteVerifiedStop(RgnPermitProtection* protection,
                                                               RgnPlan* plan,
                                                               const RgnExecutionReceipt* receipt,
                                                               const RgnRevision* coordination,
                                                               RgnPermitProtectionReport* report);
RGN_JAVA_API RgnStatus rgnExecutionInterrupt(RgnPlan* plan, RgnExecutionReport* report);
// Transfers the prepared successor under a single authority and a combined
// window quota. On success the successor retains only a destructible handle.
RGN_JAVA_API RgnStatus rgnRegionalExecutionStage(RgnPlan* current,
                                                 RgnPlan* successor,
                                                 const RgnRevision* permit,
                                                 uint64_t maximumRegionalBytes);
RGN_JAVA_API RgnStatus rgnRegionalExecutionResidentBytes(RgnPlan* plan, uint64_t* bytes);
// ABSENT means there is no settled frontier with a staged successor.
RGN_JAVA_API RgnStatus rgnRegionalExecutionFrontier(RgnPlan* plan,
                                                    RgnRegionalExecutionFrontier* frontier);
// ABSENT means no observed release was confirmed by an interruption receipt.
RGN_JAVA_API RgnStatus rgnRegionalExecutionStopped(RgnPlan* plan, RgnRegionalStopped* stopped);
// Refine step zero of a new guide to the previous plan's destination. The
// previous owner is borrowed for this call; the new plan owns its stop proof.
RGN_JAVA_API RgnStatus rgnRegionalRouteRefineFromStop(RgnRegionalRoute* route,
                                                      const RgnRegionalPlanInput* input,
                                                      RgnRegionalLoad load,
                                                      void* loadUser,
                                                      RgnRegionalWorld* world,
                                                      const RgnRegionalStoppedInput* departure,
                                                      RgnPlan** plan,
                                                      RgnRegionalPlanReport* report);
RGN_JAVA_API RgnStatus
rgnRegionalRouteRefineGeometryFromStop(RgnRegionalRoute* route,
                                       const RgnRegionalPlanInput* input,
                                       RgnRegionalNativeLoad load,
                                       void* loadUser,
                                       RgnRegionalWorld* world,
                                       const RgnRegionalStoppedInput* departure,
                                       RgnPlan** plan,
                                       RgnRegionalPlanReport* report);
// Revalidate the incoming first phase from the actual observation under the
// current authority and grant. As with propose, a zero sequence issues no effect.
RGN_JAVA_API RgnStatus rgnRegionalExecutionProposeContinuation(RgnPlan* plan,
                                                               const RgnObservation* observation,
                                                               const RgnRevision* renewedPermit,
                                                               RgnExecutionCommand* command,
                                                               RgnExecutionReport* report);
// References for the pending advance only. Charges the explicit host grant,
// with the configured sampling byte ceiling. No effect or receipt is produced.
RGN_JAVA_API RgnStatus rgnExecutionSample(RgnPlan* plan,
                                          uint64_t sequence,
                                          const RgnRevision* currentSource,
                                          uint64_t maximumWork,
                                          RgnExecutionSamples* samples);

/* Recipes are borrowed only through these synchronous attempts. The published
 * phase never retains the recipe handle. Continuation consumes the plan's
 * remaining grant and retained configuration; no grant or profile replacement. */
RGN_JAVA_API RgnStatus rgnSteeringRecipePreparePhase(const RgnSteeringRecipe*,
                                                     const RgnSteeringPhaseInput*,
                                                     const RgnSteeringExtendedComposition*,
                                                     const RgnSteeringSpringSettings*,
                                                     const RgnSteeringPhaseHost*,
                                                     const RgnSteeringBoundary*,
                                                     RgnPlan**,
                                                     RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus
rgnNavigationProfilePrepareSteeringRecipePhase(const RgnSteeringRecipe*,
                                               const RgnNavigationProfile*,
                                               const RgnProfileSteeringPhaseInput*,
                                               const RgnSteeringExtendedComposition*,
                                               const RgnSteeringPhaseHost*,
                                               const RgnSnapshotPoseHost*,
                                               const RgnAvoidanceAttempt*,
                                               const RgnSteeringBoundary*,
                                               RgnPlan**,
                                               RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus rgnSteeringRecipeContinuePhase(const RgnSteeringRecipe*,
                                                      RgnPlan*,
                                                      const RgnSteeringNextPhase*,
                                                      const RgnSteeringExtendedComposition*,
                                                      const RgnSteeringPhaseHost*,
                                                      const RgnSteeringBoundary*,
                                                      RgnExecutionCommand*,
                                                      RgnRevision*,
                                                      RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus rgnSteeringRecipeContinueProfilePhase(const RgnSteeringRecipe*,
                                                             RgnPlan*,
                                                             const RgnProfileSteeringNextPhase*,
                                                             const RgnSteeringExtendedComposition*,
                                                             const RgnSteeringPhaseHost*,
                                                             const RgnAvoidanceAttempt*,
                                                             const RgnSteeringBoundary*,
                                                             RgnExecutionCommand*,
                                                             RgnRevision*,
                                                             RgnSteeringSelectedPhaseReport*);

/* Captured native setup. Geometry is built once; profiles supply movements.
 * All handles are owner-thread confined and reject reentrant calls. */
typedef struct RgnNavigationContext RgnNavigationContext;
typedef struct RgnAgentRequest RgnAgentRequest;
typedef struct RgnNavigationContextLimits {
    uint64_t maximumChoices, maximumDurations, maximumVariants, maximumBytes;
    uint64_t work, inputBytes;
} RgnNavigationContextLimits;
typedef struct RgnGroundGeometryInput {
    RgnRevision revision;
    RgnVec3 origin;
    RgnBounds localBounds;
    uint32_t up, reserved;
    double cellSize, cellHeight, bodyHeight, bodyRadius, climb, inputError;
    float slopeDegrees, contourErrorCells;
    int32_t edgeLengthCells, minimumRegionCells, mergeRegionCells, verticesPerPolygon;
    uint64_t temporaryBytes, retainedBytes, cells;
} RgnGroundGeometryInput;
typedef struct RgnNavigationContextReport {
    uint64_t work, captureWork, residentBytes, peakBytes, quotaControlBytes;
    uint64_t geometryRetainedBytes, geometryControlBytes, transportControlBytes;
    uint32_t status, reserved;
} RgnNavigationContextReport;
typedef struct RgnAgentWorldInput {
    RgnRevision revision;
    RgnVec3 gravity;
    RgnValidatePhase validate;
    void* user;
} RgnAgentWorldInput;
/* Additive ABI 7. One synchronous world setup; descriptors are copied, callbacks
 * and user data outlive all dependent plans. Following and snapshotPose are
 * exclusive. The current/planning role never creates or replaces an authority. */
typedef struct RgnAgentWorldBindings {
    const RgnAgentWorldInput* world;
    const RgnOrientedFollowingHost* following;
    const RgnSnapshotPoseHost* snapshotPose;
} RgnAgentWorldBindings;
/* ABI 8: native source composition. All setup arrays are borrowed through
 * creation; capture owns their native copies once. Geometry is shared. */
enum {
    rgnSourceGround = 0,
    rgnSourceVolume = 1
};
/* Acquire an immutable sampling-policy revision for this body. No foreign
 * resource/graph handle is acquired. Both callbacks and user outlive all
 * dependent requests/plans. All work is cumulative, with no IO/actuation. */
typedef RgnStatus (*RgnAcquireGroundSampling)(
    void* user, uint64_t body, RgnRevision* policy, uint64_t available, uint64_t* work);
/* READY promises complete output. Never truncate to capacity. Each emitted
 * record must be fully initialized (reserved=0). Zero states are allowed.
 * The point is in the Ground/common world frame; policy is the acquired token. */
typedef RgnStatus (*RgnSampleGroundStates)(void* user,
                                           uint64_t body,
                                           const RgnRevision* policy,
                                           uint32_t polygon,
                                           const RgnVec3* point,
                                           RgnState* states,
                                           uint64_t capacity,
                                           uint64_t* count,
                                           uint64_t available,
                                           uint64_t* work);
typedef struct RgnGroundSamplingProvider {
    RgnAcquireGroundSampling acquirePolicy;
    RgnSampleGroundStates sample;
    void* user;
    uint64_t maximumStatesPerSample, maximumConversionBytes;
} RgnGroundSamplingProvider;
typedef struct RgnGroundMesh RgnGroundMesh;
typedef struct RgnVolume RgnVolume;
typedef struct RgnVolumeSourceLimits RgnVolumeSourceLimits;
enum {
    rgnGeometryConstruct = 0,
    rgnGeometryResident = 1
};
/* Closed selection. The inactive branch MUST be entirely null/zero.
 * Construction uses the context's cumulative work/input grant. */
typedef struct RgnGroundMeshSource {
    uint32_t kind, reserved;
    const RgnGroundGeometryInput* build;
    const RgnTriangle* triangles;
    uint64_t triangleCount;
    const RgnGroundMesh* resident;
} RgnGroundMeshSource;
typedef struct RgnVolumeGeometryInput {
    RgnRevision revision;
    RgnVec3 origin;
    RgnBounds localBounds;
    uint32_t maximumDepth, reserved;
    uint64_t temporaryBytes, retainedBytes, cells;
} RgnVolumeGeometryInput;
typedef struct RgnVolumeGeometrySource {
    uint32_t kind, reserved;
    const RgnVolumeGeometryInput* build;
    RgnVolumeClassify classify;
    void* user;
    const RgnVolume* resident;
} RgnVolumeGeometrySource;
typedef struct RgnNavigationGroundDomain {
    const RgnGroundMeshSource* geometry;
    const RgnGroundProfileSource* source;
    const RgnGroundSamplingProvider* sampling;
    const RgnSteeringKey* movements;
    uint64_t movementCount;
} RgnNavigationGroundDomain;
typedef struct RgnNavigationVolumeDomain {
    const RgnVolumeGeometrySource* geometry;
    const RgnVolumeSourceLimits* source;
    const RgnVolumeVariant* variants;
    uint64_t variantCount;
    const RgnSteeringKey* movements;
    uint64_t movementCount;
    RgnVec3 translation;
    const RgnPlacementRotation* frame;
} RgnNavigationVolumeDomain;
typedef struct RgnNavigationSourcePort {
    uint32_t domain, reserved;
    RgnState state;
} RgnNavigationSourcePort;
typedef struct RgnNavigationSourceTransfer {
    uint64_t from, target;
    RgnSteeringKey movement;
    double duration;
} RgnNavigationSourceTransfer;
typedef struct RgnNavigationSourceCompositionLimits {
    uint64_t maximumPorts, maximumTransfers, maximumMovementKeys, maximumKeyBytes;
    uint64_t maximumRetainedBytes, maximumScratchBytes;
} RgnNavigationSourceCompositionLimits;
typedef struct RgnNavigationSourceComposition {
    const RgnNavigationGroundDomain* ground;
    const RgnNavigationVolumeDomain* volume;
    const RgnNavigationSourcePort* ports;
    const RgnNavigationSourceTransfer* transfers;
    uint64_t portCount, transferCount;
    uint32_t initialDomain, terminalDomain;
    RgnNavigationSourceCompositionLimits limits;
} RgnNavigationSourceComposition;
/* Immutable opening statistics, not live memory/RSS. Native controls and
 * host/provider/sampler controls/payloads retain their separate accounting. */
typedef struct RgnNavigationSourceCompositionReport {
    uint64_t work, ports, transfers, retainedBytes, peakRetainedBytes, peakScratchBytes;
    uint32_t status, reserved;
} RgnNavigationSourceCompositionReport;
typedef struct RgnSessionSourcePortsReport {
    RgnRevision source;
    uint64_t ports;
    uint32_t status, reserved;
} RgnSessionSourcePortsReport;
RGN_JAVA_API RgnStatus rgnNavigationContextComposition(const RgnNavigationSourceComposition*,
                                                       const RgnNavigationContextLimits*,
                                                       RgnNavigationContext**,
                                                       RgnNavigationContextReport*);
RGN_JAVA_API RgnStatus rgnPlanSourceComposition(const RgnPlan*,
                                                RgnNavigationSourceCompositionReport*);
/* Copies active port IDs in declaration order. Insufficient capacity returns memoryLimit with
 * required count/source and writes no IDs. No query, repair or hidden retry. */
RGN_JAVA_API RgnStatus rgnSessionSourcePorts(const RgnPlan*,
                                             uint64_t* ids,
                                             uint64_t capacity,
                                             RgnSessionSourcePortsReport*);

enum {
    rgnAgentCurrentWorld = 0,
    rgnAgentPlanningWorld = 1
};
/* Ground sampler/user remain borrowed through all requests/plans using the
 * context. Triangle/input pointers are consumed synchronously. Volume classify
 * and user are borrowed only during creation. Geometry has its own quotas. */
RGN_JAVA_API RgnStatus rgnNavigationContextGround(const RgnGroundGeometryInput*,
                                                  const RgnGroundProfileSource*,
                                                  const RgnTriangle*,
                                                  uint64_t triangleCount,
                                                  RgnGroundSample,
                                                  void*,
                                                  const RgnNavigationContextLimits*,
                                                  RgnNavigationContext**,
                                                  RgnNavigationContextReport*);
RGN_JAVA_API RgnStatus rgnNavigationContextVolume(const RgnRevision*,
                                                  const RgnVolumeRegionInput*,
                                                  const RgnVolumeVariant*,
                                                  uint64_t variantCount,
                                                  RgnVolumeClassify,
                                                  void*,
                                                  const RgnNavigationContextLimits*,
                                                  RgnNavigationContext**,
                                                  RgnNavigationContextReport*);
/* Destroy refuses with authorityUnresolved while a dependent request exists. */
RGN_JAVA_API RgnStatus rgnNavigationContextDestroy(RgnNavigationContext*);
RGN_JAVA_API RgnStatus rgnNavigationContextAgent(const RgnNavigationContext*,
                                                 uint64_t body,
                                                 RgnAgentRequest**);
/* Setters publish native request values atomically. World callbacks/user remain
 * borrowed until request destruction. Mutations/destruction refuse while a plan
 * depends on the request; independent repeated opens are allowed. Profiles are
 * copied native snapshots and can be closed after usingProfile returns. */
/* Additive ABI 6. Only an applied interruption can produce this opaque proof.
 * It owns fixed facts, never the old plan/session/world or a movement grant.
 * ABSENT publishes no handle. maximumBytes bounds the owner payload (allocator
 * metadata excluded). All operations are confined to the capturing OS thread.
 * Reentrant refusals leave output buffers untouched, as other C entries. */
typedef struct RgnNavigationStopInfo {
    RgnObservation observation;
    RgnRevision execution;
    uint64_t retainedBytes;
} RgnNavigationStopInfo;
RGN_JAVA_API RgnStatus rgnExecutionCaptureStop(const RgnPlan*,
                                               uint64_t maximumBytes,
                                               RgnNavigationStop**,
                                               RgnNavigationStopInfo*);
RGN_JAVA_API RgnStatus rgnNavigationStopDestroy(RgnNavigationStop*);
/* One selected model from the explicit profile, shared without keeping its
 * catalogue. duration is caller supplied, not its generation table's lifetime. */
typedef struct RgnNavigationStopConnector {
    const RgnNavigationProfile* profile;
    RgnSteeringKey movement;
    double duration;
} RgnNavigationStopConnector;
typedef struct RgnNavigationStopSetupLimits {
    uint64_t work, maximumKeyBytes;
} RgnNavigationStopSetupLimits;
typedef struct RgnNavigationStopSetupReport {
    uint64_t work;
    RgnStatus status;
    uint32_t reserved;
} RgnNavigationStopSetupReport;
/* Copies proof/model into the native request; their handles may close on return.
 * Null proof explicitly stages native nullopt: subsequent opening refuses,
 * never silently opens an ordinary request. Physical checks remain at open /
 * admission. Invalid data or exhausted setup grants publish no new value. */
RGN_JAVA_API RgnStatus rgnAgentRequestAfterStop(RgnAgentRequest*,
                                                const RgnNavigationStop*,
                                                const RgnObservation*,
                                                const RgnNavigationStopConnector*,
                                                const RgnNavigationStopSetupLimits*,
                                                RgnNavigationStopSetupReport*);
RGN_JAVA_API RgnStatus rgnAgentRequestUsingProfile(RgnAgentRequest*, const RgnNavigationProfile*);
RGN_JAVA_API RgnStatus rgnAgentRequestBindWorld(RgnAgentRequest*,
                                                uint32_t role,
                                                const RgnAgentWorldBindings*);
RGN_JAVA_API RgnStatus rgnAgentRequestIn(RgnAgentRequest*, const RgnAgentWorldInput*);
RGN_JAVA_API RgnStatus rgnAgentRequestPlanning(RgnAgentRequest*, const RgnAgentWorldInput*);
RGN_JAVA_API RgnStatus rgnAgentRequestFrom(RgnAgentRequest*, const RgnState*);
RGN_JAVA_API RgnStatus rgnAgentRequestGoal(RgnAgentRequest*, const RgnState*);
/* Domain is rgnSourceGround or rgnSourceVolume. States use their provider's frame.
   The untagged setters restore the context default for the corresponding endpoint. */
RGN_JAVA_API RgnStatus rgnAgentRequestFromDomain(RgnAgentRequest*,
                                                 uint32_t domain,
                                                 const RgnState*);
RGN_JAVA_API RgnStatus rgnAgentRequestGoalDomain(RgnAgentRequest*,
                                                 uint32_t domain,
                                                 const RgnState*);
RGN_JAVA_API RgnStatus rgnAgentRequestOpen(
    const RgnAgentRequest*, const RgnRevision*, uint64_t work, RgnPlan**, RgnPlanReport*);
RGN_JAVA_API RgnStatus rgnAgentRequestOpenSession(const RgnAgentRequest*,
                                                  const RgnSessionRevisions*,
                                                  const RgnRevision* request,
                                                  uint64_t work,
                                                  RgnPlan**,
                                                  RgnSessionReport*);
RGN_JAVA_API RgnStatus rgnAgentRequestDestroy(RgnAgentRequest*);

/* Owned, thread-confined native registry. Limits and work cover custom
 * registrations; integrated modes and standard allocator overhead are separate.
 * Callback/user storage outlives the registry and every retained consumer. */
typedef struct RgnSteeringRegistry RgnSteeringRegistry;
enum {
    rgnSteeringAxisLinear,
    rgnSteeringAxisRadial,
    rgnSteeringAxisTangential,
    rgnSteeringAxisAngular,
    rgnSteeringAxisNormal,
    rgnSteeringAxisDrive
};
typedef struct RgnSteeringRegistryInput {
    uint64_t maximumStrategies, maximumKeyBytes, work;
} RgnSteeringRegistryInput;
typedef struct RgnSteeringRegistryReport {
    uint64_t strategies, keyBytes, work, handleBytes;
} RgnSteeringRegistryReport;
typedef struct RgnSteeringAlgorithmPlane {
    RgnVec3 origin, normal;
    double signedDistance;
    RgnSteeringEpoch epoch;
} RgnSteeringAlgorithmPlane;
typedef struct RgnSteeringAlgorithmDrive {
    uint32_t kind, reserved;
    RgnSteeringDriveValue value;
} RgnSteeringAlgorithmDrive;
/* Exact, normalized callback input. Every pointer borrows this invocation. */
typedef struct RgnSteeringAlgorithmInput {
    RgnState observed;
    RgnSteeringTarget target;
    const RgnSteeringEpoch* epoch;
    double interval;
    const RgnVec3 *planeNormal, *reversalAxis;
    const RgnSteeringFacingObservation* facing;
    const RgnSteeringDisplacement* displacementPrediction;
    const RgnSteeringFacingObservation* attitudeTarget;
    const RgnSteeringAlgorithmPlane* plane;
    const RgnSteeringAlgorithmDrive* drive;
    const RgnSteeringAngularVelocity* angularVelocityTarget;
    const RgnVec3* linearPlaneNormal;
    const RgnSteeringRadiusProgram* radiusProgram;
    const RgnSteeringEllipse* ellipse;
    const RgnSteeringFrame* orbitFrame;
    const RgnSteeringLead* lead;
} RgnSteeringAlgorithmInput;
typedef struct RgnSteeringAlgorithmSettings {
    double maximumSpeed, maximumAcceleration, arrivalRadius, slowingRadius;
    uint64_t maximumTerms, maximumScratchBytes;
    const double* fleeDistance;
    const RgnSteeringPredictionSettings* prediction;
    const RgnSteeringRangeSettings* range;
    const double* tangentialSpeed;
    const RgnSteeringFacingSettings* facing;
    const double *planeResponseTime, *rendezvousResponseTime;
    const RgnSteeringSpringSettings* spring;
} RgnSteeringAlgorithmSettings;
typedef struct RgnSteeringAlgorithmResult {
    RgnVec3 velocity;
    uint32_t hasVelocity, passiveTranslation;
    RgnSteeringIssue issue;
    uint32_t reserved;
} RgnSteeringAlgorithmResult;
/* Validation uses the same signature and returns no velocity/passive output.
 * Exceptions must be contained by an FFM stub before returning through C. */
typedef RgnStatus (*RgnSteeringAlgorithm)(void* user,
                                          const RgnSteeringAlgorithmInput*,
                                          const RgnSteeringAlgorithmSettings*,
                                          uint64_t context,
                                          RgnSteeringAlgorithmResult*);
typedef struct RgnSteeringAlgorithmDefinition {
    void* user;
    RgnSteeringAlgorithm calculate, validate;
    uint32_t axis, reserved;
} RgnSteeringAlgorithmDefinition;
RGN_JAVA_API RgnStatus rgnSteeringRegistryCreate(const RgnSteeringRegistryInput*,
                                                 RgnSteeringRegistry**,
                                                 RgnSteeringRegistryReport*);
RGN_JAVA_API RgnStatus rgnSteeringRegistryAdd(RgnSteeringRegistry*,
                                              RgnSteeringKey,
                                              const RgnSteeringAlgorithmDefinition*,
                                              RgnSteeringRegistryReport*);
RGN_JAVA_API RgnStatus rgnSteeringRegistryInspect(const RgnSteeringRegistry*,
                                                  RgnSteeringRegistryReport*);
RGN_JAVA_API RgnStatus rgnSteeringRegistryDestroy(RgnSteeringRegistry*);
/* Context tokens expire when the callback returns. Failed consume/allocation
 * is latched even if ignored. Scratch pointers must not escape the callback. */
RGN_JAVA_API RgnStatus rgnSteeringAlgorithmRemaining(uint64_t context, uint64_t*);
RGN_JAVA_API RgnStatus rgnSteeringAlgorithmConsume(uint64_t context, uint64_t credits);
RGN_JAVA_API RgnStatus rgnSteeringAlgorithmAllocate(uint64_t context,
                                                    uint64_t bytes,
                                                    uint64_t alignment,
                                                    void**);
RGN_JAVA_API RgnStatus rgnSteeringRegistryEvaluate(const RgnSteeringRegistry*,
                                                   const RgnSteeringInput*,
                                                   const RgnSteeringTerm*,
                                                   uint64_t terms,
                                                   const RgnSteeringSpringSettings*,
                                                   RgnSteeringReport*);
RGN_JAVA_API RgnStatus rgnSteeringRegistryCompose(const RgnSteeringRegistry*,
                                                  const RgnSteeringInput*,
                                                  const RgnSteeringExtendedComposition*,
                                                  const RgnSteeringSpringSettings*,
                                                  RgnSteeringExtendedReport*);
/* Null registry preserves the integrated registry for the legacy wrappers. */
RGN_JAVA_API RgnStatus rgnSteeringRecipeCreateWithRegistry(const RgnSteeringRecipeInput*,
                                                           const RgnSteeringRegistry*,
                                                           RgnSteeringRecipe**,
                                                           RgnSteeringRecipeReport*);
RGN_JAVA_API RgnStatus rgnSteeringRegistryComposeRecipe(const RgnSteeringRegistry*,
                                                        const RgnSteeringRecipe*,
                                                        const RgnSteeringInput*,
                                                        const RgnSteeringExtendedComposition*,
                                                        const RgnSteeringSpringSettings*,
                                                        RgnSteeringExtendedReport*);
RGN_JAVA_API RgnStatus rgnSteeringRegistryComposeProgram(const RgnSteeringRegistry*,
                                                         const RgnSteeringProgram*,
                                                         const RgnSteeringInput*,
                                                         const RgnSteeringDataSource*,
                                                         const RgnSteeringSpringSettings*,
                                                         RgnSteeringSelectionReport*);
RGN_JAVA_API RgnStatus rgnFollowingAdmitWithRegistry(RgnPlan*,
                                                     const RgnFollowingAdmissionInput*,
                                                     const RgnFollowingProgramSource*,
                                                     const RgnSteeringRegistry*,
                                                     RgnFollowingAdmissionReport*);

/* Borrowed for one local-phase operation. Exactly one of composition,
 * selection, guards or source is present. A recipe requires composition.
 * A standalone program opening requires program + source; profiles and
 * continuations use their retained choice and reject program/responses.
 * Non-program standalone responses may only provide spring. No registry
 * functions are retained by the prepared phase or its execution. */
typedef struct RgnSteeringPhaseIntent {
    const RgnSteeringRegistry* registry;
    const RgnSteeringRecipe* recipe;
    const RgnSteeringProgram* program;
    const RgnSteeringExtendedComposition* composition;
    const RgnSteeringSelection* selection;
    const RgnSteeringGuardSelection* guards;
    const RgnSteeringDataSource* source;
    const RgnSteeringResponseSettings* responses;
} RgnSteeringPhaseIntent;
RGN_JAVA_API RgnStatus rgnSteeringPrepareRegisteredPhase(const RgnSteeringPhaseInput*,
                                                         const RgnSteeringPhaseIntent*,
                                                         const RgnSteeringPhaseHost*,
                                                         const RgnSteeringBoundary*,
                                                         RgnPlan**,
                                                         RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus
rgnNavigationProfilePrepareRegisteredSteeringPhase(const RgnNavigationProfile*,
                                                   const RgnProfileSteeringPhaseInput*,
                                                   const RgnSteeringPhaseIntent*,
                                                   const RgnSteeringPhaseHost*,
                                                   const RgnSnapshotPoseHost*,
                                                   const RgnAvoidanceAttempt*,
                                                   const RgnSteeringBoundary*,
                                                   RgnPlan**,
                                                   RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus rgnSteeringContinueRegisteredPhase(RgnPlan*,
                                                          const RgnSteeringNextPhase*,
                                                          const RgnSteeringPhaseIntent*,
                                                          const RgnSteeringPhaseHost*,
                                                          const RgnSteeringBoundary*,
                                                          RgnExecutionCommand*,
                                                          RgnRevision*,
                                                          RgnSteeringSelectedPhaseReport*);
RGN_JAVA_API RgnStatus rgnSteeringContinueRegisteredProfilePhase(RgnPlan*,
                                                                 const RgnProfileSteeringNextPhase*,
                                                                 const RgnSteeringPhaseIntent*,
                                                                 const RgnSteeringPhaseHost*,
                                                                 const RgnAvoidanceAttempt*,
                                                                 const RgnSteeringBoundary*,
                                                                 RgnExecutionCommand*,
                                                                 RgnRevision*,
                                                                 RgnSteeringSelectedPhaseReport*);

/* Static SearchQuery/SearchSpace transport. These are result/source codes,
 * not an extensible algorithm catalogue. Existing ABI records are unchanged. */
typedef struct RgnSearchQuery RgnSearchQuery;
enum {
    rgnSearchInProgress = 0,
    rgnSearchFound,
    rgnSearchNoPath,
    rgnSearchWorkLimit,
    rgnSearchMemoryLimit,
    rgnSearchStateLimit,
    rgnSearchFrontierLimit,
    rgnSearchMissingData,
    rgnSearchStale,
    rgnSearchUnsupported,
    rgnSearchInvalidSource,
    rgnSearchCancelled,
    rgnSearchAllocationFailure,
    rgnSearchCallbackFailure,
    rgnSearchNumericRange
};
enum {
    rgnSearchSourceReady = 0,
    rgnSearchSourceMissingData,
    rgnSearchSourceUnsupported,
    rgnSearchSourceInvalid,
    rgnSearchSourceWorkLimit,
    rgnSearchSourceMemoryLimit,
    rgnSearchSourceStateLimit,
    rgnSearchSourceStale,
    rgnSearchSourceAllocationFailure,
    rgnSearchSourceCallbackFailure,
    rgnSearchSourceNumericRange
};
typedef struct RgnSearchKey {
    const char* data;
    uint64_t bytes;
} RgnSearchKey;
typedef struct RgnSearchLimits {
    uint64_t maximumStates, maximumQueuedEntries, maximumBytes;
} RgnSearchLimits;
typedef struct RgnSearchStatistics {
    uint64_t work, sourceCalls, expansions, generated, staleEntries;
    uint64_t states, queued, residentBytes, peakBytes, controlBytes;
} RgnSearchStatistics;
typedef struct RgnSearchReport {
    RgnRevision revision;
    uint32_t status, reserved;
    uint64_t pathSize;
    double cost;
    RgnSearchStatistics statistics;
    uint64_t outputPeakBytes, transportControlBytes;
} RgnSearchReport;
typedef struct RgnSearchEvaluation {
    uint32_t status, goal;
    double heuristic;
} RgnSearchEvaluation;
typedef struct RgnSearchTransition {
    uint64_t target, action;
    double cost;
    int32_t priority;
    uint32_t reserved;
} RgnSearchTransition;
typedef struct RgnSearchPathStep {
    uint64_t state, action;
    double cost;
    uint32_t hasAction, reserved;
} RgnSearchPathStep;
typedef RgnRevision (*RgnSearchRevision)(void*);
typedef RgnStatus (*RgnSearchEvaluate)(void*, uint64_t token, uint64_t state, RgnSearchEvaluation*);
typedef RgnStatus (*RgnSearchExpand)(void*, uint64_t token, uint64_t state, uint32_t* sourceStatus);
typedef uint32_t (*RgnSearchExhaustion)(void*);
/* Callbacks/userdata outlive the query. revision/exhaustion are constant,
 * nonthrowing metadata. evaluate/expand may only use their synchronous services;
 * expand returns SourceReady only after COMPLETE enumeration. No nested calls. */
typedef struct RgnSearchSpace {
    void* user;
    RgnSearchRevision revision;
    RgnSearchEvaluate evaluate;
    RgnSearchExpand expand;
    RgnSearchExhaustion exhaustion;
} RgnSearchSpace;
typedef struct RgnSearchOpenInput {
    RgnSearchKey strategy;
    RgnSearchSpace source;
    uint64_t initial, work;
    RgnSearchLimits limits;
    uint64_t maximumKeyBytes, maximumOutputBytes;
} RgnSearchOpenInput;
/* Open publishes an owner on Ready; the report initially says InProgress.
 * This entry selects the integrated registry; OpenWithRegistry below selects
 * the same query contract with custom factories. No authority is created. */
RGN_JAVA_API RgnStatus rgnSearchOpen(const RgnSearchOpenInput*, RgnSearchQuery**, RgnSearchReport*);
RGN_JAVA_API RgnStatus rgnSearchQueryRead(const RgnSearchQuery*, RgnSearchReport*);
RGN_JAVA_API RgnStatus rgnSearchQueryAdvance(RgnSearchQuery*,
                                             uint64_t maximumExpansions,
                                             RgnSearchReport*);
RGN_JAVA_API RgnStatus rgnSearchQueryCancel(RgnSearchQuery*, RgnSearchReport*);
/* Count is required size on Found. Small capacity makes no writes/consumes no
 * copy credit. Publication is all-or-nothing; output staging has its own cap. */
RGN_JAVA_API RgnStatus rgnSearchQueryCopyPath(
    RgnSearchQuery*, RgnSearchPathStep*, uint64_t capacity, uint64_t* count, RgnSearchReport*);
RGN_JAVA_API RgnStatus rgnSearchQueryDestroy(RgnSearchQuery*);
/* Tokens/scratch expire at callback return. Emit is expand-only. A refusal
 * must stop enumeration; ignoring work/allocation/emit refusal cannot succeed. */
RGN_JAVA_API RgnStatus rgnSearchEmit(uint64_t token, const RgnSearchTransition*);
RGN_JAVA_API RgnStatus rgnSearchRemaining(uint64_t token, uint64_t*);
RGN_JAVA_API RgnStatus rgnSearchConsume(uint64_t token, uint64_t credits);
RGN_JAVA_API RgnStatus rgnSearchScratchAllocate(uint64_t token,
                                                uint64_t bytes,
                                                uint64_t alignment,
                                                void**);

/* Full static solver extensions. Create/advance fill cached query reports;
 * source/work/memory counters are native, staleEntries is host cumulative.
 * Ready from OpenWithRegistry publishes an owner: inspect its report for a
 * create result/refusal. Partial nonnull create userdata is always destroyed.
 * destroy must not throw; violations increment registry.retirementFailures.
 * Userdata/stubs stay alive through every
 * created query; closing a retained registry refuses rather than freeing them. */
typedef struct RgnSearchRegistry RgnSearchRegistry;
typedef struct RgnSearchRegistryInput {
    uint64_t maximumStrategies, maximumKeyBytes, work;
} RgnSearchRegistryInput;
typedef struct RgnSearchRegistryReport {
    uint64_t strategies, keyBytes, work, handleBytes, retirementFailures;
} RgnSearchRegistryReport;
typedef struct RgnSearchFactoryInput {
    RgnRevision revision;
    uint64_t initial;
    RgnSearchLimits limits;
} RgnSearchFactoryInput;
typedef RgnStatus (*RgnSearchCreateAlgorithm)(
    void*, uint64_t token, const RgnSearchFactoryInput*, void** query, RgnSearchReport*);
typedef RgnStatus (*RgnSearchAdvanceAlgorithm)(void* query,
                                               uint64_t token,
                                               uint64_t maximumExpansions,
                                               RgnSearchReport*);
typedef RgnStatus (*RgnSearchCopyAlgorithm)(void* query,
                                            uint64_t token,
                                            RgnSearchPathStep*,
                                            uint64_t count);
typedef RgnStatus (*RgnSearchCancelAlgorithm)(void* query);
typedef void (*RgnSearchDestroyAlgorithm)(void* query);
typedef struct RgnSearchAlgorithmDefinition {
    void* user;
    RgnSearchCreateAlgorithm create;
    RgnSearchAdvanceAlgorithm advance;
    RgnSearchCopyAlgorithm copy;
    RgnSearchCancelAlgorithm cancel;
    RgnSearchDestroyAlgorithm destroy;
} RgnSearchAlgorithmDefinition;
RGN_JAVA_API RgnStatus rgnSearchRegistryCreate(const RgnSearchRegistryInput*,
                                               RgnSearchRegistry**,
                                               RgnSearchRegistryReport*);
/* Explicit aggregate creation/depth/key bounds for delegated query trees.
 * Old Create disables delegation. No layout change to existing records. */
typedef struct RgnSearchDelegationLimits {
    uint64_t maximumQueries, maximumDepth, maximumKeyBytes;
} RgnSearchDelegationLimits;
RGN_JAVA_API RgnStatus rgnSearchRegistryCreateWithDelegation(const RgnSearchRegistryInput*,
                                                             const RgnSearchDelegationLimits*,
                                                             RgnSearchRegistry**,
                                                             RgnSearchRegistryReport*);
RGN_JAVA_API RgnStatus rgnSearchRegistryAdd(RgnSearchRegistry*,
                                            RgnSearchKey,
                                            const RgnSearchAlgorithmDefinition*,
                                            RgnSearchRegistryReport*);
RGN_JAVA_API RgnStatus rgnSearchRegistryInspect(const RgnSearchRegistry*, RgnSearchRegistryReport*);
RGN_JAVA_API RgnStatus rgnSearchRegistryDestroy(RgnSearchRegistry*);
RGN_JAVA_API RgnStatus rgnSearchOpenWithRegistry(const RgnSearchRegistry*,
                                                 const RgnSearchOpenInput*,
                                                 RgnSearchQuery**,
                                                 RgnSearchReport*);
typedef RgnStatus (*RgnSearchTransitionConsumer)(void*, uint64_t token, const RgnSearchTransition*);
RGN_JAVA_API RgnStatus rgnSearchSourceEvaluate(uint64_t token,
                                               uint64_t state,
                                               RgnSearchEvaluation*);
RGN_JAVA_API RgnStatus rgnSearchSourceExpand(
    uint64_t token, uint64_t state, RgnSearchTransitionConsumer, void*, uint32_t* sourceStatus);
RGN_JAVA_API RgnStatus rgnSearchSourceExhaustion(uint64_t token, uint32_t* sourceStatus);
/* Unlike callback scratch, these bytes survive until algorithm destruction.
 * Monotone workspace: reuse blocks; no individual frees and no quota renewal. */
RGN_JAVA_API RgnStatus rgnSearchWorkspaceAllocate(uint64_t token,
                                                  uint64_t bytes,
                                                  uint64_t alignment,
                                                  void**);
/* Algorithm-token services, not public query reentry. Children share the exact
 * source/work and parent memory; state/queue capacities partition among siblings.
 * Parent owns every child through retirement. IDs are never reused or pointers.
 * Copy callbacks cannot create children or expand states. Nested initialization
 * inherits the remaining expansion slice of its creating callback.
 * Ready means the operation ran: inspect report.status for the query phase. */
RGN_JAVA_API RgnStatus rgnSearchDelegateCreate(
    uint64_t token, RgnSearchKey, const RgnSearchLimits*, uint64_t* child, RgnSearchReport*);
RGN_JAVA_API RgnStatus rgnSearchDelegateRead(uint64_t token, uint64_t child, RgnSearchReport*);
RGN_JAVA_API RgnStatus rgnSearchDelegateAdvance(uint64_t token,
                                                uint64_t child,
                                                uint64_t maximumExpansions,
                                                RgnSearchReport*);
RGN_JAVA_API RgnStatus rgnSearchDelegateCancel(uint64_t token, uint64_t child, RgnSearchReport*);
/* Small capacity returns Refused with required count, consumes no copy credit
 * and writes no steps. Complete staging before publication; no child free API. */
RGN_JAVA_API RgnStatus rgnSearchDelegateCopyPath(uint64_t token,
                                                 uint64_t child,
                                                 RgnSearchPathStep*,
                                                 uint64_t capacity,
                                                 uint64_t* count,
                                                 RgnSearchReport*);

/* Selected static registry is shared by the captured context and its users.
 * A valid live handle on its owning thread is required during creation.
 * Null/wrong-thread selections are errors; old creators use integrated modes. */
RGN_JAVA_API RgnStatus
rgnNavigationContextGroundWithSearchRegistry(const RgnSearchRegistry* registry,
                                             const RgnGroundGeometryInput* input,
                                             const RgnGroundProfileSource* source,
                                             const RgnTriangle* triangles,
                                             uint64_t triangleCount,
                                             RgnGroundSample sampler,
                                             void* user,
                                             const RgnNavigationContextLimits* limits,
                                             RgnNavigationContext** output,
                                             RgnNavigationContextReport* report);
RGN_JAVA_API RgnStatus
rgnNavigationContextVolumeWithSearchRegistry(const RgnSearchRegistry* registry,
                                             const RgnRevision* source,
                                             const RgnVolumeRegionInput* input,
                                             const RgnVolumeVariant* variants,
                                             uint64_t variantCount,
                                             RgnVolumeClassify classify,
                                             void* user,
                                             const RgnNavigationContextLimits* limits,
                                             RgnNavigationContext** output,
                                             RgnNavigationContextReport* report);
RGN_JAVA_API RgnStatus
rgnNavigationContextCompositionWithSearchRegistry(const RgnSearchRegistry* registry,
                                                  const RgnNavigationSourceComposition* input,
                                                  const RgnNavigationContextLimits* limits,
                                                  RgnNavigationContext** output,
                                                  RgnNavigationContextReport* report);

/* Pure strategy values in explicit common/profile roles. Their corresponding
 * section descriptor supplies the key cap; no registry/callback is retained. */
typedef struct RgnNavigationProfileSearchKeys {
    const RgnSearchKey* common;
    const RgnSearchKey* profile;
} RgnNavigationProfileSearchKeys;

/* Keys and legacy enum strategy are exclusive within each section. Null keys
 * preserve legacy behavior. Requests still need the external STRATEGY grant. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileAssembleWithSearchKeys(const RgnNavigationProfileAssembly* assembly,
                                           const RgnProfileMovementExtensions* extensions,
                                           const RgnNavigationProfilePolicies* inputPolicies,
                                           const RgnNavigationProfileSearchKeys* searchKeys,
                                           RgnNavigationProfile** profile,
                                           RgnNavigationCompositionReport* report);
RGN_JAVA_API RgnStatus
rgnNavigationProfileResolveSectionsWithSearchKey(const RgnNavigationProfile* parent,
                                                 const RgnNavigationRequest* navigation,
                                                 const RgnNavigationSections* sections,
                                                 const RgnMovementRequest* movements,
                                                 const RgnNavigationSectionLimits* limits,
                                                 const RgnSteeringChoice* choice,
                                                 uint32_t useFollowingProgram,
                                                 const RgnSearchKey* strategy,
                                                 RgnNavigationProfile** profile,
                                                 RgnNavigationSectionReport* report);

/* Incremental sessions use the canonical revisable graph, not SearchSpace.
 * Incoming arcs retain ORIGINAL from/target orientation. Metadata callbacks
 * are constant/nonthrowing. Graph/userdata outlive every retained snapshot. */
typedef struct RgnIncrementalQuery RgnIncrementalQuery;
typedef struct RgnSearchChanges RgnSearchChanges;
enum {
    rgnSearchOutgoing = 0,
    rgnSearchIncoming = 1
};
enum {
    rgnIncrementalAccepted = 0,
    rgnIncrementalBusy,
    rgnIncrementalTerminal,
    rgnIncrementalInvalidUpdate,
    rgnIncrementalRequiresRestart,
    rgnIncrementalRefused
};
enum {
    rgnSearchChangesReady = 0,
    rgnSearchChangesInvalidRevision,
    rgnSearchChangesStateLimit,
    rgnSearchChangesWorkLimit,
    rgnSearchChangesMemoryLimit,
    rgnSearchChangesAllocationFailure,
    rgnSearchChangesResourceFailure
};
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
typedef struct RgnIncrementalLimits {
    uint64_t maximumStates, maximumQueuedEntries, maximumRetainedBytes, maximumScratchBytes,
        maximumChangedStates;
} RgnIncrementalLimits;
typedef struct RgnIncrementalRequest {
    uint64_t initial, terminal;
    RgnRevision revision;
} RgnIncrementalRequest;
typedef struct RgnIncrementalOpenInput {
    RgnSearchKey strategy;
    RgnRevisableGraph graph;
    RgnIncrementalRequest request;
    RgnIncrementalLimits limits;
    uint64_t work, maximumKeyBytes, maximumOutputBytes;
} RgnIncrementalOpenInput;
typedef struct RgnIncrementalReport {
    RgnSearchReport search;
    RgnRevision graph;
    uint64_t episode, totalWork, peakScratchBytes, pendingChangedStates, grantWork;
} RgnIncrementalReport;
typedef struct RgnIncrementalUpdateReport {
    uint32_t status, problem;
    uint64_t work;
    RgnIncrementalReport current;
} RgnIncrementalUpdateReport;
typedef struct RgnSearchChangesInput {
    RgnRevision from, to;
    const uint64_t* states;
    uint64_t count, maximumInputStates, maximumInputBytes, maximumBytes, work;
} RgnSearchChangesInput;
typedef struct RgnSearchChangesReport {
    uint32_t status, reserved;
    uint64_t work, inputStates, changedStates, residentBytes, peakBytes, quotaControlBytes,
        inputBytes, transportControlBytes;
} RgnSearchChangesReport;
/* Owned immutable batch, canonical builder. No omissions detection or ID remap.
 * Input conversion and native batch payload have separate public caps. */
RGN_JAVA_API RgnStatus rgnSearchChangesCreate(const RgnSearchChangesInput*,
                                              RgnSearchChanges**,
                                              RgnSearchChangesReport*);
RGN_JAVA_API RgnStatus rgnSearchChangesInspect(const RgnSearchChanges*, RgnSearchChangesReport*);
RGN_JAVA_API RgnStatus rgnSearchChangesDestroy(RgnSearchChanges*);
RGN_JAVA_API RgnStatus rgnIncrementalOpen(const RgnIncrementalOpenInput*,
                                          RgnIncrementalQuery**,
                                          RgnIncrementalReport*);
RGN_JAVA_API RgnStatus rgnIncrementalRead(const RgnIncrementalQuery*, RgnIncrementalReport*);
RGN_JAVA_API RgnStatus rgnIncrementalAdvance(RgnIncrementalQuery*,
                                             uint64_t maximumSteps,
                                             RgnIncrementalReport*);
/* Update accepts an explicit new episode grant only on native Accepted.
 * On preflight refusal the old DATA/grant stays; this is not physical validity.
 * reanchor/refresh unsupported by a strategy return RequiresRestart. */
RGN_JAVA_API RgnStatus rgnIncrementalUpdate(RgnIncrementalQuery*,
                                            const RgnRevisableGraph*,
                                            const RgnSearchChanges*,
                                            const RgnIncrementalRequest*,
                                            uint64_t work,
                                            RgnIncrementalUpdateReport*);
RGN_JAVA_API RgnStatus rgnIncrementalReanchor(RgnIncrementalQuery*,
                                              const RgnIncrementalRequest*,
                                              uint64_t work,
                                              RgnIncrementalUpdateReport*);
RGN_JAVA_API RgnStatus rgnIncrementalRefresh(RgnIncrementalQuery*,
                                             const RgnIncrementalRequest*,
                                             uint64_t work,
                                             RgnIncrementalUpdateReport*);
RGN_JAVA_API RgnStatus rgnIncrementalCancel(RgnIncrementalQuery*, RgnIncrementalReport*);
RGN_JAVA_API RgnStatus rgnIncrementalCopyPath(RgnIncrementalQuery*,
                                              RgnSearchPathStep*,
                                              uint64_t capacity,
                                              uint64_t* count,
                                              RgnIncrementalReport*);
RGN_JAVA_API RgnStatus rgnIncrementalDestroy(RgnIncrementalQuery*);
/* Arc emit only during graph.arcs. Work/scratch reuse rgnSearch* services.
 * Refusal must stop enumeration; ignored refusal cannot authorize success. */
RGN_JAVA_API RgnStatus rgnSearchArcEmit(uint64_t token, const RgnSearchArc*);

/* Factory/userdata survive the registry and its retained sessions. Partial
 * create state is destroyed once. Mutate Ready+Refused promises unchanged host
 * state; exceptions/malformed results/ignored service failures after entry are
 * an accepted terminal episode, never an invented rollback of opaque state.
 * Extensible incremental factories. Snapshots reuse RgnSearchReport; only
 * revision/status/path/cost/states/queued/staleEntries are supplied by a host.
 * Own step/pop counts are cumulative within an episode, excluding delegates;
 * own pending IDs are bounded by its batch. The bridge owns other counters,
 * reports aggregate pending IDs, and validates steps against the shared slice. */
typedef struct RgnIncrementalRegistry RgnIncrementalRegistry;
enum {
    rgnIncrementalMovingStart = 1,
    rgnIncrementalCanRefresh = 2
};
enum {
    rgnIncrementalUpdateOperation = 0,
    rgnIncrementalReanchorOperation = 1,
    rgnIncrementalRefreshOperation = 2
};
typedef struct RgnIncrementalFactoryInput {
    RgnRevision graph;
    RgnIncrementalRequest request;
    RgnIncrementalLimits limits;
} RgnIncrementalFactoryInput;
typedef struct RgnIncrementalMutationInput {
    uint32_t operation, reserved;
    RgnRevision graph;
    RgnIncrementalRequest request;
    uint64_t changedStates;
} RgnIncrementalMutationInput;
typedef struct RgnIncrementalAlgorithmSnapshot {
    RgnSearchReport search;
    uint64_t ownSteps, ownExpansions, ownPendingChangedStates;
} RgnIncrementalAlgorithmSnapshot;
typedef struct RgnIncrementalAlgorithmUpdate {
    uint32_t status, problem;
    RgnIncrementalAlgorithmSnapshot snapshot;
} RgnIncrementalAlgorithmUpdate;
typedef RgnStatus (*RgnIncrementalCreateAlgorithm)(
    void*, uint64_t, const RgnIncrementalFactoryInput*, void**, RgnIncrementalAlgorithmSnapshot*);
typedef RgnStatus (*RgnIncrementalAdvanceAlgorithm)(void*,
                                                    uint64_t,
                                                    uint64_t,
                                                    RgnIncrementalAlgorithmSnapshot*);
typedef RgnStatus (*RgnIncrementalMutateAlgorithm)(void*,
                                                   uint64_t,
                                                   const RgnIncrementalMutationInput*,
                                                   RgnIncrementalAlgorithmUpdate*);
typedef struct RgnIncrementalAlgorithmDefinition {
    void* user;
    RgnIncrementalCreateAlgorithm create;
    RgnIncrementalAdvanceAlgorithm advance;
    RgnIncrementalMutateAlgorithm mutate;
    RgnSearchCopyAlgorithm copy;
    RgnSearchCancelAlgorithm cancel;
    RgnSearchCancelAlgorithm destroy;
    uint32_t capabilities, reserved;
} RgnIncrementalAlgorithmDefinition;
/* Registration and delegation use the existing explicit resource records. */
RGN_JAVA_API RgnStatus rgnIncrementalRegistryCreate(const RgnSearchRegistryInput*,
                                                    const RgnSearchDelegationLimits*,
                                                    RgnIncrementalRegistry**,
                                                    RgnSearchRegistryReport*);
RGN_JAVA_API RgnStatus rgnIncrementalRegistryAdd(RgnIncrementalRegistry*,
                                                 RgnSearchKey,
                                                 const RgnIncrementalAlgorithmDefinition*,
                                                 RgnSearchRegistryReport*);
RGN_JAVA_API RgnStatus rgnIncrementalRegistryInspect(const RgnIncrementalRegistry*,
                                                     RgnSearchRegistryReport*);
RGN_JAVA_API RgnStatus rgnIncrementalRegistryDestroy(RgnIncrementalRegistry*);
RGN_JAVA_API RgnStatus rgnIncrementalOpenWithRegistry(const RgnIncrementalRegistry*,
                                                      const RgnIncrementalOpenInput*,
                                                      RgnIncrementalQuery**,
                                                      RgnIncrementalReport*);
typedef RgnStatus (*RgnSearchArcConsumer)(void*, uint64_t token, const RgnSearchArc*);
/* Views borrow this callback; work/scratch/workspace reuse rgnSearch* services. */
RGN_JAVA_API RgnStatus rgnIncrementalGraphPresence(uint64_t, uint64_t state, RgnSearchPresence*);
RGN_JAVA_API RgnStatus rgnIncrementalGraphEstimate(uint64_t,
                                                   uint64_t from,
                                                   uint64_t to,
                                                   RgnSearchBound*);
RGN_JAVA_API RgnStatus rgnIncrementalGraphArcs(uint64_t,
                                               uint64_t state,
                                               uint32_t adjacency,
                                               RgnSearchArcConsumer,
                                               void*,
                                               uint32_t* sourceStatus);
RGN_JAVA_API RgnStatus rgnIncrementalChangedState(uint64_t, uint64_t index, uint64_t* state);
RGN_JAVA_API RgnStatus rgnIncrementalRemainingSteps(uint64_t, uint64_t*);
/* IDs are local opaque aliases, never independently owned handles. Requested
 * slices are reserved before child advance. Mutation uses this callback's
 * candidate inputs/grant; all retained children must adopt on parent commit. */
RGN_JAVA_API RgnStatus rgnIncrementalDelegateCreate(
    uint64_t, RgnSearchKey, const RgnIncrementalLimits*, uint64_t* id, RgnIncrementalReport*);
RGN_JAVA_API RgnStatus rgnIncrementalDelegateRead(uint64_t, uint64_t id, RgnIncrementalReport*);
RGN_JAVA_API RgnStatus rgnIncrementalDelegateAdvance(uint64_t,
                                                     uint64_t id,
                                                     uint64_t steps,
                                                     RgnIncrementalReport*);
RGN_JAVA_API RgnStatus rgnIncrementalDelegateMutate(uint64_t,
                                                    uint64_t id,
                                                    RgnIncrementalUpdateReport*);
RGN_JAVA_API RgnStatus rgnIncrementalDelegateCopy(uint64_t,
                                                  uint64_t id,
                                                  RgnSearchPathStep*,
                                                  uint64_t capacity,
                                                  uint64_t* count,
                                                  RgnIncrementalReport*);
RGN_JAVA_API RgnStatus rgnIncrementalDelegateRelease(uint64_t, uint64_t id);
RGN_JAVA_API RgnStatus rgnIncrementalDelegateCancel(uint64_t, uint64_t id, RgnIncrementalReport*);

/* Borrowed during capture. Null fields explicitly select the integrated
 * registries. A nonnull descriptor and live, owning-thread handles are required.
 * Captured contexts and their plans retain the selected native registries. */
typedef struct RgnNavigationRegistries {
    const RgnSearchRegistry* search;
    const RgnIncrementalRegistry* repair;
} RgnNavigationRegistries;
RGN_JAVA_API RgnStatus rgnNavigationContextGroundWithRegistries(const RgnNavigationRegistries*,
                                                                const RgnGroundGeometryInput*,
                                                                const RgnGroundProfileSource*,
                                                                const RgnTriangle*,
                                                                uint64_t triangleCount,
                                                                RgnGroundSample,
                                                                void*,
                                                                const RgnNavigationContextLimits*,
                                                                RgnNavigationContext**,
                                                                RgnNavigationContextReport*);
RGN_JAVA_API RgnStatus rgnNavigationContextVolumeWithRegistries(const RgnNavigationRegistries*,
                                                                const RgnRevision*,
                                                                const RgnVolumeRegionInput*,
                                                                const RgnVolumeVariant*,
                                                                uint64_t variantCount,
                                                                RgnVolumeClassify,
                                                                void*,
                                                                const RgnNavigationContextLimits*,
                                                                RgnNavigationContext**,
                                                                RgnNavigationContextReport*);
RGN_JAVA_API RgnStatus
rgnNavigationContextCompositionWithRegistries(const RgnNavigationRegistries*,
                                              const RgnNavigationSourceComposition*,
                                              const RgnNavigationContextLimits*,
                                              RgnNavigationContext**,
                                              RgnNavigationContextReport*);

/* Additive repair roles. Keys/records are borrowed through assembly only.
 * maximumKeyBytes bounds ALL new repair key characters together; native setup
 * and resolution quotas still apply. Duplicate profile declarations are invalid. */
typedef struct RgnNavigationRepairLayers {
    const RgnNavigationRepairSelection *common, *profile;
    uint64_t maximumKeyBytes;
} RgnNavigationRepairLayers;
typedef struct RgnNavigationRepairOverride {
    RgnSearchKey strategy;
    uint64_t maximumScratchBytes, maximumChangedStates;
} RgnNavigationRepairOverride;
typedef struct RgnNavigationRepairProvenance {
    RgnRevision revision;
    uint32_t origin, reserved;
} RgnNavigationRepairProvenance;
RGN_JAVA_API RgnStatus
rgnNavigationProfileAssembleWithRepairLayers(const RgnNavigationProfileAssembly*,
                                             const RgnProfileMovementExtensions*,
                                             const RgnNavigationProfilePolicies*,
                                             const RgnNavigationProfileSearchKeys*,
                                             const RgnNavigationRepairLayers*,
                                             RgnNavigationProfile**,
                                             RgnNavigationCompositionReport*);
/* Static and repair choices are independent. Repair needs the external
 * Incremental section grant; STRATEGY alone never authorizes it. A duplicate
 * legacy incremental section is invalid. navigation supplies repairRevision. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileResolveSectionsWithStrategies(const RgnNavigationProfile*,
                                                  const RgnNavigationRequest*,
                                                  const RgnNavigationSections*,
                                                  const RgnMovementRequest*,
                                                  const RgnNavigationSectionLimits*,
                                                  const RgnSteeringChoice*,
                                                  uint32_t useFollowingProgram,
                                                  const RgnSearchKey* strategy,
                                                  const RgnNavigationRepairOverride*,
                                                  RgnNavigationProfile**,
                                                  RgnNavigationSectionReport*);
/* O(1) borrowed profile inspection. Unsupported/cleared if lineage is absent. */
RGN_JAVA_API RgnStatus rgnNavigationProfileInspectRepairChoice(const RgnNavigationProfile*,
                                                               RgnNavigationRepairProvenance*);

/* Immutable movement availability. Native PMR quotas bound NEW version payload;
 * conversionBytes bounds temporary descriptors. Shared inherited/host storage,
 * the fixed C handle and allocator metadata are separate, never a heap/RSS cap.
 * Inputs borrow through create. Inspected key/duration views borrow the handle.
 * All operations/reclamation are owner-thread and synchronous. */
typedef struct RgnMovementCatalogue RgnMovementCatalogue;
typedef struct RgnMovementTransfer {
    RgnVelocityInterval departureVelocity, arrivalVelocity, initialChange, terminalChange;
} RgnMovementTransfer;
typedef struct RgnMovementDescription {
    double maximumSpeed, maximumAcceleration, maximumRange, maximumDuration;
    double costPerSecond, fixedCost, maximumControlAcceleration;
    int32_t priority;
    uint32_t metric, contact, endpoints, hasMaximumControlAcceleration, poseFromWorld;
    const RgnMovementTransfer* transfer;
} RgnMovementDescription;
typedef struct RgnMovementDefinition {
    RgnRevision model;
    const RgnMovementDescription* description;
    const RgnMovementModel* hosted;
} RgnMovementDefinition;
typedef struct RgnMovementCatalogueRow {
    RgnSteeringKey key;
    RgnMovementDefinition definition;
    RgnMovementGeneration generation;
} RgnMovementCatalogueRow;
typedef struct RgnMovementCatalogueInput {
    const RgnMovementCatalogue* base;
    const RgnMovementCatalogueRow *entries, *replacements;
    uint64_t entryCount, replacementCount;
    RgnRevision revision;
    uint64_t maximumEntries, maximumKeyBytes, maximumDurations, maximumBytes, conversionBytes, work;
} RgnMovementCatalogueInput;
typedef struct RgnMovementCatalogueReport {
    RgnRevision revision;
    uint64_t entries, keyBytes, durations, sharedEntries, externalModels;
    uint64_t residentBytes, peakBytes, quotaControlBytes, nativeWork, work, conversionPeakBytes,
        handleBytes;
    RgnStatus status;
    uint32_t movementIssue;
} RgnMovementCatalogueReport;
typedef struct RgnMovementCatalogueEntry {
    RgnSteeringKey key;
    RgnRevision model;
    RgnMovementGeneration generation;
    uint32_t externalModel, reserved;
    RgnMovementDescription description;
    RgnMovementTransfer transfer;
} RgnMovementCatalogueEntry;
/* Entry/Find clear output before access. key/durations borrow the catalogue;
 * description.transfer, when present, points into that SAME output record.
 * Copying the record does not rebase this pointer. Report allocation counters
 * describe the native build attempt, including a failed handle publication. */
typedef struct RgnMovementProfileOverride {
    RgnMovementOverride values;
    const RgnMovementDefinition* definition;
} RgnMovementProfileOverride;
typedef struct RgnMovementCatalogueUse {
    const RgnMovementCatalogue* catalogue;
    const RgnMovementProfileOverride* overrides;
    uint64_t overrideCount, maximumSelectedDurations;
} RgnMovementCatalogueUse;
RGN_JAVA_API RgnStatus rgnMovementCatalogueCreate(const RgnMovementCatalogueInput*,
                                                  RgnMovementCatalogue**,
                                                  RgnMovementCatalogueReport*);
RGN_JAVA_API RgnStatus rgnMovementCatalogueShare(const RgnMovementCatalogue*,
                                                 RgnMovementCatalogue**);
RGN_JAVA_API RgnStatus rgnMovementCatalogueInspect(const RgnMovementCatalogue*,
                                                   RgnMovementCatalogueReport*);
/* O(1) metadata loan, no allocation/capture/actuation or algorithm grant.
 * Index uses the owned immutable directory. ABSENT means a native model with
 * no host stubs, UNSUPPORTED a host without a loan hook; invalid index is INVALID.
 * Host user/program/stubs still outlive every dependent. Owner-thread/non-reentrant. */
RGN_JAVA_API RgnStatus rgnMovementCatalogueBorrowModelCallbacks(const RgnMovementCatalogue*,
                                                                uint64_t index);
/* Only resolved model slots: primary configuration, then optional repair.
 * Same callback root may occur in multiple slots. Count/loan are O(1); callers
 * bound any enumeration separately. No original catalogue or Java input table.
 * Model slot order is stable until this immutable profile handle is destroyed. */
RGN_JAVA_API RgnStatus rgnNavigationProfileModelCount(const RgnNavigationProfile*, uint64_t* count);
RGN_JAVA_API RgnStatus rgnNavigationProfileBorrowModelCallbacks(const RgnNavigationProfile*,
                                                                uint64_t index);
RGN_JAVA_API RgnStatus rgnMovementCatalogueEntry(const RgnMovementCatalogue*,
                                                 uint64_t index,
                                                 RgnMovementCatalogueEntry*);
RGN_JAVA_API RgnStatus rgnMovementCatalogueFind(const RgnMovementCatalogue*,
                                                RgnSteeringKey,
                                                uint64_t maximumKeyBytes,
                                                RgnMovementCatalogueEntry*);
/* Capture only the selected model, not the directory/key/durations. Borrowed
   host program/callback lifetimes still apply after the catalogue is closed. */
RGN_JAVA_API RgnStatus rgnMovementCatalogueCaptureModel(const RgnMovementCatalogue*,
                                                        RgnSteeringKey,
                                                        uint64_t maximumKeyBytes,
                                                        uint64_t maximumHandleBytes,
                                                        RgnMovementModel**,
                                                        RgnMovementModelReport*);
RGN_JAVA_API RgnStatus rgnMovementCatalogueDestroy(RgnMovementCatalogue*);
/* Existing catalogue/extension lists must be absent with owned availability.
 * input.catalogue must match its revision. Selection is explicit, including empty.
 * Profile definition overrides are trusted setup, never request permissions. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileAssembleWithCatalogue(const RgnNavigationProfileAssembly*,
                                          const RgnProfileMovementExtensions*,
                                          const RgnNavigationProfilePolicies*,
                                          const RgnNavigationProfileSearchKeys*,
                                          const RgnNavigationRepairLayers*,
                                          const RgnMovementCatalogueUse*,
                                          RgnNavigationProfile**,
                                          RgnNavigationCompositionReport*);

/* Root snapshot statistics/provenance, without deriving a request snapshot. */
RGN_JAVA_API RgnStatus rgnNavigationProfileInspectMovements(const RgnNavigationProfile*,
                                                            RgnMovementConfigurationReport*);

/* Generic immutable destination table. The graph/callbacks borrow through build
 * only; published tables retain no graph, world or execution authority.
 * Counters are build-attempt requested payloads, excluding allocator/host/VM
 * metadata. Share/lookup/destroy use the existing destination-field handle. */
typedef struct RgnDestinationTableInput {
    RgnRevisableGraph graph;
    uint64_t destination;
    RgnSearchLimits limits;
    uint64_t work;
} RgnDestinationTableInput;
typedef struct RgnDestinationTableReport {
    RgnRevision graph;
    uint64_t destination, work, states;
    RgnSearchStatistics traversal;
    uint64_t residentBytes, peakBytes, quotaControlBytes, ownerBytes;
    RgnStatus status;
    uint32_t problem;
} RgnDestinationTableReport;
RGN_JAVA_API RgnStatus rgnDestinationTableBuild(const RgnDestinationTableInput*,
                                                RgnDestinationField**,
                                                RgnDestinationTableReport*);
RGN_JAVA_API RgnStatus rgnDestinationTableInspect(const RgnDestinationField*,
                                                  RgnDestinationTableReport*);

/* Advanced physical sources own their proposals. No resolved movement selection
 * is attached to this profile (not even an empty selection). Reuses the common
 * profile resolver, sections, permissions and repair. assembly catalogue and
 * selection pointers/counts, input.catalogue revision and movement policy grants
 * must be absent/zero. Existing assembly terminals keep their original rules. */
RGN_JAVA_API RgnStatus rgnNavigationProfileAssembleForSource(const RgnNavigationProfileAssembly*,
                                                             const RgnNavigationProfilePolicies*,
                                                             const RgnNavigationProfileSearchKeys*,
                                                             const RgnNavigationRepairLayers*,
                                                             RgnNavigationProfile**,
                                                             RgnNavigationCompositionReport*);

typedef struct RgnMovementNodeResult {
    uint32_t status, hasState;
    RgnState state;
} RgnMovementNodeResult;
typedef struct RgnMovementTransition {
    uint64_t from, target, action, model;
    RgnHostMovementRequest request;
} RgnMovementTransition;
typedef struct RgnMovementLookup {
    uint32_t status, hasTransition;
    RgnMovementTransition transition;
} RgnMovementLookup;
typedef RgnStatus (*RgnMovementSourceState)(void*,
                                            uint64_t token,
                                            uint64_t state,
                                            RgnMovementNodeResult*);
typedef RgnStatus (*RgnMovementSourceExpand)(void*,
                                             uint64_t token,
                                             uint64_t state,
                                             uint32_t* sourceStatus);
typedef RgnStatus (*RgnMovementSourceDescribe)(void*,
                                               uint64_t token,
                                               uint64_t action,
                                               RgnMovementLookup*);
typedef struct RgnMovementSourceCallbacks {
    void* user;
    RgnSearchRevision revision;
    RgnMovementSourceState state;
    RgnMovementSourceExpand expand;
    RgnMovementSourceDescribe describe;
    RgnGraphPresence presence;
    RgnMovementSourceExpand incoming;
    RgnSearchExhaustion exhaustion;
} RgnMovementSourceCallbacks;
/* Copies fixed descriptors; shares catalogue/models in their sorted key order.
 * transition.model is an index in THAT immutable catalogue version, not a model
 * ID or a profile-selected generation. No source graph/model copy, implicit
 * neighbors, catalogue duration filtering or new execution authority.
 * State IDs include all velocity/support/host state; describe must reproduce
 * expand/incoming under revision. Requests/states use the host's common frame.
 * All callbacks/userdata live through accepted context/dependent destruction.
 * Owner-thread, synchronous, non-reentrant. Required: revision/state/expand/
 * describe. Missing presence/incoming stays Unsupported; missing exhaustion
 * defaults to SourceReady for the declared finite problem. Metadata is coherent
 * and nonthrowing. SourceReady expansion means COMPLETE enumeration.
 * Tokens support existing rgnSearchRemaining/Consume/ScratchAllocate; their
 * scratch and sink expire at callback return. Stop after any Emit refusal.
 * Registries may be null to select both integrated roles. Existing capture
 * limits cover capture payload; inputBytes must cover the copied descriptors.
 * Catalogue/host/JDK/allocator payloads and shared-control metadata are separate.
 */
RGN_JAVA_API RgnStatus rgnNavigationContextSource(const RgnMovementSourceCallbacks*,
                                                  const RgnMovementCatalogue*,
                                                  uint64_t initial,
                                                  uint64_t terminal,
                                                  const RgnNavigationRegistries*,
                                                  const RgnNavigationContextLimits*,
                                                  RgnNavigationContext**,
                                                  RgnNavigationContextReport*);
RGN_JAVA_API RgnStatus rgnMovementSourceEmit(uint64_t token, const RgnMovementTransition*);

/* Geometry resources. Build callbacks are borrowed synchronously; consumers
 * retain the native immutable value, not these owner-thread handles.
 * Reentrant calls return before touching outputs; always check the return status.
 * Once required output pointers are present, other refusals initialize records/counts.
 * Detail zero means no typed result was produced. Shared accessible
 * payload is counted once at its geometry owner, not summed across contexts. */
enum {
    rgnGeometryFree = 0,
    rgnGeometryBlocked = 1,
    rgnGeometryMixed = 2,
    rgnGeometryUnknown = 3,
    rgnGeometryMixedUnknown = 4
};
enum {
    rgnMeshUnavailable = 0,
    rgnMeshBuilt = 1,
    rgnMeshEmpty = 2,
    rgnMeshInvalidInput = 3,
    rgnMeshInvalidSettings = 4,
    rgnMeshPrecisionLoss = 5,
    rgnMeshNumericRange = 6,
    rgnMeshWorkLimit = 7,
    rgnMeshCellLimit = 8,
    rgnMeshTemporaryMemoryLimit = 9,
    rgnMeshRetainedMemoryLimit = 10,
    rgnMeshAllocationFailure = 11,
    rgnMeshResourceFailure = 12,
    rgnMeshBackendFailure = 13,
    rgnMeshReentrant = 14
};
enum {
    rgnVolumeUnavailable = 0,
    rgnVolumeReady = 1,
    rgnVolumeOutside = 2,
    rgnVolumeInvalidInput = 3,
    rgnVolumeInvalidSettings = 4,
    rgnVolumeNumericRange = 5,
    rgnVolumeWorkLimit = 6,
    rgnVolumeCellLimit = 7,
    rgnVolumeTemporaryMemoryLimit = 8,
    rgnVolumeRetainedMemoryLimit = 9,
    rgnVolumeAllocationFailure = 10,
    rgnVolumeResourceFailure = 11,
    rgnVolumeCallbackFailure = 12,
    rgnVolumeStale = 13,
    rgnVolumeStopped = 14,
    rgnVolumeMissingData = 15,
    rgnVolumeUnsupported = 16
};
typedef struct RgnGroundMeshBuildInput {
    const RgnGroundGeometryInput* geometry;
    const RgnTriangle* triangles;
    uint64_t triangleCount, work, inputBytes;
    const RgnGroundMesh* resident;
    /* 0: ordinary build (no resident); 1: retain/try the native reuse witness.
     * A nonmatching hint builds once under this same grant; inspect topologyReused. */
    uint32_t topologyReuse, reserved;
} RgnGroundMeshBuildInput;
typedef struct RgnGroundMeshStatistics {
    uint64_t work, peakTemporaryBytes, retainedBytes, peakRetainedBytes, controlBytes;
    int32_t cellsX, cellsZ, heightVoxels, radiusVoxels, climbVoxels;
    uint32_t topologyReused;
} RgnGroundMeshStatistics;
typedef struct RgnGroundMeshBuildReport {
    uint32_t status, detail;
    uint64_t work;
    RgnGroundMeshStatistics statistics;
    uint64_t conversionBytes, transportControlBytes;
} RgnGroundMeshBuildReport;
typedef struct RgnGroundMeshSettings {
    double cellSize, cellHeight, bodyHeight, bodyRadius, climb, inputError;
    float slopeDegrees, contourErrorCells;
    int32_t edgeLengthCells, minimumRegionCells, mergeRegionCells, verticesPerPolygon;
} RgnGroundMeshSettings;
RGN_JAVA_API RgnStatus rgnGroundSettingsValid(const RgnGroundMeshSettings*, uint32_t*);
typedef struct RgnGroundMeshInfo {
    RgnRevision revision;
    RgnVec3 origin;
    uint32_t up, reserved;
    RgnGroundMeshSettings settings;
    RgnGroundMeshStatistics statistics;
    uint64_t vertices, polygons, corners;
} RgnGroundMeshInfo;
typedef struct RgnGroundPolygon {
    uint64_t firstCorner, cornerCount;
    RgnVec3 center;
} RgnGroundPolygon;
typedef struct RgnGroundCorner {
    uint32_t vertex, neighbor, hasNeighbor, reserved;
} RgnGroundCorner;
enum {
    rgnMeshImportUnavailable = 0,
    rgnMeshImportImported,
    rgnMeshImportEmpty,
    rgnMeshImportInvalidInput,
    rgnMeshImportInvalidSettings,
    rgnMeshImportPrecisionLoss,
    rgnMeshImportNumericRange,
    rgnMeshImportWorkLimit,
    rgnMeshImportVertexLimit,
    rgnMeshImportPolygonLimit,
    rgnMeshImportCornerLimit,
    rgnMeshImportRetainedMemoryLimit,
    rgnMeshImportAllocationFailure,
    rgnMeshImportResourceFailure
};
enum {
    rgnMeshImportIssueNone = 0,
    rgnMeshImportIssueRevision,
    rgnMeshImportIssueFrame,
    rgnMeshImportIssueSettings,
    rgnMeshImportIssueVertex,
    rgnMeshImportIssuePolygon,
    rgnMeshImportIssueCorner,
    rgnMeshImportIssueEdge
};
typedef struct RgnGroundMeshImportInput {
    RgnRevision revision;
    RgnVec3 origin;
    uint32_t up, reserved;
    const RgnGroundMeshSettings* settings;
    const RgnVec3* vertices;
    const RgnGroundPolygon* polygons;
    const RgnGroundCorner* corners;
    uint64_t vertexCount, polygonCount, cornerCount;
    uint64_t work, inputBytes, retainedBytes, maximumVertices, maximumPolygons, maximumCorners;
} RgnGroundMeshImportInput;
typedef struct RgnGroundMeshImportReport {
    uint32_t status, detail, issue, hasElement;
    uint64_t element, work, retainedBytes, peakRetainedBytes, controlBytes, conversionBytes,
        transportControlBytes;
} RgnGroundMeshImportReport;
/* Input tables borrowed during this call. Native structural validation/copy only,
 * no Recast, index rewrite, convexity/manifold or body clearance certificate. */
RGN_JAVA_API RgnStatus rgnGroundMeshImport(const RgnGroundMeshImportInput*,
                                           RgnGroundMesh**,
                                           RgnGroundMeshImportReport*);
typedef struct RgnVolumeBuildInput {
    RgnRevision revision;
    RgnVec3 origin;
    RgnBounds localBounds;
    uint32_t maximumDepth, reserved;
    uint64_t temporaryBytes, retainedBytes, cells, work;
} RgnVolumeBuildInput;
typedef struct RgnVolumeStatistics {
    uint64_t work, classifications, cells, branches, leaves, freeLeaves, blockedLeaves, mixedLeaves,
        unknownLeaves, peakTemporaryBytes, retainedBytes, peakRetainedBytes, controlBytes,
        descriptorBytes;
    uint32_t deepestLeaf, reserved;
} RgnVolumeStatistics;
typedef struct RgnVolumeBuildReport {
    uint32_t status, detail;
    uint64_t work;
    RgnVolumeStatistics statistics;
    uint64_t transportControlBytes;
} RgnVolumeBuildReport;
typedef struct RgnVolumeInfo {
    RgnRevision revision;
    RgnVec3 origin;
    RgnBounds localBounds;
    uint32_t maximumDepth, fullyKnown;
    RgnVolumeStatistics statistics;
    uint32_t storageKind, reserved;
    uint64_t declaredExternalBytes;
} RgnVolumeInfo;
enum {
    rgnVolumeStorageNative = 0,
    rgnVolumeStorageExternal = 1
};
/* Cell identities are meaningful only under their source revision. */
typedef struct RgnVolumeCellRef {
    RgnRevision revision;
    uint32_t value, reserved;
} RgnVolumeCellRef;
typedef struct RgnVolumeCell {
    RgnVolumeCellRef reference;
    RgnBounds bounds;
    uint32_t region, depth, leaf, reserved;
} RgnVolumeCell;
typedef struct RgnVolumeQueryLimits {
    uint64_t work, scratchBytes;
} RgnVolumeQueryLimits;
typedef struct RgnVolumeQueryReport {
    RgnRevision revision;
    uint32_t status, detail;
    uint64_t work, peakTemporaryBytes, visitedCells, offeredCells;
    uint32_t callbackStatus, reserved;
} RgnVolumeQueryReport;
typedef struct RgnVolumeCellResult {
    RgnVolumeQueryReport report;
    RgnVolumeCell cell;
    uint32_t hasCell, reserved;
} RgnVolumeCellResult;
typedef struct RgnVolumeRegionResult {
    RgnVolumeQueryReport report;
    uint32_t region, hasRegion;
} RgnVolumeRegionResult;
/* READY continues; CANCELLED stops; WORK_LIMIT refuses callback work.
 * Other statuses are callback failures. Native STOPPED and callbackStatus
 * distinguish these callback refusals from a native traversal budget refusal.
 * Cell is borrowed only during this call. Work is cooperative/cumulative. */
typedef RgnStatus (*RgnVolumeCellVisitor)(void*,
                                          const RgnVolumeCell*,
                                          uint64_t available,
                                          uint64_t* work);
/* Callback-local result. For locate/cell: region=0, READY requires hasCell=1.
 * For classify: hasCell=0 and cell all-zero; region meaningful only on READY.
 * For visit: hasCell/region/cell zero; offers use rgnVolumeHostOffer instead.
 * Non-READY has no cell/region. visitedCells is producer-declared, not measured work. */
typedef struct RgnVolumeHostResult {
    uint32_t detail, hasCell, region, reserved;
    RgnVolumeCell cell;
    uint64_t visitedCells;
} RgnVolumeHostResult;
typedef RgnRevision (*RgnVolumeHostRevision)(void*);
typedef RgnStatus (*RgnVolumeHostLocate)(void*,
                                         uint64_t token,
                                         const RgnVec3*,
                                         RgnVolumeHostResult*);
typedef RgnStatus (*RgnVolumeHostCell)(void*, uint64_t token, uint32_t id, RgnVolumeHostResult*);
typedef RgnStatus (*RgnVolumeHostRegionQuery)(void*,
                                              uint64_t token,
                                              const RgnBounds*,
                                              RgnVolumeHostResult*);
/* Confined producer keeps user/stubs alive until Destroy succeeds. External
 * Destroy refuses while captured. Metadata immutable under revision. Input
 * statistics: geometry counts declared, build/work/allocation fields zero.
 * storageKind=External. No global arena, tree copy or implicit SVO build. */
typedef struct RgnVolumeHostDefinition {
    RgnVolumeInfo metadata;
    uint64_t maximumScratchBytes;
    void* user;
    RgnVolumeHostRevision revision;
    RgnVolumeHostLocate locate;
    RgnVolumeHostCell cell;
    RgnVolumeHostRegionQuery classify, visit;
} RgnVolumeHostDefinition;
RGN_JAVA_API RgnStatus rgnVolumeHostCreate(const RgnVolumeHostDefinition*,
                                           uint64_t maximumControlBytes,
                                           RgnVolume**,
                                           uint64_t* controlBytes);
/* Same borrowed tokens as SearchRemaining/Consume/ScratchAllocate. A false
 * sink is latched STOPPED; it cannot be converted into a successful visit. */
RGN_JAVA_API RgnStatus rgnVolumeHostOffer(uint64_t token, const RgnVolumeCell*);
struct RgnVolumeSourceLimits {
    uint64_t bytes, scratchBytes, proposalsPerState;
};
RGN_JAVA_API RgnStatus rgnGroundMeshBuild(const RgnGroundMeshBuildInput*,
                                          RgnGroundMesh**,
                                          RgnGroundMeshBuildReport*);
RGN_JAVA_API RgnStatus rgnGroundMeshInspect(const RgnGroundMesh*, RgnGroundMeshInfo*);
/* Pages copy min(capacity, size-first) elements. All work is checked first;
 * written=0 on refusal after the reentrant fence, elements untouched.
 * No allocation/cached cursor; caller output/callback/allocator costs are separate. */
RGN_JAVA_API RgnStatus rgnGroundMeshVertices(const RgnGroundMesh*,
                                             uint64_t first,
                                             RgnVec3*,
                                             uint64_t capacity,
                                             uint64_t work,
                                             uint64_t* written);
RGN_JAVA_API RgnStatus rgnGroundMeshPolygons(const RgnGroundMesh*,
                                             uint64_t first,
                                             RgnGroundPolygon*,
                                             uint64_t capacity,
                                             uint64_t work,
                                             uint64_t* written);
RGN_JAVA_API RgnStatus rgnGroundMeshCorners(const RgnGroundMesh*,
                                            uint64_t first,
                                            RgnGroundCorner*,
                                            uint64_t capacity,
                                            uint64_t work,
                                            uint64_t* written);
RGN_JAVA_API RgnStatus rgnGroundMeshDestroy(RgnGroundMesh*);
RGN_JAVA_API RgnStatus rgnVolumeBuild(
    const RgnVolumeBuildInput*, RgnVolumeClassify, void*, RgnVolume**, RgnVolumeBuildReport*);
RGN_JAVA_API RgnStatus rgnVolumeInspect(const RgnVolume*, RgnVolumeInfo*);
RGN_JAVA_API RgnStatus rgnVolumeLocate(const RgnVolume*,
                                       RgnVec3 local,
                                       const RgnVolumeQueryLimits*,
                                       RgnVolumeCellResult*);
RGN_JAVA_API RgnStatus rgnVolumeCellRead(const RgnVolume*,
                                         const RgnVolumeCellRef*,
                                         const RgnVolumeQueryLimits*,
                                         RgnVolumeCellResult*);
RGN_JAVA_API RgnStatus rgnVolumeClassifyRegion(const RgnVolume*,
                                               const RgnBounds* local,
                                               const RgnVolumeQueryLimits*,
                                               RgnVolumeRegionResult*);
RGN_JAVA_API RgnStatus rgnVolumeVisit(const RgnVolume*,
                                      const RgnBounds* local,
                                      const RgnVolumeQueryLimits*,
                                      RgnVolumeCellVisitor,
                                      void*,
                                      RgnVolumeQueryReport*);
RGN_JAVA_API RgnStatus rgnVolumeDestroy(RgnVolume*);
RGN_JAVA_API RgnStatus rgnNavigationContextGroundMesh(const RgnGroundMesh*,
                                                      const RgnGroundProfileSource*,
                                                      RgnGroundSample,
                                                      void*,
                                                      const RgnNavigationRegistries*,
                                                      const RgnNavigationContextLimits*,
                                                      RgnNavigationContext**,
                                                      RgnNavigationContextReport*);
RGN_JAVA_API RgnStatus rgnNavigationContextVolumeResource(const RgnVolume*,
                                                          const RgnVolumeSourceLimits*,
                                                          const RgnVolumeVariant*,
                                                          uint64_t variantCount,
                                                          const RgnNavigationRegistries*,
                                                          const RgnNavigationContextLimits*,
                                                          RgnNavigationContext**,
                                                          RgnNavigationContextReport*);

#ifdef __cplusplus
}
#endif
