// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
    #include <windows.h>
#else
    #include <pthread.h>
#endif

#define CREDITS 10000000
static void check(int valid, int line) {
    if (!valid) {
        fprintf(stderr, "context contract failed at line %d\n", line);
        exit(1);
    }
}
#define REQUIRE(value) check((value), __LINE__)
typedef struct Host {
    uint64_t samples, classifications, validations;
    RgnStatus validation;
    RgnNavigationContext* context;
    RgnAgentRequest* request;
    int reentered;
} Host;
static const RgnTriangle triangles[] = {{{0, 0, 0}, {0, 0, 8}, {8, 0, 8}},
                                        {{0, 0, 0}, {8, 0, 8}, {8, 0, 0}}};
static const RgnGroundGeometryInput ground = {.revision = {7, 1},
                                              .localBounds = {{-1, -1, -1}, {9, 4, 9}},
                                              .up = rgnPositiveY,
                                              .cellSize = .5,
                                              .cellHeight = .25,
                                              .bodyHeight = 1,
                                              .bodyRadius = .2,
                                              .climb = .5,
                                              .inputError = 1e-5,
                                              .slopeDegrees = 45,
                                              .contourErrorCells = 1.3F,
                                              .edgeLengthCells = 12,
                                              .verticesPerPolygon = 6,
                                              .temporaryBytes = 1 << 22,
                                              .retainedBytes = 1 << 20,
                                              .cells = 1024};
static const RgnGroundProfileSource groundSource = {1, 1, 128, 1 << 20};
static const RgnVolumeRegionInput volume = {.localBounds = {{0, 0, 0}, {8, 8, 8}},
                                            .maximumDepth = 2,
                                            .temporaryBytes = 1 << 20,
                                            .retainedBytes = 1 << 20,
                                            .cells = 1024,
                                            .sourceBytes = 1 << 20,
                                            .sourceScratchBytes = 1 << 20,
                                            .proposalsPerState = 128};
