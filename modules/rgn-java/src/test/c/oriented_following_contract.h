// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "following_contract.h"

typedef enum FollowingCase {
    linearFollowing,
    orientedFollowing,
    avoidingFollowing,
    uncoveredFollowing
} FollowingCase;

typedef struct OrientedFixture {
    uint64_t token;
    unsigned turns, interior, recursionRefused;
    int predict, samplingSweep, adaptive;
} OrientedFixture;

static const RgnRevision orientationFrame = {191, 1};
static const double poseScale = 1000000;
static const uint64_t poseOffset = 10000000;

static double followingAngle(uint64_t pose) {
    return pose < poseOffset / 2 ? 0 : ((double)pose - (double)poseOffset) / poseScale;
}

static uint64_t followingPoseAt(RgnState initial, RgnState terminal, double duration, double time) {
    if (time == 0 || initial.hostState == terminal.hostState)
        return initial.hostState;
    if (time == duration)
        return terminal.hostState;
    const double start = followingAngle(initial.hostState),
                 end = followingAngle(terminal.hostState);
    return poseOffset + llround((start + (end - start) * time / duration) * poseScale);
}

static RgnStatus observeOrientation(void* user,
                                    const RgnObservation* body,
                                    RgnFollowingObservation* output,
                                    uint64_t available,
                                    uint64_t* work) {
    if (!available)
        return rgnWorkLimit;
    const OrientedFixture* fixture = user;
    const RgnVec3 p = body->state.position;
    const double angle = followingAngle(body->state.hostState);
    const RgnSteeringEpoch epoch = {orientationFrame, body->time};
    *output = (RgnFollowingObservation){.body = body->body,
                                        .version = body->version,
                                        .source = body->source,
                                        .forward = {sin(angle), 0, cos(angle)},
                                        .epoch = epoch,
                                        .target = {.position = {p.x, p.y, p.z + 3}},
                                        .facingTarget = {.position = {p.x + 3, p.y, p.z}},
                                        .prediction = {{2, 0, 0}, 1, epoch},
                                        .hasFacingTarget = !fixture->predict,
                                        .hasPrediction = fixture->predict};
    *work = 1;
    return rgnReady;
}

static RgnStatus resolveOrientation(void* user,
                                    const RgnSteeringLocomotion* input,
                                    const RgnState* guide,
                                    RgnState* endpoint,
                                    uint64_t available,
                                    uint64_t* work) {
    if (!available)
        return rgnWorkLimit;
    OrientedFixture* fixture = user;
    if (!input->angularVelocity || (input->velocity != NULL) != fixture->adaptive
        || (!fixture->turns
            && (input->angularVelocity->y <= 0
                || input->angularVelocity->y > input->maximumAngularSpeed)))
        return rgnInvalid;
    ++fixture->turns;
    *endpoint = *guide;
    if (input->velocity)
        endpoint->velocity = *input->velocity;
    const double angle = followingAngle(input->observed.state.hostState)
                         + input->angularVelocity->y * input->duration / 2;
    endpoint->hostState = poseOffset + llround(angle * poseScale);
    *work = 1;
    return rgnReady;
}

static RgnStatus sampleOrientation(void* user,
                                   const RgnFollowingPoseRequest* request,
                                   double time,
                                   uint64_t* pose,
                                   uint64_t available,
                                   uint64_t* work) {
    if (!available)
        return rgnWorkLimit;
    OrientedFixture* fixture = user;
    if (fixture->samplingSweep) {
        RgnReferenceSample nested;
        if (rgnSteeringTrajectorySample(fixture->token, time, &nested) != rgnStale)
            return rgnInvalid;
        ++fixture->recursionRefused;
    }
    *pose = followingPoseAt(request->initial, request->terminal, request->duration, time);
    *work = 1;
    return rgnReady;
}

