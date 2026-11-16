// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include "following_contract.h"
#include <math.h>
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

static RgnPlan* prepare(Host* host, RgnPlanReport* report) {
    RgnPlan* plan = NULL;
    RgnStatus status = open(&fixture, host, &plan, report);
    require(plan != NULL && host->classifications != 0, "plan retains built tree");
    const uint64_t classified = host->classifications;
    for (int tick = 0; status == rgnPlanning && tick < 128; ++tick)
        status = rgnPlanAdvance(plan, 32, report);
    if (status != rgnReady)
        fprintf(stderr,
                "detour=%d status=%u work=%llu\n",
                host->solid,
                status,
                (unsigned long long)report->work);
    require(status == rgnReady && host->classifications == classified && host->validations > 0,
            "advance uses owned tree and retained validator");
    return plan;
}

static void journey(int detour) {
    Host host = {.solid = detour};
    RgnPlanReport report;
    RgnPlan* plan = prepare(&host, &report);
    const uint64_t classified = host.classifications;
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

static void sharedProfile(void) {
    const RgnNavigationProfileInput input = {.profile = {12, 1},
                                             .catalogue = {11, 1},
                                             .strategy = fixture.strategy,
                                             .positionError = fixture.positionError,
                                             .velocityError = fixture.velocityError,
                                             .timeError = fixture.timeError,
                                             .maximumStep = fixture.maximumStep,
                                             .searchStates = fixture.searchStates,
                                             .queueEntries = fixture.queueEntries,
                                             .searchBytes = fixture.searchBytes,
                                             .pathBytes = fixture.pathBytes,
                                             .checkBytes = fixture.checkBytes,
                                             .sequencePhases = fixture.sequencePhases,
                                             .sequenceScratchBytes = fixture.sequenceScratchBytes,
                                             .sequenceBytes = fixture.sequenceBytes,
                                             .samplingBytes = fixture.samplingBytes,
                                             .work = 1024,
                                             .inputBytes = 1024,
                                             .movementEntries = 1,
                                             .movementKeyBytes = 32,
                                             .catalogueBytes = 4096,
                                             .selectionBytes = 4096};
    RgnNamedNavigationMove model = {
        {"volume", 6}, move.movement, move.maximumControlAcceleration, 1, 0};
    RgnNavigationProfile* profile = NULL;
    uint64_t setupWork = 0;
    RgnNavigationProfileInput composedInput = input;
    composedInput.work = 100000;
    composedInput.inputBytes = 65536;
    const RgnNamedProfileMove entry = {.entry = model};
    const RgnNavigationSearchSelection search = {
        {"rgn.astar", 9}, input.searchStates, input.queueEntries, input.searchBytes};
    const RgnNavigationProfileComposition composition = {.common = {10, 1},
                                                         .effective = {12, 2},
                                                         .capture = {8192, 16, 32, 32, 64, 32768},
                                                         .setup = {4096, 8, 8192},
                                                         .maximumStrategyKeyBytes = 128,
                                                         .search = &search};
    const RgnNavigationProfileOptions options = {0};
    RgnNavigationCompositionReport composed;
    const RgnNavigationProfileAssembly assembly = {.input = &composedInput,
                                                   .catalogue = &entry,
                                                   .catalogueCount = 1,
                                                   .selection = &model.key,
                                                   .selectionCount = 1,
                                                   .options = &options,
                                                   .composition = &composition};
    require(rgnNavigationProfileAssemble(&assembly, &profile, &composed) == rgnReady && profile
                && composed.work > 0 && composed.work <= composedInput.work,
            "compose native Volume routing once with explicit capture/setup limits");
    RgnVolumeProfileRequest request = {.world = fixture.world,
                                       .request = fixture.request,
                                       .origin = fixture.origin,
                                       .gravity = fixture.gravity,
                                       .localBounds = fixture.localBounds,
                                       .initial = fixture.initial,
                                       .terminal = fixture.terminal,
                                       .body = fixture.body,
                                       .maximumDepth = fixture.maximumDepth,
                                       .work = 0,
                                       .inputBytes = fixture.inputBytes,
                                       .volumeTemporaryBytes = fixture.volumeTemporaryBytes,
                                       .volumeRetainedBytes = fixture.volumeRetainedBytes,
                                       .volumeCells = fixture.volumeCells,
                                       .sourceBytes = fixture.sourceBytes,
                                       .sourceScratchBytes = fixture.sourceScratchBytes,
                                       .proposalsPerState = fixture.proposalsPerState};
    Host worlds[2] = {{0}, {.solid = 1}};
    const RgnVolumeHost hosts[] = {{classify, validate, &worlds[0]},
                                   {classify, validate, &worlds[1]}};
    RgnPlan* plans[2] = {NULL, NULL};
    RgnPlanReport report;
    require(rgnNavigationProfileOpenVolume(
                profile, &request, &variant, 1, &hosts[0], &plans[0], &report)
                    == rgnWorkLimit
                && !plans[0] && !worlds[0].classifications,
            "zero attempt work refuses before classification");
    request.work = fixture.work;
    for (unsigned index = 0; index < 2; ++index) {
        ++request.world.revision;
        ++request.request.revision;
        require(rgnNavigationProfileOpenVolume(
                    profile, &request, &variant, 1, &hosts[index], &plans[index], &report)
                        == rgnPlanning
                    && plans[index] && worlds[index].classifications > 0,
                "separate host and work for each Volume opening");
    }
    require(rgnNavigationProfileDestroy(profile) == rgnReady, "close resolved profile");
    for (unsigned index = 0; index < 2; ++index) {
        RgnStatus status = rgnPlanning;
        for (int tick = 0; status == rgnPlanning && tick < 128; ++tick)
            status = rgnPlanAdvance(plans[index], 32, &report);
        require(status == rgnReady && (index ? report.phases > 1 : report.phases == 1)
                    && worlds[index].validations > 0 && report.work <= request.work,
                "independent direct or detour plan after profile closure");
        require(rgnPlanDestroy(plans[index]) == rgnReady, "close resolved Volume plan");
    }

    model.maximumControlAcceleration = 1;
    require(rgnNavigationProfileCreate(&input, &model, 1, &model.key, 1, NULL, &profile, &setupWork)
                == rgnReady,
            "resolve capped declaration");
    RgnPlan* limited = NULL;
    worlds[0] = (Host){0};
    RgnStatus status = rgnNavigationProfileOpenVolume(
        profile, &request, &variant, 1, &hosts[0], &limited, &report);
    require(status == rgnPlanning && limited, "open capped plan");
    for (int tick = 0; status == rgnPlanning && tick < 128; ++tick)
        status = rgnPlanAdvance(limited, 32, &report);
    require(status == rgnNoPath && !worlds[0].validations,
            "resolved acceleration cap refuses before host can approve");
    require(rgnPlanDestroy(limited) == rgnReady && rgnNavigationProfileDestroy(profile) == rgnReady,
            "close capped profile and plan");
}

static const RgnRevision execution = {5, 1};
static const double tickStep = .125;
static const uint64_t referenceWork = 16;

typedef struct Driver {
    RgnObservation observed;
    RgnRevision grant;
    uint64_t lastEffect;
} Driver;

static Driver driver(void) {
    return (Driver){
        {.source = fixture.world, .state = fixture.initial, .body = fixture.body, .version = 1},
        execution,
        0};
}

static int equalRevision(RgnRevision left, RgnRevision right) {
    return left.identity == right.identity && left.revision == right.revision;
}

static int near(RgnVec3 left, RgnVec3 right, double tolerance) {
    return fabs(left.x - right.x) <= tolerance && fabs(left.y - right.y) <= tolerance
           && fabs(left.z - right.z) <= tolerance;
}

static RgnVec3 add(RgnVec3 left, RgnVec3 right) {
    return (RgnVec3){left.x + right.x, left.y + right.y, left.z + right.z};
}

static RgnVec3 scale(RgnVec3 value, double factor) {
    return (RgnVec3){value.x * factor, value.y * factor, value.z * factor};
}

static RgnExecutionCommand propose(RgnPlan* plan, const Driver* host, RgnExecutionReport* report) {
    RgnExecutionCommand command;
    require(rgnExecutionPropose(plan, &host->observed, tickStep, &command, report) == rgnReady,
            "execution proposal transport");
    return command;
}

static RgnExecutionReceipt apply(RgnPlan* plan, Driver* host, RgnExecutionCommand command) {
    RgnObservation* observed = &host->observed;
    require(command.sequence > host->lastEffect && equalRevision(command.execution, host->grant)
                && command.before.body == observed->body,
            "unique effect key and correct body");
    if (command.kind != rgnCommandInterrupt)
        require(equalRevision(command.before.source, observed->source)
                    && command.before.version == observed->version
                    && equalState(command.before.state, observed->state),
                "host compares pre-effect observation");
    require(command.kind == rgnCommandBegin
                ? !observed->hasOwner
                : observed->hasOwner && equalRevision(observed->owner, host->grant),
            "same owner across Volume phases");
    switch (command.kind) {
        case rgnCommandBegin:
            observed->owner = host->grant;
            observed->hasOwner = 1;
            break;
        case rgnCommandTransition:
            require(near(observed->state.position,
                         command.phase.initial.position,
                         fixture.positionError)
                        && near(observed->state.velocity,
                                command.phase.initial.velocity,
                                fixture.velocityError),
                    "observed junction preserves position and velocity");
            break;
        case rgnCommandAdvance: {
            RgnExecutionSamples references;
            require(rgnExecutionSample(
                        plan, command.sequence, &observed->source, referenceWork, &references)
                            == rgnReady
                        && references.work > 0 && references.work <= referenceWork,
                    "bounded references under current revision");
            const double dt = command.end - command.begin;
            const RgnVec3 a = references.begin.acceleration, b = references.end.acceleration;
            // Integrate this body's own state under linearly varying acceleration.
            observed->state.position =
                add(add(observed->state.position, scale(observed->state.velocity, dt)),
                    scale(add(scale(a, 2), b), dt * dt / 6));
            observed->state.velocity = add(observed->state.velocity, scale(add(a, b), dt / 2));
            require(near(observed->state.position, references.end.position, fixture.positionError)
                        && near(observed->state.velocity,
                                references.end.velocity,
                                fixture.velocityError),
                    "host integration agrees with the reference");
            observed->time += dt;
            if (command.phaseFinal && command.releasesAtPhaseEnd)
                observed->hasOwner = 0;
            break;
        }
        case rgnCommandInterrupt:
            observed->state.position =
                add(observed->state.position, scale(observed->state.velocity, tickStep / 2));
            observed->state.velocity = (RgnVec3){0};
            observed->time += tickStep;
            observed->hasOwner = 0;
            break;
        default:
            require(0, "known execution command");
    }
    ++observed->version;
    host->lastEffect = command.sequence;
    return (RgnExecutionReceipt){.observation = *observed,
                                 .execution = host->grant,
                                 .sequence = command.sequence,
                                 .disposition = rgnReceiptApplied,
                                 .hasObservation = 1};
}

static void acknowledge(RgnPlan* plan, RgnExecutionReceipt receipt, RgnExecutionReport* report) {
    require(rgnExecutionAcknowledge(plan, &receipt, report) == rgnReady, "receipt transport");
}

static void arrival(void) {
    Host world = {.solid = 1};
    RgnPlanReport prepared;
    RgnPlan* plan = prepare(&world, &prepared);
    require(prepared.phases > 1, "execute the multi-phase detour");
    const uint64_t validated = world.validations, classified = world.classifications;
    Driver host = driver();
    RgnExecutionReport report;
    require(rgnExecutionAdmit(plan, &execution, &report) == rgnReady
                && report.phase == rgnExecReady,
            "admit Volume to shared execution");
    require(rgnPlanAdvance(plan, 0, &prepared) == rgnInvalid, "planning closed after admission");
    uint64_t transitions = 0;
    const uint64_t tickLimit = (uint64_t)(prepared.duration / tickStep) + prepared.phases + 1;
    for (uint64_t tick = 0; tick < tickLimit && report.phase != rgnExecCompleted; ++tick) {
        const RgnExecutionCommand command = propose(plan, &host, &report);
        transitions += command.kind == rgnCommandTransition;
        require(!report.hasArrival && report.authority == rgnAuthorityUnknown,
                "only receipts can confirm an arrival");
        acknowledge(plan, apply(plan, &host, command), &report);
        require(report.phase == rgnExecActive || report.phase == rgnExecCompleted,
                "observed Volume progress");
    }
    require(
        report.phase == rgnExecCompleted && report.authority == rgnAuthorityFree
            && report.hasArrival && equalState(report.arrival.state, host.observed.state)
            && report.arrival.version == host.observed.version
            && report.arrival.time == prepared.duration
            && near(report.arrival.state.position, fixture.terminal.position, fixture.positionError)
            && near(report.arrival.state.velocity, fixture.terminal.velocity, fixture.velocityError)
            && !report.arrival.state.hasSupport && !report.arrival.hasOwner
            && transitions == prepared.phases - 1,
        "arrival is the host's released observation after every junction");
    require(world.validations > validated && world.classifications == classified,
            "execution revalidates phases without rebuilding geometry");
    require(rgnPlanDestroy(plan) == rgnReady, "destroy released plan");
    printf("volume observed phases=%llu transitions=%llu effects=%llu\n",
           (unsigned long long)prepared.phases,
           (unsigned long long)transitions,
           (unsigned long long)host.lastEffect);
}

static void stopAfterUnknown(void) {
    Host world = {.solid = 1};
    RgnPlanReport prepared;
    RgnPlan* plan = prepare(&world, &prepared);
    Driver host = driver();
    RgnExecutionReport report;
    require(rgnExecutionAdmit(plan, &execution, &report) == rgnReady, "admit before interruption");
    acknowledge(plan, apply(plan, &host, propose(plan, &host, &report)), &report);
    require(report.authority == rgnAuthorityOwned && rgnPlanDestroy(plan) == rgnAuthorityUnresolved,
            "engaged authority retains the plan");
    const RgnExecutionCommand command = propose(plan, &host, &report);
    require(command.kind == rgnCommandAdvance && command.sequence != 0, "advance awaits receipt");
    require(propose(plan, &host, &report).sequence == 0
                && report.pendingSequence == command.sequence,
            "deferred receipt does not republish a command");
    RgnExecutionSamples references;
    require(rgnExecutionSample(plan, command.sequence, &host.observed.source, 0, &references)
                    == rgnWorkLimit
                && references.work == 0,
            "zero reference work refuses without output");
    require(rgnExecutionSample(plan, command.sequence, &host.observed.source, 1, &references)
                    == rgnWorkLimit
                && references.work == 1 && references.begin.hostState == 0
                && references.end.hostState == 0,
            "one sample cannot expose an incomplete reference pair");
    RgnRevision revised = fixture.world;
    ++revised.revision;
    require(rgnExecutionSample(plan, command.sequence, &revised, referenceWork, &references)
                    == rgnStale
                && references.work == 0,
            "changed revision refuses references without work");
    RgnExecutionReceipt applied = apply(plan, &host, command);
    RgnExecutionReceipt unknown = {
        .execution = execution, .sequence = command.sequence, .disposition = rgnReceiptUnknown};
    acknowledge(plan, unknown, &report);
    require(report.authority == rgnAuthorityUnknown && report.pendingSequence == command.sequence
                && rgnPlanDestroy(plan) == rgnAuthorityUnresolved
                && propose(plan, &host, &report).sequence == 0,
            "unknown result pins authority and does not replay");
    RgnExecutionReceipt wrong = applied;
    ++wrong.sequence;
    acknowledge(plan, wrong, &report);
    require(report.event == rgnEventIgnored && report.authority == rgnAuthorityUnknown,
            "another effect key cannot reconcile the receipt");
    require(rgnExecutionInterrupt(plan, &report) == rgnReady && report.interruptionRequested,
            "stop requested while receipt pending");
    acknowledge(plan, applied, &report);
    require(report.authority == rgnAuthorityOwned && host.lastEffect == applied.sequence,
            "known receipt reconciles without repeating the effect");
    host.observed.source = revised;
    ++host.observed.version;
    const RgnObservation beforeStop = host.observed;
    const RgnExecutionCommand stop = propose(plan, &host, &report);
    require(stop.kind == rgnCommandInterrupt && stop.sequence != 0, "stop under revised world");
    acknowledge(plan, apply(plan, &host, stop), &report);
    require(
        report.phase == rgnExecInterrupted && report.authority == rgnAuthorityFree
            && !report.hasArrival && !host.observed.hasOwner && host.observed.time > beforeStop.time
            && !near(host.observed.state.position, beforeStop.state.position, fixture.positionError)
            && near(host.observed.state.velocity, (RgnVec3){0}, 0),
        "host braking observation releases ownership without claiming arrival");
    require(rgnPlanDestroy(plan) == rgnReady, "destroy interrupted plan");
}

static void staleBeforeEffect(void) {
    Host world = {.solid = 1};
    RgnPlanReport prepared;
    RgnPlan* plan = prepare(&world, &prepared);
    Driver host = driver();
    ++host.observed.source.revision;
    ++host.observed.version;
    RgnExecutionReport report;
    require(rgnExecutionAdmit(plan, &execution, &report) == rgnReady
                && propose(plan, &host, &report).sequence == 0 && report.movement == rgnStale
                && report.authority == rgnAuthorityFree && host.lastEffect == 0,
            "stale initial observation publishes no effect");
    require(rgnPlanDestroy(plan) == rgnReady, "destroy stale plan without authority");
}

static void settleSession(RgnPlan* plan, RgnStatus expected, RgnSessionReport* report) {
    RgnStatus status = rgnSessionReport(plan, report);
    for (int tick = 0; status == rgnPlanning && tick < 128; ++tick) {
        RgnPlanReport step;
        status = rgnPlanAdvance(plan, 32, &step);
        require(step.status == status, "incremental step report agrees");
    }
    if (status != expected)
        fprintf(stderr, "Volume session expected=%u got=%u\n", expected, status);
    require(status == expected && rgnSessionReport(plan, report) == expected,
            "incremental Volume settles with explicit status");
}

static void exactSessionAnchors(RgnPlan* plan, const RgnSessionReport* report) {
    RgnPhase first, last;
    require(report->plan.phases > 0 && rgnPlanPhase(plan, 0, &first) == rgnReady
                && rgnPlanPhase(plan, report->plan.phases - 1, &last) == rgnReady
                && equalState(first.initial, fixture.initial)
                && equalState(last.terminal, fixture.terminal),
            "incremental phases keep exact local anchors");
}

static const RgnState center = {.position = {8, 8, 8}, .velocity = {0, 0, 0}, .hostState = 11};

static void mobileVolume(RgnPlan* plan,
                         uint32_t strategy,
                         const Driver* host,
                         const RgnSessionReport* settled) {
    RgnSessionPath path;
    uint64_t states[] = {UINT64_MAX, UINT64_MAX, UINT64_MAX};
    require(rgnSessionCopyPath(plan, states, 1, 1 << 20, &path) == rgnMemoryLimit
                && path.states == 2 && states[0] == UINT64_MAX,
            "short buffer reports whole path without writing");
    require(rgnSessionCopyPath(plan, states, 3, 0, &path) == rgnMemoryLimit
                && states[0] == UINT64_MAX,
            "temporary-byte refusal leaves path output untouched");
    const int fixed = strategy == rgnLpaStar;
    require(rgnSessionCopyPath(plan, states, 3, 1 << 20, &path) == rgnReady && path.states == 2
                && states[0] == (fixed ? 0U : 2U) && states[1] == 1 && states[2] == UINT64_MAX
                && equalRevision(path.source, settled->source)
                && equalRevision(path.graph, settled->graph)
                && equalRevision(path.request, settled->request),
            "native path returns exact IDs and provenance");
    RgnSessionDeparture departure = {.source = path.source,
                                     .graph = path.graph,
                                     .fromRequest = path.request,
                                     .request = {fixture.request.identity, 4},
                                     .initial = fixed ? 2U : 0U,
                                     .work = fixture.work};
    RgnRepairReport update;
    --departure.graph.revision;
    require(rgnSessionReanchor(plan, &departure, &update) == rgnStale && !update.committed,
            "stale departure provenance");
    departure.graph = path.graph;
    if (fixed) {
        require(rgnSessionReanchor(plan, &departure, &update) == rgnUnsupported && !update.committed
                    && update.disposition == rgnRepairRestartRequired,
                "fixed strategy requires explicit restart");
        return;
    }
    departure.initial = UINT64_MAX;
    require(rgnSessionReanchor(plan, &departure, &update) != rgnReady && !update.committed,
            "absent canonical ID cannot become a departure");
    departure.initial = 0;
    departure.work = 0;
    require(rgnSessionReanchor(plan, &departure, &update) == rgnWorkLimit && !update.committed,
            "mobile work cap preserves previous episode");
    departure.work = fixture.work;
    require(rgnSessionReanchor(plan, &departure, &update) == rgnReady && update.committed
                && update.session.episode > settled->episode && update.updateWork > 0
                && equalRevision(update.session.graph, path.graph),
            "same-graph mobile departure adopts explicit grant");
    RgnSessionReport report;
    settleSession(plan, rgnReady, &report);
    require(rgnSessionCopyPath(plan, states, 3, 1 << 20, &path) == rgnReady && path.states > 0
                && states[0] == 0 && states[path.states - 1] == 1,
            "new path originates at selected canonical ID");
    RgnPhase first, last;
    require(rgnPlanPhase(plan, 0, &first) == rgnReady && equalState(first.initial, fixture.initial)
                && rgnPlanPhase(plan, report.plan.phases - 1, &last) == rgnReady
                && equalState(last.terminal, fixture.terminal),
            "reanchor retains complete physical state");
    RgnSessionAdmissionReport admission;
    const RgnRevision replacement = {host->grant.identity, host->grant.revision + 1};
    require(rgnSessionAdmit(plan, &replacement, fixture.work, &admission) == rgnReady
                && admission.committed,
            "new departure can be admitted");
    RgnExecutionReport active;
    require(propose(plan, host, &active).sequence == 0 && active.authority == rgnAuthorityFree
                && !active.hasArrival,
            "noncanonical physical observation cannot begin moved route");
}

static void unchangedRepair(const RgnRepairReport* attempt, const RgnSessionReport* before) {
    require(!attempt->committed && attempt->session.episode == before->episode
                && attempt->session.plan.work == before->plan.work
                && equalRevision(attempt->session.graph, before->graph)
                && equalRevision(attempt->session.request, before->request)
                && equalRevision(attempt->session.snapshotWorld, before->snapshotWorld),
            "refusal leaves the original episode, grant and snapshot");
}

static void
combinedDeparture(RgnPlan* plan, const RgnSessionReport* report, Driver* host, int wrong) {
    RgnPhase first, last;
    require(rgnPlanPhase(plan, 0, &first) == rgnReady && equalState(first.initial, center)
                && rgnPlanPhase(plan, report->plan.phases - 1, &last) == rgnReady
                && equalState(last.terminal, fixture.terminal),
            "ordinary reopening preserves the exact combined departure");
    RgnSessionAdmissionReport admission;
    RgnExecutionReport active;
    ++host->grant.revision;
    host->lastEffect = 0;
    require(rgnSessionAdmit(plan, &host->grant, fixture.work, &admission) == rgnReady
                && admission.committed,
            "new authority for the combined plan");
    if (wrong) {
        require(!propose(plan, host, &active).sequence && active.authority == rgnAuthorityFree,
                "wrong physical state cannot engage combined departure");
        return;
    }
    // A separate host observation places the released body at the canonical point.
    host->observed.state = center;
    ++host->observed.version;
    const RgnExecutionCommand begin = propose(plan, host, &active);
    require(begin.sequence && begin.kind == rgnCommandBegin
                && equalState(begin.before.state, center),
            "exact observed state starts the combined route");
    acknowledge(plan, apply(plan, host, begin), &active);
    require(rgnExecutionInterrupt(plan, &active) == rgnReady, "release combined execution");
    acknowledge(plan, apply(plan, host, propose(plan, host, &active)), &active);
    require(active.phase == rgnExecInterrupted && active.authority == rgnAuthorityFree,
            "new authority releases on its own receipt");
}

static void incrementalVolume(uint32_t strategy) {
    // Two anchors and the single variant of the free root cell.
    const uint64_t ids[] = {0, 1, 2};
    RgnVolumeSessionInput input = {.volume = fixture,
                                   .source = {30, 1},
                                   .graph = {40, 1},
                                   .searchScratchBytes = 1 << 20,
                                   .changedStates = 3};
    input.volume.strategy = strategy;
    Host initial = {0}, live = {0}, blocked = {.solid = 1}, reopened = {0};
    const RgnVolumeHost snapshot = {classify, validate, &initial};
    RgnPlan* plan = NULL;
    RgnSessionReport report;
    if (strategy == rgnLpaStar) {
        input.volume.strategy = UINT32_MAX;
        require(rgnVolumeSession(
                    &input, &variant, 1, &move, 1, &snapshot, validate, &live, &plan, &report)
                        == rgnInvalid
                    && !plan && !initial.classifications,
                "invalid incremental strategy refused before classifying");
        input.volume.strategy = strategy;
    }
    require(
        rgnVolumeSession(&input, &variant, 1, &move, 1, &snapshot, validate, &live, &plan, &report)
                == rgnPlanning
            && plan,
        "open revisable Volume from shared transport");
    settleSession(plan, rgnReady, &report);
    RgnSessionCanonicalRange range = {.states = UINT64_MAX};
    require(rgnSessionCanonicalRange(plan, &range) == rgnUnsupported && !range.states,
            "Volume does not advertise a dense canonical range");
    exactSessionAnchors(plan, &report);
    const uint64_t classified = initial.classifications, firstEpisode = report.episode;
    const uint64_t initialWork = report.plan.work, initialValidations = initial.validations;

    RgnSessionChange change = {.source = input.source,
                               .fromGraph = input.graph,
                               .toGraph = {40, 2},
                               .request = {fixture.request.identity, 2},
                               .world = {fixture.world.identity, 2},
                               .work = fixture.work,
                               .inputBytes = 1 << 20};
    RgnRepairReport update;
    ++change.source.revision;
    require(rgnSessionRepair(plan, &change, ids, 3, validate, &blocked, &update) == rgnUnsupported
                && !update.committed && update.disposition == rgnRepairRestartRequired,
            "replacement tree needs restart");
    change.source = input.source;
    ++change.fromGraph.revision;
    require(rgnSessionRepairFrom(plan, &change, 2, ids, 3, validate, &blocked, &update) == rgnStale,
            "old graph identity cannot be bypassed");
    unchangedRepair(&update, &report);
    change.fromGraph = input.graph;
    change.inputBytes = 1;
    require(rgnSessionRepair(plan, &change, ids, 3, validate, &blocked, &update) == rgnMemoryLimit
                && !update.committed && update.session.plan.work == initialWork,
            "repair quota preserves current grant");
    change.inputBytes = 1 << 20;
    change.work = 0;
    require(rgnSessionRepairFrom(plan, &change, 2, ids, 3, validate, &blocked, &update)
                    == rgnWorkLimit
                && !blocked.validations,
            "work refusal does not call the replacement snapshot");
    unchangedRepair(&update, &report);
    change.work = fixture.work;
    Host rejected = {0};
    require(rgnSessionRepairFrom(plan, &change, UINT64_MAX, ids, 3, validate, &rejected, &update)
                != rgnReady,
            "unknown canonical departure is refused");
    unchangedRepair(&update, &report);
    if (strategy == rgnLpaStar) {
        require(rgnSessionRepairFrom(plan, &change, 2, ids, 3, validate, &rejected, &update)
                        == rgnUnsupported
                    && update.disposition == rgnRepairRestartRequired,
                "fixed strategy cannot adopt a different departure");
        unchangedRepair(&update, &report);
    }
    const uint64_t rejectedValidations = rejected.validations;

    Driver host = driver();
    RgnSessionAdmissionReport admission;
    require(rgnSessionAdmit(plan, &execution, fixture.work, &admission) == rgnReady
                && admission.committed && admission.hasExecution,
            "admit Volume under a separate execution grant");
    RgnExecutionReport active;
    acknowledge(plan, apply(plan, &host, propose(plan, &host, &active)), &active);
    const RgnExecutionCommand command = propose(plan, &host, &active);
    require(command.kind == rgnCommandAdvance, "pending Volume advance");
    const RgnExecutionReceipt applied = apply(plan, &host, command);
    const uint64_t executionWork = active.work;

    const uint64_t departure = strategy == rgnLpaStar ? 0 : 2;
    require(rgnSessionRepairFrom(plan, &change, departure, ids, 3, validate, &blocked, &update)
                    == rgnReady
                && update.committed && update.disposition == rgnRepairAccepted
                && update.session.episode == firstEpisode + 1
                && equalRevision(update.session.graph, change.toGraph)
                && equalRevision(update.session.request, change.request)
                && update.session.snapshotWorld.revision == 2
                && update.session.liveWorld.revision == 1,
            "repair adopts snapshot independently of the live world");
    live.solid = 1;
    require(rgnSessionPublishWorld(plan, change.world) == rgnReady,
            "publish observed Volume epoch");
    settleSession(plan, rgnNoPath, &report);
    require(blocked.validations > 0 && report.plan.phases == 0, "blocked fixed Volume route");
    host.observed.source = change.world;
    ++host.observed.version;
    require(propose(plan, &host, &active).sequence == 0
                && active.pendingSequence == command.sequence && active.work == executionWork,
            "repair leaves pending command and execution grant intact");
    const RgnExecutionReceipt unknown = {
        .execution = execution, .sequence = command.sequence, .disposition = rgnReceiptUnknown};
    acknowledge(plan, unknown, &active);
    require(active.authority == rgnAuthorityUnknown
                && rgnPlanDestroy(plan) == rgnAuthorityUnresolved
                && rgnExecutionInterrupt(plan, &active) == rgnReady && active.interruptionRequested,
            "unknown receipt pins the session until the stop can settle");
    acknowledge(plan, applied, &active);
    require(active.authority == rgnAuthorityOwned, "old receipt reconciles physical effect");
    const RgnExecutionCommand stop = propose(plan, &host, &active);
    require(stop.kind == rgnCommandInterrupt && stop.sequence, "stop under new Volume world");
    acknowledge(plan, apply(plan, &host, stop), &active);
    require(active.phase == rgnExecInterrupted && active.authority == rgnAuthorityFree
                && !active.hasArrival && !host.observed.hasOwner,
            "observed stop releases Volume authority");

    change.fromGraph = change.toGraph;
    ++change.toGraph.revision;
    ++change.request.revision;
    ++change.world.revision;
    live.solid = 0;
    require(rgnSessionPublishWorld(plan, change.world) == rgnReady
                && rgnSessionRepair(plan, &change, ids, 3, validate, &reopened, &update) == rgnReady
                && update.committed,
            "reopen blocked passage on same tree");
    settleSession(plan, rgnReady, &report);
    require(report.graph.revision == 3 && report.request.revision == 3 && reopened.validations
                && initial.classifications == classified
                && initial.validations == initialValidations
                && rejected.validations == rejectedValidations,
            "reopening never reclassifies or revisits retired validators");
    host.observed.source = change.world;
    ++host.observed.version;
    if (strategy == rgnLpaStar)
        exactSessionAnchors(plan, &report);
    else
        combinedDeparture(plan, &report, &host, strategy == rgnDStarLite);
    mobileVolume(plan, strategy, &host, &report);
    require(rgnPlanDestroy(plan) == rgnReady, "destroy settled session");
    printf("Volume strategy %u repaired, settled receipt, and checked canonical departure\n",
           strategy);
}

static void resumeFromStop(int connector) {
    RgnVolumeSessionInput input = {.volume = fixture,
                                   .source = {30, 1},
                                   .graph = {40, 1},
                                   .searchScratchBytes = 1 << 20,
                                   .changedStates = 3};
    input.volume.strategy = rgnDStarLite;
    input.volume.initial.velocity = (RgnVec3){0};
    Host world = {0};
    const RgnVolumeHost snapshot = {classify, validate, &world};
    RgnPlan* plan = NULL;
    RgnSessionReport report;
    require(
        rgnVolumeSession(&input, &variant, 1, &move, 1, &snapshot, validate, &world, &plan, &report)
                == rgnPlanning
            && plan,
        "open Volume resumption fixture");
    settleSession(plan, rgnReady, &report);
    RgnSessionPath path;
    RgnSessionPathStep steps[2] = {{.state = UINT64_MAX}, {.state = UINT64_MAX}};
    require(rgnSessionCopyPathSteps(plan, steps, 1, 1 << 20, &path) == rgnMemoryLimit
                && path.states == 2 && steps[0].state == UINT64_MAX,
            "short step output leaves action and ID untouched");
    require(rgnSessionCopyPathSteps(plan, steps, 2, 1 << 20, &path) == rgnReady && path.states == 2
                && steps[0].state == 0 && !steps[0].hasAction && steps[1].state == 1
                && steps[1].hasAction,
            "read selected incident action with path provenance");
    Driver host = driver();
    host.observed.state = input.volume.initial;
    RgnSessionAdmissionReport admission;
    require(rgnSessionAdmit(plan, &host.grant, fixture.work, &admission) == rgnReady
                && admission.committed,
            "admit authority before stopping");
    RgnExecutionReport active;
    acknowledge(plan, apply(plan, &host, propose(plan, &host, &active)), &active);
    if (connector)
        acknowledge(plan, apply(plan, &host, propose(plan, &host, &active)), &active);
    require(rgnExecutionInterrupt(plan, &active) == rgnReady && active.interruptionRequested,
            "request an observed stop");
    const RgnExecutionCommand stop = propose(plan, &host, &active);
    require(stop.kind == rgnCommandInterrupt && stop.sequence, "issue stop effect");
    const RgnExecutionReceipt applied = apply(plan, &host, stop);
    require(equalState(host.observed.state, input.volume.initial) == !connector,
            "fixture stops on or off canonical state as requested");

    RgnSessionStoppedDeparture departure = {
        .departure = {.source = path.source,
                      .graph = path.graph,
                      .fromRequest = path.request,
                      .request = {path.request.identity, path.request.revision + 1},
                      .initial = steps[0].state,
                      .work = fixture.work},
        .observation = host.observed};
    RgnRepairReport update;
    const RgnExecutionReceipt unknown = {
        .execution = host.grant, .sequence = stop.sequence, .disposition = rgnReceiptUnknown};
    acknowledge(plan, unknown, &active);
    require(rgnSessionReanchorFromStop(plan, &departure, &update) == rgnRefused && !update.committed
                && update.disposition == rgnRepairBusy
                && rgnPlanDestroy(plan) == rgnAuthorityUnresolved,
            "uncertain stop cannot create a new episode");
    acknowledge(plan, applied, &active);
    require(active.phase == rgnExecInterrupted && active.authority == rgnAuthorityFree,
            "applied stop releases original authority");
    --departure.observation.version;
    require(rgnSessionReanchorFromStop(plan, &departure, &update) == rgnStale && !update.committed,
            "older observation cannot confirm the stop");
    departure.observation = host.observed;
    if (connector) {
        require(rgnSessionReanchorFromStop(plan, &departure, &update) == rgnUnsupported
                    && !update.committed && update.disposition == rgnRepairRestartRequired,
                "off-graph stop requires a connector");
        departure.hasConnector = 1;
        departure.connector = UINT64_MAX;
        require(rgnSessionReanchorFromStop(plan, &departure, &update) != rgnReady
                    && !update.committed,
                "incompatible connector cannot change departure");
        departure.connector = steps[1].action;
    }
    departure.departure.work = 0;
    require(rgnSessionReanchorFromStop(plan, &departure, &update) == rgnWorkLimit
                && !update.committed,
            "stop preparation consumes its explicit grant");
    departure.departure.work = fixture.work;
    require(rgnSessionReanchorFromStop(plan, &departure, &update) == rgnReady && update.committed
                && update.updateWork > 0 && equalRevision(update.session.graph, path.graph),
            "confirmed stop adopts a same-graph episode");
    settleSession(plan, rgnReady, &report);
    RgnPhase first;
    require(report.plan.phases == 1U + (unsigned)connector
                && rgnPlanPhase(plan, 0, &first) == rgnReady
                && equalState(first.initial, host.observed.state)
                && equalState(first.terminal, connector ? input.volume.initial : fixture.terminal),
            "physical prefix is explicit and starts at the observed stop");
    ++host.grant.revision;
    host.lastEffect = 0;
    require(rgnSessionAdmit(plan, &host.grant, fixture.work, &admission) == rgnReady
                && admission.committed,
            "new authority explicitly admits the resumed route");
    const uint64_t limit = (uint64_t)(report.plan.duration / tickStep) + report.plan.phases + 1;
    for (uint64_t tick = 0; tick < limit && active.phase != rgnExecCompleted; ++tick)
        acknowledge(plan, apply(plan, &host, propose(plan, &host, &active)), &active);
    require(
        active.phase == rgnExecCompleted && active.hasArrival
            && equalState(active.arrival.state, host.observed.state)
            && near(active.arrival.state.position, fixture.terminal.position, fixture.positionError)
            && near(active.arrival.state.velocity, fixture.terminal.velocity, fixture.velocityError)
            && rgnPlanDestroy(plan) == rgnReady,
        "resumed Volume reaches the observed goal and releases");
}

static void followingVolume(int blocked) {
    Host initial = {.solid = 1}, live = {.solid = 1};
    const RgnVolumeHost snapshot = {classify, validate, &initial};
    RgnVolumeSessionInput input = {.volume = fixture,
                                   .source = {70, 1},
                                   .graph = {71, 1},
                                   .searchScratchBytes = 1 << 20,
                                   .changedStates = 512};
    input.volume.strategy = rgnLpaStar;
    RgnFollowingSettings settings = followingSettings();
    const RgnNavigationOptions options = {.following = &settings};
    RgnPlan* plan = NULL;
    RgnSessionReport report;
    const RgnStatus status = rgnVolumeSessionWithOptions(
        &input, &variant, 1, &move, 1, &snapshot, validate, &live, &options, &plan, &report);
    require(status == rgnPlanning && plan, "Volume following session opens");
    settleSession(plan, rgnReady, &report);
    const RgnObservation observed = {
        .source = fixture.world, .state = fixture.initial, .body = fixture.body, .version = 1};
    require(followingDrive(plan,
                           observed,
                           fixture.terminal.position,
                           0,
                           blocked ? &live.validateStatus : NULL,
                           NULL),
            "Volume following session settles its observed recovery or stop");
    require(rgnPlanDestroy(plan) == rgnReady, "closed settled Volume following session");
}

int main(void) {
    sharedProfile();
    journey(0);
    journey(1);
    followingVolume(0);
    followingVolume(1);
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
    arrival();
    stopAfterUnknown();
    staleBeforeEffect();
    incrementalVolume(rgnLpaStar);
    incrementalVolume(rgnDStarLite);
    incrementalVolume(rgnDStar);
    resumeFromStop(0);
    resumeFromStop(1);
}
