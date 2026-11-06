// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <stdio.h>

typedef struct Host {
    double bodyTop;
    uint64_t samples, validations;
    RgnStatus sampleStatus;
    int badCallback;
} Host;

static const RgnTriangle triangles[] = {{{0, 0, -3}, {0, 0, 3}, {8, 0, 3}},
                                        {{0, 0, -3}, {8, 0, 3}, {8, 0, -3}}};
static const RgnMove motion = {
    .model = {3, 1},
    .speed = 12,
    .acceleration = 32,
    .range = 8,
    .maximumDuration = 2,
    .generationDistance = 8,
    .duration = 2,
    .costPerSecond = 1,
    .metric = rgnSpatial,
    .contact = rgnContinuousSupport,
    .endpoints = rgnSupportRequired,
};
static const RgnGroundInput fixture = {
    .world = {1, 1},
    .request = {2, 1},
    .gravity = {0, -10, 0},
    .localBounds = {{-1, -1, -4}, {9, 4, 4}},
    .initial = {.position = {1, .5, 0}, .support = 1, .hasSupport = 1},
    .terminal = {.position = {7, .5, 0}, .support = 1, .hasSupport = 1},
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
    .inputBytes = 1024,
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
    .sequencePhases = 64,
    .sequenceScratchBytes = 1 << 20,
    .sequenceBytes = 1 << 20,
    .samplingBytes = 1 << 18,
    .movementChoices = 4,
};

static RgnStatus sample(void* user,
                        uint32_t polygon,
                        const RgnVec3* point,
                        RgnState* state,
                        uint64_t available,
                        uint64_t* work) {
    Host* host = user;
    ++host->samples;
    (void)polygon;
    if (available == 0)
        return rgnWorkLimit;
    *work = 1;
    *state = (RgnState){.position = {point->x, .5, point->z}, .support = 1, .hasSupport = 1};
    return host->sampleStatus;
}

static RgnStatus validate(void* user,
                          uint64_t body,
                          const RgnPhase* phase,
                          const RgnBounds* bounds,
                          uint64_t available,
                          uint64_t* work) {
    Host* host = user;
    ++host->validations;
    if (available == 0)
        return rgnWorkLimit;
    *work = 1;
    if (body != fixture.body || phase->model.identity != motion.model.identity
        || phase->contact != rgnContinuousSupport || bounds->minimum.y < .49
        || bounds->maximum.y > .51 || rgnPlanDestroy(NULL) != rgnReentrant) {
        host->badCallback = 1;
        return rgnCallbackFailure;
    }
    // A beam spans the platform at x=4, above the shorter body.
    if (bounds->minimum.x - .125 <= 4 && bounds->maximum.x + .125 >= 4
        && bounds->maximum.y + host->bodyTop >= 1.25)
        return rgnCollision;
    return rgnReady;
}

static int observeArrival(RgnPlan* plan, RgnGroundInput input) {
    const RgnRevision grant = {5, 1};
    RgnExecutionReport report;
    RgnObservation observed = {
        .source = input.world, .state = input.initial, .body = input.body, .version = 1};
    if (rgnExecutionAdmit(plan, &grant, &report) != rgnReady || report.phase != rgnExecReady)
        return 0;
    for (unsigned step = 0; step < 32 && report.phase != rgnExecCompleted; ++step) {
        RgnExecutionCommand command;
        if (rgnExecutionPropose(plan, &observed, .125, &command, &report) != rgnReady
            || !command.sequence || report.authority != rgnAuthorityUnknown
            || rgnPlanDestroy(plan) != rgnAuthorityUnresolved)
            return 0;
        observed.owner = grant;
        observed.hasOwner = 1;
        if (command.kind == rgnCommandAdvance) {
            RgnExecutionSamples references;
            if (rgnExecutionSample(plan, command.sequence, &observed.source, 16, &references)
                    != rgnReady
                || !references.work)
                return 0;
            const double dt = command.end - command.begin;
            const double a = references.begin.acceleration.x, b = references.end.acceleration.x;
            observed.state.position.x += observed.state.velocity.x * dt + (2 * a + b) * dt * dt / 6;
            observed.state.velocity.x += (a + b) * dt / 2;
            observed.time += dt;
            if (command.phaseFinal && command.releasesAtPhaseEnd)
                observed.hasOwner = 0;
        } else if (command.kind != rgnCommandBegin) {
            return 0;
        }
        ++observed.version;
        const RgnExecutionReceipt receipt = {.observation = observed,
                                             .execution = grant,
                                             .sequence = command.sequence,
                                             .disposition = rgnReceiptApplied,
                                             .hasObservation = 1};
        if (rgnExecutionAcknowledge(plan, &receipt, &report) != rgnReady)
            return 0;
    }
    return report.phase == rgnExecCompleted && report.authority == rgnAuthorityFree
           && report.hasArrival && report.arrival.state.position.x == 7
           && report.arrival.state.velocity.x == 0 && report.arrival.time == 2;
}

