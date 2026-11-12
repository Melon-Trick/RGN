// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "following_contract.h"

typedef enum FollowingCase {
    linearFollowing,
    orientedFollowing,
    avoidingFollowing,
    uncoveredFollowing,
    coordinatedFollowing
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

static int admitFollowing(RgnPlan* plan, RgnRevision execution) {
    RgnFollowingGuide guide;
    if (rgnFollowingGuide(plan, &guide) != rgnReady)
        return 0;
    const uint64_t model = 0;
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
    return rgnFollowingAdmit(plan, &admission, &admitted) == rgnReady
           && admitted.admission.committed;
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

    const RgnRevision execution = {192, 1};
    RgnExecutionCommand command;
    RgnExecutionReport report;
    const RgnAvoidanceVelocityPlane support = {{0, 1, 0}, 0, 0};
    const int proposed =
        admitFollowing(plan, execution)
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

static RgnStatus validatePeer(void* user,
                              uint64_t body,
                              const RgnPhase* phase,
                              const RgnBounds* bounds,
                              uint64_t trajectoryToken,
                              uint64_t available,
                              uint64_t* work) {
    (void)phase;
    (void)bounds;
    if (body != *(const uint64_t*)user)
        return rgnInvalid;
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    return rgnReady;
}

static int startPeer(RgnPlan** plan, RgnObservation* observation, RgnRevision execution) {
    const RgnState start = observation->state;
    RgnState goal = start;
    goal.position.x += .2;
    const RgnGroundInput input = {.world = observation->source,
                                  .request = {219, 1},
                                  .gravity = {0, -10, 0},
                                  .initial = start,
                                  .terminal = goal,
                                  .body = observation->body,
                                  .positionError = 1e-6,
                                  .velocityError = 1e-6,
                                  .timeError = 1e-6,
                                  .maximumStep = .125,
                                  .work = 4096,
                                  .inputBytes = 4096,
                                  .checkBytes = 4096,
                                  .sequencePhases = 1,
                                  .sequenceScratchBytes = 4096,
                                  .sequenceBytes = 4096,
                                  .samplingBytes = 4096,
                                  .movementChoices = 1};
    const RgnMove move = {.model = {218, 1},
                          .speed = 2,
                          .acceleration = 8,
                          .range = 4,
                          .maximumDuration = 2,
                          .generationDistance = 4,
                          .duration = 2,
                          .costPerSecond = 1,
                          .metric = rgnSpatial,
                          .contact = rgnEndpointSupport,
                          .endpoints = rgnSupportForbidden};
    const RgnDeclaredPhase phase = {.terminal = goal, .duration = 2};
    const RgnGroundHost host = {.validate = validatePeer, .user = &observation->body};
    RgnPlanReport prepared;
    RgnExecutionReport report;
    RgnExecutionCommand command;
    if (rgnPrepareGroundSequence(&input, &move, 1, &phase, 1, &host, plan, &prepared) != rgnReady
        || rgnExecutionAdmit(*plan, &execution, &report) != rgnReady
        || rgnExecutionPropose(*plan, observation, .125, &command, &report) != rgnReady
        || !command.sequence || command.kind != rgnCommandBegin)
        return 0;
    observation->owner = execution;
    observation->hasOwner = 1;
    ++observation->version;
    const RgnExecutionReceipt receipt = {.observation = *observation,
                                         .execution = execution,
                                         .sequence = command.sequence,
                                         .disposition = rgnReceiptApplied,
                                         .hasObservation = 1};
    return rgnExecutionAcknowledge(*plan, &receipt, &report) == rgnReady
           && report.authority == rgnAuthorityOwned;
}

static int coordinatedAdvance(RgnPlan* plan,
                              RgnObservation* current,
                              const RgnRevision* permit,
                              RgnPermitProtection* protection,
                              int* finished) {
    RgnExecutionProposalDetails details;
    RgnExecutionReport report;
    if (rgnExecutionProposeDetailed(plan, current, .125, NULL, &details, &report) != rgnReady)
        return 0;
    const RgnExecutionCommand command = details.command;
    if (!command.sequence || command.kind != rgnCommandAdvance
        || details.coordination.identity != (permit ? permit->identity : 0)
        || details.coordination.revision != (permit ? permit->revision : 0))
        return 0;
    RgnExecutionSamples samples;
    if (rgnExecutionSample(plan, command.sequence, &current->source, 32, &samples) != rgnReady)
        return 0;
    const double step = command.end - command.begin;
    followingAdvanceAxis(&current->state.position.x,
                         &current->state.velocity.x,
                         samples.begin.acceleration.x,
                         samples.end.acceleration.x,
                         step);
    followingAdvanceAxis(&current->state.position.y,
                         &current->state.velocity.y,
                         samples.begin.acceleration.y,
                         samples.end.acceleration.y,
                         step);
    followingAdvanceAxis(&current->state.position.z,
                         &current->state.velocity.z,
                         samples.begin.acceleration.z,
                         samples.end.acceleration.z,
                         step);
    current->state.hostState = followingPoseAt(
        command.phase.initial, command.phase.terminal, command.phase.duration, command.end);
    if (current->state.hostState != samples.end.hostState)
        return 0;
    current->time += step;
    ++current->version;
    if (protection) {
        const RgnPermitEffectKey key = {command.execution, command.sequence};
        RgnPermitProtectionReport state;
        const RgnStatus complete =
            rgnPermitProtectionComplete(protection, plan, &key, current, 1e-6, 1e-6, &state);
        if (!followingCheck(command.phaseFinal
                                ? complete == rgnReady && state.state == rgnPermitIdle
                                : complete == rgnRefused && state.state == rgnPermitRetiring
                                      && state.hasProtection,
                            "only the observed final advance releases the permit"))
            return 0;
    }
    if (command.phaseFinal && command.releasesAtPhaseEnd)
        current->hasOwner = 0;
    const RgnExecutionReceipt receipt = {.observation = *current,
                                         .execution = command.execution,
                                         .sequence = command.sequence,
                                         .disposition = rgnReceiptApplied,
                                         .hasObservation = 1};
    *finished = command.phaseFinal;
    return rgnExecutionAcknowledgeCoordinated(plan, &receipt, permit, &report) == rgnReady
           && !report.pendingSequence && report.issue == rgnIssueNone;
}

static int coordinateAtStart(RgnPlan* plan, RgnObservation self, int ground) {
    const RgnVec3 p = self.state.position;
    RgnObservation peer = {.source = self.source,
                           .body = 97,
                           .version = 1,
                           .time = self.time,
                           .state = {.position = {p.x, p.y, p.z - 5}}};
    const RgnRevision peerExecution = {217, 1}, execution = {192, 1}, permit = {216, 1};
    RgnPlan* peerOwner = NULL;
    if (!followingCheck(startPeer(&peerOwner, &peer, peerExecution), "confirmed peer program"))
        return 0;
    const RgnVec3 mob = {p.x + 4, p.y, p.z - 4.5};
    const RgnGroupStartActor actors[] = {
        {.observation = self, .envelope = around(p, .08), .hasVelocity = 1},
        {.observation = peer, .envelope = around(peer.state.position, .08), .hasVelocity = 1},
        {.observation = {.source = self.source,
                         .body = 99,
                         .version = 1,
                         .time = self.time,
                         .state = {.position = mob}},
         .envelope = around(mob, .08)}};
    const RgnAvoidanceSnapshotInput settings = {.world = self.source,
                                                .population = {199, 2},
                                                .frame = orientationFrame,
                                                .coverage = around(p, 32),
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
                                                .maximumBytes = 65536,
                                                .maximumActors = 4,
                                                .maximumLeafActors = 2};
    RgnAvoidanceSnapshot* snapshot = NULL;
    RgnAvoidanceSnapshotReport snapshotReport;
    if (rgnAvoidanceSnapshotBuild(&settings, actors, 3, &snapshot, &snapshotReport) != rgnReady
        || !admitFollowing(plan, execution))
        return 0;
    RgnPhasePermitPeer evidence = {.owner = peerOwner,
                                   .execution = peerExecution,
                                   .actorIndex = 1,
                                   .body = peer.body,
                                   .observationVersion = peer.version,
                                   .receiptSequence = 2};
    const RgnPhasePermitInput input = {.revision = permit,
                                       .population = settings.population,
                                       .frame = settings.frame,
                                       .body = self.body,
                                       .observationVersion = self.version,
                                       .sampledAt = self.time,
                                       .duration = 2,
                                       .peers = &evidence,
                                       .peerCount = 1,
                                       .work = 1,
                                       .maximumBytes = 4096};
    const RgnAvoidanceVelocityPlane support = {{0, 1, 0}, 0, 0};
    const RgnAvoidanceAttempt attempt = {.snapshot = snapshot,
                                         .velocityPlane = ground ? &support : NULL,
                                         .permit = &input,
                                         .selfHullCoversPhase = 1};
    RgnPermitProtection* protection = NULL;
    RgnPermitProtectionReport protectionReport;
    if (rgnPermitProtectionCreate(permit.identity, 0, &protection) != rgnMemoryLimit || protection
        || rgnPermitProtectionCreate(permit.identity, 4096, &protection) != rgnReady
        || rgnPermitProtectionOffer(protection, &input, &self, &protectionReport) != rgnReady
        || protectionReport.state != rgnPermitOffered
        || rgnPermitProtectionDestroy(protection) != rgnRefused)
        return followingCheck(0, "fixed owner and explicit offer");
    RgnExecutionProposalDetails details;
    RgnExecutionReport report;
    if (!followingCheck(rgnExecutionProposeDetailed(plan, &self, .125, &attempt, &details, &report)
                                == rgnStale
                            && !details.command.sequence,
                        "stale peer receipt yields no command"))
        return 0;
    evidence.receiptSequence = 1;
    const RgnStatus status =
        rgnExecutionProposeDetailed(plan, &self, .125, &attempt, &details, &report);
    if (rgnAvoidanceSnapshotDestroy(snapshot) != rgnReady || status != rgnReady
        || !followingCheck(
            details.command.sequence && details.coordination.identity == permit.identity
                && details.coordination.revision == permit.revision && details.conversionWork == 1
                && details.conversionPeakBytes <= input.maximumBytes,
            "bounded coordinated proposal stamps the applied permit"))
        return 0;
    RgnPermitEffectKey key = {execution, details.command.sequence + 1};
    if (rgnPermitProtectionCommit(protection, plan, &key, &self, 1, &protectionReport) != rgnStale)
        return followingCheck(0, "commit matches the exact pending sequence");
    --key.sequence;
    if (rgnPermitProtectionCommit(protection, plan, &key, &self, 0, &protectionReport)
            != rgnWorkLimit
        || rgnPermitProtectionCommit(protection, plan, &key, &self, 1, &protectionReport)
               != rgnReady
        || protectionReport.state != rgnPermitCommitted || !protectionReport.hasProtection
        || protectionReport.protectedUntil != self.time + input.duration
        || protectionReport.work != 1)
        return followingCheck(0, "commit protects the peer before the first effect");
    self.owner = execution;
    self.hasOwner = 1;
    ++self.version;
    RgnExecutionReceipt receipt = {.observation = self,
                                   .execution = execution,
                                   .sequence = details.command.sequence,
                                   .disposition = rgnReceiptApplied,
                                   .hasObservation = 1};
    if (!followingCheck(rgnExecutionAcknowledge(plan, &receipt, &report) == rgnReady
                            && report.pendingSequence == receipt.sequence
                            && report.authority == rgnAuthorityUnknown
                            && rgnExecutionAcknowledgeCoordinated(plan, &receipt, &permit, &report)
                                   == rgnReady
                            && !report.pendingSequence && report.authority == rgnAuthorityOwned,
                        "the applied effect waits for the explicit coordination echo"))
        return 0;
    if (rgnPermitProtectionRevoke(protection, &permit, &protectionReport) != rgnReady
        || protectionReport.state != rgnPermitRetiring || !protectionReport.hasProtection
        || rgnPermitProtectionDestroy(protection) != rgnAuthorityUnresolved)
        return followingCheck(0, "revoking a committed permit retains protection");
    for (unsigned tick = 0; tick < 128; ++tick) {
        int peerFinished = 0, selfFinished = 0;
        if (!coordinatedAdvance(peerOwner, &peer, NULL, NULL, &peerFinished)
            || !coordinatedAdvance(plan, &self, &permit, protection, &selfFinished)
            || peerFinished != selfFinished)
            return followingCheck(
                0, "both owners preserve the checked programs to the phase boundary");
        if (selfFinished) {
            if (rgnPermitProtectionRead(protection, &protectionReport) != rgnReady
                || protectionReport.state != rgnPermitIdle
                || rgnPermitProtectionDestroy(protection) != rgnReady)
                return followingCheck(0, "nominal completion allows closure");
            RgnExecutionCommand stop;
            if (rgnExecutionInterrupt(plan, &report) != rgnReady
                || rgnExecutionProposeDetailed(plan, &self, .125, NULL, &details, &report)
                       != rgnReady)
                return 0;
            stop = details.command;
            if (!stop.sequence || stop.kind != rgnCommandInterrupt
                || details.coordination.identity != permit.identity)
                return 0;
            self.hasOwner = 0;
            const RgnVec3 velocity = self.state.velocity;
            const double braking = hypot(hypot(velocity.x, velocity.y), velocity.z) / 6;
            self.state.position.x += velocity.x * braking / 2;
            self.state.position.y += velocity.y * braking / 2;
            self.state.position.z += velocity.z * braking / 2;
            self.time += braking;
            self.state.velocity = (RgnVec3){0};
            ++self.version;
            receipt.observation = self;
            receipt.sequence = stop.sequence;
            return rgnExecutionAcknowledgeCoordinated(plan, &receipt, &permit, &report) == rgnReady
                   && report.phase == rgnExecInterrupted && report.authority == rgnAuthorityFree
                   && rgnPlanDestroy(peerOwner) == rgnReady;
        }
    }
    return 0;
}
