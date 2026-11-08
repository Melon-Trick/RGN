// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void require(int value, const char* message) {
    if (!value) {
        fprintf(stderr, "%s\n", message);
        exit(1);
    }
}
static RgnSteeringKey key(const char* value) {
    return (RgnSteeringKey){value, strlen(value)};
}
static int near(RgnVec3 value, double x, double y, double z) {
    const double tolerance = 1e-11;
    return fabs(value.x - x) < tolerance && fabs(value.y - y) < tolerance
           && fabs(value.z - z) < tolerance;
}

static void conditional(RgnSteeringInput input) {
    RgnSteeringCondition condition = {rgnSteeringSupportAbsent, 0, 0};
    RgnSteeringExtendedComposition choices[] = {
        {.axes = {.target = {{4, 0, 0}, NULL}}, .linear = key("rgn.seek")},
        {.linear = key("test.unknown")},
    };
    RgnSteeringSelection selection = {&condition, choices, 1, 2, 1};
    RgnSteeringSelectionReport report;
    require(rgnSteeringComposeSelection(&input, &selection, &report) == rgnReady && report.hasBranch
                && report.branch == 0 && report.selected.preference.hasVelocity,
            "only the matching branch is decoded and evaluated");
    selection.maximumConditions = 0;
    require(rgnSteeringComposeSelection(&input, &selection, &report) == rgnMemoryLimit
                && report.selected.preference.issue == rgnSteeringTermLimit && !report.hasBranch
                && report.selected.preference.work == 0,
            "condition quota refuses before conversion");
    selection.maximumConditions = 1;
    selection.choiceCount = 1;
    require(rgnSteeringComposeSelection(&input, &selection, &report) == rgnInvalid
                && !report.hasBranch && !report.selected.preference.hasVelocity,
            "malformed selection clears output");
    RgnSteeringGuardNode nodes[] = {
        {.parent = 0, .end = 4, .kind = rgnSteeringGuardAny},
        {.parent = 0, .end = 2, .predicate = {rgnSteeringSupportAbsent, 0, 0}},
        {.parent = 0, .end = 4, .kind = rgnSteeringGuardNot},
        {.parent = 2, .end = 4, .predicate = {rgnSteeringSupportAny, 1, 1}},
    };
    RgnSteeringGuardSelection guards = {nodes, choices, 4, 2, 1, 4, 3};
    require(rgnSteeringComposeGuardSelection(&input, &guards, &report) == rgnReady
                && report.hasBranch && report.branch == 0 && report.selected.preference.hasVelocity,
            "guard selection uses the existing preference owner");
    nodes[3].parent = 0;
    require(rgnSteeringComposeGuardSelection(&input, &guards, &report) == rgnInvalid
                && !report.hasBranch && !report.selected.preference.hasVelocity,
            "skipped operand still needs a valid tree");
    nodes[3].parent = 2;
    guards.maximumDepth = 2;
    require(rgnSteeringComposeGuardSelection(&input, &guards, &report) == rgnMemoryLimit
                && !report.hasBranch && report.selected.preference.issue == rgnSteeringTermLimit,
            "guard depth is bounded before evaluating");
    guards.maximumDepth = 3;
    input.work = 9;
    require(rgnSteeringComposeGuardSelection(&input, &guards, &report) == rgnWorkLimit
                && !report.hasBranch && report.selected.preference.work == 9,
            "conversion, validation and evaluation share work");
}