static int exercise(Host* world, RgnGroundInput input, RgnMove move, RgnStatus expected) {
    const RgnGroundHost host = {sample, validate, world};
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    RgnStatus status = rgnGroundPlan(&input, triangles, 2, &move, 1, &host, &plan, &report);
    unsigned slices = 0;
    while (status == rgnPlanning && slices++ < 1024)
        status = rgnPlanAdvance(plan, 8, &report);
    int valid = !world->badCallback && status == expected && report.status == status;
    if (expected == rgnReady && valid) {
        RgnPhase phase;
        valid = plan && report.phases == 1 && report.cost == 2 && report.duration == 2
                && rgnPlanPhase(plan, 0, &phase) == rgnReady && phase.terminal.position.x == 7
                && rgnPlanPhase(plan, 1, &phase) == rgnAbsent && observeArrival(plan, input);
    }
    if (plan && rgnPlanDestroy(plan) != rgnReady)
        valid = 0;
    if (!valid)
        fprintf(stderr,
                "expected %u, got %u; work=%llu samples=%llu validations=%llu\n",
                expected,
                status,
                (unsigned long long)report.work,
                (unsigned long long)world->samples,
                (unsigned long long)world->validations);
    if (valid)
        printf("status=%u work=%llu phases=%llu cost=%.0f\n",
               status,
               (unsigned long long)report.work,
               (unsigned long long)report.phases,
               report.cost);
    return valid;
}

static int planarControls(void) {
    RgnPlanarControlInput input = {.desired = {1, 0, 1},
                                   .viewForward = {1, 2, 0},
                                   .up = {0, 1, 0},
                                   .minimumPlanarFraction = .01,
                                   .tieTolerance = 1e-12,
                                   .diagonal = 1};
    RgnPlanarControlAxes axes;
    if (rgnSelectPlanarControls(&input, &axes) != rgnReady || axes.longitudinal != 1
        || axes.lateral != 1)
        return 0;
    input.diagonal = 0;
    if (rgnSelectPlanarControls(&input, &axes) != rgnReady || axes.longitudinal != 1
        || axes.lateral != 0)
        return 0;
    input.desired = (RgnVec3){0, 1, 0};
    if (rgnSelectPlanarControls(&input, &axes) != rgnAbsent || axes.longitudinal || axes.lateral)
        return 0;
    input.reserved = 1;
    axes = (RgnPlanarControlAxes){1, 1};
    return rgnSelectPlanarControls(&input, &axes) == rgnInvalid && !axes.longitudinal
           && !axes.lateral && rgnSelectPlanarControls(&input, NULL) == rgnInvalid;
}

static int declaredSequence(void) {
    Host world = {.bodyTop = .5};
    const RgnGroundHost host = {.validate = validate, .user = &world};
    RgnDeclaredPhase phase = {.terminal = fixture.terminal, .duration = 2, .moveIndex = 0};
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    if (rgnPrepareGroundSequence(&fixture, &motion, 1, &phase, 1, &host, &plan, &report) != rgnReady
        || !plan || report.phases != 1 || world.samples || world.validations != 1
        || !observeArrival(plan, fixture) || rgnPlanDestroy(plan) != rgnReady)
        return 0;
    world = (Host){.bodyTop = 1};
    if (rgnPrepareGroundSequence(&fixture, &motion, 1, &phase, 1, &host, &plan, &report)
            != rgnCollision
        || plan || world.samples || world.validations != 1)
        return 0;
    RgnGroundInput limited = fixture;
    limited.inputBytes = 0;
    if (rgnPrepareGroundSequence(&limited, &motion, 1, &phase, 1, &host, &plan, &report)
            != rgnMemoryLimit
        || plan || world.validations != 1)
        return 0;
    limited = fixture;
    limited.work = 0;
    if (rgnPrepareGroundSequence(&limited, &motion, 1, &phase, 1, &host, &plan, &report)
            != rgnWorkLimit
        || plan || world.validations != 1)
        return 0;
    phase.moveIndex = 1;
    return rgnPrepareGroundSequence(&fixture, &motion, 1, &phase, 1, &host, &plan, &report)
               == rgnInvalid
           && !plan && world.validations == 1;
}

int main(void) {
    Host world = {.bodyTop = .5};
    if (rgnAbiVersion() != 1 || !planarControls() || !declaredSequence()
        || !exercise(&world, fixture, motion, rgnReady))
        return 1;
    world = (Host){.bodyTop = 1};
    if (!exercise(&world, fixture, motion, rgnNoPath) || !world.validations)
        return 1;
    world = (Host){.bodyTop = .5};
    RgnMove slow = motion;
    slow.speed = 0;
    if (!exercise(&world, fixture, slow, rgnNoPath) || world.validations)
        return 1;
    world = (Host){.sampleStatus = rgnMissingData};
    if (!exercise(&world, fixture, motion, rgnMissingData) || !world.samples)
        return 1;
    world = (Host){0};
    RgnGroundInput noMemory = fixture;
    noMemory.inputBytes = 0;
    if (!exercise(&world, noMemory, motion, rgnMemoryLimit) || world.samples)
        return 1;
    RgnGroundInput noWork = fixture;
    noWork.work = 0;
    return exercise(&world, noWork, motion, rgnWorkLimit) && !world.samples ? 0 : 1;
}
