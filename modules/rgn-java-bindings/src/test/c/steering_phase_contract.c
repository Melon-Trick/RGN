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
typedef struct Fixture {
    RgnState terminal;
    uint64_t token;
    int blocked, endpointsOnly, checks;
} Fixture;

static RgnStatus resolve(void* user,
                         const RgnSteeringLocomotion* input,
                         RgnState* endpoint,
                         uint64_t available,
                         uint64_t* work) {
    Fixture* fixture = user;
    require(input->velocity && input->velocity->x == 2 && input->angularVelocity
                && fabs(input->angularVelocity->y - atan(1.)) < 1e-11 && input->facing
                && input->duration == 2,
            "host receives translation and angular preferences");
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    *endpoint = fixture->terminal;
    return rgnReady;
}

static RgnStatus validate(void* user,
                          const RgnSteeringLocomotion* input,
                          const RgnPhase* phase,
                          uint64_t token,
                          RgnSteeringPhaseProof* proof,
                          uint64_t available,
                          uint64_t* work) {
    Fixture* fixture = user;
    RgnReferenceSample sample;
    RgnBounds bounds;
    ++fixture->checks;
    fixture->token = token;
    if (!available)
        return rgnWorkLimit;
    require(rgnSteeringTrajectorySample(token, 1, &sample) == rgnReady && sample.hostState == 102
                && rgnSteeringTrajectoryBounds(token, 0, phase->duration, &bounds) == rgnReady
                && bounds.minimum.x == 0 && bounds.maximum.x == 2,
            "borrow exposes the native interior state and full reference sweep");
    *work = 1;
    // The host's obstacle intersects the body at the middle pose only.
    if (fixture->blocked && sample.position.x == .5 && sample.hostState == 102)
        return rgnCollision;
    *proof = (RgnSteeringPhaseProof){input->observed.source,
                                     fixture->endpointsOnly ? rgnSteeringEndpointsOnly
                                                            : rgnSteeringWholeMovement,
                                     0};
    return rgnReady;
}

static void acknowledge(RgnPlan* plan,
                        const RgnExecutionCommand* command,
                        RgnObservation* current,
                        RgnExecutionReport* report) {
    RgnExecutionReceipt receipt = {.observation = *current,
                                   .execution = command->execution,
                                   .sequence = command->sequence,
                                   .disposition = rgnReceiptApplied,
                                   .hasObservation = 1};
    require(rgnExecutionAcknowledge(plan, &receipt, report) == rgnReady,
            "applied receipt transported");
}

static RgnStatus validateBoundary(void* user,
                                  const RgnSteeringLocomotion* input,
                                  const RgnPhase* phase,
                                  uint64_t token,
                                  const RgnRevision* permit,
                                  uint64_t available,
                                  uint64_t* work) {
    Fixture* fixture = user;
    RgnReferenceSample endpoint;
    fixture->token = token;
    require(permit->identity == 26 && permit->revision == 1 && input->observed.body == 1
                && rgnSteeringTrajectorySample(token, phase->duration, &endpoint) == rgnReady
                && endpoint.hostState == fixture->terminal.hostState,
            "boundary proof sees the exact prepared phase");
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    return endpoint.position.x + endpoint.velocity.x * endpoint.velocity.x / 12 < 3 ? rgnReady
                                                                                    : rgnRefused;
}

