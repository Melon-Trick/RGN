// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    memberCount = 2
};
static const RgnRevision world = {1, 1};
static const double step = .125;
static const RgnGroupStartInput settings = {.world = {1, 1},
                                            .population = {2, 1},
                                            .frame = {3, 1},
                                            .coverage = {{-32, -32, -32}, {32, 32, 32}},
                                            .sampledAt = 0,
                                            .validUntil = 0,
                                            .horizon = 2,
                                            .maximumActorSpeed = 4,
                                            .maximumActorRadius = 1,
                                            .clearance = .125,
                                            .work = 65536,
                                            .maximumBytes = 1 << 18,
                                            .maximumActors = 3,
                                            .maximumLeafActors = 2,
                                            .maximumMembers = memberCount,
                                            .maximumNeighbors = 3,
                                            .maximumSubdivision = 12};

typedef struct Host {
    RgnObservation observations[memberCount];
    unsigned published;
} Host;

static void require(int condition, const char* description) {
    if (!condition) {
        fprintf(stderr, "%s\n", description);
        exit(1);
    }
}

static RgnStatus validate(void* user,
                          uint64_t body,
                          const RgnPhase* phase,
                          const RgnBounds* bounds,
                          uint64_t available,
                          uint64_t* work) {
    (void)user;
    require(body >= 1 && body <= memberCount && phase->initial.hasSupport
                && phase->terminal.hasSupport && bounds->minimum.y == 0 && bounds->maximum.y == 0,
            "supported physical phase");
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    return rgnReady;
}

static RgnPlan* prepare(uint64_t body, double start, double goal, double lane, RgnObservation* at) {
    RgnGroundInput input = {
        .world = world,
        .request = {4, body},
        .gravity = {0, -10, 0},
        .initial = {.position = {start, 0, lane}, .support = 1, .hasSupport = 1},
        .terminal = {.position = {goal, 0, lane}, .support = 1, .hasSupport = 1},
        .body = body,
        .positionError = 1e-6,
        .velocityError = 1e-6,
        .timeError = 1e-6,
        .maximumStep = .125,
        .work = 65536,
        .inputBytes = 4096,
        .checkBytes = 4096,
        .sequencePhases = 1,
        .sequenceScratchBytes = 4096,
        .sequenceBytes = 4096,
        .samplingBytes = 4096,
        .movementChoices = 1};
    const RgnMove movement = {.model = {5, 1},
                              .speed = 10,
                              .acceleration = 20,
                              .range = 10,
                              .maximumDuration = 2,
                              .duration = 2,
                              .costPerSecond = 1,
                              .metric = rgnSpatial,
                              .contact = rgnContinuousSupport,
                              .endpoints = rgnSupportRequired};
    const RgnDeclaredPhase phase = {.terminal = input.terminal, .duration = 2, .moveIndex = 0};
    const RgnGroundHost callbacks = {.validate = validate};
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    require(rgnPrepareGroundSequence(&input, &movement, 1, &phase, 1, &callbacks, &plan, &report)
                == rgnReady,
            "prepare one phase per body");
    *at = (RgnObservation){.source = world, .state = input.initial, .body = body, .version = 1};
    const RgnRevision grant = {6, body};
    RgnExecutionReport execution;
    require(rgnExecutionAdmit(plan, &grant, &execution) == rgnReady, "install native authority");
    return plan;
}

static RgnGroupStartActor actor(RgnObservation at) {
    const RgnVec3 p = at.state.position;
    const double half = .125;
    return (RgnGroupStartActor){
        .observation = at,
        .envelope = {{p.x - half, p.y - half, p.z - half}, {p.x + half, p.y + half, p.z + half}},
        .hasVelocity = 1};
}

static void verify(const RgnGroupStartInput* input,
                   const RgnGroupStartActor* actors,
                   unsigned actorsSize,
                   const RgnGroupStartMember* members,
                   RgnStatus expected) {
    RgnGroupStartReport report;
    const RgnStatus status =
        rgnVerifyGroupStart(input, actors, actorsSize, members, memberCount, &report);
    if (status != expected)
        fprintf(stderr,
                "group status=%u expected=%u work=%llu bytes=%llu\n",
                status,
                expected,
                (unsigned long long)report.work,
                (unsigned long long)report.peakBytes);
    require(status == expected && report.status == status && report.work <= input->work
                && report.peakBytes <= input->maximumBytes,
            "group proof reports bounded work and storage");
}

static void receipt(RgnPlan* plan,
                    const RgnExecutionCommand* command,
                    const RgnObservation* observed,
                    uint32_t disposition,
                    RgnExecutionReport* report) {
    RgnExecutionReceipt result = {.execution = command->execution,
                                  .sequence = command->sequence,
                                  .disposition = disposition,
                                  .hasObservation = observed != NULL};
    if (observed)
        result.observation = *observed;
    require(rgnExecutionAcknowledge(plan, &result, report) == rgnReady, "individual receipt");
}

