// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static const RgnTriangle platforms[] = {{{0, 0, -3}, {0, 0, 3}, {4, 0, 3}},
                                        {{0, 0, -3}, {4, 0, 3}, {4, 0, -3}},
                                        {{12, 0, -3}, {12, 0, 3}, {16, 0, 3}},
                                        {{12, 0, -3}, {16, 0, 3}, {16, 0, -3}}};
static const RgnVolumeVariant variant = {{0, 0, 0}, 0};

static RgnMove motion(uint64_t id, uint32_t contact, uint32_t endpoints, double range) {
    return (RgnMove){.model = {id, 1},
                     .speed = 20,
                     .acceleration = 40,
                     .range = range,
                     .maximumDuration = 2,
                     .generationDistance = range,
                     .duration = 2,
                     .costPerSecond = 1,
                     .metric = rgnSpatial,
                     .contact = contact,
                     .endpoints = endpoints};
}

static RgnMixedInput fixture(void) {
    return (RgnMixedInput){
        .ground = {.world = {1, 1},
                   .request = {2, 1},
                   .gravity = {0, -10, 0},
                   .localBounds = {{-1, -1, -4}, {17, 4, 4}},
                   .initial = {.position = {1, .5, 0}, .support = 1, .hasSupport = 1},
                   .terminal = {.position = {15, .5, 0}, .support = 2, .hasSupport = 1},
                   .body = 42,
                   .up = rgnPositiveY,
                   .strategy = rgnAStar,
                   .cellSize = .25,
                   .cellHeight = .125,
                   .bodyHeight = 1,
                   .bodyRadius = .125,
                   .climb = .25,
                   .inputError = 1e-5,
                   .slopeDegrees = 45,
                   .contourErrorCells = 1.3F,
                   .edgeLengthCells = 12,
                   .verticesPerPolygon = 6,
                   .edgeSpacing = 1,
                   .projectionDistance = 1,
                   .positionError = 1e-6,
                   .velocityError = 1e-6,
                   .timeError = 1e-6,
                   .maximumStep = .125,
                   .work = 4000000,
                   .inputBytes = 4096,
                   .meshTemporaryBytes = 1 << 24,
                   .meshRetainedBytes = 1 << 22,
                   .meshCells = 1 << 20,
                   .sourceStates = 1024,
                   .sourceBytes = 1 << 22,
                   .searchStates = 1024,
                   .queueEntries = 2048,
                   .searchBytes = 1 << 22,
                   .pathBytes = 1 << 20,
                   .checkBytes = 1 << 18,
                   .sequencePhases = 16,
                   .sequenceScratchBytes = 1 << 20,
                   .sequenceBytes = 1 << 20,
                   .samplingBytes = 1 << 18,
                   .movementChoices = 4},
        .volume = {.origin = {3, 2, -2},
                   .localBounds = {{0, 0, 0}, {10, 4, 4}},
                   .maximumDepth = 3,
                   .temporaryBytes = 1 << 20,
                   .retainedBytes = 1 << 20,
                   .cells = 1024,
                   .sourceBytes = 1 << 20,
                   .sourceScratchBytes = 1 << 20,
                   .proposalsPerState = 64},
        .departure = {.ground = {.position = {3, .5, 0}, .support = 1, .hasSupport = 1},
                      .volume = {.position = {1, 1, 2}},
                      .transfer = motion(4, rgnEndpointSupport, rgnSupportAny, 5)},
        .arrival = {.ground = {.position = {13, .5, 0}, .support = 2, .hasSupport = 1},
                    .volume = {.position = {9, 1, 2}},
                    .transfer = motion(6, rgnEndpointSupport, rgnSupportAny, 5)}};
}

typedef struct Host {
    unsigned samples, classifications, validations;
    RgnBounds localBounds;
    RgnStatus classification;
    int refuseTransfer;
} Host;

static void require(int condition, const char* message) {
    if (!condition) {
        fprintf(stderr, "%s\n", message);
        exit(1);
    }
}

static RgnStatus sample(void* user,
                        uint32_t polygon,
                        const RgnVec3* point,
                        RgnState* state,
                        uint64_t available,
                        uint64_t* work) {
    Host* host = user;
    ++host->samples;
    (void)polygon;
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    *state = (RgnState){
        .position = {point->x, .5, point->z}, .support = point->x < 8 ? 1 : 2, .hasSupport = 1};
    return rgnReady;
}

static RgnStatus classify(
    void* user, const RgnBounds* bounds, uint32_t* region, uint64_t available, uint64_t* work) {
    Host* host = user;
    ++host->classifications;
    const RgnBounds expected = host->localBounds;
    require(
        bounds->minimum.x == expected.minimum.x && bounds->maximum.x == expected.maximum.x
            && bounds->minimum.y == expected.minimum.y && bounds->maximum.y == expected.maximum.y
            && bounds->minimum.z == expected.minimum.z && bounds->maximum.z == expected.maximum.z,
        "classifier uses Volume-local bounds");
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    *region = rgnVolumeFree;
    return host->classification;
}

static RgnStatus validate(void* user,
                          uint64_t body,
                          const RgnPhase* phase,
                          const RgnBounds* bounds,
                          uint64_t trajectoryToken,
                          uint64_t available,
                          uint64_t* work) {
    Host* host = user;
    ++host->validations;
    require(body == 42 && rgnPlanDestroy(NULL) == rgnReentrant, "shared body and callback guard");
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    if (phase->initial.hasSupport != phase->terminal.hasSupport) {
        require(phase->model.identity == 4 || phase->model.identity == 6,
                "declared transfers bridge support semantics");
        return host->refuseTransfer ? rgnCollision : rgnReady;
    }
    switch (phase->model.identity) {
        case 3:
            return phase->initial.support == phase->terminal.support ? rgnReady : rgnCollision;
        case 4:
        case 5:
            require(!phase->initial.hasSupport, "Volume has free endpoints");
            require(bounds->minimum.x >= 3 && bounds->minimum.y >= 2,
                    "swept validator sees world-space Volume trajectory");
            return rgnReady;
        default:
            require(0, "host receives only declared models");
            return rgnCallbackFailure;
    }
}