static void springModes(RgnSteeringInput input) {
    RgnSteeringTargetMotion motion = {
        .frame = {1, 1}, .observation = {2, 1}, .sampledAt = 2, .validUntil = 2};
    const RgnSteeringTarget target = {{3, 0, 0}, &motion};
    const RgnSteeringExtendedComposition choices[] = {
        {.axes = {.target = target}, .linear = key("rgn.spring")},
        {.axes = {.target = target, .radial = key("rgn.elastic-follow")}}};
    const RgnSteeringTerm term = {key("rgn.spring"), target, 1};
    const double distance = 2;
    const RgnSteeringCondition condition = {rgnSteeringSupportPresent, 0, 0};
    const RgnSteeringSelection selection = {&condition, choices, 1, 2, 1};
    const RgnSteeringGuardNode node = {.end = 1, .predicate = condition};
    const RgnSteeringGuardSelection guards = {&node, choices, 1, 2, 1, 1, 1};
    RgnSteeringSpringRequest request = {.composition = choices, .settings = {4, 4, .5, &distance}};
    RgnSteeringReport weighted;
    RgnSteeringSelectionReport report;
    require(rgnSteeringEvaluateWithSpring(&input, &term, 1, &request.settings, &weighted)
                    == rgnReady
                && weighted.hasVelocity && near(weighted.velocity, 3 / 2.125, 0, 0),
            "weighted spring matches the implicit native preference");
    require(rgnSteeringComposeWithSpring(&input, &request, &report) == rgnReady && !report.hasBranch
                && near(report.selected.preference.velocity, weighted.velocity.x, 0, 0),
            "direct composition uses the same spring gains");
    request.composition = NULL;
    request.selection = &selection;
    require(rgnSteeringComposeWithSpring(&input, &request, &report) == rgnReady && report.hasBranch
                && report.branch == 1 && near(report.selected.preference.velocity, 1 / 2.125, 0, 0),
            "ordinary selection keeps the original choice stride");
    request.selection = NULL;
    request.guards = &guards;
    require(rgnSteeringComposeWithSpring(&input, &request, &report) == rgnReady && report.hasBranch
                && report.branch == 1 && near(report.selected.preference.velocity, 1 / 2.125, 0, 0),
            "guard selection shares the same spring settings");
    input.interval = 1;
    require(rgnSteeringComposeWithSpring(&input, &request, &report) == rgnInvalid
                && report.selected.preference.issue == rgnSteeringIncompatibleInterval
                && report.hasBranch && !report.selected.preference.hasVelocity,
            "selected branch preserves the interval refusal");
    input.interval = .25;
    request.settings.damping = -1;
    require(rgnSteeringComposeWithSpring(&input, &request, &report) == rgnInvalid
                && report.selected.preference.issue == rgnSteeringInvalidSettings
                && !report.selected.preference.hasVelocity,
            "invalid gain is rejected by the native configuration");
    request.settings.damping = 4;
    request.selection = &selection;
    require(rgnSteeringComposeWithSpring(&input, &request, &report) == rgnInvalid
                && !report.hasBranch && !report.selected.preference.hasVelocity,
            "multiple intent kinds cannot publish a partial preference");
}

static void extendedDrive(RgnSteeringInput input) {
    const RgnVec3 up = {0, 1, 0};
    const RgnSteeringFacingObservation observed = {
        .forward = {0, 0, 1}, .epoch = *input.epoch, .upHint = &up};
    RgnSteeringFacing facing = {.strategy = key("rgn.face-target"), .observed = &observed};
    RgnSteeringDrive drive = {
        .strategy = key("rgn.coast"), .epoch = *input.epoch, .kind = rgnSteeringDriveCoast};
    RgnSteeringExtendedComposition request = {
        .axes = {.target = {{4, 0, 0}, NULL}, .facing = &facing}, .drive = &drive};
    RgnSteeringExtendedReport report;
    require(rgnSteeringComposeExtended(&input, &request, &report) == rgnReady
                && report.passiveTranslation && !report.preference.hasVelocity
                && near(report.preference.angularVelocity, 0, atan(1.), 0),
            "passive translation preserves independent facing");
    const double rest = 0;
    request.terminalSpeedLimit = &rest;
    drive = (RgnSteeringDrive){.strategy = key("rgn.move-velocity"),
                               .epoch = *input.epoch,
                               .kind = rgnSteeringDriveVelocity,
                               .value.velocity = {8, 0, 0}};
    input.maximumAcceleration = 4;
    input.observed.velocity.x = 4;
    require(rgnSteeringComposeExtended(&input, &request, &report) == rgnReady
                && !report.passiveTranslation && report.hasTerminalSpeedLimit
                && report.terminalSpeedLimit == 0 && near(report.preference.velocity, 3, 0, 0),
            "terminal limit remains distinct from the reachable preference");
    drive.kind = UINT32_MAX;
    require(rgnSteeringComposeExtended(&input, &request, &report) == rgnInvalid
                && !report.preference.hasAngularVelocity && !report.hasTerminalSpeedLimit
                && !report.passiveTranslation,
            "unknown union discriminant clears the full output");
    drive.kind = rgnSteeringDriveVelocity;
    drive.epoch.time -= .25;
    require(rgnSteeringComposeExtended(&input, &request, &report) == rgnStale
                && report.preference.issue == rgnSteeringStaleTarget,
            "drive epoch is checked by the kernel");
    drive.epoch = *input.epoch;
    input.work = request.axes.facing->strategy.bytes + drive.strategy.bytes;
    require(rgnSteeringComposeExtended(&input, &request, &report) == rgnWorkLimit
                && report.preference.work == input.work && !report.preference.hasVelocity,
            "extended keys and native calculation share the work grant");
}