static void retain(const RgnSteeringPhaseInput* input,
                   const RgnSteeringExtendedComposition* composition,
                   const RgnSteeringPhaseHost* host,
                   const RgnObservation* initial) {
    const RgnSteeringBoundary boundary = {{26, 1}, validateBoundary};
    RgnSteeringSelectedPhaseReport prepared;
    RgnPlan* plan = NULL;
    require(
        rgnSteeringPrepareRetainedPhase(input, composition, NULL, host, &boundary, &plan, &prepared)
                == rgnReady
            && plan && prepared.phase.hasExecution,
        "retained phase is admitted after host proof");
    RgnReferenceSample stale;
    require(rgnSteeringTrajectorySample(((Fixture*)host->user)->token, 0, &stale) == rgnStale,
            "boundary trajectory expires after preparation");
    RgnExecutionProposalDetails details;
    RgnExecutionReport report;
    require(rgnExecutionPropose(plan, initial, 1, &details.command, &report) == rgnUnsupported,
            "legacy call cannot publish a command without returning its boundary");
    RgnRevision permit;
    require(rgnExecutionProposeWithBoundary(plan, initial, 1, NULL, &details, &permit, &report)
                    == rgnReady
                && details.command.kind == rgnCommandBegin && details.command.sequence == 1
                && permit.identity == boundary.permit.identity
                && permit.revision == boundary.permit.revision,
            "the first emitted command carries its boundary");
    RgnObservation observed = *initial;
    ++observed.version;
    observed.owner = details.command.execution;
    observed.hasOwner = 1;
    RgnExecutionReceipt receipt = {.observation = observed,
                                   .execution = details.command.execution,
                                   .sequence = details.command.sequence,
                                   .disposition = rgnReceiptApplied,
                                   .hasObservation = 1};
    require(rgnExecutionAcknowledge(plan, &receipt, &report) == rgnReady
                && report.pendingSequence == receipt.sequence
                && report.authority == rgnAuthorityUnknown,
            "missing echo leaves the command pending");
    RgnSteeringFrontier frontier;
    RgnExecutionCommand next;
    RgnRevision nextPermit;
    require(rgnSteeringReadFrontier(plan, &frontier) == rgnAbsent
                && rgnSteeringContinuePhase(
                       plan, NULL, NULL, NULL, NULL, NULL, &next, &nextPermit, &prepared)
                       == rgnAbsent
                && !next.sequence && !nextPermit.identity && !prepared.phase.hasExecution,
            "pending effect refuses continuation before decoding any new phase input");
    require(
        rgnSteeringContinueGuardPhase(plan, NULL, NULL, NULL, NULL, &next, &nextPermit, &prepared)
                == rgnAbsent
            && !next.sequence && !prepared.phase.hasExecution,
        "guard continuation cannot bypass the unresolved effect");
    require(rgnExecutionAcknowledgeWithBoundary(plan, &receipt, NULL, &permit, &report) == rgnReady
                && !report.pendingSequence && report.authority == rgnAuthorityOwned,
            "matching echo settles acquisition");
    require(
        rgnExecutionInterrupt(plan, &report) == rgnReady
            && rgnExecutionProposeWithBoundary(plan, &observed, 1, NULL, &details, &permit, &report)
                   == rgnReady
            && details.command.kind == rgnCommandInterrupt
            && permit.identity == boundary.permit.identity,
        "stop command preserves the permit");
    ++receipt.observation.version;
    receipt.observation.hasOwner = 0;
    receipt.observation.owner = (RgnRevision){0, 0};
    receipt.sequence = details.command.sequence;
    require(rgnExecutionAcknowledgeWithBoundary(plan, &receipt, NULL, &permit, &report) == rgnReady
                && report.phase == rgnExecInterrupted && report.authority == rgnAuthorityFree
                && rgnPlanDestroy(plan) == rgnReady,
            "physical stop receipt releases authority");
}

