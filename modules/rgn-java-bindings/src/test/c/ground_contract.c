// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include "following_contract.h"
#include <stdio.h>
#include <string.h>

typedef struct Host {
    double bodyTop;
    uint64_t samples, validations;
    RgnStatus sampleStatus, validateStatus;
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
        || bounds->maximum.y > .51 || rgnPlanDestroy(NULL) != rgnReentrant
        || rgnPlanCancel(NULL, NULL) != rgnReentrant) {
        host->badCallback = 1;
        return rgnCallbackFailure;
    }
    // A beam spans the platform at x=4, above the shorter body.
    if (host->validateStatus != rgnReady)
        return host->validateStatus;
    if (bounds->minimum.x - .125 <= 4 && bounds->maximum.x + .125 >= 4
        && bounds->maximum.y + host->bodyTop >= 1.25)
        return rgnCollision;
    return rgnReady;
}

static int
applyGroundAdvance(RgnPlan* plan, const RgnExecutionCommand* command, RgnObservation* observed) {
    RgnExecutionSamples references;
    if (rgnExecutionSample(plan, command->sequence, &observed->source, 16, &references) != rgnReady
        || !references.work)
        return 0;
    const double dt = command->end - command->begin;
    const double a = references.begin.acceleration.x, b = references.end.acceleration.x;
    observed->state.position.x += observed->state.velocity.x * dt + (2 * a + b) * dt * dt / 6;
    observed->state.velocity.x += (a + b) * dt / 2;
    observed->time += dt;
    if (command->phaseFinal && command->releasesAtPhaseEnd)
        observed->hasOwner = 0;
    return 1;
}

static int driveArrival(RgnPlan* plan,
                        RgnGroundInput input,
                        RgnRevision grant,
                        RgnExecutionReport report,
                        RgnObservation* arrival) {
    RgnObservation observed = {
        .source = input.world, .state = input.initial, .body = input.body, .version = 1};
    if (report.phase != rgnExecReady)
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
            if (!applyGroundAdvance(plan, &command, &observed))
                return 0;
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
    if (arrival && report.hasArrival)
        *arrival = report.arrival;
    return report.phase == rgnExecCompleted && report.authority == rgnAuthorityFree
           && report.hasArrival && report.arrival.state.position.x == 7
           && report.arrival.state.velocity.x == 0 && report.arrival.time == 2;
}

static int observeArrival(RgnPlan* plan, RgnGroundInput input) {
    const RgnRevision grant = {5, 1};
    RgnExecutionReport report;
    return rgnExecutionAdmit(plan, &grant, &report) == rgnReady
           && driveArrival(plan, input, grant, report, NULL);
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
    RgnPlanarControlSelection selected;
    if (rgnSelectPlanarControlsDetailed(&input, &selected) != rgnReady
        || selected.selection != rgnPlanarReady || selected.axes.longitudinal != 1
        || selected.axes.lateral != 1 || selected.forward.x != 1 || selected.forward.y != 0
        || selected.forward.z != 0 || selected.right.x != 0 || selected.right.y != 0
        || selected.right.z != 1)
        return 0;
    input.diagonal = 0;
    if (rgnSelectPlanarControlsDetailed(&input, &selected) != rgnReady
        || selected.selection != rgnPlanarReady || selected.axes.longitudinal != 1
        || selected.axes.lateral != 0)
        return 0;
    input.desired = (RgnVec3){0, 1, 0};
    if (rgnSelectPlanarControlsDetailed(&input, &selected) != rgnAbsent
        || selected.selection != rgnPlanarNeutral || selected.axes.longitudinal
        || selected.axes.lateral)
        return 0;
    input.reserved = 1;
    const unsigned char empty[sizeof(selected)] = {0};
    memset(&selected, 0x7f, sizeof(selected));
    return rgnSelectPlanarControlsDetailed(&input, &selected) == rgnInvalid
           && memcmp(&selected, empty, sizeof(selected)) == 0
           && rgnSelectPlanarControlsDetailed(&input, NULL) == rgnInvalid;
}

static int finishSession(RgnPlan* plan, RgnStatus expected, RgnSessionReport* report) {
    RgnStatus status = rgnSessionReport(plan, report);
    for (int i = 0; status == rgnPlanning && i < 128; ++i) {
        RgnPlanReport step;
        status = rgnPlanAdvance(plan, 64, &step);
        if (step.status != status)
            return 0;
    }
    if (status != expected) {
        fprintf(stderr, "Ground session expected status=%u actual=%u\n", expected, status);
        return 0;
    }
    return rgnSessionReport(plan, report) == expected && report->plan.status == expected;
}

