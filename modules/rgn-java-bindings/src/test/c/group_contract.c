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
                          uint64_t trajectoryToken,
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

static RgnStatus classifyVolume(
    void* user, const RgnBounds* bounds, uint32_t* region, uint64_t available, uint64_t* work) {
    (void)user;
    (void)bounds;
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    *region = rgnVolumeFree;
    return rgnReady;
}

static RgnStatus validateVolume(void* user,
                                uint64_t body,
                                const RgnPhase* phase,
                                const RgnBounds* bounds,
                                uint64_t trajectoryToken,
                                uint64_t available,
                                uint64_t* work) {
    (void)user;
    require(body == 2 && !phase->initial.hasSupport && !phase->terminal.hasSupport
                && bounds->minimum.x >= 0 && bounds->maximum.x <= 16 && bounds->minimum.y >= 0
                && bounds->maximum.y <= 16 && bounds->minimum.z >= 0 && bounds->maximum.z <= 16,
            "physical Volume phase");
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    return rgnReady;
}

static RgnPlan* prepareSession(RgnObservation* at) {
    const RgnVolumeSessionInput input = {.volume = {.world = {1, 1},
                                                    .request = {4, 2},
                                                    .gravity = {0, -10, 0},
                                                    .localBounds = {{0, 0, 0}, {16, 16, 16}},
                                                    .initial = {.position = {6, 4, 4}},
                                                    .terminal = {.position = {2, 4, 4}},
                                                    .body = 2,
                                                    .maximumDepth = 3,
                                                    .strategy = rgnLpaStar,
                                                    .positionError = 1e-6,
                                                    .velocityError = 1e-6,
                                                    .timeError = 1e-6,
                                                    .maximumStep = .125,
                                                    .work = 65536,
                                                    .inputBytes = 4096,
                                                    .volumeTemporaryBytes = 1 << 16,
                                                    .volumeRetainedBytes = 1 << 16,
                                                    .volumeCells = 32,
                                                    .sourceBytes = 1 << 16,
                                                    .sourceScratchBytes = 1 << 16,
                                                    .proposalsPerState = 32,
                                                    .searchStates = 64,
                                                    .queueEntries = 128,
                                                    .searchBytes = 1 << 18,
                                                    .pathBytes = 4096,
                                                    .checkBytes = 4096,
                                                    .sequencePhases = 4,
                                                    .sequenceScratchBytes = 4096,
                                                    .sequenceBytes = 4096,
                                                    .samplingBytes = 4096,
                                                    .movementChoices = 1},
                                         .source = {7, 1},
                                         .graph = {8, 1},
                                         .searchScratchBytes = 1 << 16,
                                         .changedStates = 8};
    const RgnVolumeMove movement = {.movement = {.model = {5, 1},
                                                 .speed = 10,
                                                 .acceleration = 20,
                                                 .range = 10,
                                                 .maximumDuration = 2,
                                                 .generationDistance = 10,
                                                 .duration = 2,
                                                 .costPerSecond = 1,
                                                 .metric = rgnSpatial,
                                                 .contact = rgnEndpointSupport,
                                                 .endpoints = rgnSupportForbidden},
                                    .maximumControlAcceleration = 30};
    const RgnVolumeVariant variant = {0};
    const RgnVolumeHost callbacks = {classifyVolume, validateVolume, NULL};
    RgnPlan* plan = NULL;
    RgnSessionReport opened;
    RgnStatus status = rgnVolumeSession(
        &input, &variant, 1, &movement, 1, &callbacks, validateVolume, NULL, &plan, &opened);
    RgnPlanReport report = opened.plan;
    for (unsigned step = 0; status == rgnPlanning && step < 64; ++step)
        status = rgnPlanAdvance(plan, 8, &report);
    require(status == rgnReady && plan && report.phases == 1, "one-phase Volume Session");
    *at = (RgnObservation){.source = world, .state = input.volume.initial, .body = 2, .version = 1};
    const RgnRevision grant = {6, 2};
    RgnSessionAdmissionReport admitted;
    require(rgnSessionAdmit(plan, &grant, 4096, &admitted) == rgnReady && admitted.committed,
            "install the Volume Session authority");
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

static RgnGroupProofInput proofInput(RgnGroupStartInput input) {
    return (RgnGroupProofInput){.world = input.world,
                                .population = input.population,
                                .frame = input.frame,
                                .work = input.work,
                                .maximumBytes = input.maximumBytes,
                                .maximumMembers = input.maximumMembers,
                                .maximumNeighbors = input.maximumNeighbors,
                                .maximumSubdivision = input.maximumSubdivision};
}

static RgnAvoidanceSnapshot*
buildShared(RgnGroupStartInput input, const RgnGroupStartActor* actors, unsigned actorCount) {
    const RgnAvoidanceSnapshotInput snapshot = {.world = input.world,
                                                .population = input.population,
                                                .frame = input.frame,
                                                .coverage = input.coverage,
                                                .sampledAt = input.sampledAt,
                                                .validUntil = input.validUntil,
                                                .horizon = input.horizon,
                                                .maximumActorSpeed = input.maximumActorSpeed,
                                                .maximumActorRadius = input.maximumActorRadius,
                                                .clearance = input.clearance,
                                                .sideAxis = {1, 0, 0},
                                                .work = input.work,
                                                .maximumBytes = input.maximumBytes,
                                                .maximumActors = input.maximumActors,
                                                .maximumLeafActors = input.maximumLeafActors};
    RgnAvoidanceSnapshot* handle = NULL;
    RgnAvoidanceSnapshotReport report;
    require(rgnAvoidanceSnapshotBuild(&snapshot, actors, actorCount, &handle, &report) == rgnReady
                && handle && report.work <= input.work && report.residentBytes <= report.peakBytes
                && report.peakBytes <= input.maximumBytes,
            "build one bounded native group snapshot");
    return handle;
}

static void verifySharedStart(const RgnAvoidanceSnapshot* snapshot,
                              RgnGroupProofInput input,
                              const RgnGroupStartMember* members,
                              RgnStatus expected) {
    RgnGroupStartReport report;
    require(rgnVerifyGroupStartWithSnapshot(&input, snapshot, members, memberCount, &report)
                    == expected
                && report.status == expected && report.work <= input.work
                && report.peakBytes <= input.maximumBytes,
            "bounded shared start proof");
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

static RgnBounds brakingBounds(const StopTrace* trace, double begin, double end) {
    const RgnVec3 a = stopPosition(trace, begin), b = stopPosition(trace, end);
    return a.x <= b.x ? (RgnBounds){a, b} : (RgnBounds){b, a};
}

static RgnStatus stopBounds(
    void* user, double begin, double end, RgnBounds* output, uint64_t available, uint64_t* work) {
    const StopTrace* trace = user;
    require(begin >= 0 && begin <= end && end <= stopDuration
                && rgnPlanDestroy(NULL) == rgnReentrant,
            "closed host interval and callback guard");
    *work = trace->overspend ? available + 1 : 1;
    if (!trace->omitBounds)
        *output = brakingBounds(trace, begin, end);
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

static void verifySharedStop(const RgnAvoidanceSnapshot* snapshot,
                             RgnGroupProofInput input,
                             const RgnGroupStopMember* members,
                             RgnStatus expected) {
    RgnGroupStartReport report;
    require(rgnVerifyGroupStopWithSnapshot(
                &input, snapshot, members, memberCount, stopDuration, &report)
                    == expected
                && report.status == expected && report.work <= input.work
                && report.peakBytes <= input.maximumBytes,
            "bounded shared stop proof");
}

static void stopGroup(Host* host,
                      RgnPlan** plans,
                      RgnExecutionCommand* commands,
                      RgnExecutionReport* reports,
                      int held,
                      int mixed) {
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
    if (mixed) {
        const RgnGroupProofInput input = proofInput(snapshot);
        RgnAvoidanceSnapshot* shared = buildShared(snapshot, actors, memberCount);
        verifySharedStop(shared, input, members, rgnReady);
        verifySharedStop(shared, input, members, rgnReady);
        RgnGroupProofInput limited = input;
        limited.work = 1;
        verifySharedStop(shared, limited, members, rgnWorkLimit);
        limited = input;
        limited.maximumBytes = 1;
        verifySharedStop(shared, limited, members, rgnMemoryLimit);
        ++members[1].receiptSequence;
        verifySharedStop(shared, input, members, rgnStale);
        --members[1].receiptSequence;
        require(rgnAvoidanceSnapshotDestroy(shared) == rgnReady, "release shared stop population");
    }
    if (!held) {
        ++actors[0].observation.version;
        verifyStop(&snapshot, actors, memberCount, members, rgnStale);
        --actors[0].observation.version;
        const unsigned affected = mixed ? 1 : 0;
        ++members[affected].receiptSequence;
        verifyStop(&snapshot, actors, memberCount, members, rgnStale);
        --members[affected].receiptSequence;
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
        narrow.coverage = (RgnBounds){{-2, -1, -3}, {mixed ? 8 : 2, mixed ? 5 : 1, mixed ? 5 : 3}};
        verifyStop(&narrow, actors, memberCount, members, rgnUnsupported);
        if (mixed) {
            RgnAvoidanceSnapshot* shared = buildShared(narrow, actors, memberCount);
            verifySharedStop(shared, proofInput(narrow), members, rgnUnsupported);
            require(rgnAvoidanceSnapshotDestroy(shared) == rgnReady, "release narrow population");
        }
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
    if (mixed) {
        for (unsigned i = 0; i < memberCount; ++i) {
            RgnPhase brake = commands[i].phase;
            brake.initial = host->observations[i].state;
            brake.terminal = members[i].terminal;
            brake.duration = stopDuration;
            const RgnBounds bounds = brakingBounds(&traces[i], 0, stopDuration);
            uint64_t work = 0;
            RgnValidatePhase physics = i == 0 ? validate : validateVolume;
            require(physics(NULL, host->observations[i].body, &brake, &bounds, 0, 8, &work)
                        == rgnReady,
                    "the host validates support and physical coverage for both brakes");
        }
    }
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
    const unsigned uncertain = mixed ? 1 : 0;
    receipt(plans[uncertain], &commands[uncertain], NULL, rgnReceiptUnknown, &reports[uncertain]);
    require(rgnPlanDestroy(plans[uncertain]) == rgnAuthorityUnresolved,
            "unknown stop retains owner");
    RgnExecutionCommand deferred;
    require(
        rgnExecutionPropose(
            plans[uncertain], &host->observations[uncertain], step, &deferred, &reports[uncertain])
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
    holding,
    staleWorld
};

static void journey(enum Scenario scenario, int mixed) {
    const int crossing = scenario == conflict;
    const int held = scenario == holding;
    const int brake = scenario == braking || held;
    Host host = {0};
    RgnPlan* plans[memberCount] = {
        prepare(1, -2, 2, crossing ? 0 : -2, &host.observations[0]),
        mixed ? prepareSession(&host.observations[1])
              : prepare(2, 2, held ? 2 : -2, crossing ? 0 : 2, &host.observations[1])};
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
    if (mixed) {
        RgnAvoidanceSnapshot* shared = buildShared(settings, actors, memberCount);
        const RgnGroupProofInput input = proofInput(settings);
        verifySharedStart(shared, input, members, rgnReady);
        verifySharedStart(shared, input, members, rgnReady);
        RgnGroupProofInput stale = input;
        ++stale.world.revision;
        verifySharedStart(shared, stale, members, rgnStale);
        stale = input;
        ++stale.population.revision;
        verifySharedStart(shared, stale, members, rgnStale);
        stale = input;
        ++stale.frame.revision;
        verifySharedStart(shared, stale, members, rgnStale);
        require(rgnAvoidanceSnapshotDestroy(shared) == rgnReady, "release shared start population");
    }
    if (scenario == staleWorld) {
        RgnAvoidanceSnapshot* shared = buildShared(settings, actors, memberCount);
        const RgnRevision live = {1, 2};
        require(rgnSessionPublishWorld(plans[1], live) == rgnReady, "publish only the live world");
        verify(&settings, actors, memberCount, members, rgnStale);
        verifySharedStart(shared, proofInput(settings), members, rgnStale);
        require(rgnAvoidanceSnapshotDestroy(shared) == rgnReady, "release stale start population");
        require(rgnExecutionPropose(
                    plans[1], &host.observations[1], step, &(RgnExecutionCommand){0}, &reports[1])
                        == rgnReady
                    && reports[1].pendingSequence == commands[1].sequence,
                "proof failure preserves the pending Session effect");
        host.observations[1].source = live;
        ++host.observations[1].version;
        for (unsigned i = 0; i < memberCount; ++i) {
            receipt(plans[i], &commands[i], &host.observations[i], rgnReceiptDeclined, &reports[i]);
            require(reports[i].authority == rgnAuthorityFree
                        && rgnPlanDestroy(plans[i]) == rgnReady,
                    "decline the same unexecuted command after a live-world refusal");
        }
        return;
    }
    if (crossing) {
        for (unsigned i = 0; i < memberCount; ++i) {
            receipt(plans[i], &commands[i], &host.observations[i], rgnReceiptDeclined, &reports[i]);
            require(reports[i].authority == rgnAuthorityFree
                        && rgnPlanDestroy(plans[i]) == rgnReady,
                    "decline all begins with zero effects");
        }
        return;
    }
    ++members[1].sequence;
    verify(&settings, actors, memberCount, members, rgnStale);
    --members[1].sequence;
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
    if (mixed) {
        RgnAvoidanceSnapshot* shared = buildShared(settings, actors, 3);
        verifySharedStart(shared, proofInput(settings), members, rgnUnsupported);
        require(rgnAvoidanceSnapshotDestroy(shared) == rgnReady,
                "release the obstructed population");
    }

    Host staged = host;
    for (unsigned i = 0; i < memberCount; ++i) {
        staged.observations[i].owner = commands[i].execution;
        staged.observations[i].hasOwner = 1;
        ++staged.observations[i].version;
    }
    ++staged.published;
    host = staged;
    const unsigned uncertain = mixed ? 1 : 0;
    receipt(plans[uncertain], &commands[uncertain], NULL, rgnReceiptUnknown, &reports[uncertain]);
    require(rgnPlanDestroy(plans[uncertain]) == rgnAuthorityUnresolved,
            "unknown begin retains owner");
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
        stopGroup(&host, plans, commands, reports, held, mixed);
        return;
    }
    for (unsigned i = 0; i < memberCount; ++i)
        require(reports[i].phase == rgnExecCompleted && reports[i].authority == rgnAuthorityFree
                    && reports[i].hasArrival && reports[i].arrival.time == 2
                    && fabs(reports[i].arrival.state.position.x - (i == 0 || mixed ? 2 : -2)) < 1e-6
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
                           const RgnAvoidanceSnapshot* snapshot,
                           const RgnAvoidanceTrace* trace,
                           RgnStatus expected) {
    RgnGroupStartReport report;
    const RgnStatus status = rgnVerifyAvoidanceTrace(input, actors, 2, trace, &report);
    if (status != expected)
        fprintf(stderr, "external trace status %u, expected %u\n", status, expected);
    require(status == expected && report.status == status && report.work <= input->work
                && report.peakBytes <= input->maximumBytes,
            "external trace preserves proof status and limits");
    const RgnGroupProofInput limits = proofInput(*input);
    require(rgnVerifyAvoidanceTraceWithSnapshot(&limits, snapshot, trace, &report) == expected
                && report.status == expected && report.work <= limits.work
                && report.peakBytes <= limits.maximumBytes,
            "borrowed external trace preserves proof status and limits");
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
    RgnAvoidanceSnapshot* shared = buildShared(input, actors, 2);
    TraceMotion motion = {.boundsStatus = rgnReady};
    RgnAvoidanceTrace trace = {.observation = self,
                               .frame = input.frame,
                               .actorIndex = 0,
                               .duration = 2,
                               .trackingError = 1e-6,
                               .bounds = externalBounds,
                               .user = &motion};
    trace.terminal = (RgnState){.position = tracePoint(&motion, 2), .velocity = {2, 0, 0}};
    verifyExternal(&input, actors, shared, &trace, rgnUnsupported);

    motion.accelerationZ = 4;
    trace.terminal = (RgnState){.position = tracePoint(&motion, 2), .velocity = {2, 0, 8}};
    verifyExternal(&input, actors, shared, &trace, rgnReady);

    motion = (TraceMotion){.accelerationX = -2, .boundsStatus = rgnReady};
    trace.duration = 1;
    trace.terminal = (RgnState){.position = tracePoint(&motion, 1)};
    verifyExternal(&input, actors, shared, &trace, rgnReady);
    ++trace.observation.version;
    verifyExternal(&input, actors, shared, &trace, rgnStale);
    trace.observation = self;
    ++trace.frame.revision;
    verifyExternal(&input, actors, shared, &trace, rgnInvalid);
    trace.frame = input.frame;

    RgnGroupStartInput narrow = input;
    narrow.coverage = (RgnBounds){{-1, 1, -1}, {3, 3, 1}};
    RgnAvoidanceSnapshot* narrowSnapshot = buildShared(narrow, actors, 2);
    verifyExternal(&narrow, actors, narrowSnapshot, &trace, rgnUnsupported);
    require(rgnAvoidanceSnapshotDestroy(narrowSnapshot) == rgnReady,
            "release narrow trace snapshot");
    motion.boundsStatus = rgnMissingData;
    verifyExternal(&input, actors, shared, &trace, rgnMissingData);
    motion.boundsStatus = rgnReady;
    trace.terminal.position.x = 2;
    verifyExternal(&input, actors, shared, &trace, rgnCallbackFailure);
    trace.terminal.position = tracePoint(&motion, 1);
    input.work = 1;
    verifyExternal(&input, actors, shared, &trace, rgnWorkLimit);
    input.work = settings.work;
    input.maximumBytes = 1;
    verifyExternal(&input, actors, shared, &trace, rgnMemoryLimit);
    require(rgnAvoidanceSnapshotDestroy(shared) == rgnReady, "release shared trace snapshot");
}

static void flockPreferences(void) {
    const RgnRevision frame = {24, 1}, population = {25, 1};
    const RgnGroupStartInput settings = {.world = world,
                                         .population = population,
                                         .frame = frame,
                                         .coverage = {{-16, -16, -16}, {16, 16, 16}},
                                         .horizon = 1,
                                         .maximumActorSpeed = 20,
                                         .maximumActorRadius = .5,
                                         .work = 4096,
                                         .maximumBytes = 16384,
                                         .maximumActors = 4,
                                         .maximumLeafActors = 2};
    const RgnObservation self = {.source = world, .body = 1, .version = 1};
    RgnGroupStartActor actors[] = {
        actor(self),
        actor((RgnObservation){.source = world,
                               .state = {.position = {1, 0, 0}, .velocity = {0, 0, 2}},
                               .body = 2,
                               .version = 1}),
        actor((RgnObservation){.source = world,
                               .state = {.position = {0, 1, 0}, .velocity = {9, 9, 9}},
                               .body = 3,
                               .version = 1}),
        actor((RgnObservation){.source = world,
                               .state = {.position = {-1, 0, 0}, .velocity = {-9, -9, -9}},
                               .body = 4,
                               .version = 1})};
    actors[2].hasVelocity = 0;
    RgnAvoidanceSnapshot* snapshot = buildShared(settings, actors, 4);
    const uint64_t groups[] = {1, 1, 1, 2};
    RgnFlockInput input = {.observed = self,
                           .frame = frame,
                           .population = population,
                           .separation = {2, 1},
                           .cohesion = {2, 2},
                           .alignment = {2, 1},
                           .separationSpeed = 2,
                           .cohesionSpeed = 4,
                           .work = 1024,
                           .maximumGroupBytes = sizeof(groups),
                           .maximumScratchBytes = 3 * sizeof(size_t),
                           .maximumCandidates = 3};
    RgnFlockReport report;
    require(rgnSteeringEvaluateFlock(snapshot, &input, groups, 4, &report) == rgnReady
                && report.candidates == 3 && report.scratchPeakBytes == 3 * sizeof(size_t)
                && report.hasSeparation && report.separation.x == -.5 && report.separation.y == -.5
                && report.hasCohesion && report.cohesion.x == 1 && report.cohesion.y == 1
                && report.hasAlignment && report.alignment.z == 2 && report.hasVelocity
                && fabs(report.velocity.x - .375) < 1e-12 && fabs(report.velocity.y - .375) < 1e-12
                && fabs(report.velocity.z - .5) < 1e-12,
            "flock terms and blend match the native corpus");
    const uint64_t readyWork = report.work;
    input.maximumCandidates = 2;
    require(rgnSteeringEvaluateFlock(snapshot, &input, groups, 4, &report) == rgnMemoryLimit
                && report.candidates == 3 && !report.hasVelocity,
            "candidate limit includes independent actors and exposes required count");
    input.maximumCandidates = 3;
    --input.maximumScratchBytes;
    require(rgnSteeringEvaluateFlock(snapshot, &input, groups, 4, &report) == rgnMemoryLimit
                && !report.scratchPeakBytes && !report.work,
            "scratch cap is enforced before allocation");
    ++input.maximumScratchBytes;
    --input.maximumGroupBytes;
    require(rgnSteeringEvaluateFlock(snapshot, &input, groups, 4, &report) == rgnMemoryLimit
                && !report.scratchPeakBytes && !report.work,
            "borrowed table respects its byte cap");
    ++input.maximumGroupBytes;
    input.work = readyWork - 1;
    require(rgnSteeringEvaluateFlock(snapshot, &input, groups, 4, &report) == rgnWorkLimit
                && !report.hasVelocity,
            "scratch and kernel share one grant");
    input.work = 1024;
    ++input.frame.revision;
    require(rgnSteeringEvaluateFlock(snapshot, &input, groups, 4, &report) == rgnInvalid
                && !report.hasVelocity,
            "different frame cannot share a preference");
    input.frame = frame;
    ++input.population.revision;
    require(rgnSteeringEvaluateFlock(snapshot, &input, groups, 4, &report) == rgnStale
                && !report.hasVelocity,
            "groups must belong to the current population");
    require(rgnAvoidanceSnapshotDestroy(snapshot) == rgnReady, "release flock population");
}

static void queuePreference(RgnAvoidanceSnapshot* snapshot,
                            const RgnObservation* self,
                            RgnSteeringEpoch epoch,
                            RgnRevision population) {
    const RgnRevision order = {26, 1};
    RgnQueueInput input = {.observed = *self,
                           .epoch = epoch,
                           .order = order,
                           .expectedOrder = order,
                           .population = population,
                           .forward = {1, 0, 0},
                           .settings = {.minimumGap = .125,
                                        .responseTime = 1,
                                        .maximumSpeed = 2,
                                        .brakingDeceleration = .5},
                           .rank = 1,
                           .count = 2,
                           .predecessorIndex = 1,
                           .work = 2};
    RgnQueueReport report;
    require(rgnSteeringEvaluateQueue(snapshot, &input, &report) == rgnReady && report.hasPreference
                && report.predecessor == 2 && report.work == 2 && fabs(report.gap - .25) < 1e-12
                && fabs(report.terminalSpeedLimit - sqrt(.125)) < 1e-12
                && report.velocity.x == report.terminalSpeedLimit
                && report.epoch.time == epoch.time,
            "queue links the immediate predecessor and carries the braking cap");
    input.work = 1;
    require(rgnSteeringEvaluateQueue(snapshot, &input, &report) == rgnWorkLimit
                && !report.hasPreference && report.work == 1,
            "following cannot spend a second credit");
    input.work = 2;
    ++input.expectedOrder.revision;
    require(rgnSteeringEvaluateQueue(snapshot, &input, &report) == rgnStale
                && !report.hasPreference,
            "order revision must match the published link");
    ++input.order.revision;
    input.expectedOrder = input.order;
    input.predecessorIndex = 2;
    require(rgnSteeringEvaluateQueue(snapshot, &input, &report) == rgnMissingData
                && report.issue == rgnSteeringMissingTargetMotion && !report.hasPreference,
            "queue needs an observed predecessor velocity");
    input.predecessorIndex = UINT64_MAX;
    require(rgnSteeringEvaluateQueue(snapshot, &input, &report) == rgnInvalid
                && !report.hasPreference,
            "invalid predecessor index is rejected");
    ++input.order.revision;
    input.expectedOrder = input.order;
    input.rank = 0;
    require(rgnSteeringEvaluateQueue(snapshot, &input, &report) == rgnReady && report.work == 1
                && !report.hasPreference,
            "head ignores the predecessor field");
}

static void yieldPreferences(void) {
    const RgnRevision frame = {31, 1}, interaction = {32, 1};
    RgnGroupStartInput settings = {.world = world,
                                   .population = {33, 1},
                                   .frame = frame,
                                   .coverage = {{-8, -8, -8}, {8, 8, 8}},
                                   .horizon = 2,
                                   .maximumActorSpeed = 2,
                                   .maximumActorRadius = .5,
                                   .work = 4096,
                                   .maximumBytes = 16384,
                                   .maximumActors = 3,
                                   .maximumLeafActors = 2};
    const RgnObservation self = {.source = world, .body = 1, .version = 1};
    const RgnGroupStartActor actors[] = {
        actor(self),
        actor((RgnObservation){
            .source = world, .state.position = {6, 0, 0}, .body = 2, .version = 1}),
        actor((RgnObservation){
            .source = world, .state.position = {1.25, 0, 0}, .body = 3, .version = 1})};
    RgnAvoidanceSnapshot* blocked = buildShared(settings, actors, 3);
    ++settings.population.revision;
    RgnAvoidanceSnapshot* clear = buildShared(settings, actors, 2);
    ++settings.population.revision;
    settings.coverage = (RgnBounds){{-1, -1, -1}, {1, 1, 1}};
    RgnAvoidanceSnapshot* narrow = buildShared(settings, actors, 2);
    RgnYieldInput input = {.observed = self,
                           .epoch = {frame, 0},
                           .interaction = interaction,
                           .expectedInteraction = interaction,
                           .population = {33, 1},
                           .conflict = {{4, -.25, -.25}, {5, .25, .25}},
                           .waitingPoint = {2, 0, 0},
                           .yielding = 1,
                           .priority = 2,
                           .work = 1,
                           .holdRadius = .125,
                           .clearanceHorizon = .5,
                           .mode = rgnYieldModeApproach,
                           .hasWaitingPoint = 1};
    RgnYieldReport report;
    require(rgnSteeringEvaluateYield(blocked, &input, &report) == rgnReady
                && report.action == rgnYieldActionApproach
                && report.guidance == rgnYieldGuidanceArrive && report.target.x == 2
                && report.epoch.frame.identity == frame.identity && report.work == 1,
            "approach carries the native arrival target and epoch");
    input.mode = rgnYieldModeGiveWay;
    input.waitingPoint = (RgnVec3){0, 0, 1};
    require(rgnSteeringEvaluateYield(blocked, &input, &report) == rgnReady
                && report.action == rgnYieldActionGiveWay && report.target.z == 1,
            "give way carries the refuge target");
    input.waitingPoint = (RgnVec3){3.75, 0, 0};
    require(rgnSteeringEvaluateYield(blocked, &input, &report) == rgnInvalid && !report.guidance,
            "refuge cannot place the stopped body in the conflict");
    input.mode = rgnYieldModeUntilClear;
    input.hasWaitingPoint = 0;
    input.conflict = (RgnBounds){{-.25, -.25, -.25}, {.25, .25, .25}};
    require(rgnSteeringEvaluateYield(blocked, &input, &report) == rgnReady
                && report.action == rgnYieldActionHold && report.guidance == rgnYieldGuidanceStop
                && report.terminalSpeedLimit == 0 && report.possibleBlockers == 0
                && report.work == 1,
            "hold while the owner retains priority");
    input.released = 1;
    require(rgnSteeringEvaluateYield(blocked, &input, &report) == rgnWorkLimit && !report.guidance
                && report.work == 1,
            "release cannot bypass the spatial query budget");
    input.work = 128;
    require(rgnSteeringEvaluateYield(blocked, &input, &report) == rgnReady
                && report.action == rgnYieldActionHold && report.possibleBlockers == 1,
            "independent observed actor delays release");
    ++input.population.revision;
    require(rgnSteeringEvaluateYield(clear, &input, &report) == rgnReady
                && report.action == rgnYieldActionResume && report.guidance == rgnYieldGuidanceNone
                && !report.possibleBlockers,
            "release permits resuming only after clearance");
    ++input.expectedInteraction.revision;
    require(rgnSteeringEvaluateYield(clear, &input, &report) == rgnStale,
            "require the current interaction revision");
    input.expectedInteraction = interaction;
    ++input.observed.version;
    require(rgnSteeringEvaluateYield(clear, &input, &report) == rgnStale,
            "require the exact observed actor");
    input.observed = self;
    ++input.population.revision;
    require(rgnSteeringEvaluateYield(narrow, &input, &report) == rgnMissingData && !report.guidance,
            "release outside coverage cannot certify clearance");
    input.mode = UINT32_MAX;
    require(rgnSteeringEvaluateYield(narrow, &input, &report) == rgnInvalid && !report.work,
            "unknown modes fail at the C boundary");
    require(rgnAvoidanceSnapshotDestroy(narrow) == rgnReady
                && rgnAvoidanceSnapshotDestroy(clear) == rgnReady
                && rgnAvoidanceSnapshotDestroy(blocked) == rgnReady,
            "release yield snapshots");
}

static void formationCenter(RgnAvoidanceSnapshot* snapshot,
                            RgnSteeringEpoch epoch,
                            RgnRevision formation,
                            RgnRevision population) {
    RgnFormationCenterInput input = {.epoch = epoch,
                                     .formation = formation,
                                     .rosterFormation = formation,
                                     .population = population,
                                     .limits = {3, 1024, 1024}};
    const uint64_t members[] = {0, 1};
    RgnSteeringTargetReport report;
    require(rgnSteeringResolveFormationCenter(snapshot, &input, members, 2, &report) == rgnReady
                && report.diagnostics.hasTarget && report.diagnostics.work == 5
                && report.target.position.x == .25 && report.target.hasMotion
                && report.target.motion.velocity.x == .5
                && report.target.motion.timeModel == rgnSteeringInstantaneousTarget
                && report.target.motion.observation.identity == formation.identity,
            "center uses the ordered subset and carries native motion metadata");
    require(rgnSteeringResolveFormationCenter(snapshot, &input, NULL, 0, &report) == rgnAbsent
                && !report.diagnostics.hasTarget,
            "empty roster has no target");
    const uint64_t invalid[] = {0, UINT64_MAX}, repeated[] = {1, 1}, unknown[] = {2};
    require(rgnSteeringResolveFormationCenter(snapshot, &input, invalid, 2, &report) == rgnInvalid
                && rgnSteeringResolveFormationCenter(snapshot, &input, repeated, 2, &report)
                       == rgnInvalid
                && !report.diagnostics.hasTarget,
            "invalid indices cannot produce a partial center");
    require(rgnSteeringResolveFormationCenter(snapshot, &input, unknown, 1, &report)
                    == rgnMissingData
                && report.diagnostics.issue == rgnSteeringMissingTargetMotion
                && !report.diagnostics.hasTarget,
            "unknown velocity prevents a kinematic center");
    ++input.rosterFormation.revision;
    require(rgnSteeringResolveFormationCenter(snapshot, &input, members, 2, &report) == rgnStale
                && !report.diagnostics.hasTarget,
            "outdated roster is refused");
    input.rosterFormation = formation;
    input.limits.maximumConversionBytes = 1;
    require(rgnSteeringResolveFormationCenter(snapshot, &input, members, 2, &report)
                    == rgnMemoryLimit
                && !report.diagnostics.conversionPeakBytes && !report.diagnostics.hasTarget,
            "index conversion respects the byte cap");
    input.limits.maximumConversionBytes = 1024;
    input.limits.work = 4;
    require(rgnSteeringResolveFormationCenter(snapshot, &input, members, 2, &report) == rgnWorkLimit
                && report.diagnostics.work == 4 && !report.diagnostics.hasTarget,
            "transport and center share one grant");
}

static void formationPlacement(void) {
    const RgnRevision frame = {21, 1}, formation = {22, 1}, population = {23, 1};
    const RgnGroupStartInput snapshotSettings = {.world = world,
                                                 .population = population,
                                                 .frame = frame,
                                                 .coverage = {{-8, -8, -8}, {8, 8, 8}},
                                                 .horizon = 1,
                                                 .maximumActorSpeed = 2,
                                                 .maximumActorRadius = .5,
                                                 .work = 4096,
                                                 .maximumBytes = 16384,
                                                 .maximumActors = 3,
                                                 .maximumLeafActors = 2};
    const RgnObservation self = {.source = world, .body = 1, .version = 1};
    RgnGroupStartActor actors[] = {
        actor(self),
        actor((RgnObservation){
            .source = world, .state.position = {.5, 0, 0}, .body = 2, .version = 1}),
        actor((RgnObservation){
            .source = world, .state.position = {-2, 0, 0}, .body = 3, .version = 1})};
    actors[1].observation.state.velocity.x = 1;
    actors[2].hasVelocity = 0;
    RgnAvoidanceSnapshot* snapshot = buildShared(snapshotSettings, actors, 3);
    const RgnSteeringEpoch epoch = {frame, 0};
    formationCenter(snapshot, epoch, formation, population);
    queuePreference(snapshot, &self, epoch, population);
    RgnFormationInput input = {.frame = {.forward = {1, 0, 0},
                                         .upHint = {0, 1, 0},
                                         .linearVelocity = {1, 0, 0},
                                         .epoch = epoch,
                                         .observation = formation},
                               .epoch = epoch,
                               .formation = formation,
                               .assignmentFormation = formation,
                               .population = population,
                               .limits = {6, 1024, 1024}};
    RgnFormationSlot assignments[] = {{0, {0}}, {0, {0}}, {12, {1, 0, 0}}};
    const RgnFormationSlot candidates[] = {{11, {.25, 0, 0}}, {12, {1, 0, 0}}, {13, {2, 0, 0}}};
    RgnFormationPlacementReport placement;
    require(rgnSteeringSelectFormationSlot(
                snapshot, &input, &self, assignments, 3, candidates, 3, 0, &placement)
                    == rgnReady
                && placement.diagnostics.hasTarget && placement.slot == 13
                && placement.target.position.x == 2 && placement.target.motion.velocity.x == 1
                && placement.population.identity == population.identity
                && placement.world.identity == world.identity && placement.body == 1
                && placement.observationVersion == 1,
            "touching and assigned candidates are skipped and the stamped target is owned");
    const RgnFormationPlacementReport proposed = placement;
    RgnObservation revised = self;
    ++revised.version;
    require(rgnSteeringSelectFormationSlot(
                snapshot, &input, &revised, assignments, 3, candidates, 3, 0, &placement)
                    == rgnStale
                && !placement.diagnostics.hasTarget,
            "the selected actor must match the snapshot observation");
    const RgnFormationSlot outside = {14, {9, 0, 0}};
    require(rgnSteeringSelectFormationSlot(
                snapshot, &input, &self, assignments, 3, &outside, 1, 0, &placement)
                    == rgnMissingData
                && !placement.diagnostics.hasTarget,
            "missing spatial coverage is distinct from saturation");
    RgnSteeringTargetReport resolved;
    require(rgnSteeringResolveAssignedFormationSlot(snapshot, &input, 1, assignments, 3, &resolved)
                    == rgnAbsent
                && !resolved.diagnostics.hasTarget,
            "unassigned body has no target");
    ++input.formation.revision;
    ++input.frame.observation.revision;
    require(rgnSteeringSelectFormationSlot(
                snapshot, &input, &self, assignments, 3, candidates, 3, 0, &placement)
                    == rgnStale
                && !placement.diagnostics.hasTarget,
            "published revision rejects stale assignment view");
    input.assignmentFormation = input.formation;
    assignments[1] = candidates[2];
    require(rgnSteeringSelectFormationSlot(
                snapshot, &input, &self, assignments, 3, candidates, 3, 0, &placement)
                    == rgnAbsent
                && !placement.diagnostics.hasTarget && !placement.slot,
            "contention saturates the revised formation without partial output");
    input.bodyIndex = 1;
    input.limits.maximumConversionBytes = sizeof(RgnFormationSlot);
    input.limits.work = 4;
    require(rgnSteeringResolveAssignedFormationSlot(snapshot, &input, 2, assignments, 3, &resolved)
                    == rgnReady
                && resolved.diagnostics.hasTarget && resolved.diagnostics.work == 4
                && resolved.diagnostics.conversionPeakBytes == sizeof(RgnFormationSlot)
                && resolved.target.position.x == proposed.target.position.x,
            "table call converts only the indexed slot");
    RgnSteeringTargetReport direct;
    require(
        rgnSteeringResolveAssignedFormationMember(snapshot, &input, 2, &assignments[1], 3, &direct)
                == rgnReady
            && direct.target.position.x == resolved.target.position.x
            && direct.target.motion.velocity.x == resolved.target.motion.velocity.x
            && direct.diagnostics.work == resolved.diagnostics.work
            && direct.diagnostics.conversionPeakBytes == resolved.diagnostics.conversionPeakBytes,
        "single-entry call has the same target and fixed cost");
    require(
        rgnSteeringResolveAssignedFormationMember(snapshot, &input, 2, &assignments[1], 2, &direct)
                == rgnInvalid
            && !direct.diagnostics.hasTarget && !direct.diagnostics.conversionPeakBytes,
        "declared table size must match the snapshot");
    require(
        rgnSteeringResolveAssignedFormationMember(snapshot, &input, 3, &assignments[1], 3, &direct)
                == rgnStale
            && !direct.diagnostics.hasTarget,
        "indexed assignment remains tied to the observed body");
    ++input.assignmentFormation.revision;
    require(
        rgnSteeringResolveAssignedFormationMember(snapshot, &input, 2, &assignments[1], 3, &direct)
                == rgnStale
            && !direct.diagnostics.hasTarget,
        "scalar assignment cannot bypass formation freshness");
    input.assignmentFormation = input.formation;
    input.bodyIndex = 0;
    input.limits.maximumConversionBytes = 1;
    require(rgnSteeringSelectFormationSlot(
                snapshot, &input, &self, assignments, 3, candidates, 3, 0, &placement)
                    == rgnMemoryLimit
                && !placement.diagnostics.conversionPeakBytes && !placement.diagnostics.hasTarget,
            "combined array quota is applied before conversion");
    input.limits.maximumConversionBytes = 1024;
    input.limits.work = 6;
    require(rgnSteeringSelectFormationSlot(
                snapshot, &input, &self, assignments, 3, candidates, 3, 0, &placement)
                    == rgnWorkLimit
                && placement.diagnostics.work == 6 && !placement.diagnostics.hasTarget,
            "selection spends the remaining shared grant");
    require(rgnAvoidanceSnapshotDestroy(snapshot) == rgnReady,
            "release shared formation population");
}

static void trafficPreferences(void) {
    const RgnRevision frame = {36, 1}, guide = {37, 1};
    RgnGroupStartInput settings = {.world = world,
                                   .population = {38, 1},
                                   .frame = frame,
                                   .coverage = {{-8, -8, -8}, {8, 8, 8}},
                                   .horizon = 2,
                                   .maximumActorSpeed = 2,
                                   .maximumActorRadius = .5,
                                   .work = 4096,
                                   .maximumBytes = 16384,
                                   .maximumActors = 3,
                                   .maximumLeafActors = 2};
    RgnTrafficInput input = {.frame = {.forward = {1, 0, 0},
                                       .upHint = {0, 1, 0},
                                       .epoch = {frame, 0},
                                       .observation = guide},
                             .expected = {frame, 0},
                             .expectedGuide = guide,
                             .minimumOffset = -1.5,
                             .maximumOffset = 1.5,
                             .work = 4};
    const RgnOvertakeInput overtake = {.slower = 1,
                                       .cruiseSpeed = 1.25,
                                       .minimumSpeedAdvantage = .25,
                                       .returnGap = .25,
                                       .minimumOffset = .75,
                                       .clearance = .125,
                                       .side = rgnSteeringSideLeft};
    const RgnVec3 positions[] = {{0}, {.25, 0, -.75}, {1.125, 0, -.75}, {1.625, 0, -.75}};
    const RgnTrafficStage stages[] = {
        rgnTrafficShiftToPass, rgnTrafficPass, rgnTrafficPass, rgnTrafficReturnToLane};
    RgnTrafficReport result;
    for (unsigned index = 0; index < 4; ++index) {
        settings.population.revision = index + 1;
        const RgnObservation self = {
            .source = world, .body = 1, .version = 1, .state.position = positions[index]};
        RgnGroupStartActor actors[] = {
            actor(self),
            actor((RgnObservation){.source = world,
                                   .body = 2,
                                   .version = 1,
                                   .state = {.position = {1, 0, 0}, .velocity = {.25, 0, 0}}})};
        RgnAvoidanceSnapshot* snapshot = buildShared(settings, actors, 2);
        input.observed = self;
        input.population = settings.population;
        require(rgnSteeringEvaluateOvertake(snapshot, &input, &overtake, &result) == rgnReady
                    && result.hasPreference && result.hasNormal && result.stage == stages[index]
                    && result.drive.kind == rgnSteeringDriveVelocity
                    && result.drive.value.velocity.x == (index == 0 ? .25 : 1.25)
                    && result.work == (index == 3 ? 2 : 4),
                "overtake preserves native shift, pass and full-body return stages");
        input.work = 1;
        require(rgnSteeringEvaluateOvertake(snapshot, &input, &overtake, &result) == rgnWorkLimit
                    && !result.hasPreference && result.work == 1,
                "overtake respects the shared work grant");
        input.work = 4;
        require(rgnAvoidanceSnapshotDestroy(snapshot) == rgnReady, "release overtake snapshot");
    }
    const RgnMergeInput merge = {.front = 1,
                                 .rear = 2,
                                 .minimumGap = 1,
                                 .maximumSpeed = 1.5,
                                 .speedTolerance = .125,
                                 .horizon = 1};
    for (unsigned index = 0; index < 4; ++index) {
        settings.population.revision = index + 5;
        const RgnObservation self = {
            .source = world,
            .body = 1,
            .version = 1,
            .state = {.position = {0, 0, .5}, .velocity = {index ? .75 : .25, 0, 0}}};
        RgnGroupStartActor actors[] = {
            actor(self),
            actor((RgnObservation){.source = world,
                                   .body = 2,
                                   .version = 1,
                                   .state = {.position = {2, 0, 0}, .velocity = {.5, 0, 0}}}),
            actor((RgnObservation){.source = world,
                                   .body = 3,
                                   .version = 1,
                                   .state = {.position = {-2, 0, 0}, .velocity = {1, 0, 0}}})};
        if (index >= 2) {
            actors[1] = actor(
                (RgnObservation){.source = world,
                                 .body = 2,
                                 .version = 1,
                                 .state = {.position = {1.375, 0, 0}, .velocity = {.125, 0, 0}}});
            actors[2] = actor(
                (RgnObservation){.source = world,
                                 .body = 3,
                                 .version = 1,
                                 .state = {.position = {-1.375, 0, 0}, .velocity = {1.75, 0, 0}}});
        }
        actors[2].hasVelocity = index != 3;
        RgnAvoidanceSnapshot* snapshot = buildShared(settings, actors, 3);
        input.observed = self;
        input.population = settings.population;
        const RgnStatus status = rgnSteeringEvaluateMerge(snapshot, &input, &merge, &result);
        require(index == 3 ? status == rgnMissingData && !result.hasPreference
                           : status == rgnReady && result.hasPreference == (index < 2),
                "merge refuses an unknown rear velocity and leaves a closing opening unused");
        if (index < 2)
            require(result.stage == (index ? rgnTrafficJoinFlow : rgnTrafficMatchFlow)
                        && result.hasNormal == (index != 0) && result.drive.value.velocity.x == .75
                        && result.work == 3,
                    "merge matches speed before joining the lane");
        ++input.population.revision;
        require(rgnSteeringEvaluateMerge(snapshot, &input, &merge, &result) == rgnStale
                    && !result.hasPreference,
                "traffic revision must match the observed population");
        input.population = settings.population;
        input.expected.time = .5;
        require(rgnSteeringEvaluateMerge(snapshot, &input, &merge, &result) == rgnStale
                    && !result.hasPreference,
                "a traffic preference requires the exact guide time");
        input.expected.time = 0;
        RgnMergeInput invalid = merge;
        invalid.front = invalid.rear;
        require(rgnSteeringEvaluateMerge(snapshot, &input, &invalid, &result) == rgnInvalid
                    && !result.hasPreference,
                "an opening requires two distinct ends");
        require(rgnAvoidanceSnapshotDestroy(snapshot) == rgnReady, "release merge snapshot");
    }
}

int main(void) {
    trafficPreferences();
    journey(arrival, 0);
    journey(conflict, 0);
    journey(braking, 0);
    journey(holding, 0);
    journey(arrival, 1);
    journey(braking, 1);
    journey(staleWorld, 1);
    externalTrace();
    flockPreferences();
    formationPlacement();
    yieldPreferences();
    puts(
        "group C: continuous proof, independent actors, arrivals, braking, holds, receipts and quotas");
}