static void course(int ground) {
    const RgnRevision world = {21, 1}, frame = {22, 1}, grant = {23, 1};
    const RgnSteeringEpoch epoch = {frame, 0};
    const RgnState start = {.support = ground ? 1 : 0, .hostState = 101, .hasSupport = ground};
    const RgnState middle = {.position = {.5, 0, 0},
                             .velocity = {1, 0, 0},
                             .support = start.support,
                             .hostState = 102,
                             .hasSupport = ground};
    const RgnState end = {.position = {2, 0, 0},
                          .velocity = {2, 0, 0},
                          .support = start.support,
                          .hostState = 103,
                          .hasSupport = ground};
    const RgnSampledStep steps[] = {{middle, {{0, 0, 0}, {.5, 0, 0}}},
                                    {end, {{.5, 0, 0}, {2, 0, 0}}}};
    const RgnSampledMove model = {.model = {24, 1},
                                  .initial = start,
                                  .stepCount = 2,
                                  .maximumBytes = 2048,
                                  .cost = 2,
                                  .contact = ground ? rgnContinuousSupport : rgnEndpointSupport};
    const RgnSteeringFacingSettings angular = {2, 4, 10};
    const RgnVec3 up = {0, 1, 0};
    const RgnSteeringFacingObservation facingState = {.forward = {0, 0, 1}, .epoch = epoch};
    const RgnSteeringFacing facing = {
        .strategy = key("rgn.face-target"), .observed = &facingState, .planeNormal = &up};
    const RgnSteeringDrive drive = {.strategy = key("rgn.move-velocity"),
                                    .epoch = epoch,
                                    .kind = rgnSteeringDriveVelocity,
                                    .value.velocity = {2, 0, 0}};
    const RgnSteeringExtendedComposition composition = {
        .axes = {.target = {{4, 0, 0}, NULL}, .facing = &facing}, .drive = &drive};
    RgnSteeringPhaseInput input = {.steering = {.observed = start,
                                                .configuration = {25, 1},
                                                .epoch = &epoch,
                                                .interval = 2,
                                                .maximumSpeed = 4,
                                                .maximumAcceleration = 10,
                                                .slowingRadius = 1,
                                                .facing = &angular,
                                                .maximumTerms = 2,
                                                .maximumKeyBytes = 32,
                                                .work = 256},
                                   .world = world,
                                   .frame = frame,
                                   .execution = grant,
                                   .observedSource = world,
                                   .body = 1,
                                   .observedBody = 1,
                                   .observationVersion = 1,
                                   .positionError = 1e-9,
                                   .velocityError = 1e-9,
                                   .timeError = 1e-9,
                                   .maximumStep = 1,
                                   .checkBytes = 4096,
                                   .samplingBytes = 4096,
                                   .sampledModel = &model,
                                   .sampledSteps = steps,
                                   .sampledStepCount = 2,
                                   .maximumModelBytes = 4096};
    Fixture fixture = {.terminal = end};
    const RgnSteeringPhaseHost host = {resolve, validate, &fixture};
    RgnSteeringPhaseReport built;
    RgnPlan* plan = NULL;
    require(rgnSteeringPreparePhase(&input, &composition, &host, &plan, &built) == rgnReady && plan
                && built.hasExecution && built.preferenceStatus == rgnReady
                && built.execution.authority == rgnAuthorityFree && fixture.checks == 1,
            "admission installs one free execution after physical validation");
    RgnReferenceSample staleSample;
    require(rgnSteeringTrajectorySample(fixture.token, 1, &staleSample) == rgnStale,
            "trajectory token cannot escape validation");
    RgnObservation current = {.source = world, .state = start, .body = 1, .version = 1};
    RgnExecutionCommand command;
    RgnExecutionReport report;
    require(rgnExecutionPropose(plan, &current, 1, &command, &report) == rgnReady
                && command.kind == rgnCommandBegin && command.sequence,
            "begin command uses the existing execution protocol");
    require(rgnPlanDestroy(plan) == rgnAuthorityUnresolved,
            "pending effect retains the native owner");
    current.hasOwner = 1;
    current.owner = grant;
    ++current.version;
    acknowledge(plan, &command, &current, &report);
    for (int tick = 0; tick < 2; ++tick) {
        require(rgnExecutionPropose(plan, &current, 1, &command, &report) == rgnReady
                    && command.kind == rgnCommandAdvance && command.end == tick + 1,
                "observed command advances the host trace");
        RgnExecutionSamples reference;
        require(rgnExecutionSample(plan, command.sequence, &world, 32, &reference) == rgnReady
                    && reference.end.hostState == steps[tick].terminal.hostState,
                "reference sampling uses the retained model and physical source");
        current.state = steps[tick].terminal;
        current.time = command.end;
        ++current.version;
        current.hasOwner = tick == 0;
        acknowledge(plan, &command, &current, &report);
    }
    require(report.phase == rgnExecCompleted && report.authority == rgnAuthorityFree
                && report.hasArrival && report.arrival.state.hostState == 103 && fixture.checks == 1
                && rgnPlanDestroy(plan) == rgnReady,
            "final observed receipt releases authority without calling retired validators");
    fixture.blocked = 1;
    require(rgnSteeringPreparePhase(&input, &composition, &host, &plan, &built) == rgnCollision
                && !plan && !built.hasExecution,
            "collision between endpoints prevents authority installation");
    const RgnSteeringCondition condition = {rgnSteeringSupportPresent, 1, 0};
    const RgnSteeringExtendedComposition unused = {.linear = key("test.unselected")};
    const RgnSteeringExtendedComposition choices[] = {ground ? composition : unused,
                                                      ground ? unused : composition};
    RgnSteeringSelection selection = {&condition, choices, 1, 2, 1};
    RgnSteeringSelectedPhaseReport selected;
    input.steering.maximumConversionBytes = 128;
    const int checks = fixture.checks;
    require(rgnSteeringPrepareSelectedPhase(&input, &selection, &host, &plan, &selected)
                    == rgnCollision
                && !plan && !selected.phase.hasExecution && selected.hasBranch
                && selected.branch == (ground ? 0 : 1) && fixture.checks == checks + 1,
            "physical refusal keeps the chosen branch and never evaluates another");
    selection.choiceCount = 1;
    require(rgnSteeringPrepareSelectedPhase(&input, &selection, &host, &plan, &selected)
                    == rgnInvalid
                && !plan && !selected.hasBranch && fixture.checks == checks + 1,
            "a missing fallback prevents host callbacks");
    const RgnSteeringGuardNode guards[] = {
        {.parent = 0, .end = 3, .kind = rgnSteeringGuardAll},
        {.parent = 0, .end = 2, .predicate = {rgnSteeringSupportPresent, 0, 0}},
        {.parent = 0, .end = 3, .predicate = {rgnSteeringSupportAny, 1, 0}},
    };
    const RgnSteeringGuardSelection guarded = {guards, choices, 3, 2, 1, 3, 2};
    input.steering.maximumConversionBytes = 512;
    require(rgnSteeringPrepareGuardPhase(&input, &guarded, &host, NULL, &plan, &selected)
                    == rgnCollision
                && !plan && selected.hasBranch && selected.branch == (ground ? 0 : 1)
                && fixture.checks == checks + 2,
            "guarded phase preserves a physical refusal and its chosen branch");
    fixture.blocked = 0;
    const RgnSteeringTargetMotion springTarget = {
        .velocity = {2, 0, 0}, .frame = frame, .observation = {27, 1}};
    RgnSteeringExtendedComposition springComposition = composition;
    RgnSteeringFacing springFacing = facing;
    springFacing.target = &composition.axes.target;
    springComposition.drive = NULL;
    springComposition.linear = key("rgn.spring");
    springComposition.axes.target = (RgnSteeringTarget){{0, 0, 0}, &springTarget};
    springComposition.axes.facing = &springFacing;
    RgnSteeringSpringRequest springRequest = {.composition = &springComposition,
                                              .settings = {.5, 1, 2, NULL}};
    require(rgnSteeringPreparePhaseWithSpring(&input, &springRequest, &host, NULL, &plan, &selected)
                    == rgnReady
                && plan && selected.phase.hasExecution && !selected.hasBranch
                && rgnPlanDestroy(plan) == rgnReady,
            "spring reaches the same checked physical preparation");
    fixture.blocked = 1;
    require(rgnSteeringPreparePhaseWithSpring(&input, &springRequest, &host, NULL, &plan, &selected)
                    == rgnCollision
                && !plan && !selected.phase.hasExecution,
            "spring cannot bypass the host sweep");
    fixture.blocked = 0;
    springRequest.settings.stiffness = -1;
    require(rgnSteeringPreparePhaseWithSpring(&input, &springRequest, &host, NULL, &plan, &selected)
                    == rgnInvalid
                && !plan
                && selected.phase.preference.preference.issue == rgnSteeringInvalidSettings,
            "bad spring gains reach phase diagnostics");
    fixture.endpointsOnly = 1;
    require(rgnSteeringPreparePhase(&input, &composition, &host, &plan, &built) != rgnReady
                && !plan,
            "endpoint-only proof cannot authorize the phase");
    fixture.endpointsOnly = 0;
    input.observedBody = 2;
    require(rgnSteeringPreparePhase(&input, &composition, &host, &plan, &built) == rgnInvalid
                && !plan,
            "body identity must match");
    input.observedBody = 1;
    input.steering.work = 0;
    require(rgnSteeringPreparePhase(&input, &composition, &host, &plan, &built) == rgnWorkLimit
                && !plan,
            "one explicit grant covers preparation");
    input.steering.work = 256;
    require(rgnSteeringPreparePhase(&input, &composition, &host, &plan, &built) == rgnReady && plan,
            "fresh phase before revision change");
    require(rgnSteeringPublishWorld(plan, (RgnRevision){21, 2}, frame) == rgnReady,
            "publish newer physical revision");
    current = (RgnObservation){.source = world, .state = start, .body = 1, .version = 1};
    require(rgnExecutionPropose(plan, &current, 1, &command, &report) == rgnReady
                && !command.sequence && report.movement == rgnStale
                && report.authority == rgnAuthorityFree && rgnPlanDestroy(plan) == rgnReady,
            "stale world cannot issue the first effect");
    retain(&input, &composition, &host, &current);
}

