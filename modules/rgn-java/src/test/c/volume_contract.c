// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct Host {
    int solid, unknown, omitRegion, overspend;
    uint64_t classifications, validations;
    RgnStatus classifyStatus, validateStatus;
} Host;

static const RgnVolumeInput fixture = {
    .world = {1, 1},
    .request = {2, 1},
    .origin = {1000000, -1000000, 2000000},
    .gravity = {0, -10, 0},
    .localBounds = {{0, 0, 0}, {16, 16, 16}},
    .initial = {.position = {2, 4, 4}, .velocity = {.25, 0, 0}, .hostState = 11},
    .terminal = {.position = {14, 4, 4}, .velocity = {.25, 0, 0}, .hostState = 11},
    .body = 42,
    .maximumDepth = 3,
    .strategy = rgnAStar,
    .positionError = 1e-6,
    .velocityError = 1e-6,
    .timeError = 1e-6,
    .maximumStep = .125,
    .work = 4000000,
    .inputBytes = 1024,
    .volumeTemporaryBytes = 1 << 20,
    .volumeRetainedBytes = 1 << 22,
    .volumeCells = 1 << 20,
    .sourceBytes = 1 << 20,
    .sourceScratchBytes = 1 << 20,
    .proposalsPerState = 1024,
    .searchStates = 1024,
    .queueEntries = 2048,
    .searchBytes = 1 << 22,
    .pathBytes = 1 << 20,
    .checkBytes = 1 << 18,
    .sequencePhases = 64,
    .sequenceScratchBytes = 1 << 18,
    .sequenceBytes = 1 << 18,
    .samplingBytes = 1 << 16,
    .movementChoices = 1,
};
static const RgnVolumeMove move = {
    .movement = {.model = {3, 1},
                 .speed = 100,
                 .acceleration = 100,
                 .range = 100,
                 .maximumDuration = 10,
                 .generationDistance = 100,
                 .duration = 2,
                 .costPerSecond = 1,
                 .metric = rgnSpatial,
                 .contact = rgnEndpointSupport,
                 .endpoints = rgnSupportForbidden},
    .maximumControlAcceleration = 100,
};
static const RgnVolumeVariant variant = {{0, 0, 0}, 11};

static void require(int condition, const char* description) {
    if (!condition) {
        fprintf(stderr, "%s\n", description);
        exit(1);
    }
}

static int intersects(const RgnBounds* bounds, double margin) {
    return bounds->minimum.x <= 9 + margin && bounds->maximum.x >= 7 - margin
           && bounds->minimum.y <= 12 + margin && bounds->maximum.y >= -margin
           && bounds->minimum.z <= 12 + margin && bounds->maximum.z >= -margin;
}

static RgnStatus classify(
    void* user, const RgnBounds* bounds, uint32_t* region, uint64_t available, uint64_t* work) {
    Host* host = user;
    ++host->classifications;
    require(bounds->minimum.x >= 0 && bounds->maximum.x <= 16, "classification uses local bounds");
    *work = host->overspend ? available + 1 : 1;
    if (host->classifyStatus != rgnReady || host->omitRegion)
        return host->classifyStatus;
    if (host->unknown)
        *region = rgnVolumeUnknown;
    else if (!host->solid || !intersects(bounds, 0))
        *region = rgnVolumeFree;
    else if (bounds->minimum.x >= 7 && bounds->maximum.x <= 9 && bounds->maximum.y <= 12
             && bounds->maximum.z <= 12)
        *region = rgnVolumeBlocked;
    else
        *region = rgnVolumeMixed;
    return rgnReady;
}

static RgnStatus validate(void* user,
                          uint64_t body,
                          const RgnPhase* phase,
                          const RgnBounds* bounds,
                          uint64_t available,
                          uint64_t* work) {
    Host* host = user;
    ++host->validations;
    require(body == fixture.body && phase->model.identity == move.movement.model.identity,
            "validator sees actual body and model");
    require(!phase->initial.hasSupport && !phase->terminal.hasSupport
                && phase->initial.position.x >= 0 && phase->terminal.position.x <= 16,
            "validator sees local free-space states");
    require(rgnPlanDestroy(NULL) == rgnReentrant, "plan operations are guarded in a callback");
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    if (host->validateStatus != rgnReady)
        return host->validateStatus;
    return host->solid && intersects(bounds, .1) ? rgnCollision : rgnReady;
}

