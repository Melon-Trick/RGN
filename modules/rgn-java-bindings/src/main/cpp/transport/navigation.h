// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../support/wire_records.h"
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
    rgnAbiCurrent = 72
};

typedef struct RgnPlan RgnPlan;

typedef struct RgnNavigationStop RgnNavigationStop;
typedef struct RgnNavigationProfile RgnNavigationProfile;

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
typedef struct RgnGroundSessionInput {
    RgnGroundInput ground;
    RgnRevision source, graph;
    uint64_t searchScratchBytes, changedStates;
} RgnGroundSessionInput;
typedef struct RgnVolumeSessionInput {
    RgnVolumeInput volume;
    RgnRevision source, graph;
    uint64_t searchScratchBytes, changedStates;
} RgnVolumeSessionInput;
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
    rgnSmoothNaturalCubic = 4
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
typedef struct RgnSessionChange {
    RgnRevision source, fromGraph, toGraph, request, world;
    uint64_t work, inputBytes;
} RgnSessionChange;
typedef struct RgnRepairReport {
    RgnSessionReport session;
    uint64_t updateWork;
    uint32_t disposition, committed;
} RgnRepairReport;
typedef struct RgnSessionCanonicalRange {
    RgnRevision source;
    uint64_t states;
} RgnSessionCanonicalRange;
typedef RgnStatus (*RgnValidateGroundAnchor)(
    void* user, uint64_t body, const RgnState* state, uint64_t available, uint64_t* work);
enum {
    rgnVolumeFree = 0,
    rgnVolumeBlocked = 1,
    rgnVolumeMixed = 2,
    rgnVolumeUnknown = 3,
    rgnVolumeMixedUnknown = 4
};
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
/* Domain-independent resolved profile. Geometry, source options and callbacks
   belong to each open. Input arrays are borrowed through create only. A zero
   acceleration presence flag delegates that bound to the host's validator. */
RGN_JAVA_API RgnStatus rgnNavigationProfileDestroy(RgnNavigationProfile* profile);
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
// Publish a newer revision of the same live world once the live callback's
// data reflect it. This neither adopts a planning snapshot nor repairs a plan.
RGN_JAVA_API RgnStatus rgnSessionPublishWorld(RgnPlan* plan, RgnRevision revision);
// IDs belong to change.source. List both endpoints of every affected arc;
// an explicit bounded conservative superset is permitted. The input list
// is borrowed for this call. Only committed changes retain the snapshot and
// grant; if refused the old snapshot remains retained. A committed terminal
// disposition is still committed. Current-world observation is separate.
RGN_JAVA_API RgnStatus rgnSessionRepair(RgnPlan* plan,
                                        const RgnSessionChange* change,
                                        const uint64_t* changed,
                                        uint64_t changedCount,
                                        RgnValidatePhase validate,
                                        void* user,
                                        RgnRepairReport* report);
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
typedef struct RgnSessionAdmissionReport {
    RgnExecutionReport execution;
    uint32_t committed, hasExecution;
} RgnSessionAdmissionReport;
typedef struct RgnReferenceSample {
    RgnVec3 position, velocity, acceleration;
    uint64_t hostState;
} RgnReferenceSample;
typedef struct RgnExecutionSamples {
    RgnReferenceSample begin, end;
    uint64_t work;
} RgnExecutionSamples;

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
typedef struct RgnFollowingAvoidanceSettings {
    double trackingError;
    uint64_t maximumNeighbors;
    uint32_t maximumSubdivision, reserved;
} RgnFollowingAvoidanceSettings;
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
    rgnProfileRequestAll = 2047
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
/* Limits for reading typed sections during profile assembly. Table payload
   bytes are bounded separately by the assembly inputs. */
typedef struct RgnNavigationResolutionLimits {
    uint64_t work, maximumStrategyKeyBytes, movementEntries, movementKeyBytes;
    uint64_t movementDurations, followingCandidates;
} RgnNavigationResolutionLimits;
typedef struct RgnMovementRequestPolicy {
    uint32_t selection, objective, generation, reserved;
} RgnMovementRequestPolicy;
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
    uint64_t maximumFollowingCandidates, maximumFollowingBytes;
} RgnNavigationProfileAssembly;