static int sessionAnchors(RgnPlan* plan, RgnSessionReport report) {
    RgnPhase first, last;
    return report.plan.phases > 0 && rgnPlanPhase(plan, 0, &first) == rgnReady
           && rgnPlanPhase(plan, report.plan.phases - 1, &last) == rgnReady
           && first.initial.position.x == fixture.initial.position.x
           && first.initial.position.y == fixture.initial.position.y
           && first.initial.support == fixture.initial.support && first.initial.hasSupport
           && last.terminal.position.x == fixture.terminal.position.x
           && last.terminal.position.y == fixture.terminal.position.y
           && last.terminal.support == fixture.terminal.support && last.terminal.hasSupport;
}

static int
startPendingAdvance(RgnPlan* plan, RgnExecutionReceipt* applied, uint64_t* executionWork) {
    const RgnRevision grant = {5, 1};
    RgnSessionAdmissionReport admission;
    if (rgnSessionAdmit(plan, &grant, fixture.work, &admission) != rgnReady || !admission.committed
        || !admission.hasExecution || admission.execution.work != 0)
        return 0;
    RgnObservation observed = {
        .source = fixture.world, .state = fixture.initial, .body = fixture.body, .version = 1};
    RgnExecutionCommand command;
    RgnExecutionReport report;
    if (rgnExecutionPropose(plan, &observed, .125, &command, &report) != rgnReady
        || command.kind != rgnCommandBegin || !command.sequence)
        return 0;
    observed.owner = grant;
    observed.hasOwner = 1;
    ++observed.version;
    *applied = (RgnExecutionReceipt){.observation = observed,
                                     .execution = grant,
                                     .sequence = command.sequence,
                                     .disposition = rgnReceiptApplied,
                                     .hasObservation = 1};
    if (rgnExecutionAcknowledge(plan, applied, &report) != rgnReady
        || report.authority != rgnAuthorityOwned
        || rgnExecutionPropose(plan, &observed, .125, &command, &report) != rgnReady
        || command.kind != rgnCommandAdvance || !command.sequence
        || !applyGroundAdvance(plan, &command, &observed))
        return 0;
    ++observed.version;
    applied->observation = observed;
    applied->sequence = command.sequence;
    *executionWork = report.work;
    return observed.state.velocity.x > 0;
}

static int stopAfterRepair(RgnPlan* plan,
                           const RgnExecutionReceipt* applied,
                           RgnRevision live,
                           uint64_t executionWork) {
    RgnObservation observed = applied->observation;
    observed.source = live;
    ++observed.version;
    RgnExecutionReport report;
    RgnExecutionCommand command;
    RgnExecutionSamples references;
    RgnSessionAdmissionReport refused;
    const RgnRevision replacement = {5, 2};
    if (rgnExecutionPropose(plan, &observed, .125, &command, &report) != rgnReady
        || command.sequence || report.pendingSequence != applied->sequence
        || report.work != executionWork || rgnPlanDestroy(plan) != rgnAuthorityUnresolved
        || rgnExecutionSample(
               plan, applied->sequence, &applied->observation.source, 16, &references)
               != rgnStale)
        return 0;
    const RgnExecutionReceipt unknown = {.execution = applied->execution,
                                         .sequence = applied->sequence,
                                         .disposition = rgnReceiptUnknown};
    if (rgnExecutionAcknowledge(plan, &unknown, &report) != rgnReady
        || report.authority != rgnAuthorityUnknown
        || rgnSessionAdmit(plan, &replacement, fixture.work, &refused) != rgnAuthorityUnresolved
        || refused.committed || !refused.hasExecution
        || refused.execution.pendingSequence != applied->sequence
        || rgnExecutionInterrupt(plan, &report) != rgnReady || !report.interruptionRequested
        || rgnExecutionAcknowledge(plan, applied, &report) != rgnReady
        || report.authority != rgnAuthorityOwned || rgnPlanDestroy(plan) != rgnAuthorityUnresolved
        || rgnExecutionPropose(plan, &observed, .125, &command, &report) != rgnReady
        || !command.sequence || command.kind != rgnCommandInterrupt)
        return 0;
    // The fixture brakes under the same owner and then publishes the stopped body.
    observed.state.position.x += observed.state.velocity.x * .0625;
    observed.state.velocity.x = 0;
    observed.time += .125;
    observed.hasOwner = 0;
    ++observed.version;
    RgnExecutionReceipt stopped = *applied;
    stopped.sequence = command.sequence;
    stopped.observation = observed;
    return rgnExecutionAcknowledge(plan, &stopped, &report) == rgnReady
           && report.phase == rgnExecInterrupted && report.authority == rgnAuthorityFree
           && !report.pendingSequence && !report.hasArrival;
}