static RgnStatus validateOrientation(void* user,
                                     const RgnSteeringLocomotion* input,
                                     const RgnPhase* phase,
                                     uint64_t token,
                                     RgnSteeringPhaseProof* proof,
                                     uint64_t available,
                                     uint64_t* work) {
    if (!available)
        return rgnWorkLimit;
    OrientedFixture* fixture = user;
    RgnReferenceSample sample;
    fixture->token = token;
    fixture->samplingSweep = 1;
    const RgnStatus sampled = rgnSteeringTrajectorySample(token, phase->duration / 2, &sample);
    fixture->samplingSweep = 0;
    if (sampled != rgnReady)
        return sampled;
    if (phase->initial.hostState != phase->terminal.hostState) {
        if (sample.hostState == phase->initial.hostState
            || sample.hostState == phase->terminal.hostState)
            return rgnInvalid;
        ++fixture->interior;
    }
    *proof = (RgnSteeringPhaseProof){.source = input->observed.source,
                                     .coverage = rgnSteeringWholeMovement};
    *work = 1;
    return rgnReady;
}

static RgnOrientedFollowingOptions orientedOptions(RgnFollowingSettings* settings,
                                                   OrientedFixture* fixture) {
    static const char face[] = "rgn.face-target", look[] = "rgn.look-ahead";
    static const RgnVec3 up = {0, 1, 0};
    static const RgnSteeringPredictionSettings prediction = {.maximumTime = 4};
    *settings = followingSettings();
    settings->strategy = (RgnSteeringKey){0};
    settings->weights = NULL;
    settings->weightCount = 0;
    settings->lookAheadDistance = 0;
    settings->maximumLookAheadPhases = 0;
    settings->maximumRecoveryPhases = 0;
    return (RgnOrientedFollowingOptions){
        .common = {.following = settings},
        .axes = {.facing = fixture->predict ? (RgnSteeringKey){look, sizeof(look) - 1}
                                            : (RgnSteeringKey){face, sizeof(face) - 1},
                 .facingNormal = &up,
                 .prediction = fixture->predict ? &prediction : NULL,
                 .angular = {2, 3, 12},
                 .facingTarget =
                     fixture->predict ? rgnFollowingFaceTranslation : rgnFollowingFaceIndependent},
        .live = {.frame = orientationFrame,
                 .observe = observeOrientation,
                 .resolve = resolveOrientation,
                 .validate = validateOrientation,
                 .samplePose = sampleOrientation,
                 .user = fixture,
                 .poseUser = fixture}};
}

static int
orientedDrive(RgnPlan* plan, RgnObservation start, RgnState goal, OrientedFixture* host) {
    RgnReferenceSample stale;
    return followingDrive(plan, start, goal.position, 0, NULL, &goal.hostState)
           && followingCheck(host->turns && host->interior && host->recursionRefused && host->token
                                 && rgnSteeringTrajectorySample(host->token, 0, &stale) != rgnReady,
                             "oriented sweep sampled intermediate pose and closed its token");
}

static RgnAvoidingFollowingOptions avoidingOptions(RgnFollowingSettings* settings,
                                                   OrientedFixture* fixture) {
    fixture->adaptive = 1;
    const RgnOrientedFollowingOptions oriented = orientedOptions(settings, fixture);
    *settings = followingSettings();
    settings->maximumRecoveryPhases = 0;
    settings->maximumSteeringTerms = 2;
    settings->maximumSpeed = 2;
    return (RgnAvoidingFollowingOptions){oriented,
                                         {.maximumNeighbors = 4, .maximumSubdivision = 6}};
}

static RgnBounds around(RgnVec3 point, double radius) {
    return (RgnBounds){{point.x - radius, point.y - radius, point.z - radius},
                       {point.x + radius, point.y + radius, point.z + radius}};
}