static void extendedNormalAndFacing(RgnSteeringInput input) {
    const RgnVec3 up = {0, 1, 0};
    const RgnSteeringFacingObservation observed = {
        .forward = {0, 0, 1}, .epoch = *input.epoch, .upHint = &up};
    const RgnSteeringFacingObservation attitude = {
        .forward = {1, 0, 0}, .epoch = *input.epoch, .upHint = &up};
    RgnSteeringFacing facing = {.strategy = key("rgn.align-orientation"), .observed = &observed};
    const RgnSteeringNormalVelocity normal = {{0, -3, -4}, -5, *input.epoch};
    RgnSteeringExtendedComposition request = {
        .axes.facing = &facing, .normalVelocity = &normal, .attitudeTarget = &attitude};
    RgnSteeringExtendedReport report;
    input.observed.velocity.x = 2;
    require(rgnSteeringComposeExtended(&input, &request, &report) == rgnReady
                && near(report.preference.velocity, 2, 3, 4)
                && near(report.preference.angularVelocity, 0, atan(1.), 0),
            "normal rate preserves tangent and composes with full attitude");
    const RgnSteeringPlaneCorrection plane = {.strategy = key("rgn.maintain-plane"),
                                              .normal = {0, 1, 0},
                                              .signedDistance = 2,
                                              .epoch = *input.epoch};
    const double response = 2;
    request.normal = &plane;
    request.planeResponseTime = &response;
    require(rgnSteeringComposeExtended(&input, &request, &report) == rgnInvalid
                && report.preference.issue == rgnSteeringIncompatibleAxis,
            "normal distance and normal velocity cannot both own the axis");
    const RgnSteeringAngularVelocity rate = {{0, 2, 0}, *input.epoch};
    request.normalVelocity = NULL;
    request.attitudeTarget = NULL;
    request.angularVelocityTarget = &rate;
    facing.strategy = key("rgn.match-angular-velocity");
    require(rgnSteeringComposeExtended(&input, &request, &report) == rgnReady
                && near(report.preference.velocity, 2, 1, 0)
                && near(report.preference.angularVelocity, 0, 2, 0),
            "plane feedback and independent angular rate");
}

static void extendedOrbit(RgnSteeringInput input) {
    const RgnVec3 up = {0, 1, 0};
    const RgnSteeringRangeSettings range = {0, 4, 8, 2};
    const double planeResponse = 1, tangentialSpeed = 3;
    const RgnSteeringRadiusProgram radius = {*input.epoch, 4, 4, 6};
    RgnSteeringExtendedComposition request = {.linear = key("rgn.orbit"),
                                              .linearPlaneNormal = &up,
                                              .radiusProgram = &radius,
                                              .planeResponseTime = &planeResponse};
    RgnSteeringExtendedReport report;
    input.range = &range;
    input.tangentialSpeed = &tangentialSpeed;
    input.observed.position.x = 4;
    require(rgnSteeringComposeExtended(&input, &request, &report) == rgnReady
                && near(report.preference.velocity, 1, 0, 3)
                && report.preference.conversionPeakBytes == 0,
            "radius schedule adds radial feedforward with fixed conversion storage");
    const RgnVec3 localUp = {0, 0, 1};
    const RgnSteeringEllipse ellipse = {{1, 0, 0}, 8, 2};
    RgnSteeringFrame frame = {.origin = {6, 4, 2},
                              .forward = {0, 0, 1},
                              .upHint = {0, 1, 0},
                              .linearVelocity = {.25, .5, .75},
                              .angularVelocity = {0, .25, 0},
                              .epoch = *input.epoch,
                              .observation = {7, 1}};
    request.linear = key("rgn.elliptic-orbit");
    request.radiusProgram = NULL;
    request.linearPlaneNormal = &localUp;
    request.ellipse = &ellipse;
    request.orbitFrame = &frame;
    input.observed.position = (RgnVec3){6, 4, 10};
    require(rgnSteeringComposeExtended(&input, &request, &report) == rgnReady
                && near(report.preference.velocity, -.75, .5, .75),
            "local ellipse uses rotating frame and linear drift");
    frame.epoch.time -= .25;
    require(rgnSteeringComposeExtended(&input, &request, &report) == rgnStale
                && report.preference.issue == rgnSteeringStaleTarget,
            "moving-frame orbit refuses a stale observation");
}