static const RgnVolumeVariant variant = {{0, 0, 0}, 0};
static const RgnRevision worldRevision = {7, 1}, requestRevision = {22, 1};
static const RgnSessionRevisions revisions = {{23, 1}, {24, 1}};
static const RgnNavigationContextLimits limits = {0, 0, 1, 65536, CREDITS, 1024};
static RgnState initial(int flying) {
    return (RgnState){
        .position = {1, flying ? 2 : .5, 1}, .hasSupport = !flying, .support = flying ? 0 : 1};
}
static RgnState terminal(int flying) {
    RgnState value = initial(flying);
    value.position.x = 7;
    return value;
}
static RgnStatus sample(void* user,
                        uint32_t polygon,
                        const RgnVec3* position,
                        RgnState* state,
                        uint64_t available,
                        uint64_t* work) {
    (void)polygon;
    Host* host = user;
    ++host->samples;
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    *state = (RgnState){.position = {position->x, .5, position->z}, .support = 1, .hasSupport = 1};
    return rgnReady;
}
static RgnStatus classify(
    void* user, const RgnBounds* bounds, uint32_t* region, uint64_t available, uint64_t* work) {
    (void)bounds;
    Host* host = user;
    ++host->classifications;
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    *region = rgnVolumeFree;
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
    REQUIRE(body == 42 && phase->model.identity == 3 && bounds->minimum.x >= 0);
    if (host->request && !host->reentered) {
        RgnAgentRequest* sentinel = (RgnAgentRequest*)(uintptr_t)1;
        host->reentered = 1;
        REQUIRE(rgnNavigationContextDestroy(host->context) == rgnReentrant);
        REQUIRE(rgnAgentRequestDestroy(host->request) == rgnReentrant);
        REQUIRE(rgnNavigationContextAgent(host->context, 99, &sentinel) == rgnReentrant
                && sentinel == (RgnAgentRequest*)(uintptr_t)1);
    }
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    return host->validation;
}
static RgnStatus create(int flying,
                        Host* host,
                        const RgnNavigationContextLimits* caps,
                        RgnNavigationContext** context,
                        RgnNavigationContextReport* report) {
    if (flying)
        return rgnNavigationContextVolume(
            &worldRevision, &volume, &variant, 1, classify, host, caps, context, report);
    return rgnNavigationContextGround(
        &ground, &groundSource, triangles, 2, sample, host, caps, context, report);
}
static RgnNavigationProfile* profile(int flying, int unknownRepair) {
    const RgnNavigationProfileInput input = {.profile = {200, 1},
                                             .catalogue = {201, 1},
                                             .strategy = rgnAStar,
                                             .positionError = 1e-6,
                                             .velocityError = 1e-6,
                                             .timeError = 1e-6,
                                             .maximumStep = .125,
                                             .searchStates = 1024,
                                             .queueEntries = 2048,
                                             .searchBytes = 1 << 22,
                                             .pathBytes = 1 << 20,
                                             .checkBytes = 1 << 20,
                                             .sequencePhases = 128,
                                             .sequenceScratchBytes = 1 << 20,
                                             .sequenceBytes = 1 << 20,
                                             .samplingBytes = 65536,
                                             .work = CREDITS,
                                             .inputBytes = 8192,
                                             .movementEntries = 1,
                                             .movementKeyBytes = 64,
                                             .catalogueBytes = 8192,
                                             .selectionBytes = 8192};
    const RgnNamedNavigationMove move = {
        .key = {"host.custom", 11},
        .movement = {.model = {3, 1},
                     .speed = 100,
                     .acceleration = 100,
                     .range = 100,
                     .maximumDuration = 10,
                     .generationDistance = 100,
                     .duration = 2,
                     .costPerSecond = 1,
                     .metric = rgnSpatial,
                     .contact = flying ? rgnEndpointSupport : rgnContinuousSupport,
                     .endpoints = flying ? rgnSupportForbidden : rgnSupportRequired},
        .maximumControlAcceleration = 100,
        .hasMaximumControlAcceleration = 1};
    const RgnNavigationRepairSettings repair = {{202, 1}, rgnLpaStar, 0, 1 << 20, 128};
    RgnNavigationProfile* result = NULL;
    uint64_t work = 0;
    if (unknownRepair) {
        const RgnNamedProfileMove entry = {.entry = move};
        const RgnNavigationRepairSelection selected = {
            {"host.missing", 12}, {202, 1}, 1 << 20, 128};
        const RgnNavigationProfileComposition composition = {.common = {190, 1},
                                                             .effective = {200, 2},
                                                             .capture = {8192, 4, 4, 4, 4, 65536},
                                                             .setup = {128, 4, 65536},
                                                             .maximumStrategyKeyBytes = 128,
                                                             .repair = &selected};
        RgnNavigationCompositionReport report;
        const RgnNavigationProfileOptions options = {0};
        const RgnStatus status = rgnNavigationProfileCompose(
            &input, &entry, 1, &move.key, 1, &options, NULL, &composition, &result, &report);
        if (status != rgnReady)
            fprintf(stderr,
                    "unknown repair profile status=%u movement=%u work=%llu capture=%llu\n",
                    status,
                    report.movementIssue,
                    (unsigned long long)report.work,
                    (unsigned long long)report.captureWork);
        REQUIRE(status == rgnReady && result);
    } else {
        REQUIRE(rgnNavigationProfileCreateWithRepair(
                    &input, &move, 1, &move.key, 1, NULL, &repair, &result, &work)
                    == rgnReady
                && result && work);
    }
    return result;
}
static RgnAgentRequest* agent(RgnNavigationContext* context, Host* host, int flying, int repair) {
    RgnAgentRequest* request = NULL;
    REQUIRE(rgnNavigationContextAgent(context, 42, &request) == rgnReady && request);
    RgnNavigationProfile* configured = profile(flying, 0);
    REQUIRE(rgnAgentRequestUsingProfile(request, configured) == rgnReady);
    REQUIRE(rgnNavigationProfileDestroy(configured) == rgnReady);
    RgnAgentWorldInput world = {worldRevision, {0, flying ? 0 : -10, 0}, validate, host};
    RgnState from = initial(flying), goal = terminal(flying);
    REQUIRE(rgnAgentRequestIn(request, &world) == rgnReady);
    if (repair)
        REQUIRE(rgnAgentRequestPlanning(request, &world) == rgnReady);
    REQUIRE(rgnAgentRequestFrom(request, &from) == rgnReady);
    REQUIRE(rgnAgentRequestGoal(request, &goal) == rgnReady);
    // These records are copied. The host payload/callback itself stays borrowed.
    world.validate = NULL;
    from.position.x = 999;
    goal.position.x = 999;
    return request;
}
static RgnPlanReport readyPlan(RgnPlan* plan, RgnPlanReport report) {
    for (unsigned n = 0; n < 10000 && report.status == rgnPlanning; ++n)
        rgnPlanAdvance(plan, 64, &report);
    REQUIRE(report.status == rgnReady && report.phases > 0);
    return report;
}
static RgnStatus advanceSession(RgnPlan* plan, RgnSessionReport* report) {
    const RgnStatus status = rgnPlanAdvance(plan, 64, &report->plan);
    rgnSessionReport(plan, report);
    return status;
}
static RgnSessionReport readySession(RgnPlan* plan, RgnSessionReport report) {
    for (unsigned n = 0; n < 10000 && report.plan.status == rgnPlanning; ++n)
        advanceSession(plan, &report);
    REQUIRE(report.plan.status == rgnReady && report.episode == 1);
    return report;
}
static void values(void) {
    for (int flying = 0; flying < 2; ++flying) {
        Host host = {0};
        RgnNavigationContext* context = NULL;
        RgnNavigationContextReport setup;
        REQUIRE(create(flying, &host, &limits, &context, &setup) == rgnReady && context);
        REQUIRE(setup.work && setup.captureWork && setup.residentBytes
                && (setup.geometryRetainedBytes || setup.geometryControlBytes));
        RgnAgentRequest* incomplete = NULL;
        REQUIRE(rgnNavigationContextAgent(context, 42, &incomplete) == rgnReady);
        RgnPlan* missing = (RgnPlan*)(uintptr_t)1;
        RgnPlanReport refused;
        REQUIRE(rgnAgentRequestOpen(incomplete, &requestRevision, 0, &missing, &refused)
                    == rgnInvalid
                && !missing && !refused.work);
        REQUIRE(rgnAgentRequestDestroy(incomplete) == rgnReady);
        RgnAgentRequest* request = agent(context, &host, flying, 0);
        RgnState malformed = initial(flying);
        malformed.hasSupport = 2;
        REQUIRE(rgnAgentRequestFrom(request, &malformed) == rgnInvalid);
        REQUIRE(rgnAgentRequestIn(request, NULL) == rgnInvalid);
        REQUIRE(rgnAgentRequestUsingProfile(request, NULL) == rgnInvalid);
        const uint64_t classifications = host.classifications;
        RgnPlan* plans[2] = {0};
        for (unsigned i = 0; i < 2; ++i) {
            RgnPlanReport report;
            REQUIRE(rgnAgentRequestOpen(request, &requestRevision, CREDITS, &plans[i], &report)
                    == rgnPlanning);
            readyPlan(plans[i], report);
            RgnPhase phase;
            REQUIRE(rgnPlanPhase(plans[i], 0, &phase) == rgnReady && phase.initial.position.x == 1);
            REQUIRE(host.classifications == classifications);
        }
        REQUIRE(rgnPlanDestroy(plans[0]) == rgnReady && rgnPlanDestroy(plans[1]) == rgnReady);
        REQUIRE(rgnAgentRequestDestroy(request) == rgnReady);
        REQUIRE(rgnNavigationContextDestroy(context) == rgnReady);
    }
}
#ifdef _WIN32
static DWORD WINAPI wrongThread(LPVOID value) {
#else
static void* wrongThread(void* value) {
#endif
    REQUIRE(rgnAgentRequestDestroy((RgnAgentRequest*)value) == rgnWrongThread);
    return 0;
}
static void ownership(void) {
    Host host = {0};
    RgnNavigationContext* context = NULL;
    RgnNavigationContextReport setup;
    REQUIRE(create(0, &host, &limits, &context, &setup) == rgnReady);
    RgnAgentRequest* request = agent(context, &host, 0, 0);
#ifdef _WIN32
    HANDLE thread = CreateThread(NULL, 0, wrongThread, request, 0, NULL);
    REQUIRE(thread && WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0);
    CloseHandle(thread);
#else
    pthread_t thread;
    REQUIRE(pthread_create(&thread, NULL, wrongThread, request) == 0
            && pthread_join(thread, NULL) == 0);
#endif
    REQUIRE(rgnNavigationContextDestroy(context) == rgnAuthorityUnresolved);
    host.context = context;
    host.request = request;
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    REQUIRE(rgnAgentRequestOpen(request, &requestRevision, CREDITS, &plan, &report) == rgnPlanning);
    REQUIRE(rgnAgentRequestDestroy(request) == rgnAuthorityUnresolved);
    RgnState goal = terminal(0);
    REQUIRE(rgnAgentRequestGoal(request, &goal) == rgnAuthorityUnresolved);
    readyPlan(plan, report);
    REQUIRE(host.reentered);
    REQUIRE(rgnPlanDestroy(plan) == rgnReady);
    REQUIRE(rgnAgentRequestGoal(request, &goal) == rgnReady);
    REQUIRE(rgnAgentRequestDestroy(request) == rgnReady
            && rgnNavigationContextDestroy(context) == rgnReady);
}
static void
integrateAxis(double* position, double* velocity, double first, double last, double duration) {
    *position += *velocity * duration + (2 * first + last) * duration * duration / 6;
    *velocity += (first + last) * duration / 2;
}
static void drive(RgnPlan* plan, int flying, int repair) {
    const RgnRevision grant = {45, 1};
    RgnExecutionReport report;
    if (repair) {
        RgnSessionAdmissionReport admission;
        REQUIRE(rgnSessionAdmit(plan, &grant, CREDITS, &admission) == rgnReady
                && admission.committed);
        report = admission.execution;
    } else
        REQUIRE(rgnExecutionAdmit(plan, &grant, &report) == rgnReady);
    RgnObservation observed = {
        .source = worldRevision, .state = initial(flying), .body = 42, .version = 1};
    for (unsigned tick = 0; tick < 10000 && report.phase != rgnExecCompleted; ++tick) {
        RgnExecutionCommand command;
        REQUIRE(rgnExecutionPropose(plan, &observed, .125, &command, &report) == rgnReady
                && command.sequence);
        observed.owner = grant;
        observed.hasOwner = 1;
        if (command.kind == rgnCommandAdvance) {
            RgnExecutionSamples references;
            REQUIRE(rgnExecutionSample(plan, command.sequence, &worldRevision, 64, &references)
                    == rgnReady);
            const double dt = command.end - command.begin;
            integrateAxis(&observed.state.position.x,
                          &observed.state.velocity.x,
                          references.begin.acceleration.x,
                          references.end.acceleration.x,
                          dt);
            integrateAxis(&observed.state.position.y,
                          &observed.state.velocity.y,
                          references.begin.acceleration.y,
                          references.end.acceleration.y,
                          dt);
            integrateAxis(&observed.state.position.z,
                          &observed.state.velocity.z,
                          references.begin.acceleration.z,
                          references.end.acceleration.z,
                          dt);
            observed.time += dt;
            if (command.phaseFinal && command.releasesAtPhaseEnd)
                observed.hasOwner = 0;
        } else
            REQUIRE(command.kind == rgnCommandBegin || command.kind == rgnCommandTransition);
        ++observed.version;
        const RgnExecutionReceipt receipt = {.observation = observed,
                                             .execution = grant,
                                             .sequence = command.sequence,
                                             .disposition = rgnReceiptApplied,
                                             .hasObservation = 1};
        REQUIRE(rgnExecutionAcknowledge(plan, &receipt, &report) == rgnReady);
    }
    REQUIRE(report.phase == rgnExecCompleted && report.hasArrival && !report.arrival.hasOwner
            && fabs(report.arrival.state.position.x - 7) < 1e-6
            && fabs(report.arrival.state.velocity.x) < 1e-6);
}
static void journeys(void) {
    for (int flying = 0; flying < 2; ++flying)
        for (int repair = 0; repair < 2; ++repair) {
            Host host = {0};
            RgnNavigationContext* context = NULL;
            RgnNavigationContextReport setup;
            REQUIRE(create(flying, &host, &limits, &context, &setup) == rgnReady);
            RgnAgentRequest* request = agent(context, &host, flying, repair);
            RgnPlan* plan = NULL;
            if (repair) {
                RgnSessionReport report;
                REQUIRE(rgnAgentRequestOpenSession(
                            request, &revisions, &requestRevision, CREDITS, &plan, &report)
                        == rgnPlanning);
                report = readySession(plan, report);
                REQUIRE(report.source.identity == 23 && report.graph.identity == 24);
            } else {
                RgnPlanReport report;
                REQUIRE(rgnAgentRequestOpen(request, &requestRevision, CREDITS, &plan, &report)
                        == rgnPlanning);
                readyPlan(plan, report);
            }
            REQUIRE(host.validations);
            drive(plan, flying, repair);
            REQUIRE(rgnPlanDestroy(plan) == rgnReady && rgnAgentRequestDestroy(request) == rgnReady
                    && rgnNavigationContextDestroy(context) == rgnReady);
        }
}
static void resources(void) {
    for (int flying = 0; flying < 2; ++flying) {
        Host host = {0};
        RgnNavigationContext* context = NULL;
        RgnNavigationContextReport setup;
        REQUIRE(create(flying, &host, &limits, &context, &setup) == rgnReady);
        const uint64_t setupWork = setup.work, captureBytes = setup.peakBytes;
        REQUIRE(rgnNavigationContextDestroy(context) == rgnReady);
        RgnNavigationContextLimits caps = limits;
        caps.work = setupWork;
        caps.maximumBytes = captureBytes;
        REQUIRE(create(flying, &host, &caps, &context, &setup) == rgnReady);
        RgnAgentRequest* request = agent(context, &host, flying, 0);
        uint64_t exact = 0;
        for (unsigned mode = 0; mode < 3; ++mode) {
            RgnPlan* plan = NULL;
            RgnPlanReport report;
            RgnStatus status = rgnAgentRequestOpen(
                request, &requestRevision, mode ? exact - (mode == 2) : CREDITS, &plan, &report);
            for (unsigned n = 0; n < 10000 && status == rgnPlanning; ++n)
                status = rgnPlanAdvance(plan, 64, &report);
            if (!mode)
                exact = report.work;
            REQUIRE(mode < 2 ? status == rgnReady : status == rgnWorkLimit);
            if (plan)
                REQUIRE(rgnPlanDestroy(plan) == rgnReady);
        }
        printf("context domain=%s setup_work=%llu capture_bytes=%llu plan_work=%llu\n",
               flying ? "volume" : "ground",
               (unsigned long long)setupWork,
               (unsigned long long)captureBytes,
               (unsigned long long)exact);
        REQUIRE(rgnAgentRequestDestroy(request) == rgnReady
                && rgnNavigationContextDestroy(context) == rgnReady);
        caps.work = setupWork - 1;
        REQUIRE(create(flying, &host, &caps, &context, &setup) == rgnWorkLimit && !context);
        caps = limits;
        caps.work = 0;
        const uint64_t classifications = host.classifications;
        REQUIRE(create(flying, &host, &caps, &context, &setup) == rgnWorkLimit && !context
                && !setup.work && host.classifications == classifications);
        caps = limits;
        caps.inputBytes = 0;
        REQUIRE(create(flying, &host, &caps, &context, &setup) == rgnMemoryLimit && !context
                && !setup.work);
        caps = limits;
        caps.maximumBytes = captureBytes - 1;
        REQUIRE(create(flying, &host, &caps, &context, &setup) == rgnMemoryLimit && !context);
    }
}
static void epochs(void) {
    for (int flying = 0; flying < 2; ++flying) {
        Host host = {0};
        RgnNavigationContext* context = NULL;
        RgnNavigationContextReport setup;
        REQUIRE(create(flying, &host, &limits, &context, &setup) == rgnReady);
        RgnAgentRequest* request = agent(context, &host, flying, 1);
        RgnPlan* plan = NULL;
        RgnPlanReport staticReport;
        REQUIRE(rgnAgentRequestOpen(request, &requestRevision, CREDITS, &plan, &staticReport)
                    == rgnUnsupported
                && !plan);
        RgnAgentWorldInput edited = {{7, 2}, {0, flying ? 0 : -10, 0}, validate, &host};
        REQUIRE(rgnAgentRequestIn(request, &edited) == rgnReady);
        RgnSessionReport report;
        RgnStatus status = rgnAgentRequestOpenSession(
            request, &revisions, &requestRevision, CREDITS, &plan, &report);
        for (unsigned n = 0; n < 10000 && status == rgnPlanning; ++n)
            status = advanceSession(plan, &report);
        REQUIRE(status == rgnStale);
        if (plan)
            REQUIRE(rgnPlanDestroy(plan) == rgnReady);
        REQUIRE(rgnAgentRequestDestroy(request) == rgnReady);
        request = agent(context, &host, flying, 0);
        host.validation = rgnCollision;
        status = rgnAgentRequestOpen(request, &requestRevision, CREDITS, &plan, &staticReport);
        for (unsigned n = 0; n < 10000 && status == rgnPlanning; ++n)
            status = rgnPlanAdvance(plan, 64, &staticReport);
        REQUIRE(status == rgnNoPath && host.validations);
        REQUIRE(rgnPlanDestroy(plan) == rgnReady && rgnAgentRequestDestroy(request) == rgnReady);
        host.validation = rgnReady;
        request = agent(context, &host, flying, 1);
        RgnNavigationProfile* unknown = profile(flying, 1);
        REQUIRE(rgnAgentRequestUsingProfile(request, unknown) == rgnReady);
        REQUIRE(rgnNavigationProfileDestroy(unknown) == rgnReady);
        REQUIRE(rgnAgentRequestOpenSession(
                    request, &revisions, &requestRevision, CREDITS, &plan, &report)
                    == rgnUnsupported
                && !plan);
        REQUIRE(rgnAgentRequestDestroy(request) == rgnReady
                && rgnNavigationContextDestroy(context) == rgnReady);
    }
}
int main(int argc, char** argv) {
    REQUIRE(argc == 2);
    if (!strcmp(argv[1], "values"))
        values();
    else if (!strcmp(argv[1], "ownership"))
        ownership();
    else if (!strcmp(argv[1], "journeys"))
        journeys();
    else if (!strcmp(argv[1], "resources"))
        resources();
    else if (!strcmp(argv[1], "epochs"))
        epochs();
    else
        REQUIRE(0);
    printf("context %s: passed\n", argv[1]);
    return 0;
}