static RgnStatus prepare(const RgnMixedInput* input,
                         const RgnPlacementRotation* frame,
                         const RgnMixedHost* host,
                         RgnPlan** plan,
                         RgnPlanReport* report) {
    const RgnMove ground = motion(3, rgnContinuousSupport, rgnSupportRequired, 4);
    const RgnVolumeMove volume = {motion(5, rgnEndpointSupport, rgnSupportForbidden, 10), 40};
    if (frame)
        return rgnMixedPlanInFrame(
            input, frame, platforms, 4, &ground, 1, &variant, 1, &volume, 1, host, plan, report);
    return rgnMixedPlan(
        input, platforms, 4, &ground, 1, &variant, 1, &volume, 1, host, plan, report);
}

static RgnStatus finish(RgnPlan* plan, RgnPlanReport* report, RgnStatus status) {
    for (unsigned i = 0; status == rgnPlanning && i < 128; ++i)
        status = rgnPlanAdvance(plan, 32, report);
    return status;
}

static int near(RgnVec3 left, RgnVec3 right) {
    return fabs(left.x - right.x) < 1e-6 && fabs(left.y - right.y) < 1e-6
           && fabs(left.z - right.z) < 1e-6;
}

static void advance(RgnPlan* plan, const RgnExecutionCommand* command, RgnObservation* observed) {
    RgnExecutionSamples samples;
    require(rgnExecutionSample(plan, command->sequence, &observed->source, 16, &samples)
                == rgnReady,
            "one plan supplies references in every phase");
    const double dt = command->end - command->begin;
    const RgnVec3 a = samples.begin.acceleration, b = samples.end.acceleration;
    RgnVec3* p = &observed->state.position;
    RgnVec3* v = &observed->state.velocity;
    *p = (RgnVec3){p->x + v->x * dt + (2 * a.x + b.x) * dt * dt / 6,
                   p->y + v->y * dt + (2 * a.y + b.y) * dt * dt / 6,
                   p->z + v->z * dt + (2 * a.z + b.z) * dt * dt / 6};
    *v = (RgnVec3){
        v->x + (a.x + b.x) * dt / 2, v->y + (a.y + b.y) * dt / 2, v->z + (a.z + b.z) * dt / 2};
    observed->time += dt;
    observed->state.hasSupport = fabs(p->y - .5) < 1e-6;
    observed->state.support = observed->state.hasSupport ? (p->x < 8 ? 1 : 2) : 0;
    if (command->phaseFinal && command->releasesAtPhaseEnd)
        observed->hasOwner = 0;
}

enum FrameCase {
    translated,
    cardinal,
    noncardinal
};

static RgnPlacementRotation orient(RgnMixedInput* input, enum FrameCase mode) {
    if (mode == cardinal) {
        // The independent +90 degree Y oracle maps (x,y,z) to (z,y,-x).
        input->volume.localBounds = (RgnBounds){{-4, 0, 0}, {6, 4, 10}};
        input->departure.volume.position = (RgnVec3){-2, 1, 1};
        input->arrival.volume.position = (RgnVec3){-2, 1, 9};
        input->departure.volume.velocity = (RgnVec3){0, 1, 1};
        input->arrival.volume.velocity = (RgnVec3){0, -1, 1};
        return (RgnPlacementRotation){
            {rgnRotationCardinal, rgnAxisNegativeZ, rgnAxisPositiveY, rgnAxisPositiveX, 0, {0}},
            0,
            0};
    }
    // Quaternion (2,0,1,0) has cos=3/5, sin=4/5 around Y.
    input->volume.origin = (RgnVec3){4, 2, 0};
    input->volume.localBounds = (RgnBounds){{-4, 0, -4}, {10, 4, 10}};
    input->departure.volume.position = (RgnVec3){0, 1, 0};
    input->arrival.volume.position = (RgnVec3){24.0 / 5, 1, 32.0 / 5};
    input->departure.volume.velocity = (RgnVec3){1, 1, 0};
    input->arrival.volume.velocity = (RgnVec3){1, -1, 0};
    return (RgnPlacementRotation){{rgnRotationQuaternion, 0, 0, 0, 2, {0, 1, 0}}, 1e-10, 1e-12};
}

static int sameState(RgnState a, RgnState b) {
    return a.position.x == b.position.x && a.position.y == b.position.y
           && a.position.z == b.position.z && a.velocity.x == b.velocity.x
           && a.velocity.y == b.velocity.y && a.velocity.z == b.velocity.z
           && a.hostState == b.hostState && a.hasSupport == b.hasSupport && a.support == b.support;
}

static int sameTransfer(RgnPhase a, RgnPhase b) {
    return a.model.identity == b.model.identity && a.model.revision == b.model.revision
           && a.contact == b.contact && a.duration == b.duration && a.cost == b.cost
           && sameState(a.initial, b.initial) && sameState(a.terminal, b.terminal);
}