typedef struct RgnVelocityInterval {
    double minimum, maximum;
} RgnVelocityInterval;
typedef struct RgnProfileGravityTransfer {
    uint64_t catalogueIndex;
    RgnVelocityInterval departureVelocity, arrivalVelocity, initialChange, terminalChange;
} RgnProfileGravityTransfer;

typedef struct RgnProfileGravityTable {
    /* Transfers are ordered by catalogueIndex. Velocities and changes are signed
       opposite gravity. The table consumes inputBytes and one setup credit per entry. */
    const RgnProfileGravityTransfer* transfers;
    uint64_t transferCount;
} RgnProfileGravityTable;
enum {
    rgnRoutingGround = 1,
    rgnRoutingVolume = 2,
    rgnRoutingBoth = 3
};
/* Zero leaves the corresponding layer unspecified. Other values are one of
   the three declared nonempty provider sets. */
typedef struct RgnNavigationProfilePolicies {
    uint32_t commonDomains, profileDomains, reserved;
} RgnNavigationProfilePolicies;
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
RGN_JAVA_API RgnStatus rgnExecutionAcknowledge(RgnPlan* plan,
                                               const RgnExecutionReceipt* receipt,
                                               RgnExecutionReport* report);
RGN_JAVA_API RgnStatus rgnExecutionInterrupt(RgnPlan* plan, RgnExecutionReport* report);
// References for the pending advance only. Charges the explicit host grant,
// with the configured sampling byte ceiling. No effect or receipt is produced.
RGN_JAVA_API RgnStatus rgnExecutionSample(RgnPlan* plan,
                                          uint64_t sequence,
                                          const RgnRevision* currentSource,
                                          uint64_t maximumWork,
                                          RgnExecutionSamples* samples);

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
typedef struct RgnVolumeSourceLimits RgnVolumeSourceLimits;
/* Geometry construction uses the context's cumulative work/input grant. */
typedef struct RgnGroundMeshSource {
    const RgnGroundGeometryInput* build;
    const RgnTriangle* triangles;
    uint64_t triangleCount;
} RgnGroundMeshSource;
typedef struct RgnVolumeGeometryInput {
    RgnRevision revision;
    RgnVec3 origin;
    RgnBounds localBounds;
    uint32_t maximumDepth, reserved;
    uint64_t temporaryBytes, retainedBytes, cells;
} RgnVolumeGeometryInput;
typedef struct RgnVolumeGeometrySource {
    const RgnVolumeGeometryInput* build;
    RgnVolumeClassify classify;
    void* user;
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
typedef struct RgnSearchKey {
    const char* data;
    uint64_t bytes;
} RgnSearchKey;
/* Pure strategy values in explicit common/profile roles. Their corresponding
 * section descriptor supplies the key cap; no registry/callback is retained. */
typedef struct RgnNavigationProfileSearchKeys {
    const RgnSearchKey* common;
    const RgnSearchKey* profile;
} RgnNavigationProfileSearchKeys;

/* Gravity transfers, domain policies and search keys are optional. Keys and legacy
 * enum strategy are exclusive within each section. Requests still need the
 * external STRATEGY grant. */
RGN_JAVA_API RgnStatus
rgnNavigationProfileAssembleWithSearchKeys(const RgnNavigationProfileAssembly* assembly,
                                           const RgnProfileGravityTable* gravity,
                                           const RgnNavigationProfilePolicies* inputPolicies,
                                           const RgnNavigationProfileSearchKeys* searchKeys,
                                           RgnNavigationProfile** profile,
                                           RgnNavigationCompositionReport* report);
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
RGN_JAVA_API RgnStatus rgnNavigationContextComposition(const RgnNavigationSourceComposition*,
                                                       const RgnNavigationContextLimits*,
                                                       RgnNavigationContext**,
                                                       RgnNavigationContextReport*);

/* Immutable movement availability. Native PMR quotas bound NEW version payload;
 * conversionBytes bounds temporary descriptors. Shared inherited/host storage,
 * the fixed C handle and allocator metadata are separate, never a heap/RSS cap.
 * Inputs borrow through create. Inspected key/duration views borrow the handle.
 * All operations/reclamation are owner-thread and synchronous. */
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
struct RgnVolumeSourceLimits {
    uint64_t bytes, scratchBytes, proposalsPerState;
};
#ifdef __cplusplus
}
#endif
