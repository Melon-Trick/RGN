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

typedef struct StopTrace {
    RgnState initial;
    int overspend, omitBounds;
} StopTrace;

static const double brakingTime = .25, stopDuration = .5;

static RgnVec3 stopPosition(const StopTrace* trace, double time) {
    const double moving = time < brakingTime ? time : brakingTime;
    RgnVec3 position = trace->initial.position;
    position.x += trace->initial.velocity.x * moving * (1 - moving / (2 * brakingTime));
    return position;
}

static RgnState applyBraking(RgnState initial) {
    RgnState observed = initial;
    for (double time = step; time <= stopDuration; time += step) {
        const double fraction = time < brakingTime ? time / brakingTime : 1;
        const double next = initial.velocity.x * (1 - fraction);
        observed.position.x += (observed.velocity.x + next) * step / 2;
        observed.velocity.x = next;
    }
    return observed;
}

static RgnStatus stopBounds(
    void* user, double begin, double end, RgnBounds* output, uint64_t available, uint64_t* work) {
    const StopTrace* trace = user;
    require(begin >= 0 && begin <= end && end <= stopDuration
                && rgnPlanDestroy(NULL) == rgnReentrant,
            "closed host interval and callback guard");
    *work = trace->overspend ? available + 1 : 1;
    if (!trace->omitBounds) {
        const RgnVec3 a = stopPosition(trace, begin), b = stopPosition(trace, end);
        *output = a.x <= b.x ? (RgnBounds){a, b} : (RgnBounds){b, a};
    }
    return rgnReady;
}

static void verifyStop(const RgnGroupStartInput* input,
                       const RgnGroupStartActor* actors,
                       unsigned actorCount,
                       const RgnGroupStopMember* members,
                       RgnStatus expected) {
    RgnGroupStartReport report;
    const RgnStatus status =
        rgnVerifyGroupStop(input, actors, actorCount, members, memberCount, stopDuration, &report);
    if (status != expected)
        fprintf(stderr, "group stop status=%u expected=%u\n", status, expected);
    require(status == expected && report.status == status && report.work <= input->work
                && report.peakBytes <= input->maximumBytes,
            "bounded stop proof");
}