static RgnStatus openSmoothed(const RgnMixedInput* input,
                              const RgnPlacementRotation* frame,
                              const RgnMixedHost* host,
                              RgnPlan** plan,
                              RgnPlanReport* report) {
    const RgnMove ground = motion(3, rgnContinuousSupport, rgnSupportRequired, 4);
    RgnVolumeMove volume = {motion(5, rgnEndpointSupport, rgnSupportForbidden, 10), 40};
    volume.movement.model.revision = 2;
    // Search legs have a shorter generation reach than the model's actual
    // capabilities. Smoothing may combine the two air legs into one.
    volume.movement.generationDistance = 6;
    volume.movement.maximumDuration = 4;
    const uint32_t passes[] = {rgnSmoothGreedyShortcut, rgnSmoothCatmullRom};
    const RgnSmoothingSettings settings = {.strategies = passes,
                                           .strategyCount = 2,
                                           .maximumPasses = 2,
                                           .maximumConfigurationBytes = 1024,
                                           .maximumAttempts = 32,
                                           .maximumSpan = 8,
                                           .maximumModels = 1,
                                           .maximumFixedJunctions = 4,
                                           .maximumScratchBytes = 1 << 18,
                                           .maximumOutputBytes = 1 << 18};
    return rgnMixedPlanWithSmoothing(input,
                                     frame,
                                     platforms,
                                     4,
                                     &ground,
                                     1,
                                     &variant,
                                     1,
                                     &volume,
                                     1,
                                     host,
                                     &settings,
                                     plan,
                                     report);
}

static void smoothMixed(RgnPlan* plan, Host* host, RgnPlanReport* planning) {
    require(planning->phases == 6 && planning->duration == 12,
            "two eligible air legs before smoothing");
    RgnPhase takeoff, landing, firstAir;
    require(
        rgnPlanPhase(plan, 1, &takeoff) == rgnReady && rgnPlanPhase(plan, 4, &landing) == rgnReady
            && rgnPlanPhase(plan, 2, &firstAir) == rgnReady
            && takeoff.model.identity != firstAir.model.identity && firstAir.model.revision == 2,
        "capture both declared transfers");
    RgnRevision sequence;
    require(rgnPlanSmoothingRevision(plan, &sequence) == rgnReady,
            "read the mixed proposal version");
    uint64_t model = 1;
    const uint64_t fixed = 2;
    RgnSmoothingInput input = {.sequence = sequence,
                               .permissions = {8, 1},
                               .output = {sequence.identity, sequence.revision + 1},
                               .modelPhases = &model,
                               .fixedJunctions = &fixed,
                               .modelCount = 1,
                               .junctionCount = 1,
                               .work = 1 << 20,
                               .maximumInputBytes = 1024,
                               .allowReshape = 1};
    RgnSmoothingReport report;
    require(rgnPlanSmooth(plan, &input, &report) == rgnRefused && !report.committed,
            "the port model is outside the host smoothing permission");
    model = 2;
    const uint64_t additional = 3;
    input.fixedJunctions = &additional;
    require(rgnPlanSmooth(plan, &input, &report) == rgnMemoryLimit && !report.committed,
            "requested and automatic junctions share one boundary count");
    input.fixedJunctions = &fixed;
    input.maximumInputBytes = 24;
    require(rgnPlanSmooth(plan, &input, &report) == rgnMemoryLimit && !report.committed,
            "automatically protected junctions consume the input quota");
    input.maximumInputBytes = 1024;
    host->refuseTransfer = 1;
    require(rgnPlanSmooth(plan, &input, &report) == rgnRefused && !report.committed
                && report.plan.phases == planning->phases,
            "transfer validation protects the old proposal");
    host->refuseTransfer = 0;
    require(rgnPlanSmooth(plan, &input, &report) == rgnReady && report.committed && report.changed
                && report.completedPasses == 2 && report.plan.phases == 5
                && report.plan.duration == planning->duration && report.work <= input.work,
            "only the eligible air legs are shortened");
    RgnPhase afterTakeoff, afterLanding, air;
    require(rgnPlanPhase(plan, 1, &afterTakeoff) == rgnReady && sameTransfer(takeoff, afterTakeoff)
                && rgnPlanPhase(plan, 3, &afterLanding) == rgnReady
                && sameTransfer(landing, afterLanding) && rgnPlanPhase(plan, 2, &air) == rgnReady
                && air.duration == 4,
            "the port phases and their times survive the chain");
    *planning = report.plan;
}