static RgnStatus
open(const RgnVolumeInput* input, Host* user, RgnPlan** plan, RgnPlanReport* report) {
    const RgnVolumeHost host = {classify, validate, user};
    const RgnStatus status = rgnVolumePlan(input, &variant, 1, &move, 1, &host, plan, report);
    require(report->status == status && report->work <= input->work, "bounded report agrees");
    return status;
}

static int equalState(RgnState left, RgnState right) {
    return left.position.x == right.position.x && left.position.y == right.position.y
           && left.position.z == right.position.z && left.velocity.x == right.velocity.x
           && left.velocity.y == right.velocity.y && left.velocity.z == right.velocity.z
           && left.hostState == right.hostState && left.hasSupport == right.hasSupport;
}

static void journey(int detour) {
    Host host = {.solid = detour};
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    RgnStatus status = open(&fixture, &host, &plan, &report);
    require(plan != NULL && host.classifications != 0, "plan retains built tree");
    const uint64_t classified = host.classifications;
    for (int tick = 0; status == rgnPlanning && tick < 128; ++tick)
        status = rgnPlanAdvance(plan, 32, &report);
    if (status != rgnReady)
        fprintf(stderr,
                "detour=%d status=%u work=%llu\n",
                detour,
                status,
                (unsigned long long)report.work);
    require(status == rgnReady && host.classifications == classified && host.validations > 0,
            "advance uses owned tree and retained validator");
    require(detour ? report.phases > 1 : report.phases == 1, "direct or multi-phase detour");
    RgnState previous = fixture.initial;
    RgnPhase phase;
    for (uint64_t index = 0; index < report.phases; ++index) {
        require(rgnPlanPhase(plan, index, &phase) == rgnReady
                    && equalState(previous, phase.initial),
                "continuous exact phase states");
        previous = phase.terminal;
    }
    require(equalState(previous, fixture.terminal), "exact terminal state");
    require(rgnPlanPhase(plan, report.phases, &phase) == rgnAbsent, "bounded phase inspection");
    const uint64_t validated = host.validations;
    require(rgnPlanDestroy(plan) == rgnReady && host.validations == validated
                && host.classifications == classified,
            "destroy does not call host");
    printf("volume detour=%d phases=%llu cost=%.0f duration=%.0f work=%llu\n",
           detour,
           (unsigned long long)report.phases,
           report.cost,
           report.duration,
           (unsigned long long)report.work);
}

static void rejected(RgnVolumeInput input, Host host, RgnStatus expected) {
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    RgnStatus status = open(&input, &host, &plan, &report);
    for (int tick = 0; status == rgnPlanning && tick < 128; ++tick)
        status = rgnPlanAdvance(plan, 32, &report);
    if (status != expected)
        fprintf(stderr, "expected=%u status=%u\n", expected, status);
    require(status == expected, "explicit rejection");
    if (plan)
        require(rgnPlanDestroy(plan) == rgnReady, "failed advance leaves a destroyable plan");
}

int main(void) {
    journey(0);
    journey(1);
    rejected(fixture, (Host){.unknown = 1}, rgnMissingData);
    rejected(fixture, (Host){.classifyStatus = rgnStale}, rgnStale);
    rejected(fixture, (Host){.validateStatus = rgnStale}, rgnStale);
    rejected(fixture, (Host){.omitRegion = 1}, rgnCallbackFailure);
    rejected(fixture, (Host){.overspend = 1}, rgnWorkLimit);
    RgnVolumeInput input = fixture;
    ++input.terminal.hostState;
    rejected(input, (Host){0}, rgnUnsupported);
    input = fixture;
    input.initial.hasSupport = 1;
    rejected(input, (Host){0}, rgnInvalid);
    input = fixture;
    input.inputBytes = 1;
    rejected(input, (Host){0}, rgnMemoryLimit);
    input = fixture;
    input.volumeCells = 1;
    rejected(input, (Host){.solid = 1}, rgnMemoryLimit);
}