static int incrementalGround(uint32_t strategy) {
    enum {
        canonicalLimit = 128
    };
    RgnGroundSessionInput input = {.ground = fixture,
                                   .source = {30, 1},
                                   .graph = {40, 1},
                                   .searchScratchBytes = 1 << 20,
                                   .changedStates = canonicalLimit};
    input.ground.sourceStates = canonicalLimit;
    input.ground.strategy = strategy;
    Host openWorld = {.bodyTop = .5};
    Host blockedWorld = {.bodyTop = 1};
    Host reopenedWorld = {.bodyTop = .5};
    Host failedWorld = {.validateStatus = rgnCallbackFailure};
    Host liveWorld = {.bodyTop = .5};
    const RgnGroundHost initial = {sample, validate, &openWorld};
    const RgnGroundHost live = {NULL, validate, &liveWorld};
    RgnPlan* plan = NULL;
    RgnSessionReport report;
    if (strategy == rgnLpaStar) {
        input.ground.strategy = UINT32_MAX;
        if (rgnGroundSession(&input, triangles, 2, &motion, 1, &initial, &live, &plan, &report)
                != rgnInvalid
            || plan || openWorld.samples)
            return 0;
        input.ground.strategy = strategy;
    }
    if (rgnGroundSession(&input, triangles, 2, &motion, 1, &initial, &live, &plan, &report)
            != rgnPlanning
        || !plan || !finishSession(plan, rgnReady, &report) || !sessionAnchors(plan, report))
        return 0;
    const uint64_t initialEpisode = report.episode;
    const uint64_t originalWork = report.plan.work;
    const uint64_t originalSamples = openWorld.samples;
    const uint64_t originalValidations = openWorld.validations;
    RgnSessionCanonicalRange range;
    if (rgnSessionCanonicalRange(plan, &range) != rgnReady || range.states <= 2
        || range.states > canonicalLimit || range.source.identity != input.source.identity
        || range.source.revision != input.source.revision)
        return 0;
    uint64_t ids[canonicalLimit];
    // Every actual ID, bounded by the provider's maximum states.
    for (uint64_t i = 0; i < range.states; ++i)
        ids[i] = i;
    RgnSessionChange change = {.source = input.source,
                               .fromGraph = input.graph,
                               .toGraph = {40, 2},
                               .request = {fixture.request.identity, 2},
                               .world = {fixture.world.identity, 2},
                               .work = fixture.work,
                               .inputBytes = 1 << 20};
    RgnRepairReport update;
    ++change.source.revision;
    if (rgnSessionRepair(plan, &change, ids, range.states, validate, &blockedWorld, &update)
            != rgnUnsupported
        || update.committed || update.disposition != rgnRepairRestartRequired)
        return 0;
    change.source = input.source;
    ++change.fromGraph.revision;
    if (rgnSessionRepair(plan, &change, ids, range.states, validate, &blockedWorld, &update)
            != rgnStale
        || update.committed || update.session.graph.revision != input.graph.revision)
        return 0;
    change.fromGraph = input.graph;
    change.inputBytes = 1;
    if (rgnSessionRepair(plan, &change, ids, range.states, validate, &blockedWorld, &update)
            != rgnMemoryLimit
        || update.committed)
        return 0;
    change.inputBytes = 1 << 20;
    change.work = 0;
    if (rgnSessionRepair(plan, &change, ids, range.states, validate, &blockedWorld, &update)
            != rgnWorkLimit
        || update.committed || update.session.plan.work != originalWork || blockedWorld.validations)
        return 0;
    change.work = fixture.work;
    RgnExecutionReceipt applied;
    uint64_t executionWork;
    if (!startPendingAdvance(plan, &applied, &executionWork))
        return 0;
    if (rgnSessionRepair(plan, &change, ids, range.states, validate, &blockedWorld, &update)
            != rgnReady
        || !update.committed || update.disposition != rgnRepairAccepted || update.updateWork == 0
        || update.session.episode <= initialEpisode || update.session.snapshotWorld.revision != 2
        || update.session.liveWorld.revision != 1)
        return 0;
    liveWorld.bodyTop = blockedWorld.bodyTop;
    if (rgnSessionPublishWorld(plan, change.world) != rgnReady
        || rgnSessionPublishWorld(plan, fixture.world) != rgnStale
        || !finishSession(plan, rgnNoPath, &report) || !blockedWorld.validations
        || !stopAfterRepair(plan, &applied, change.world, executionWork))
        return 0;
    RgnPhase phase;
    if (rgnPlanPhase(plan, 0, &phase) != rgnAbsent || report.plan.phases != 0)
        return 0;
    RgnSessionCanonicalRange blockedRange;
    if (rgnSessionCanonicalRange(plan, &blockedRange) != rgnReady
        || blockedRange.states != range.states
        || blockedRange.source.identity != range.source.identity
        || blockedRange.source.revision != range.source.revision)
        return 0;
    change.fromGraph = change.toGraph;
    ++change.toGraph.revision;
    ++change.request.revision;
    ++change.world.revision;
    liveWorld.bodyTop = reopenedWorld.bodyTop;
    if (rgnSessionPublishWorld(plan, change.world) != rgnReady
        || rgnSessionRepair(plan, &change, ids, range.states, validate, &reopenedWorld, &update)
               != rgnReady
        || !update.committed || !finishSession(plan, rgnReady, &report)
        || !sessionAnchors(plan, report) || !reopenedWorld.validations || report.graph.revision != 3
        || report.request.revision != 3)
        return 0;
    change.fromGraph = change.toGraph;
    ++change.toGraph.revision;
    ++change.request.revision;
    ++change.world.revision;
    if (rgnSessionRepair(plan, &change, ids, range.states, validate, &failedWorld, &update)
            != rgnReady
        || !update.committed || !finishSession(plan, rgnCallbackFailure, &report)
        || report.snapshotWorld.revision != 4 || report.liveWorld.revision != 3
        || !failedWorld.validations || openWorld.samples != originalSamples
        || openWorld.validations != originalValidations || !liveWorld.validations
        || rgnPlanDestroy(plan) != rgnReady)
        return 0;
    // A second body instance starts at the original canonical anchor.
    if (rgnGroundSession(&input, triangles, 2, &motion, 1, &initial, &live, &plan, &report)
            != rgnPlanning
        || !finishSession(plan, rgnReady, &report))
        return 0;
    const RgnRevision grant = {5, 1};
    RgnSessionAdmissionReport admission;
    RgnObservation arrived;
    if (rgnSessionAdmit(plan, &grant, fixture.work, &admission) != rgnReady || !admission.committed
        || !admission.hasExecution
        || !driveArrival(plan, fixture, grant, admission.execution, &arrived)
        || rgnPlanDestroy(plan) != rgnReady)
        return 0;
    printf(
        "Ground strategy %u repaired with an outstanding receipt, stopped, and confirmed arrival\n",
        strategy);
    return 1;
}