static void sidePreferences(void) {
    const RgnRevision frame = {31, 1}, revision = {32, 1};
    const RgnObservation observed = {.source = {33, 1}, .body = 1, .version = 1};
    RgnSteeringSideGuide guide = {.frame = {.forward = {1, 0, 0},
                                            .upHint = {0, 1, 0},
                                            .epoch = {frame, 0},
                                            .observation = revision},
                                  .expected = {frame, 0},
                                  .expectedGuide = revision,
                                  .minimumOffset = -2,
                                  .maximumOffset = 2,
                                  .side = rgnSteeringSideLeft};
    RgnSteeringPassingInput input = {.current = observed,
                                     .sampled = observed,
                                     .bodyEnvelope = {{-.2, -.2, -.3}, {.2, .2, .2}},
                                     .obstacleEnvelope = {{1, -.3, -.4}, {2, .3, .7}},
                                     .epoch = {frame, 0},
                                     .minimumOffset = .5,
                                     .clearance = .1};
    RgnSteeringSideReport report;
    require(rgnSteeringResolvePassingSide(&guide, &input, 2, &report) == rgnReady
                && report.hasNormal && report.work == 2 && report.normal.normal.z == -1
                && report.normal.signedDistance >= .7 && report.normal.signedDistance < .7 + 1e-12
                && report.normal.epoch.frame.identity == frame.identity,
            "left correction sizes asymmetric envelopes along the guide");
    const RgnSteeringKey expectedKey = key("rgn.maintain-plane");
    require(report.normal.strategy.bytes == expectedKey.bytes
                && memcmp(report.normal.strategy.data, expectedKey.data, expectedKey.bytes) == 0,
            "returned correction carries the native composition key");
    guide.side = rgnSteeringSideRight;
    require(rgnSteeringResolvePassingSide(&guide, &input, 2, &report) == rgnReady
                && report.hasNormal && report.normal.signedDistance <= -1.1
                && report.normal.signedDistance > -1.1 - 1e-12,
            "right correction uses the other envelope faces");
    require(rgnSteeringResolveKeepSide(&guide, .5, 1, &report) == rgnReady && report.hasNormal
                && report.work == 1 && report.normal.signedDistance == -.5,
            "keep side uses the requested offset without a sampled obstacle");
    guide.minimumOffset = -1;
    require(rgnSteeringResolvePassingSide(&guide, &input, 2, &report) == rgnInvalid
                && !report.hasNormal && report.issue == rgnSteeringIncompatibleAxis,
            "offset beyond the guide interval is refused");
    guide.minimumOffset = -2;
    require(rgnSteeringResolvePassingSide(&guide, &input, 1, &report) == rgnWorkLimit
                && report.work == 1 && !report.hasNormal,
            "a truncated work grant never returns partial guidance");
    ++input.current.version;
    require(rgnSteeringResolvePassingSide(&guide, &input, 2, &report) == rgnStale
                && !report.hasNormal && report.issue == rgnSteeringStaleTarget,
            "sampled body must match the current observation");
    ++guide.expectedGuide.revision;
    require(rgnSteeringResolveKeepSide(&guide, .5, 1, &report) == rgnStale && !report.hasNormal,
            "guide revision must match even without a sampled obstacle");
    guide.side = UINT32_MAX;
    require(rgnSteeringResolveKeepSide(&guide, .5, 1, &report) == rgnInvalid && !report.work
                && !report.hasNormal,
            "unknown sides are rejected at the ABI boundary");
}