static void journey(int interrupt, enum FrameCase mode, int smoothing) {
    Host host = {0};
    const RgnMixedHost callbacks = {sample, classify, validate, &host};
    RgnMixedInput input = fixture();
    RgnPlacementRotation frame = {0};
    if (mode != translated)
        frame = orient(&input, mode);
    host.localBounds = input.volume.localBounds;
    RgnPlan* plan = NULL;
    RgnPlanReport planning;
    const RgnPlacementRotation* orientation = mode == translated ? NULL : &frame;
    RgnStatus status = smoothing ? openSmoothed(&input, orientation, &callbacks, &plan, &planning)
                                 : prepare(&input, orientation, &callbacks, &plan, &planning);
    require(plan && host.classifications && host.samples, "both child sources constructed");
    const unsigned samples = host.samples, classifications = host.classifications;
    // Construction borrows the request and geometry arrays only for the call.
    input.departure.transfer.model.identity = 0;
    frame.rotation.scalar = 0;
    status = finish(plan, &planning, status);
    if (status != rgnReady)
        fprintf(stderr, "mixed status=%u work=%llu\n", status, (unsigned long long)planning.work);
    require(status == rgnReady, "mixed proposal is prepared");
    if (smoothing)
        smoothMixed(plan, &host, &planning);
    const double duration = smoothing ? 12 : 10;
    require(planning.phases == 5 && planning.duration == duration && planning.cost == duration,
            "five exact mixed phases");
    for (uint64_t i = 0; i < planning.phases; ++i) {
        RgnPhase phase;
        const uint64_t expectedModel = i == 4 ? 3 : i + 3;
        require(rgnPlanPhase(plan, i, &phase) == rgnReady && phase.model.identity == expectedModel,
                "path uses ground, both declared ports, and Volume in order");
        if (i == 2 && mode != translated) {
            const double vx = mode == cardinal ? 1 : .6, vz = mode == cardinal ? 0 : -.8;
            require(near(phase.initial.position, (RgnVec3){4, 3, 0})
                        && near(phase.terminal.position, (RgnVec3){12, 3, 0})
                        && near(phase.initial.velocity, (RgnVec3){vx, 1, vz})
                        && near(phase.terminal.velocity, (RgnVec3){vx, -1, vz}),
                    "world positions and nonzero velocities match the independent rotation oracle");
        }
    }

    const RgnRevision grant = {10, 1};
    RgnObservation observed = {.source = input.ground.world,
                               .state = input.ground.initial,
                               .body = input.ground.body,
                               .version = 1};
    RgnExecutionReport report;
    require(rgnExecutionAdmit(plan, &grant, &report) == rgnReady, "admit one mixed authority");
    unsigned transitions = 0;
    for (unsigned i = 0; i < 128; ++i) {
        RgnExecutionCommand command;
        require(rgnExecutionPropose(plan, &observed, .125, &command, &report) == rgnReady
                    && command.sequence && command.execution.identity == grant.identity
                    && report.authority == rgnAuthorityUnknown,
                "one execution grant and command at a time");
        if (command.kind == rgnCommandBegin) {
            observed.owner = grant;
            observed.hasOwner = 1;
        } else if (command.kind == rgnCommandAdvance) {
            advance(plan, &command, &observed);
        } else if (command.kind == rgnCommandTransition) {
            ++transitions;
            require(observed.hasOwner
                        && near(observed.state.position, command.phase.initial.position)
                        && near(observed.state.velocity, command.phase.initial.velocity),
                    "junction preserves physical state and ownership");
        } else {
            require(interrupt && command.kind == rgnCommandInterrupt, "explicit interruption only");
            const double brakingTime = .125;
            observed.state.position.x += observed.state.velocity.x * brakingTime / 2;
            observed.state.position.y += observed.state.velocity.y * brakingTime / 2;
            observed.state.position.z += observed.state.velocity.z * brakingTime / 2;
            observed.state.velocity = (RgnVec3){0};
            observed.time += brakingTime;
            observed.hasOwner = 0;
        }
        ++observed.version;
        if (interrupt && command.kind == rgnCommandAdvance && command.phase.model.identity == 5) {
            const RgnExecutionReceipt unknown = {
                .execution = grant, .sequence = command.sequence, .disposition = rgnReceiptUnknown};
            require(rgnExecutionAcknowledge(plan, &unknown, &report) == rgnReady
                        && report.authority == rgnAuthorityUnknown
                        && rgnPlanDestroy(plan) == rgnAuthorityUnresolved
                        && rgnExecutionInterrupt(plan, &report) == rgnReady,
                    "unknown Volume receipt pins the mixed authority until reconciliation");
            RgnExecutionCommand deferred;
            require(rgnExecutionPropose(plan, &observed, .125, &deferred, &report) == rgnReady
                        && !deferred.sequence,
                    "unknown effect is never replayed");
        }
        const RgnExecutionReceipt receipt = {.observation = observed,
                                             .execution = grant,
                                             .sequence = command.sequence,
                                             .disposition = rgnReceiptApplied,
                                             .hasObservation = 1};
        require(rgnExecutionAcknowledge(plan, &receipt, &report) == rgnReady, "observed receipt");
        if (report.phase == rgnExecCompleted || report.phase == rgnExecInterrupted)
            break;
    }
    require(report.authority == rgnAuthorityFree && !observed.hasOwner && host.samples == samples
                && host.classifications == classifications,
            "released authority uses retained planning data");
    if (interrupt)
        require(report.phase == rgnExecInterrupted && !report.hasArrival && transitions == 2,
                "stop reconciles while airborne");
    else
        require(report.phase == rgnExecCompleted && report.hasArrival && transitions == 4
                    && report.arrival.time == planning.duration
                    && near(report.arrival.state.position, input.ground.terminal.position)
                    && report.arrival.state.support == input.ground.terminal.support,
                "arrival confirmed after observed landing");
    require(rgnPlanDestroy(plan) == rgnReady, "destroy released mixed plan");
}

static void rejectInFrame(RgnMixedInput input,
                          const RgnPlacementRotation* frame,
                          Host host,
                          int missingClassifier,
                          RgnStatus expected) {
    host.localBounds = input.volume.localBounds;
    RgnMixedHost callbacks = {sample, missingClassifier ? NULL : classify, validate, &host};
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    RgnStatus status = prepare(&input, frame, &callbacks, &plan, &report);
    status = finish(plan, &report, status);
    if (status != expected)
        fprintf(stderr, "mixed rejection expected=%u got=%u\n", expected, status);
    require(status == expected && report.status == status && report.work <= input.ground.work,
            "explicit bounded mixed refusal");
    if (frame && (expected == rgnInvalid || expected == rgnMemoryLimit || expected == rgnWorkLimit))
        require(!host.samples && !host.classifications,
                "frame and quota preflight precede host queries");
    if (plan)
        require(rgnPlanDestroy(plan) == rgnReady, "refused plan has no execution authority");
}