static int avoidAtStart(RgnPlan* plan, RgnObservation self, int ground, int uncovered) {
    const RgnVec3 position = self.state.position;
    const RgnVec3 neighbor = {position.x + 4, position.y, position.z - 4.5};
    const RgnGroupStartActor actors[] = {
        {.observation = self, .envelope = around(position, .08), .hasVelocity = 1},
        {.observation = {.state = {.position = neighbor},
                         .source = self.source,
                         .body = 99,
                         .version = self.version,
                         .time = self.time},
         .envelope = around(neighbor, .08)}};
    const uint64_t actorCount = uncovered ? 1 : 2;
    RgnAvoidanceSnapshotInput input = {.world = self.source,
                                       .population = {199, 1},
                                       .frame = orientationFrame,
                                       .coverage = around(position, uncovered ? .25 : 32),
                                       .sampledAt = self.time,
                                       .validUntil = self.time,
                                       .horizon = 2,
                                       .maximumActorSpeed = 2,
                                       .maximumActorRadius = .5,
                                       .clearance = .01,
                                       .sideAxis = {1, 0, 0},
                                       .perpendicularTolerance = 1e-8,
                                       .normalInset = 1e-8,
                                       .maximumViolation = 1e-9,
                                       .work = 1000,
                                       .maximumBytes = 1,
                                       .maximumActors = 4,
                                       .maximumLeafActors = 2};
    RgnAvoidanceSnapshotReport snapshotReport;
    RgnAvoidanceSnapshot* snapshot = NULL;
    if (!followingCheck(
            rgnAvoidanceSnapshotBuild(&input, actors, actorCount, &snapshot, &snapshotReport)
                    == rgnMemoryLimit
                && !snapshot,
            "avoidance snapshot rejects a fixed owner above its quota"))
        return 0;
    input.maximumBytes = 65536;
    if (!followingCheck(
            rgnAvoidanceSnapshotBuild(&input, actors, actorCount, &snapshot, &snapshotReport)
                    == rgnReady
                && snapshot && snapshotReport.work > actorCount
                && snapshotReport.residentBytes <= snapshotReport.peakBytes
                && snapshotReport.peakBytes <= input.maximumBytes,
            "bounded immutable avoidance snapshot"))
        return 0;

    RgnFollowingGuide guide;
    if (rgnFollowingGuide(plan, &guide) != rgnReady)
        return 0;
    const uint64_t model = 0;
    const RgnRevision execution = {192, 1};
    const RgnFollowingAdmissionInput admission = {.guide = guide.revision,
                                                  .episode = guide.episode,
                                                  .permissions = {193, 1},
                                                  .policy = {194, 1},
                                                  .execution = execution,
                                                  .modelPhases = &model,
                                                  .modelCount = 1,
                                                  .maximumPermissionBytes = 4096,
                                                  .work = 65536};
    RgnFollowingAdmissionReport admitted;
    RgnExecutionCommand command;
    RgnExecutionReport report;
    const RgnAvoidanceVelocityPlane support = {{0, 1, 0}, 0, 0};
    const int proposed =
        rgnFollowingAdmit(plan, &admission, &admitted) == rgnReady
        && rgnExecutionProposeAvoiding(
               plan, &self, .125, snapshot, 0, 1, ground ? &support : NULL, &command, &report)
               == rgnReady;
    if (rgnAvoidanceSnapshotDestroy(snapshot) != rgnReady || !proposed)
        return followingCheck(0, "avoidance proposal borrows the snapshot");
    if (uncovered)
        return followingCheck(!command.sequence && report.movement == rgnUnsupported
                                  && report.authority == rgnAuthorityFree,
                              "uncovered neighboring space refuses the first effect");
    if (!followingCheck(command.sequence && command.kind == rgnCommandBegin
                            && command.phase.initial.hostState != command.phase.terminal.hostState,
                        "avoidance and independent facing prepare the first phase"))
        return 0;
    self.owner = execution;
    self.hasOwner = 1;
    ++self.version;
    RgnExecutionReceipt receipt = {.observation = self,
                                   .execution = execution,
                                   .sequence = command.sequence,
                                   .disposition = rgnReceiptApplied,
                                   .hasObservation = 1};
    if (!followingCheck(rgnExecutionAcknowledge(plan, &receipt, &report) == rgnReady
                            && report.authority == rgnAuthorityOwned
                            && rgnExecutionInterrupt(plan, &report) == rgnReady
                            && rgnExecutionPropose(plan, &self, .125, &command, &report) == rgnReady
                            && command.kind == rgnCommandInterrupt,
                        "observed begin and stop use the existing authority"))
        return 0;
    receipt.observation.hasOwner = 0;
    receipt.observation.state.velocity = (RgnVec3){0};
    ++receipt.observation.version;
    receipt.sequence = command.sequence;
    return followingCheck(rgnExecutionAcknowledge(plan, &receipt, &report) == rgnReady
                              && report.phase == rgnExecInterrupted
                              && report.authority == rgnAuthorityFree,
                          "observed stop releases authority after snapshot destruction");
}