static void sectionPreferences(void) {
    const RgnRevision frame = {34, 1}, revision = {35, 1};
    const RgnSteeringEpoch epoch = {frame, 0};
    const RgnSteeringLaneSection lane = {.frame = {.origin = {10, 0, 0},
                                                   .forward = {1, 0, 0},
                                                   .upHint = {0, 1, 0},
                                                   .epoch = epoch,
                                                   .observation = revision},
                                         .minimumOffset = -1,
                                         .maximumOffset = 1,
                                         .length = 4};
    RgnSteeringSectionQuery query = {.expected = epoch,
                                     .expectedGuide = revision,
                                     .position = {10.5, 0, .5},
                                     .lookAhead = 1,
                                     .work = 1};
    RgnSteeringSectionReport result;
    require(rgnSteeringFollowLane(&lane, &query, &result) == rgnReady
                && result.diagnostics.hasTarget && result.diagnostics.work == 1
                && !result.diagnostics.conversionPeakBytes && !result.hasNormal
                && result.target.position.x == 11.5 && result.target.position.z == .5
                && result.target.hasMotion
                && result.target.motion.timeModel == rgnSteeringInstantaneousTarget
                && result.target.motion.observation.identity == revision.identity
                && result.target.motion.sampledAt == 0 && result.target.motion.validUntil == 0,
            "lane aim preserves the lateral offset and its exact native validity");
    const RgnSteeringSectionReport retained = result;
    require(rgnSteeringCenterLane(&lane, &query, &result) == rgnReady && result.hasNormal
                && result.target.position.x == retained.target.position.x
                && result.normal.normal.z == -1 && result.normal.signedDistance == 0,
            "lane center keeps the aim and returns a center plane");
    query.position.x = 13.75;
    query.lookAhead = 4;
    require(rgnSteeringFollowLane(&lane, &query, &result) == rgnReady
                && result.target.position.x == 14 && retained.target.position.x == 11.5
                && retained.linear.bytes == sizeof("rgn.arrive") - 1
                && memcmp(retained.linear.data, "rgn.arrive", retained.linear.bytes) == 0,
            "lane aim stops at its end and earlier reports retain their values");

    RgnSteeringCorridorSection corridor = {.bounds = {{-1, -1, -1}, {4, 3, 2}},
                                           .target = {2, 2, 1},
                                           .epoch = epoch,
                                           .revision = revision};
    query.position = (RgnVec3){0};
    query.lookAhead = 1.5;
    require(rgnSteeringFollowCorridor(&corridor, &query, &result) == rgnReady && !result.hasNormal
                && result.target.position.x == 1 && result.target.position.y == 1
                && result.target.position.z == .5,
            "corridor aim approaches the declared corner within look-ahead");
    query.position = corridor.target;
    corridor.bounds = (RgnBounds){{1, 1, 0}, {6, 4, 3}};
    corridor.target = (RgnVec3){3, 2, 1};
    ++corridor.revision.revision;
    require(rgnSteeringFollowCorridor(&corridor, &query, &result) == rgnStale
                && !result.diagnostics.hasTarget,
            "the handoff needs the new guide revision");
    query.expectedGuide = corridor.revision;
    require(rgnSteeringFollowCorridor(&corridor, &query, &result) == rgnReady
                && result.target.position.x == 3 && result.target.motion.observation.revision == 2,
            "new corridor aim resolves from the observed overlap");
    query.expected.time = .5;
    require(rgnSteeringFollowCorridor(&corridor, &query, &result) == rgnStale
                && !result.diagnostics.hasTarget,
            "an expired section cannot issue guidance");
    query.expected = epoch;
    query.position.x = 7;
    require(rgnSteeringFollowCorridor(&corridor, &query, &result) == rgnInvalid
                && result.diagnostics.issue == rgnSteeringIncompatibleAxis
                && !result.diagnostics.hasTarget,
            "position outside the corridor cannot issue guidance");
    query.work = 0;
    require(rgnSteeringFollowCorridor(&corridor, &query, &result) == rgnWorkLimit
                && !result.diagnostics.work && !result.diagnostics.hasTarget,
            "quota refusal leaves no partial target");
}