static void reject(RgnMixedInput input, Host host, int missingClassifier, RgnStatus expected) {
    rejectInFrame(input, NULL, host, missingClassifier, expected);
}

static void frameFailures(void) {
    RgnMixedInput input = fixture();
    const RgnPlacementRotation valid = orient(&input, noncardinal);
    RgnPlacementRotation frame = {0};
    rejectInFrame(input, &frame, (Host){0}, 0, rgnInvalid);
    frame = valid;
    frame.maximumPositionError = -1;
    rejectInFrame(input, &frame, (Host){0}, 0, rgnInvalid);
    input.arrival.volume.hasSupport = 1;
    rejectInFrame(input, &valid, (Host){0}, 0, rgnInvalid);
    input.arrival.volume.hasSupport = 0;
    frame = valid;
    frame.maximumVelocityError = 0;
    rejectInFrame(input, &frame, (Host){0}, 0, rgnNumericRange);
    frame = valid;
    frame.maximumPositionError = 0;
    input.volume.origin.z = 2;
    input.departure.volume.position.x = 0x1p-52;
    rejectInFrame(input, &frame, (Host){0}, 0, rgnNumericRange);

    input = fixture();
    frame = orient(&input, cardinal);
    input.ground.work = 9;
    rejectInFrame(input, &frame, (Host){0}, 0, rgnWorkLimit);
    input.ground.work = 4000000;
    input.ground.inputBytes = 4 * sizeof(RgnTriangle) + 2 * sizeof(RgnMixedPort) + sizeof(RgnMove)
                              + sizeof(RgnVolumeVariant) + sizeof(RgnVolumeMove);
    rejectInFrame(input, &frame, (Host){0}, 0, rgnMemoryLimit);
}