static void stageAdvance(RgnPlan* plan, const RgnExecutionCommand* command, RgnObservation* state) {
    RgnExecutionSamples samples;
    require(rgnExecutionSample(plan, command->sequence, &state->source, 16, &samples) == rgnReady,
            "sample the proven reference");
    const double dt = command->end - command->begin;
    const double a = samples.begin.acceleration.x, b = samples.end.acceleration.x;
    state->state.position.x += state->state.velocity.x * dt + (2 * a + b) * dt * dt / 6;
    state->state.velocity.x += (a + b) * dt / 2;
    state->time += dt;
    if (command->phaseFinal && command->releasesAtPhaseEnd)
        state->hasOwner = 0;
}

static void journey(int crossing) {
    Host host = {0};
    RgnPlan* plans[memberCount] = {prepare(1, -2, 2, crossing ? 0 : -2, &host.observations[0]),
                                   prepare(2, 2, -2, crossing ? 0 : 2, &host.observations[1])};
    RgnGroupStartActor actors[3] = {actor(host.observations[0]), actor(host.observations[1])};
    RgnGroupStartMember members[memberCount];
    RgnExecutionCommand commands[memberCount];
    RgnExecutionReport reports[memberCount];
    for (unsigned i = 0; i < memberCount; ++i) {
        require(
            rgnExecutionPropose(plans[i], &host.observations[i], step, &commands[i], &reports[i])
                    == rgnReady
                && commands[i].kind == rgnCommandBegin && commands[i].sequence,
            "begin is proposed without a host effect");
        members[i] =
            (RgnGroupStartMember){plans[i], commands[i].execution, commands[i].sequence, i, 1e-6};
    }

    verify(&settings, actors, memberCount, members, crossing ? rgnUnsupported : rgnReady);
    if (crossing) {
        for (unsigned i = 0; i < memberCount; ++i) {
            receipt(plans[i], &commands[i], &host.observations[i], rgnReceiptDeclined, &reports[i]);
            require(reports[i].authority == rgnAuthorityFree
                        && rgnPlanDestroy(plans[i]) == rgnReady,
                    "decline all begins with zero effects");
        }
        return;
    }
    ++actors[1].observation.version;
    verify(&settings, actors, memberCount, members, rgnStale);
    --actors[1].observation.version;
    RgnGroupStartInput limited = settings;
    limited.work = 1;
    verify(&limited, actors, memberCount, members, rgnWorkLimit);
    limited = settings;
    limited.maximumBytes = 1;
    verify(&limited, actors, memberCount, members, rgnMemoryLimit);
    RgnObservation external = {
        .source = world, .body = 3, .version = 1, .state = {.position = {0, 0, -2}}};
    actors[2] = actor(external);
    actors[2].hasVelocity = 0;
    verify(&settings, actors, 3, members, rgnUnsupported);

    Host staged = host;
    for (unsigned i = 0; i < memberCount; ++i) {
        staged.observations[i].owner = commands[i].execution;
        staged.observations[i].hasOwner = 1;
        ++staged.observations[i].version;
    }
    ++staged.published;
    host = staged;
    receipt(plans[0], &commands[0], NULL, rgnReceiptUnknown, &reports[0]);
    require(rgnPlanDestroy(plans[0]) == rgnAuthorityUnresolved, "unknown begin retains owner");
    verify(&settings, actors, memberCount, members, rgnRefused);
    for (unsigned i = 0; i < memberCount; ++i)
        receipt(plans[i], &commands[i], &host.observations[i], rgnReceiptApplied, &reports[i]);
    require(host.published == 1, "reconciliation does not replay publication");

    for (unsigned tick = 0; tick < 16; ++tick) {
        staged = host;
        for (unsigned i = 0; i < memberCount; ++i) {
            require(rgnExecutionPropose(
                        plans[i], &host.observations[i], step, &commands[i], &reports[i])
                            == rgnReady
                        && commands[i].kind == rgnCommandAdvance && commands[i].sequence,
                    "all members propose under the same host clock");
            stageAdvance(plans[i], &commands[i], &staged.observations[i]);
            ++staged.observations[i].version;
        }
        require(staged.observations[0].time == staged.observations[1].time,
                "one publication clock");
        ++staged.published;
        host = staged;
        for (unsigned i = 0; i < memberCount; ++i)
            receipt(plans[i], &commands[i], &host.observations[i], rgnReceiptApplied, &reports[i]);
    }
    for (unsigned i = 0; i < memberCount; ++i)
        require(reports[i].phase == rgnExecCompleted && reports[i].authority == rgnAuthorityFree
                    && reports[i].hasArrival && reports[i].arrival.time == 2
                    && fabs(reports[i].arrival.state.position.x - (i == 0 ? 2 : -2)) < 1e-6
                    && rgnPlanDestroy(plans[i]) == rgnReady,
                "both native arrivals are confirmed by their own observations");
    require(host.published == 17, "one group publication per command interval");
}

int main(void) {
    journey(0);
    journey(1);
    puts("group C: continuous proof, observed arrivals, receipts, external actors and quotas");
}