static void fieldPreferences(void) {
    const RgnRevision frame = {40, 1}, field = {41, 1}, model = {42, 1};
    RgnSteeringFieldObservation current = {.body = {.source = {43, 1},
                                                    .body = 1,
                                                    .version = 1,
                                                    .state = {.support = 2, .hasSupport = 1}},
                                           .epoch = {frame, 0},
                                           .field = field};
    RgnSteeringVectorSample vector = {.observed = current, .velocity = {1, 1, 2}, .hasVelocity = 1};
    RgnSteeringSurfaceSample slope = {.observed = current, .support = 2, .normal = {0, 1, 1}};
    RgnSteeringSampleReport result;
    require(rgnSteeringFollowVectorField(&vector, &current, 1, &result) == rgnReady
                && result.hasPreference && result.work == 1
                && result.value.drive.value.velocity.z == 2,
            "vector field carries the native velocity preference");
    require(rgnSteeringFollowSurfaceFlow(&vector, &slope, &current, 2, &result) == rgnReady
                && result.hasPreference && result.work == 2
                && result.value.drive.value.velocity.x == 1
                && fabs(result.value.drive.value.velocity.y + .5) < 1e-12
                && fabs(result.value.drive.value.velocity.z - .5) < 1e-12,
            "surface flow projects onto the observed tangent");
    vector.velocity = (RgnVec3){0};
    require(rgnSteeringFollowVectorField(&vector, &current, 1, &result) == rgnReady
                && result.hasPreference && result.value.drive.value.velocity.x == 0,
            "literal zero is a valid field sample");
    vector.hasVelocity = 0;
    require(rgnSteeringFollowVectorField(&vector, &current, 1, &result) == rgnMissingData
                && result.issue == rgnSteeringMissingFieldSample && !result.hasPreference,
            "missing coverage has a distinct diagnostic");
    vector.hasVelocity = 1;
    ++current.body.version;
    require(rgnSteeringFollowVectorField(&vector, &current, 1, &result) == rgnStale
                && !result.hasPreference,
            "field sample must match the current body");
    --current.body.version;
    ++slope.support;
    require(rgnSteeringFollowSurfaceFlow(&vector, &slope, &current, 2, &result) == rgnInvalid
                && result.issue == rgnSteeringIncompatibleAxis && !result.hasPreference,
            "surface flow requires the current support");
    --slope.support;
    require(rgnSteeringFollowSurfaceFlow(&vector, &slope, &current, 1, &result) == rgnWorkLimit
                && result.work == 1 && !result.hasPreference,
            "projection respects the work quota");

    RgnSteeringSurfaceReference plane = {.observed = current, .normal = {-1, 1, 0}, .hasPlane = 1};
    RgnSteeringTerrainSettings terrain = {
        .elevationAxis = {0, 2, 0}, .clearance = 1, .minimumAlignment = .5};
    require(rgnSteeringFollowSurface(&plane, &current, -.25, 1, &result) == rgnReady
                && result.hasPreference && result.value.normal.signedDistance == -.25,
            "surface following preserves the requested signed distance");
    require(rgnSteeringFollowTerrain(&plane, &current, &terrain, 1, &result) == rgnReady
                && fabs(result.value.normal.signedDistance - sqrt(.5)) < 1e-12,
            "terrain following converts axial clearance on the slope");
    terrain.elevationAxis.y = -1;
    require(rgnSteeringFollowTerrain(&plane, &current, &terrain, 1, &result) == rgnInvalid
                && !result.hasPreference,
            "terrain rejects an incompatible elevation axis");
    plane.hasPlane = 0;
    require(rgnSteeringFollowSurface(&plane, &current, 0, 1, &result) == rgnMissingData
                && result.issue == rgnSteeringMissingFieldSample && !result.hasPreference,
            "missing plane coverage is explicit");
    plane.hasPlane = 2;
    require(rgnSteeringFollowSurface(&plane, &current, 0, 1, &result) == rgnInvalid && !result.work,
            "noncanonical flags fail at the C boundary");

    vector.velocity = (RgnVec3){.25, .75, -.125};
    RgnSteeringClimbSupport contact = {
        .surface = {.observed = current, .support = 2, .normal = {2, 0, 0}},
        .movement = model,
        .hasMovement = 1};
    require(rgnSteeringClimbDirection(&vector, &contact, &current, model, 3, &result) == rgnReady
                && result.hasPreference && result.work == 3
                && result.value.drive.value.velocity.x == 0
                && result.value.drive.value.velocity.y == .75
                && result.value.drive.value.velocity.z == -.125,
            "authorized climbing uses the shared tangent projection");
    require(rgnSteeringClimbDirection(&vector, &contact, &current, model, 2, &result)
                    == rgnWorkLimit
                && result.work == 2 && !result.hasPreference,
            "climb cannot bypass the work grant");
    ++contact.movement.revision;
    require(rgnSteeringClimbDirection(&vector, &contact, &current, model, 3, &result) == rgnStale
                && !result.hasPreference,
            "movement authorization is revision specific");
    contact.hasMovement = 0;
    require(rgnSteeringClimbDirection(&vector, &contact, &current, model, 3, &result) == rgnInvalid
                && !result.hasPreference,
            "climb requires host authorization");
}

int main(void) {
    sidePreferences();
    sectionPreferences();
    fieldPreferences();
    course(1);
    course(0);
    return 0;
}