static void mixedSession(void) {
    const RgnMixedInput scene = fixture();
    const RgnGroundInput ground = scene.ground;
    const RgnNavigationProfileInput settings = {.profile = {12, 1},
                                                .catalogue = {11, 1},
                                                .strategy = ground.strategy,
                                                .positionError = ground.positionError,
                                                .velocityError = ground.velocityError,
                                                .timeError = ground.timeError,
                                                .maximumStep = ground.maximumStep,
                                                .searchStates = ground.searchStates,
                                                .queueEntries = ground.queueEntries,
                                                .searchBytes = ground.searchBytes,
                                                .pathBytes = ground.pathBytes,
                                                .checkBytes = ground.checkBytes,
                                                .sequencePhases = ground.sequencePhases,
                                                .sequenceScratchBytes = ground.sequenceScratchBytes,
                                                .sequenceBytes = ground.sequenceBytes,
                                                .samplingBytes = ground.samplingBytes,
                                                .work = 2048,
                                                .inputBytes = 4096,
                                                .movementEntries = 4,
                                                .movementKeyBytes = 64,
                                                .catalogueBytes = 8192,
                                                .selectionBytes = 8192};
    const RgnSteeringKey keys[] = {{"ground", 6}, {"volume", 6}, {"out", 3}, {"in", 2}};
    const RgnNamedNavigationMove catalogue[] = {
        {keys[0], motion(3, rgnContinuousSupport, rgnSupportRequired, 4), 0, 0, 0},
        {keys[1], motion(5, rgnEndpointSupport, rgnSupportForbidden, 10), 40, 1, 0},
        {keys[2], scene.departure.transfer, 0, 0, 0},
        {keys[3], scene.arrival.transfer, 0, 0, 0}};
    const RgnNavigationRepairSettings repair = {{12, 2}, rgnDStarLite, 0, 1 << 20, 8};
    RgnNavigationProfile* profile = NULL;
    uint64_t setupWork = 0;
    require(rgnNavigationProfileCreateWithRepair(
                &settings, catalogue, 4, keys, 4, NULL, &repair, &profile, &setupWork)
                == rgnReady,
            "resolve mixed profile and repair selection");
    const RgnMixedProfileRequest request = {
        .ground = {.world = ground.world,
                   .request = ground.request,
                   .gravity = ground.gravity,
                   .localBounds = ground.localBounds,
                   .initial = ground.initial,
                   .terminal = ground.terminal,
                   .body = ground.body,
                   .up = ground.up,
                   .cellSize = ground.cellSize,
                   .cellHeight = ground.cellHeight,
                   .bodyHeight = ground.bodyHeight,
                   .bodyRadius = ground.bodyRadius,
                   .climb = ground.climb,
                   .inputError = ground.inputError,
                   .slopeDegrees = ground.slopeDegrees,
                   .contourErrorCells = ground.contourErrorCells,
                   .edgeLengthCells = ground.edgeLengthCells,
                   .verticesPerPolygon = ground.verticesPerPolygon,
                   .work = ground.work,
                   .inputBytes = ground.inputBytes,
                   .meshTemporaryBytes = ground.meshTemporaryBytes,
                   .meshRetainedBytes = ground.meshRetainedBytes,
                   .meshCells = ground.meshCells},
        .groundSource = {ground.edgeSpacing,
                         ground.projectionDistance,
                         ground.sourceStates,
                         ground.sourceBytes},
        .volume = scene.volume,
        .departure = {scene.departure.ground,
                      scene.departure.volume,
                      keys[2],
                      scene.departure.transfer.duration},
        .arrival = {scene.arrival.ground,
                    scene.arrival.volume,
                    keys[3],
                    scene.arrival.transfer.duration},
        .groundMovements = &keys[0],
        .volumeMovements = &keys[1],
        .groundMovementCount = 1,
        .volumeMovementCount = 1};
    Host initial = {.localBounds = scene.volume.localBounds}, live = {0},
         blocked = {.refuseTransfer = 1};
    const RgnMixedHost snapshot = {sample, classify, validate, &initial};
    const RgnSessionRevisions revisions = {{70, 1}, {71, 1}};
    RgnPlan* plan = NULL;
    RgnSessionReport output;
    RgnMixedSessionPorts ports;
    RgnNamedProfileMove named[4] = {0};
    for (unsigned index = 0; index < 4; ++index)
        named[index].entry = catalogue[index];
    const RgnNavigationProfileOptions options = {.repair = &repair};
    const RgnNavigationProfileAssembly assembly = {.input = &settings,
                                                   .catalogue = named,
                                                   .catalogueCount = 4,
                                                   .selection = keys,
                                                   .selectionCount = 4,
                                                   .options = &options};
    RgnMixedProfileRequest local = request;
    local.ground.terminal = request.departure.ground;
    for (uint32_t domain = rgnRoutingGround; domain <= rgnRoutingVolume; ++domain) {
        RgnNavigationCompositionReport assembled;
        RgnNavigationProfile* restricted = NULL;
        require(rgnNavigationProfileAssembleWithRoutingDomains(
                    &assembly, NULL, 0, domain, &restricted, &assembled)
                    == rgnReady,
                "assemble restricted legacy mixed profile");
        Host localHost = {.localBounds = scene.volume.localBounds};
        const RgnMixedHost callbacks = {sample, classify, validate, &localHost};
        RgnPlanReport report;
        RgnStatus opened = rgnNavigationProfileOpenMixed(
            restricted, &local, NULL, platforms, 4, &variant, 1, &callbacks, &plan, &report);
        if (domain == rgnRoutingGround) {
            require((opened == rgnPlanning || opened == rgnReady) && plan && localHost.samples,
                    "legacy mixed Ground endpoints use the permitted provider");
            while (opened == rgnPlanning)
                opened = rgnPlanAdvance(plan, 32, &report);
            require(opened == rgnReady && rgnPlanDestroy(plan) == rgnReady,
                    "Ground-only legacy mixed route reaches its local goal");
        } else {
            require(opened == rgnUnsupported && !plan && !localHost.samples,
                    "legacy mixed Ground endpoints refuse a Volume-only profile");
        }
        const unsigned samples = localHost.samples;
        require(rgnNavigationProfileOpenMixedSession(restricted,
                                                     &local,
                                                     &revisions,
                                                     NULL,
                                                     platforms,
                                                     4,
                                                     &variant,
                                                     1,
                                                     &callbacks,
                                                     validate,
                                                     &live,
                                                     NULL,
                                                     &plan,
                                                     &output,
                                                     &ports)
                        == rgnUnsupported
                    && !plan && localHost.samples == samples,
                "fixed legacy session ports require a mixed profile");
        require(!localHost.classifications && rgnNavigationProfileDestroy(restricted) == rgnReady,
                "excluded Volume classifier is never called");
    }
    // Decoder/profile failures must retain native selection and quota checks.
    const RgnSteeringKey duplicate[] = {keys[0], keys[0]};
    for (unsigned scenario = 0; scenario < 8; ++scenario) {
        RgnMixedProfileRequest refused = request;
        RgnStatus expected = rgnInvalid;
        switch (scenario) {
            case 0:
                refused.departure.movement = (RgnSteeringKey){"absent", 6};
                break;
            case 1:
                refused.departure.duration = 0;
                break;
            case 2:
                refused.groundMovements = duplicate;
                refused.groundMovementCount = 2;
                break;
            case 3:
                refused.groundMovementCount = 0;
                break;
            case 4:
                refused.groundSource.sourceBytes = UINT64_MAX;
                expected = rgnMemoryLimit;
                break;
            case 5:
                refused.groundSource.sourceBytes = 0;
                expected = rgnMemoryLimit;
                break;
            case 6:
                refused.volume.sourceScratchBytes = 0;
                expected = rgnMemoryLimit;
                break;
            case 7:
                refused.departure.movement = (RgnSteeringKey){NULL, 6};
                break;
        }
        const unsigned oldSamples = initial.samples;
        const unsigned oldClassifications = initial.classifications;
        const unsigned oldValidations = initial.validations;
        RgnPlanReport denied;
        const RgnStatus status = rgnNavigationProfileOpenMixed(
            profile, &refused, NULL, platforms, 4, &variant, 1, &snapshot, &plan, &denied);
        if (status != expected)
            fprintf(stderr,
                    "profile mixed scenario=%u expected=%u actual=%u\n",
                    scenario,
                    expected,
                    status);
        require(status == expected && denied.status == expected && !plan,
                "profile composition rejects invalid roles and explicit resource exhaustion");
        if (scenario != 5)
            require(initial.samples == oldSamples && initial.classifications == oldClassifications
                        && initial.validations == oldValidations,
                    "selection and wire refusals precede all host queries");
    }
    RgnPlanReport measured;
    RgnStatus measure = rgnNavigationProfileOpenMixed(
        profile, &request, NULL, platforms, 4, &variant, 1, &snapshot, &plan, &measured);
    require(measure == rgnPlanning && plan, "measure native profile composition opening");
    require(rgnPlanDestroy(plan) == rgnReady, "retire measured opening without an authority");
    RgnMixedProfileRequest limited = request;
    limited.ground.work = measured.work;
    RgnPlanReport exact;
    require(rgnNavigationProfileOpenMixed(
                profile, &limited, NULL, platforms, 4, &variant, 1, &snapshot, &plan, &exact)
                    == rgnPlanning
                && plan && exact.work == measured.work,
            "profile composition accepts exactly its measured opening grant");
    require(rgnPlanDestroy(plan) == rgnReady, "retire exact-budget opening");
    --limited.ground.work;
    require(rgnNavigationProfileOpenMixed(
                profile, &limited, NULL, platforms, 4, &variant, 1, &snapshot, &plan, &exact)
                    == rgnWorkLimit
                && !plan,
            "profile composition refuses one credit below its opening grant");
    printf("profile mixed native opening-work=%llu\n", (unsigned long long)measured.work);
    const RgnStatus opened = rgnNavigationProfileOpenMixedSession(profile,
                                                                  &request,
                                                                  &revisions,
                                                                  NULL,
                                                                  platforms,
                                                                  4,
                                                                  &variant,
                                                                  1,
                                                                  &snapshot,
                                                                  validate,
                                                                  &live,
                                                                  NULL,
                                                                  &plan,
                                                                  &output,
                                                                  &ports);
    require(opened == rgnPlanning && plan && ports.source.identity == revisions.source.identity
                && ports.departureFrom < ports.departureTarget
                && ports.arrivalFrom > ports.arrivalTarget,
            "native mixed session exposes directed source-qualified crossing endpoints");
    require(rgnNavigationProfileDestroy(profile) == rgnReady, "session owns the selected models");
    require(finish(plan, &output.plan, opened) == rgnReady && output.plan.phases == 5,
            "native mixed session prepares the initial route");
    RgnSessionCanonicalRange range;
    require(rgnSessionCanonicalRange(plan, &range) == rgnUnsupported,
            "mixed canonical IDs are sparse");
    const uint64_t affected[] = {
        ports.departureFrom, ports.departureTarget, ports.arrivalFrom, ports.arrivalTarget};
    RgnSessionChange change = {.source = ports.source,
                               .world = {1, 2},
                               .fromGraph = revisions.graph,
                               .toGraph = {71, 2},
                               .request = {2, 2},
                               .work = ground.work,
                               .inputBytes = 4096};
    RgnRepairReport revised;
    require(rgnSessionRepair(plan, &change, affected, 4, validate, &blocked, &revised) == rgnReady
                && revised.committed && revised.session.liveWorld.revision == 1,
            "repair changes only the planning validator");
    live.refuseTransfer = 1;
    require(rgnSessionPublishWorld(plan, change.world) == rgnReady
                && finish(plan, &output.plan, rgnPlanning) == rgnNoPath,
            "closure of the only crossings has no route");
    require(rgnPlanDestroy(plan) == rgnReady, "mixed session destroys after no-path");
}

