// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "wire_records.h"

// Private compatibility footprints for JNI steering limits and reports.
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
    uint32_t support, presentBounds;
    double maximumSpeed, maximumTargetDistance;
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