static void stopGroup(Host* host,
                      RgnPlan** plans,
                      RgnExecutionCommand* commands,
                      RgnExecutionReport* reports,
                      int held) {
    RgnGroupStartInput snapshot = settings;
    ++snapshot.population.revision;
    snapshot.sampledAt = snapshot.validUntil = host->observations[0].time;
    RgnGroupStartActor actors[3];
    RgnGroupStopMember members[memberCount];
    StopTrace traces[memberCount];
    for (unsigned i = 0; i < memberCount; ++i) {
        actors[i] = actor(host->observations[i]);
        traces[i] = (StopTrace){.initial = host->observations[i].state};
        RgnState terminal = traces[i].initial;
        terminal.position = stopPosition(&traces[i], stopDuration);
        terminal.velocity = (RgnVec3){0};
        members[i] = (RgnGroupStopMember){plans[i],
                                          commands[i].execution,
                                          commands[i].sequence,
                                          i,
                                          1e-6,
                                          terminal,
                                          stopBounds,
                                          &traces[i]};
    }
    require(traces[0].initial.velocity.x > 0
                && (held ? traces[1].initial.velocity.x == 0 : traces[1].initial.velocity.x < 0),
            "observed moving and held boundaries");
    if (!held) {
        ++actors[0].observation.version;
        verifyStop(&snapshot, actors, memberCount, members, rgnStale);
        --actors[0].observation.version;
        ++members[0].receiptSequence;
        verifyStop(&snapshot, actors, memberCount, members, rgnStale);
        --members[0].receiptSequence;
        members[0].terminal.velocity.x = 1;
        verifyStop(&snapshot, actors, memberCount, members, rgnInvalid);
        members[0].terminal.velocity.x = 0;
        traces[0].omitBounds = 1;
        verifyStop(&snapshot, actors, memberCount, members, rgnCallbackFailure);
        traces[0].omitBounds = 0;
        traces[0].overspend = 1;
        verifyStop(&snapshot, actors, memberCount, members, rgnWorkLimit);
        traces[0].overspend = 0;
        RgnGroupStartInput narrow = snapshot;
        narrow.coverage = (RgnBounds){{-2, -1, -3}, {2, 1, 3}};
        verifyStop(&narrow, actors, memberCount, members, rgnUnsupported);
        RgnObservation outsider = {.source = world,
                                   .body = 3,
                                   .version = 1,
                                   .time = snapshot.sampledAt,
                                   .state = {.position = members[0].terminal.position}};
        actors[2] = actor(outsider);
        actors[2].hasVelocity = 0;
        verifyStop(&snapshot, actors, 3, members, rgnUnsupported);
    }
    verifyStop(&snapshot, actors, memberCount, members, rgnReady);
    const unsigned beforeStop = host->published;
    Host staged = *host;
    for (unsigned i = 0; i < memberCount; ++i) {
        require(rgnExecutionInterrupt(plans[i], &reports[i]) == rgnReady
                    && rgnExecutionPropose(
                           plans[i], &host->observations[i], step, &commands[i], &reports[i])
                           == rgnReady
                    && commands[i].kind == rgnCommandInterrupt
                    && commands[i].sequence == members[i].receiptSequence + 1
                    && commands[i].before.version == host->observations[i].version
                    && commands[i].before.time == snapshot.sampledAt,
                "stop matches proved observation and next key");
        staged.observations[i].state = applyBraking(host->observations[i].state);
        require(staged.observations[i].state.position.x == members[i].terminal.position.x
                    && staged.observations[i].state.velocity.x == 0,
                "host integrates the proved braking and hold");
        staged.observations[i].time += stopDuration;
        staged.observations[i].hasOwner = 0;
        ++staged.observations[i].version;
    }
    ++staged.published;
    *host = staged;
    receipt(plans[0], &commands[0], NULL, rgnReceiptUnknown, &reports[0]);
    require(rgnPlanDestroy(plans[0]) == rgnAuthorityUnresolved, "unknown stop retains owner");
    RgnExecutionCommand deferred;
    require(rgnExecutionPropose(plans[0], &host->observations[0], step, &deferred, &reports[0])
                    == rgnReady
                && !deferred.sequence,
            "unknown stop never reissues its command");
    for (unsigned i = 0; i < memberCount; ++i) {
        receipt(plans[i], &commands[i], &host->observations[i], rgnReceiptApplied, &reports[i]);
        require(reports[i].phase == rgnExecInterrupted && reports[i].authority == rgnAuthorityFree
                    && !reports[i].hasArrival && host->observations[i].time == 1
                    && rgnPlanDestroy(plans[i]) == rgnReady,
                "individual release at common deadline");
    }
    require(host->published == beforeStop + 1
                && (!held || host->observations[1].state.position.x == 2),
            "one publication and the stationary body holds position");
}

enum Scenario {
    arrival,
    conflict,
    braking,
    holding
};