static void rawNormalization(void) {
    RgnMixedInput input = fixture();
    input.arrival.transfer = input.departure.transfer;
    input.arrival.transfer.duration = 1.5;
    input.arrival.transfer.generationDistance = 0;
    Host host = {.localBounds = input.volume.localBounds};
    const RgnMixedHost callbacks = {sample, classify, validate, &host};
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    RgnStatus status = prepare(&input, NULL, &callbacks, &plan, &report);
    require(status == rgnPlanning && plan, "raw aliases share one immutable model identity");
    const uint64_t openingWork = report.work;
    status = finish(plan, &report, status);
    RgnPhase leaving, entering;
    require(status == rgnReady && report.phases == 5 && report.duration == 9.5
                && rgnPlanPhase(plan, 1, &leaving) == rgnReady
                && rgnPlanPhase(plan, 3, &entering) == rgnReady
                && leaving.model.identity == entering.model.identity
                && leaving.model.revision == entering.model.revision && leaving.duration == 2
                && entering.duration == 1.5,
            "shared raw model keeps separate transfer durations and generation horizons");
    require(rgnPlanDestroy(plan) == rgnReady, "release normalized model owners after preparation");
    input.ground.work = openingWork;
    require(prepare(&input, NULL, &callbacks, &plan, &report) == rgnPlanning && plan
                && report.work == openingWork,
            "raw normalization accepts exact opening credits");
    require(rgnPlanDestroy(plan) == rgnReady, "retire exact raw opening");
    --input.ground.work;
    require(prepare(&input, NULL, &callbacks, &plan, &report) == rgnWorkLimit && !plan,
            "raw normalization refuses one opening credit short");
    input.ground.work = fixture().ground.work;
    uint64_t lower = 0, upper = input.ground.inputBytes;
    while (upper - lower > 1) {
        const uint64_t middle = lower + (upper - lower) / 2;
        input.ground.inputBytes = middle;
        const RgnStatus tested = prepare(&input, NULL, &callbacks, &plan, &report);
        require(tested == rgnPlanning || tested == rgnMemoryLimit,
                "raw input-cap boundary has explicit outcomes");
        if (tested == rgnPlanning) {
            require(plan && rgnPlanDestroy(plan) == rgnReady, "release bounded raw probe");
            upper = middle;
        } else {
            require(!plan, "memory-limited raw probe publishes no plan");
            lower = middle;
        }
    }
    input.ground.inputBytes = upper;
    require(prepare(&input, NULL, &callbacks, &plan, &report) == rgnPlanning && plan,
            "raw input cap exact boundary");
    require(rgnPlanDestroy(plan) == rgnReady, "release exact raw input-cap opening");
    input.ground.inputBytes = upper - 1;
    require(prepare(&input, NULL, &callbacks, &plan, &report) == rgnMemoryLimit && !plan,
            "raw input cap one byte short");
    input.ground.inputBytes = fixture().ground.inputBytes;
    for (unsigned scenario = 0; scenario < 3; ++scenario) {
        RgnMixedInput refused = input;
        RgnStatus expected = rgnInvalid;
        if (scenario == 0)
            refused.arrival.transfer.speed -= 1;
        else if (scenario == 1) {
            refused.ground.sourceBytes = UINT64_MAX;
            expected = rgnMemoryLimit;
        } else {
            refused.ground.work = 20;
            expected = rgnWorkLimit;
        }
        Host untouched = {.localBounds = input.volume.localBounds};
        const RgnMixedHost refusing = {sample, classify, validate, &untouched};
        require(prepare(&refused, NULL, &refusing, &plan, &report) == expected && !plan
                    && !untouched.samples && !untouched.classifications && !untouched.validations,
                "raw conflicts, overflow and exhausted setup refuse before host queries");
    }
    // The retired smoothing fixture aliased (4,1) across incompatible
    // transfer and free-space declarations. Refuse it before world queries.
    const RgnMixedInput ambiguous = fixture();
    const RgnMove groundMove = motion(3, rgnContinuousSupport, rgnSupportRequired, 4);
    const RgnVolumeMove different = {motion(4, rgnEndpointSupport, rgnSupportForbidden, 10), 40};
    Host untouched = {.localBounds = ambiguous.volume.localBounds};
    const RgnMixedHost rejected = {sample, classify, validate, &untouched};
    require(rgnMixedPlan(&ambiguous,
                         platforms,
                         4,
                         &groundMove,
                         1,
                         &variant,
                         1,
                         &different,
                         1,
                         &rejected,
                         &plan,
                         &report)
                    == rgnInvalid
                && !plan && !untouched.samples && !untouched.classifications
                && !untouched.validations,
            "incompatible declarations cannot share a model revision across domains");
    RgnMixedInput variantsInput = fixture();
    variantsInput.ground.initial.position.x = .5;
    variantsInput.departure.ground.position.x = 3.5;
    variantsInput.ground.movementChoices = 5;
    RgnMove choices[] = {groundMove, groundMove};
    choices[1].generationDistance = 2;
    choices[1].duration = 1;
    const RgnVolumeMove air = {motion(5, rgnEndpointSupport, rgnSupportForbidden, 10), 40};
    Host variantsHost = {.localBounds = variantsInput.volume.localBounds};
    const RgnMixedHost shared = {sample, classify, validate, &variantsHost};
    status = rgnMixedPlan(
        &variantsInput, platforms, 4, choices, 2, &variant, 1, &air, 1, &shared, &plan, &report);
    require(status == rgnPlanning && plan, "distinct raw generations may share one model");
    require(finish(plan, &report, status) == rgnReady && report.duration == 9,
            "separate horizon-duration pairs exclude an invented shorter route");
    for (uint64_t i = 0; i < report.phases; ++i) {
        RgnPhase phase;
        require(rgnPlanPhase(plan, i, &phase) == rgnReady, "read generation provenance witness");
        if (phase.model.identity == 3 && phase.duration == 1) {
            const double dx = phase.terminal.position.x - phase.initial.position.x;
            const double dz = phase.terminal.position.z - phase.initial.position.z;
            require(dx * dx + dz * dz <= 4, "one-second generation retains its two-unit horizon");
        }
    }
    require(rgnPlanDestroy(plan) == rgnReady, "release variant generations");
    choices[1].generationDistance = choices[0].generationDistance;
    status = rgnMixedPlan(
        &variantsInput, platforms, 4, choices, 2, &variant, 1, &air, 1, &shared, &plan, &report);
    require(status == rgnPlanning && plan && finish(plan, &report, status) == rgnReady
                && report.duration == 8,
            "a distinct one-second duration at the same horizon remains explicitly available");
    require(rgnPlanDestroy(plan) == rgnReady, "release duration-only variant");
    choices[1] = choices[0];
    Host repeatedHost = {.localBounds = variantsInput.volume.localBounds};
    const RgnMixedHost repeated = {sample, classify, validate, &repeatedHost};
    require(rgnMixedPlan(&variantsInput,
                         platforms,
                         4,
                         choices,
                         2,
                         &variant,
                         1,
                         &air,
                         1,
                         &repeated,
                         &plan,
                         &report)
                    == rgnInvalid
                && !plan && !repeatedHost.samples && !repeatedHost.classifications
                && !repeatedHost.validations,
            "identical generation aliases remain a refusal before host queries");
    printf("raw normalization opening-work=%llu minimum-input-bytes=%llu\n",
           (unsigned long long)openingWork,
           (unsigned long long)upper);
}

int main(void) {
    rawNormalization();
    mixedSession();
    journey(0, translated, 0);
    journey(1, translated, 0);
    journey(0, cardinal, 0);
    journey(0, noncardinal, 0);
    journey(1, noncardinal, 0);
    journey(0, translated, 1);
    journey(0, cardinal, 1);
    journey(0, noncardinal, 1);
    frameFailures();
    reject(fixture(), (Host){0}, 1, rgnInvalid);
    reject(fixture(), (Host){.classification = rgnStale}, 0, rgnStale);
    reject(fixture(), (Host){.refuseTransfer = 1}, 0, rgnNoPath);
    RgnMixedInput input = fixture();
    input.departure.volume.hasSupport = 1;
    reject(input, (Host){0}, 0, rgnInvalid);
    input = fixture();
    input.ground.movementChoices = 3;
    reject(input, (Host){0}, 0, rgnMemoryLimit);
    input = fixture();
    input.ground.inputBytes = 1;
    reject(input, (Host){0}, 0, rgnMemoryLimit);
    input = fixture();
    input.ground.work = 4;
    reject(input, (Host){0}, 0, rgnWorkLimit);
    puts("mixed C: arrival, airborne receipt reconciliation, callbacks, ports, quotas");
}