static void targetPrediction(void) {
    const RgnVec3 origin = {0};
    const RgnSteeringEpoch epoch = {{1, 1}, 2};
    RgnSteeringTargetMotion motion = {.velocity = {2, 0, -1},
                                      .frame = {1, 1},
                                      .observation = {42, 1},
                                      .sampledAt = 1.5,
                                      .validUntil = 3};
    const RgnSteeringTarget target = {{1, 2, 3}, &motion};
    const RgnSteeringLead lead = {{0, 4, 0}, .5, 2.5};
    const double maximumAcceleration = 4;
    const RgnSteeringPredictionSettings settings = {1, &maximumAcceleration};
    RgnSteeringLeadReport prediction;
    require(rgnSteeringPredictLead(&target, &epoch, &lead, &settings, 1, &prediction) == rgnReady
                && prediction.diagnostics.hasTarget && prediction.diagnostics.work == 1
                && near(prediction.position, 3, 4, 2) && near(prediction.velocity, 2, 4, -1),
            "lead owns predicted position and velocity");
    motion.velocity = (RgnVec3){1, 0, 0};
    RgnSteeringInterceptionReport interception;
    const RgnSteeringTarget moving = {{3, 0, 0}, &motion};
    require(rgnSteeringPredictInterception(&origin, &moving, &epoch, 0, 10, 1, &interception)
                    == rgnNoPath
                && interception.diagnostics.issue == rgnSteeringNoInterception
                && !interception.diagnostics.hasTarget,
            "an unreachable interception keeps its native refusal");
    const RgnSteeringTarget fixed = {{3, 0, 0}, NULL};
    require(rgnSteeringPredictInterception(&origin, &fixed, NULL, 3, 1, 1, &interception)
                    == rgnReady
                && interception.duration == 1 && near(interception.position, 3, 0, 0),
            "stationary interception at the horizon");
}

static void targetFrame(void) {
    const RgnSteeringEpoch epoch = {{1, 1}, 2};
    const RgnSteeringFrame frame = {.origin = {4, 5, 6},
                                    .forward = {0, 1, 0},
                                    .upHint = {0, 0, 1},
                                    .linearVelocity = {1, 0, 0},
                                    .angularVelocity = {0, 0, .5},
                                    .epoch = epoch,
                                    .observation = {2, 1}};
    const RgnSteeringLocalPose local = {{2, 0, 0}, {1, 0, 0}, {0, -1, 0}};
    RgnSteeringPoseReport pose;
    RgnSteeringTargetReport point;
    require(rgnSteeringResolveOffset(&frame, &local.offset, &epoch, 1, &point) == rgnReady
                && point.target.hasMotion && near(point.target.position, 4, 7, 6)
                && near(point.target.motion.velocity, 0, 0, 0)
                && point.target.motion.timeModel == rgnSteeringInstantaneousTarget,
            "offset carries lever-arm velocity and exact time model");
    require(rgnSteeringResolvePose(&frame, &local, &epoch, 1, &pose) == rgnReady
                && near(pose.translation.position, 4, 7, 6) && near(pose.forward, 0, 1, 0)
                && pose.hasUpHint && near(pose.upHint, 1, 0, 0),
            "pose owns its translation and complete basis");
}