static int followingGround(int fenced) {
    Host world = {.bodyTop = .5};
    RgnGroundHost host = {sample, validate, &world};
    RgnMove local = motion;
    local.generationDistance = 3.25;
    RgnFollowingSettings settings = followingSettings();
    const RgnNavigationOptions options = {.following = &settings};
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    RgnStatus status = rgnGroundPlanWithOptions(
        &fixture, triangles, 2, &local, 1, &host, NULL, &options, &plan, &report);
    for (unsigned slice = 0; status == rgnPlanning && slice < 1024; ++slice)
        status = rgnPlanAdvance(plan, 8, &report);
    const RgnObservation observed = {
        .source = fixture.world, .state = fixture.initial, .body = fixture.body, .version = 1};
    return followingCheck(status == rgnReady && plan, "Ground following plan is ready")
           && followingDrive(plan, observed, fixture.terminal.position, fenced, NULL, NULL)
           && rgnPlanDestroy(plan) == rgnReady;
}

static int cancelGroundPlan(int prepare) {
    Host world = {.bodyTop = .5};
    RgnGroundHost host = {sample, validate, &world};
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    RgnStatus status = rgnGroundPlan(&fixture, triangles, 2, &motion, 1, &host, &plan, &report);
    if (status != rgnPlanning || !plan)
        return 0;
    if (prepare) {
        for (unsigned slice = 0; status == rgnPlanning && slice < 1024; ++slice)
            status = rgnPlanAdvance(plan, 8, &report);
    }
    const uint64_t work = report.work;
    const Host before = world;
    RgnPhase phase;
    RgnExecutionReport execution;
    const RgnRevision grant = {18, 1};
    const int cancelled =
        status == (prepare ? rgnReady : rgnPlanning) && rgnPlanCancel(plan, NULL) == rgnInvalid
        && rgnPlanCancel(plan, &report) == rgnReady && report.status == rgnCancelled
        && report.work == work && report.phases == 0 && report.duration == 0
        && rgnPlanCancel(plan, &report) == rgnReady && report.status == rgnCancelled
        && rgnPlanAdvance(plan, 8, &report) == rgnCancelled && report.work == work
        && rgnPlanPhase(plan, 0, &phase) == rgnAbsent
        && rgnExecutionAdmit(plan, &grant, &execution) != rgnReady
        && world.samples == before.samples && world.validations == before.validations;
    return rgnPlanDestroy(plan) == rgnReady && cancelled;
}