static void journey(enum Scenario scenario) {
    const int crossing = scenario == conflict;
    const int held = scenario == holding;
    const int brake = scenario == braking || held;
    Host host = {0};
    RgnPlan* plans[memberCount] = {
        prepare(1, -2, 2, crossing ? 0 : -2, &host.observations[0]),
        prepare(2, 2, held ? 2 : -2, crossing ? 0 : 2, &host.observations[1])};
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

    for (unsigned tick = 0; tick < (brake ? 4U : 16U); ++tick) {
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
    if (brake) {
        stopGroup(&host, plans, commands, reports, held);
        return;
    }
    for (unsigned i = 0; i < memberCount; ++i)
        require(reports[i].phase == rgnExecCompleted && reports[i].authority == rgnAuthorityFree
                    && reports[i].hasArrival && reports[i].arrival.time == 2
                    && fabs(reports[i].arrival.state.position.x - (i == 0 ? 2 : -2)) < 1e-6
                    && rgnPlanDestroy(plans[i]) == rgnReady,
                "both native arrivals are confirmed by their own observations");
    require(host.published == 17, "one group publication per command interval");
}

typedef struct TraceMotion {
    double accelerationX, accelerationZ;
    RgnStatus boundsStatus;
} TraceMotion;

static RgnVec3 tracePoint(const TraceMotion* motion, double t) {
    return (RgnVec3){
        2 * t + .5 * motion->accelerationX * t * t, 2, .5 * motion->accelerationZ * t * t};
}

static RgnStatus externalBounds(
    void* user, double begin, double end, RgnBounds* bounds, uint64_t available, uint64_t* work) {
    const TraceMotion* motion = user;
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    // The fixture only uses motions monotone on their complete intervals.
    *bounds = (RgnBounds){tracePoint(motion, begin), tracePoint(motion, end)};
    return motion->boundsStatus;
}

static void verifyExternal(const RgnGroupStartInput* input,
                           const RgnGroupStartActor* actors,
                           const RgnAvoidanceTrace* trace,
                           RgnStatus expected) {
    RgnGroupStartReport report;
    const RgnStatus status = rgnVerifyAvoidanceTrace(input, actors, 2, trace, &report);
    if (status != expected)
        fprintf(stderr, "external trace status %u, expected %u\n", status, expected);
    require(status == expected && report.status == status && report.work <= input->work
                && report.peakBytes <= input->maximumBytes,
            "external trace preserves proof status and limits");
}

static void externalTrace(void) {
    RgnGroupStartInput input = settings;
    input.maximumActorSpeed = .25;
    input.maximumActorRadius = .25;
    input.clearance = .04;
    input.maximumMembers = 1;
    const RgnObservation self = {.source = world,
                                 .state = {.position = {0, 2, 0}, .velocity = {2, 0, 0}},
                                 .body = 1,
                                 .version = 4};
    const RgnObservation peer = {
        .source = world, .state = {.position = {2.2, 2, 0}}, .body = 2, .version = 1};
    const RgnGroupStartActor actors[] = {actor(self), actor(peer)};
    TraceMotion motion = {.boundsStatus = rgnReady};
    RgnAvoidanceTrace trace = {.observation = self,
                               .frame = input.frame,
                               .actorIndex = 0,
                               .duration = 2,
                               .trackingError = 1e-6,
                               .bounds = externalBounds,
                               .user = &motion};
    trace.terminal = (RgnState){.position = tracePoint(&motion, 2), .velocity = {2, 0, 0}};
    verifyExternal(&input, actors, &trace, rgnUnsupported);

    motion.accelerationZ = 4;
    trace.terminal = (RgnState){.position = tracePoint(&motion, 2), .velocity = {2, 0, 8}};
    verifyExternal(&input, actors, &trace, rgnReady);

    motion = (TraceMotion){.accelerationX = -2, .boundsStatus = rgnReady};
    trace.duration = 1;
    trace.terminal = (RgnState){.position = tracePoint(&motion, 1)};
    verifyExternal(&input, actors, &trace, rgnReady);
    ++trace.observation.version;
    verifyExternal(&input, actors, &trace, rgnStale);
    trace.observation = self;
    ++trace.frame.revision;
    verifyExternal(&input, actors, &trace, rgnInvalid);
    trace.frame = input.frame;

    RgnGroupStartInput narrow = input;
    narrow.coverage = (RgnBounds){{-1, 1, -1}, {3, 3, 1}};
    verifyExternal(&narrow, actors, &trace, rgnUnsupported);
    motion.boundsStatus = rgnMissingData;
    verifyExternal(&input, actors, &trace, rgnMissingData);
    motion.boundsStatus = rgnReady;
    trace.terminal.position.x = 2;
    verifyExternal(&input, actors, &trace, rgnCallbackFailure);
    trace.terminal.position = tracePoint(&motion, 1);
    input.work = 1;
    verifyExternal(&input, actors, &trace, rgnWorkLimit);
    input.work = settings.work;
    input.maximumBytes = 1;
    verifyExternal(&input, actors, &trace, rgnMemoryLimit);
}

int main(void) {
    journey(arrival);
    journey(conflict);
    journey(braking);
    journey(holding);
    externalTrace();
    puts(
        "group C: continuous proof, independent actors, arrivals, braking, holds, receipts and quotas");
}