static void targetCollections(void) {
    const RgnSteeringEpoch epoch = {{7, 1}, 4};
    RgnSteeringTrailInput trail = {.frame = {7, 1},
                                   .observation = {42, 3},
                                   .advanceSpeed = 2,
                                   .distanceBehind = 1,
                                   .maximumAge = 3,
                                   .maximumSegmentLength = 2,
                                   .expected = epoch,
                                   .limits = {4, 512, 9}};
    RgnSteeringTrailSample samples[] = {
        {{-2, 0, 0}, 1}, {{0, 0, 0}, 2}, {{0, 0, 2}, 3}, {{0, 0, 2}, 4}};
    RgnSteeringTargetReport report;
    require(rgnSteeringResolveTrail(&trail, samples, 4, &report) == rgnReady
                && report.diagnostics.work == 9 && report.diagnostics.conversionPeakBytes > 0
                && near(report.target.position, 0, 0, 1)
                && near(report.target.motion.velocity, 0, 0, 2),
            "trail charges copy plus native validation");
    samples[3].time = 3;
    require(rgnSteeringResolveTrail(&trail, samples, 4, &report) == rgnStale
                && !report.diagnostics.hasTarget,
            "stale trail exposes no partial target");
    trail.limits.maximumConversionBytes = 0;
    require(rgnSteeringResolveTrail(&trail, samples, 4, &report) == rgnMemoryLimit
                && report.diagnostics.work == 0 && report.diagnostics.conversionPeakBytes == 0,
            "trail conversion quota refuses before copying");
    const RgnVec3 candidates[] = {{12, 20, 30}, {10, 20, 39}, {8, 20, 30}};
    RgnSteeringRegionInput region = {.position = {10, 20, 30},
                                     .observedPosition = {10, 20, 30},
                                     .epoch = epoch,
                                     .expected = epoch,
                                     .observation = {44, 2},
                                     .limits = {3, 512, 7},
                                     .relation = rgnSteeringRegionOutside};
    require(rgnSteeringResolveRegion(&region, candidates, 3, &report) == rgnReady
                && near(report.target.position, 8, 20, 30)
                && report.target.motion.observation.revision == 2,
            "region preserves native tie break and provenance");
    region.relation = rgnSteeringRegionInside;
    region.limits = (RgnSteeringTargetLimits){0, 0, 1};
    require(rgnSteeringResolveRegion(&region, NULL, UINT64_MAX, &report) == rgnReady
                && report.diagnostics.work == 1 && near(report.target.position, 10, 20, 30),
            "inside region ignores the unused collection");
}

static void targetExploration(void) {
    const RgnVec3 up = {0, 1, 0};
    const RgnSteeringWanderInput wander = {.previousHeading = {1, 0, 0},
                                           .planeNormal = &up,
                                           .speed = 2,
                                           .maximumTurn = .15,
                                           .sample = {0, 4},
                                           .work = 1};
    RgnSteeringWanderReport first, replay;
    require(rgnSteeringProposeWander(&wander, &first) == rgnReady
                && rgnSteeringProposeWander(&wander, &replay) == rgnReady && first.nextOffset == 5
                && first.target.speed == 2 && first.target.direction.y == 0
                && near(first.target.direction,
                        replay.target.direction.x,
                        replay.target.direction.y,
                        replay.target.direction.z),
            "host-owned seed and offset reproduce planar wander");
    const RgnVec3 points[] = {{1, 0, 0}, {2, 0, 0}, {3, 0, 0}};
    const RgnSteeringEpoch epoch = {{5, 1}, 10};
    RgnSteeringDestinationInput destinations = {.epoch = epoch,
                                                .expected = epoch,
                                                .observation = {6, 1},
                                                .sample = {UINT64_C(0x61c8864680b583eb), 0},
                                                .limits = {3, 512, 4}};
    RgnSteeringRandomPointReport choice;
    require(rgnSteeringSelectRandomPoint(&destinations, points, 3, &choice) == rgnWorkLimit
                && choice.diagnostics.work == 4 && choice.nextOffset == 0
                && !choice.diagnostics.hasTarget,
            "rejected draw consumes work but does not advance the host cursor");
    destinations.limits.work = 5;
    require(rgnSteeringSelectRandomPoint(&destinations, points, 3, &choice) == rgnReady
                && choice.nextOffset == 2 && choice.diagnostics.work == 5 && choice.index < 3
                && near(choice.target.position, points[choice.index].x, 0, 0),
            "a larger caller grant exposes the accepted native draw");
}