typedef struct RegistryHost {
    RgnSteeringRegistry* registry;
    uint64_t calls;
} RegistryHost;

static RgnStatus registryPreference(void* user,
                                    const RgnSteeringAlgorithmInput* input,
                                    const RgnSteeringAlgorithmSettings* settings,
                                    uint64_t context,
                                    RgnSteeringAlgorithmResult* output) {
    RegistryHost* host = user;
    ++host->calls;
    if (!input || !settings || rgnSteeringAlgorithmConsume(context, 1) != rgnReady
        || rgnSteeringRegistryDestroy(host->registry) != rgnReentrant)
        return rgnCallbackFailure;
    output->velocity = (RgnVec3){2, 0, 0};
    output->hasVelocity = 1;
    return rgnReady;
}

static int registeredFollowing(void) {
    RegistryHost algorithm = {0};
    const RgnSteeringRegistryInput limits = {1, 128, 4096};
    RgnSteeringRegistryReport registered;
    if (rgnSteeringRegistryCreate(&limits, &algorithm.registry, &registered) != rgnReady)
        return 0;
    const RgnSteeringKey key = {"host.preference", 15};
    const RgnSteeringAlgorithmDefinition definition = {
        &algorithm, registryPreference, NULL, rgnSteeringAxisLinear, 0};
    if (rgnSteeringRegistryAdd(algorithm.registry, key, &definition, &registered) != rgnReady)
        return 0;
    Host world = {.bodyTop = .5};
    const RgnGroundHost host = {sample, validate, &world};
    RgnMove local = motion;
    local.generationDistance = 3.25;
    RgnFollowingSettings following = followingSettings();
    following.strategy = key;
    const RgnNavigationOptions options = {.following = &following};
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    RgnStatus status = rgnGroundPlanWithOptions(
        &fixture, triangles, 2, &local, 1, &host, NULL, &options, &plan, &report);
    for (unsigned slice = 0; status == rgnPlanning && slice < 1024; ++slice)
        status = rgnPlanAdvance(plan, 8, &report);
    const RgnObservation observed = {
        .source = fixture.world, .state = fixture.initial, .body = fixture.body, .version = 1};
    const uint64_t goalPose = fixture.terminal.hostState;
    return followingCheck(status == rgnReady && plan, "custom registry Ground plan")
           && followingDriveWithRegistry(
               plan, observed, fixture.terminal.position, 0, NULL, &goalPose, algorithm.registry)
           && followingCheck(algorithm.calls > 0,
                             "custom calculation reaches the actual followed guide")
           && rgnPlanDestroy(plan) == rgnReady
           && rgnSteeringRegistryDestroy(algorithm.registry) == rgnReady;
}

int main(int argc, char** argv) {
    if (argc == 2 && strcmp(argv[1], "registry") == 0)
        return registeredFollowing() ? 0 : 1;
    if (argc == 2 && strcmp(argv[1], "following") == 0)
        return followingGround(0) && followingGround(1) ? 0 : 1;
    Host world = {.bodyTop = .5};
    if (rgnAbiVersion() != rgnAbiCurrent || !planarControls()
        || !exercise(&world, fixture, motion, rgnReady) || !cancelGroundPlan(0)
        || !cancelGroundPlan(1) || !followingGround(0) || !followingGround(1))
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
    if (!exercise(&world, noWork, motion, rgnWorkLimit) || world.samples)
        return 1;
    const uint32_t strategies[] = {rgnLpaStar, rgnDStarLite, rgnDStar};
    for (unsigned index = 0; index < sizeof(strategies) / sizeof(*strategies); ++index) {
        if (!incrementalGround(strategies[index])) {
            fprintf(
                stderr, "Ground incremental contract failed for strategy %u\n", strategies[index]);
            return 1;
        }
    }
    return 0;
}
