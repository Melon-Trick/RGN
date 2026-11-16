// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "following_contract.h"

typedef struct OrientedSetup {
    RgnFollowingSettings settings;
    RgnOrientedFollowingAxes axes;
    RgnOrientedFollowingHost live;
} OrientedSetup;

typedef struct OrientedFixture {
    uint64_t token;
    unsigned turns, interior, recursionRefused;
    int predict, samplingSweep;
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
    if (!input->angularVelocity || input->velocity
        || (!fixture->turns
            && (input->angularVelocity->y <= 0
                || input->angularVelocity->y > input->maximumAngularSpeed)))
        return rgnInvalid;
    ++fixture->turns;
    *endpoint = *guide;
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
        RgnHostMovementSample nested;
        uint32_t detail;
        if (rgnTrajectorySample(fixture->token, time, &nested, &detail) != rgnStale
            || detail != rgnTrajectoryUnavailable)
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
    RgnHostMovementSample sample;
    uint32_t detail;
    fixture->token = token;
    fixture->samplingSweep = 1;
    const RgnStatus sampled = rgnTrajectorySample(token, phase->duration / 2, &sample, &detail);
    fixture->samplingSweep = 0;
    if (sampled != rgnReady)
        return sampled;
    if (detail != rgnTrajectoryReady)
        return rgnInvalid;
    if (phase->initial.hostState != phase->terminal.hostState) {
        if (sample.state.hostState == phase->initial.hostState
            || sample.state.hostState == phase->terminal.hostState)
            return rgnInvalid;
        ++fixture->interior;
    }
    *proof = (RgnSteeringPhaseProof){.source = input->observed.source,
                                     .coverage = rgnSteeringWholeMovement};
    *work = 1;
    return rgnReady;
}

static OrientedSetup orientedSetup(OrientedFixture* fixture) {
    static const char face[] = "rgn.face-target", look[] = "rgn.look-ahead";
    static const RgnVec3 up = {0, 1, 0};
    static const RgnSteeringPredictionSettings prediction = {.maximumTime = 4};
    RgnFollowingSettings settings = followingSettings();
    settings.strategy = (RgnSteeringKey){0};
    settings.weights = NULL;
    settings.weightCount = 0;
    settings.lookAheadDistance = 0;
    settings.maximumLookAheadPhases = 0;
    settings.maximumRecoveryPhases = 0;
    return (OrientedSetup){.settings = settings,
                           .axes = {.facing = fixture->predict
                                                  ? (RgnSteeringKey){look, sizeof(look) - 1}
                                                  : (RgnSteeringKey){face, sizeof(face) - 1},
                                    .facingNormal = &up,
                                    .prediction = fixture->predict ? &prediction : NULL,
                                    .angular = {2, 3, 12},
                                    .facingTarget = fixture->predict ? rgnFollowingFaceTranslation
                                                                     : rgnFollowingFaceIndependent},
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
    RgnHostMovementSample stale;
    uint32_t detail;
    return followingDrive(plan, start, goal.position, 0, NULL, &goal.hostState)
           && followingCheck(host->turns && host->interior && host->recursionRefused && host->token
                                 && rgnTrajectorySample(host->token, 0, &stale, &detail) == rgnStale
                                 && detail == rgnTrajectoryUnavailable,
                             "oriented sweep sampled intermediate pose and closed its token");
}