int main(void) {
    targetPrediction();
    targetFrame();
    targetCollections();
    targetExploration();
    const RgnSteeringEpoch epoch = {{1, 1}, 2};
    const RgnSteeringRangeSettings range = {6, 7, 8, 2};
    const RgnSteeringFacingSettings facingSettings = {2, 4, 100};
    const double tangentialSpeed = 2.5;
    RgnSteeringInput input = {.configuration = {5, 2},
                              .epoch = &epoch,
                              .interval = .25,
                              .maximumSpeed = 10,
                              .maximumAcceleration = 100,
                              .slowingRadius = 1,
                              .range = &range,
                              .tangentialSpeed = &tangentialSpeed,
                              .facing = &facingSettings,
                              .maximumTerms = 3,
                              .maximumKeyBytes = 32,
                              .maximumConversionBytes = 512,
                              .work = 256};
    conditional(input);
    springModes(input);
    extendedDrive(input);
    extendedNormalAndFacing(input);
    extendedOrbit(input);
    RgnSteeringTerm terms[] = {
        {key("rgn.seek"), {{10, 0, 0}, NULL}, 1},
        {key("rgn.seek"), {{0, 0, 10}, NULL}, 3},
    };
    RgnSteeringReport report;
    require(rgnSteeringEvaluate(&input, terms, 2, &report) == rgnReady && report.hasVelocity
                && !report.hasAngularVelocity && near(report.velocity, 2.5, 0, 7.5)
                && report.configuration.revision == 2 && report.hasEpoch && report.epoch.time == 2
                && report.conversionPeakBytes > 0 && report.work > 0,
            "weighted native preference and wire provenance");
    const RgnVec3 normal = {0, 1, 0};
    const RgnSteeringFacingObservation facingObservation = {.forward = {0, 0, 1}, .epoch = epoch};
    const RgnSteeringFacing facing = {
        .strategy = key("rgn.face-target"), .observed = &facingObservation, .planeNormal = &normal};
    RgnSteeringTargetMotion drift = {.velocity = {.5, 0, .25},
                                     .frame = {1, 1},
                                     .observation = {2, 1},
                                     .sampledAt = 2,
                                     .validUntil = 3};
    RgnSteeringComposition composition = {.target = {{9, 0, 0}, &drift},
                                          .radial = key("rgn.maintain-range"),
                                          .tangential = key("rgn.strafe"),
                                          .tangentNormal = &normal,
                                          .facing = &facing};
    require(rgnSteeringCompose(&input, &composition, &report) == rgnReady && report.hasVelocity
                && report.hasAngularVelocity && near(report.velocity, 1.5, 0, -2.25)
                && near(report.angularVelocity, 0, atan(1.), 0) && report.conversionPeakBytes == 0,
            "composition matches kernel and uses fixed conversion storage");
    drift.sampledAt = 0;
    drift.validUntil = 1;
    require(rgnSteeringCompose(&input, &composition, &report) == rgnStale
                && report.issue == rgnSteeringStaleTarget && !report.hasVelocity
                && !report.hasAngularVelocity,
            "expired target fails without a partial preference");
    composition.target.motion = NULL;
    composition.radial = key("rgn.seek");
    require(rgnSteeringCompose(&input, &composition, &report) == rgnInvalid
                && report.issue == rgnSteeringIncompatibleAxis && !report.hasAngularVelocity,
            "linear strategy is incompatible with the radial slot");
    terms[1].strategy = key("unknown");
    terms[1].weight = 0;
    require(rgnSteeringEvaluate(&input, terms, 2, &report) == rgnUnsupported
                && report.issue == rgnSteeringUnknownStrategy && !report.hasVelocity,
            "zero weight still validates the strategy key");
    input.maximumConversionBytes = 0;
    require(rgnSteeringEvaluate(&input, terms, 2, &report) == rgnMemoryLimit
                && report.conversionPeakBytes == 0 && !report.hasVelocity,
            "conversion refusal precedes allocation");
    input.maximumConversionBytes = 512;
    input.work = 2 + 2 * strlen("rgn.seek");
    terms[1].strategy = key("rgn.seek");
    require(rgnSteeringEvaluate(&input, terms, 2, &report) == rgnWorkLimit
                && report.work == input.work && !report.hasVelocity,
            "transport and kernel spend one grant");
    return 0;
}
