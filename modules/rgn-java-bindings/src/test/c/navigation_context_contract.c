// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include "search_factory_fixture.h"
#include "incremental_factory_fixture.h"
#include "oriented_following_contract.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
    #include <windows.h>
#else
    #include <pthread.h>
#endif

static void check(int valid, int line) {
    if (!valid) {
        fprintf(stderr, "context contract failed at line %d\n", line);
        exit(1);
    }
}
#define REQUIRE(value) check((value), __LINE__)
static RgnTestSearchFactory* selectedFactory;
static RgnTestIncrementalFactory* selectedRepair;
static int selectedRepairLayer = -1;
static unsigned selectedRole;
static uint32_t keyPermission = rgnProfileRequestStrategy;
static const RgnSearchKey selectedSearch = {"test.native", 11};
typedef struct Host {
    uint64_t samples, classifications, validations;
    RgnStatus validation;
    RgnNavigationContext* context;
    RgnAgentRequest* request;
    int reentered;
} Host;
#include "geometry_resource_fixture.h"
static int resourceContexts;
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
                          uint64_t trajectoryToken,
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
        REQUIRE(rgnAgentRequestBindWorld(host->request, rgnAgentCurrentWorld, NULL)
                == rgnReentrant);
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
    if (selectedRepair) {
        const RgnNavigationRegistries registries = {
            selectedFactory ? rgnTestSearchRegistry(selectedFactory) : NULL,
            rgnTestIncrementalRegistry(selectedRepair)};
        return flying ? rgnNavigationContextVolumeWithRegistries(&registries,
                                                                 &worldRevision,
                                                                 &volume,
                                                                 &variant,
                                                                 1,
                                                                 classify,
                                                                 host,
                                                                 caps,
                                                                 context,
                                                                 report)
                      : rgnNavigationContextGroundWithRegistries(&registries,
                                                                 &ground,
                                                                 &groundSource,
                                                                 triangles,
                                                                 2,
                                                                 sample,
                                                                 host,
                                                                 caps,
                                                                 context,
                                                                 report);
    }
    if (selectedFactory) {
        RgnSearchRegistry* registry = rgnTestSearchRegistry(selectedFactory);
        return flying ? rgnNavigationContextVolumeWithSearchRegistry(registry,
                                                                     &worldRevision,
                                                                     &volume,
                                                                     &variant,
                                                                     1,
                                                                     classify,
                                                                     host,
                                                                     caps,
                                                                     context,
                                                                     report)
                      : rgnNavigationContextGroundWithSearchRegistry(registry,
                                                                     &ground,
                                                                     &groundSource,
                                                                     triangles,
                                                                     2,
                                                                     sample,
                                                                     host,
                                                                     caps,
                                                                     context,
                                                                     report);
    }
    if (flying)
        return rgnNavigationContextVolume(
            &worldRevision, &volume, &variant, 1, classify, host, caps, context, report);
    return rgnNavigationContextGround(
        &ground, &groundSource, triangles, 2, sample, host, caps, context, report);
}
static RgnNavigationProfile*
profileSetup(int flying, int unknownRepair, const RgnOrientedFollowingOptions* orientation) {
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
    if (selectedRepairLayer >= 0 && !unknownRepair && !orientation) {
        const RgnNamedProfileMove entry = {.entry = move};
        const RgnNavigationSections empty = {0};
        const RgnNavigationProfileSections common = {&empty, 128, 0, 0};
        const RgnNavigationProfileOptions options = {
            .allowedRequestSections = rgnProfileRequestIncremental | rgnProfileRequestStrategy};
        const RgnNavigationProfileComposition composition = {.common = {190, 1},
                                                             .effective = {200, 2},
                                                             .capture = {8192, 8, 8, 8, 8, 65536},
                                                             .setup = {128, 8, 65536},
                                                             .maximumStrategyKeyBytes = 128};
        const RgnNavigationProfileAssembly assembly = {.input = &input,
                                                       .catalogue = &entry,
                                                       .catalogueCount = 1,
                                                       .selection = &move.key,
                                                       .selectionCount = 1,
                                                       .options = &options,
                                                       .common = selectedFactory ? &common : NULL,
                                                       .composition = &composition};
        const RgnNavigationProfileSearchKeys keys = {selectedFactory ? &selectedSearch : NULL,
                                                     NULL};
        RgnNavigationCompositionReport report;
        REQUIRE(
            rgnTestRepairLayersAssemble(
                &assembly, NULL, NULL, &keys, selectedRepairLayer, 1 << 20, 128, &result, &report)
                == rgnReady
            && result);
        RgnNavigationRepairProvenance choice;
        REQUIRE(rgnNavigationProfileInspectRepairChoice(result, &choice) == rgnReady
                && choice.origin == (uint32_t)selectedRepairLayer
                && choice.revision.identity
                       == (selectedRepairLayer == 0   ? 202
                           : selectedRepairLayer == 1 ? 203
                                                      : 301));
    } else if (selectedFactory && !unknownRepair && !orientation) {
        const RgnNamedProfileMove entry = {.entry = move};
        const RgnNavigationSections empty = {0};
        const RgnNavigationProfileSections layer = {&empty, 128, 0, 0};
        const RgnNavigationProfileOptions options = {.repair = selectedRepair ? NULL : &repair,
                                                     .configuration =
                                                         selectedRole == 1 ? &layer : NULL,
                                                     .allowedRequestSections = keyPermission};
        const RgnNavigationSearchSelection search = {{selectedSearch.data, selectedSearch.bytes},
                                                     input.searchStates,
                                                     input.queueEntries,
                                                     input.searchBytes};
        const RgnNavigationRepairSelection selectedIncremental = {
            {"test.repair", 11}, {202, 1}, 1 << 20, 128};
        const RgnNavigationProfileComposition composition = {
            .common = {190, 1},
            .effective = {200, 2},
            .capture = {8192, 8, 8, 8, 8, 65536},
            .setup = {4096, 8, 65536},
            .maximumStrategyKeyBytes = 128,
            .search = selectedRole == 2 ? &search : NULL,
            .repair = selectedRepair ? &selectedIncremental : NULL};
        const RgnNavigationProfileAssembly assembly = {.input = &input,
                                                       .catalogue = &entry,
                                                       .catalogueCount = 1,
                                                       .selection = &move.key,
                                                       .selectionCount = 1,
                                                       .options = &options,
                                                       .common = selectedRole == 0 ? &layer : NULL,
                                                       .composition = &composition};
        const RgnNavigationProfileSearchKeys keys = {selectedRole == 0 ? &selectedSearch : NULL,
                                                     selectedRole == 1 ? &selectedSearch : NULL};
        RgnNavigationCompositionReport report;
        REQUIRE(rgnNavigationProfileAssembleWithSearchKeys(
                    &assembly, NULL, NULL, &keys, &result, &report)
                    == rgnReady
                && result);
        RgnNavigationSectionInfo info;
        REQUIRE(rgnNavigationProfileInspectSections(result, 0, &info) == rgnReady
                && info.strategy.bytes == selectedSearch.bytes
                && !memcmp(info.strategy.data, selectedSearch.data, selectedSearch.bytes));
        REQUIRE((info.origins.profile & rgnProfileRequestStrategy)
                == (selectedRole ? rgnProfileRequestStrategy : 0));
    } else if (unknownRepair || (selectedRepair && !orientation)) {
        const RgnNamedProfileMove entry = {.entry = move};
        const RgnNavigationRepairSelection selected = {
            {unknownRepair ? "host.missing" : "test.repair", unknownRepair ? 12 : 11},
            {202, 1},
            1 << 20,
            128};
        const RgnNavigationProfileComposition composition = {.common = {190, 1},
                                                             .effective = {200, 2},
                                                             .capture = {8192, 4, 4, 4, 4, 65536},
                                                             .setup = {128, 4, 65536},
                                                             .maximumStrategyKeyBytes = 128,
                                                             .repair = &selected};
        RgnNavigationCompositionReport report;
        const RgnNavigationProfileOptions options = {0};
        const RgnNavigationProfileAssembly assembly = {.input = &input,
                                                       .catalogue = &entry,
                                                       .catalogueCount = 1,
                                                       .selection = &move.key,
                                                       .selectionCount = 1,
                                                       .options = &options,
                                                       .composition = &composition};
        const RgnStatus status = rgnNavigationProfileAssemble(&assembly, &result, &report);
        if (status != rgnReady)
            fprintf(stderr,
                    "unknown repair profile status=%u movement=%u work=%llu capture=%llu\n",
                    status,
                    report.movementIssue,
                    (unsigned long long)report.work,
                    (unsigned long long)report.captureWork);
        REQUIRE(status == rgnReady && result);
    } else if (orientation) {
        RgnNamedProfileMove entry = {.entry = move, .poseFromWorld = 1};
        entry.entry.movement.generationDistance = 3.25;
        const RgnProfileOrientation axes = {orientation->live.frame, orientation->axes, NULL};
        const RgnNavigationProfileOptions options = {
            .navigation = &orientation->common, .orientation = &axes, .repair = &repair};
        const RgnFollowingSettings* following = orientation->common.following;
        const RgnNavigationProfileAssembly assembly = {
            .input = &input,
            .catalogue = &entry,
            .catalogueCount = 1,
            .selection = &move.key,
            .selectionCount = 1,
            .options = &options,
            .maximumFollowingCandidates = following->maximumCandidates,
            .maximumFollowingBytes = following->maximumConfigurationBytes};
        RgnNavigationCompositionReport report;
        REQUIRE(rgnNavigationProfileAssemble(&assembly, &result, &report) == rgnReady && result);
    } else {
        REQUIRE(rgnNavigationProfileCreateWithRepair(
                    &input, &move, 1, &move.key, 1, NULL, &repair, &result, &work)
                    == rgnReady
                && result && work);
    }
    return result;
}
static RgnNavigationProfile* profile(int flying, int unknownRepair) {
    return profileSetup(flying, unknownRepair, NULL);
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
    if (selectedFactory)
        REQUIRE(rgnTestSearchDestroy(selectedFactory) == rgnAuthorityUnresolved);
    if (selectedRepair)
        REQUIRE(rgnTestIncrementalCloseRegistry(selectedRepair) == rgnAuthorityUnresolved);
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
static void driveFrom(RgnPlan* plan, int repair, RgnObservation observed, RgnRevision grant) {
    RgnExecutionReport report;
    if (repair) {
        RgnSessionAdmissionReport admission;
        REQUIRE(rgnSessionAdmit(plan, &grant, CREDITS, &admission) == rgnReady
                && admission.committed);
        report = admission.execution;
    } else
        REQUIRE(rgnExecutionAdmit(plan, &grant, &report) == rgnReady);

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
static void drive(RgnPlan* plan, int flying, int repair) {
    const RgnObservation observed = {
        .source = worldRevision, .state = initial(flying), .body = 42, .version = 1};
    driveFrom(plan, repair, observed, (RgnRevision){45, 1});
}
static void resourcePair(int flying, Host* hosts, RgnNavigationContext** contexts) {
    RgnNavigationContextReport reports[2];
    const RgnNavigationRegistries registries = {
        selectedFactory ? rgnTestSearchRegistry(selectedFactory) : NULL,
        selectedRepair ? rgnTestIncrementalRegistry(selectedRepair) : NULL};
    if (flying) {
        const RgnVolumeBuildInput input = {.revision = worldRevision,
                                           .origin = volume.origin,
                                           .localBounds = volume.localBounds,
                                           .maximumDepth = volume.maximumDepth,
                                           .temporaryBytes = volume.temporaryBytes,
                                           .retainedBytes = volume.retainedBytes,
                                           .cells = volume.cells,
                                           .work = CREDITS};
        RgnVolume* geometry = NULL;
        RgnVolumeBuildReport built;
        REQUIRE(rgnVolumeBuild(&input, classify, &hosts[0], &geometry, &built) == rgnReady);
        const uint64_t classified = hosts[0].classifications;
        const RgnVolumeSourceLimits source = {
            volume.sourceBytes, volume.sourceScratchBytes, volume.proposalsPerState};
        for (int i = 0; i < 2; ++i)
            REQUIRE(
                rgnNavigationContextVolumeResource(
                    geometry, &source, &variant, 1, &registries, &limits, &contexts[i], &reports[i])
                == rgnReady);
        REQUIRE(hosts[0].classifications == classified && hosts[1].classifications == 0);
        REQUIRE(rgnVolumeDestroy(geometry) == rgnReady);
    } else {
        const RgnGroundMeshBuildInput input = {.geometry = &ground,
                                               .triangles = triangles,
                                               .triangleCount = 2,
                                               .work = CREDITS,
                                               .inputBytes = sizeof(triangles)};
        RgnGroundMesh* geometry = NULL;
        RgnGroundMeshBuildReport built;
        REQUIRE(rgnGroundMeshBuild(&input, &geometry, &built) == rgnReady);
        for (int i = 0; i < 2; ++i)
            REQUIRE(rgnNavigationContextGroundMesh(geometry,
                                                   &groundSource,
                                                   sample,
                                                   &hosts[i],
                                                   &registries,
                                                   &limits,
                                                   &contexts[i],
                                                   &reports[i])
                    == rgnReady);
        REQUIRE(rgnGroundMeshDestroy(geometry) == rgnReady);
    }
    // A homogeneous sparse volume may have zero cellular payload. Compare the
    // actual accessible counters; ownership is checked separately by weak refs.
    REQUIRE(reports[0].geometryRetainedBytes == reports[1].geometryRetainedBytes
            && reports[0].geometryControlBytes == reports[1].geometryControlBytes);
}
static void journeys(void) {
    for (int flying = 0; flying < 2; ++flying)
        for (int repair = 0; repair < 2; ++repair) {
            Host hosts[2] = {{0}};
            RgnNavigationContext* contexts[2] = {NULL, NULL};
            const int count = resourceContexts ? 2 : 1;
            if (resourceContexts)
                resourcePair(flying, hosts, contexts);
            else {
                RgnNavigationContextReport setup;
                REQUIRE(create(flying, &hosts[0], &limits, &contexts[0], &setup) == rgnReady);
            }
            for (int i = 0; i < count; ++i) {
                Host* host = &hosts[i];
                RgnNavigationContext* context = contexts[i];
                RgnAgentRequest* request = agent(context, host, flying, repair);
                RgnPlan* plan = NULL;
                if (repair) {
                    RgnSessionReport report;
                    REQUIRE(rgnAgentRequestOpenSession(
                                request, &revisions, &requestRevision, CREDITS, &plan, &report)
                            == rgnPlanning);
                    report = readySession(plan, report);
                    REQUIRE(report.source.identity == 23 && report.graph.identity == 24);
                    if (selectedRepair)
                        REQUIRE(rgnTestIncrementalCloseRegistry(selectedRepair)
                                == rgnAuthorityUnresolved);
                } else {
                    RgnPlanReport report;
                    REQUIRE(rgnAgentRequestOpen(request, &requestRevision, CREDITS, &plan, &report)
                            == rgnPlanning);
                    readyPlan(plan, report);
                }
                REQUIRE(host->validations);
                drive(plan, flying, repair);
                REQUIRE(rgnPlanDestroy(plan) == rgnReady
                        && rgnAgentRequestDestroy(request) == rgnReady
                        && rgnNavigationContextDestroy(context) == rgnReady);
            }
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
typedef struct StoppedJourney {
    Host host;
    RgnNavigationContext* context;
    RgnAgentRequest* request;
    RgnPlan* plan;
    RgnNavigationStop* proof;
    RgnNavigationStopInfo info;
    RgnObservation observed;
} StoppedJourney;
static void stopPrepare(StoppedJourney* journey, int flying, int repair) {
    RgnNavigationContextReport contextReport;
    REQUIRE(create(flying, &journey->host, &limits, &journey->context, &contextReport) == rgnReady);
    journey->request = agent(journey->context, &journey->host, flying, repair);
    if (repair) {
        RgnSessionReport report;
        REQUIRE(
            rgnAgentRequestOpenSession(
                journey->request, &revisions, &requestRevision, CREDITS, &journey->plan, &report)
            == rgnPlanning);
        readySession(journey->plan, report);
    } else {
        RgnPlanReport report;
        REQUIRE(rgnAgentRequestOpen(
                    journey->request, &requestRevision, CREDITS, &journey->plan, &report)
                == rgnPlanning);
        readyPlan(journey->plan, report);
    }
    REQUIRE(rgnExecutionCaptureStop(journey->plan, 65536, &journey->proof, &journey->info)
                == rgnAbsent
            && !journey->proof);
    const RgnRevision grant = {45, 1};
    RgnExecutionReport report;
    if (repair) {
        RgnSessionAdmissionReport admission;
        REQUIRE(rgnSessionAdmit(journey->plan, &grant, CREDITS, &admission) == rgnReady
                && admission.committed);
    } else
        REQUIRE(rgnExecutionAdmit(journey->plan, &grant, &report) == rgnReady);
    journey->observed = (RgnObservation){
        .source = worldRevision, .state = initial(flying), .body = 42, .version = 1};
    RgnExecutionCommand command;
    REQUIRE(rgnExecutionPropose(journey->plan, &journey->observed, .125, &command, &report)
                == rgnReady
            && command.kind == rgnCommandBegin);
    journey->observed.owner = grant;
    journey->observed.hasOwner = 1;
    ++journey->observed.version;
    RgnExecutionReceipt receipt = {.observation = journey->observed,
                                   .execution = grant,
                                   .sequence = command.sequence,
                                   .disposition = rgnReceiptApplied,
                                   .hasObservation = 1};
    REQUIRE(rgnExecutionAcknowledge(journey->plan, &receipt, &report) == rgnReady);
    REQUIRE(rgnExecutionPropose(journey->plan, &journey->observed, .125, &command, &report)
                == rgnReady
            && command.kind == rgnCommandAdvance);
    RgnExecutionSamples samples;
    REQUIRE(rgnExecutionSample(journey->plan, command.sequence, &worldRevision, 64, &samples)
            == rgnReady);
    const double step = command.end - command.begin;
    integrateAxis(&journey->observed.state.position.x,
                  &journey->observed.state.velocity.x,
                  samples.begin.acceleration.x,
                  samples.end.acceleration.x,
                  step);
    integrateAxis(&journey->observed.state.position.y,
                  &journey->observed.state.velocity.y,
                  samples.begin.acceleration.y,
                  samples.end.acceleration.y,
                  step);
    integrateAxis(&journey->observed.state.position.z,
                  &journey->observed.state.velocity.z,
                  samples.begin.acceleration.z,
                  samples.end.acceleration.z,
                  step);
    journey->observed.time += step;
    ++journey->observed.version;
    REQUIRE(journey->observed.state.velocity.x > 0);
    receipt.observation = journey->observed;
    receipt.sequence = command.sequence;
    REQUIRE(rgnExecutionAcknowledge(journey->plan, &receipt, &report) == rgnReady);
    REQUIRE(rgnExecutionInterrupt(journey->plan, &report) == rgnReady);
    REQUIRE(rgnExecutionPropose(journey->plan, &journey->observed, .125, &command, &report)
                == rgnReady
            && command.kind == rgnCommandInterrupt);
    receipt.sequence = command.sequence;
    receipt.disposition = rgnReceiptUnknown;
    receipt.hasObservation = 0;
    REQUIRE(rgnExecutionAcknowledge(journey->plan, &receipt, &report) == rgnReady);
    REQUIRE(rgnExecutionCaptureStop(journey->plan, 65536, &journey->proof, &journey->info)
                == rgnAbsent
            && !journey->proof);
    REQUIRE(rgnPlanDestroy(journey->plan) == rgnAuthorityUnresolved);
    // This deterministic host brakes the observed X velocity with its declared
    // fixture acceleration; it never copies the planner's terminal into a receipt.
    const double velocity = journey->observed.state.velocity.x, acceleration = 6;
    journey->observed.state.position.x += velocity * velocity / (2 * acceleration);
    journey->observed.time += velocity / acceleration;
    journey->observed.state.velocity = (RgnVec3){0, 0, 0};
    journey->observed.hasOwner = 0;
    ++journey->observed.version;
    receipt.observation = journey->observed;
    receipt.disposition = rgnReceiptApplied;
    receipt.hasObservation = 1;
    REQUIRE(rgnExecutionAcknowledge(journey->plan, &receipt, &report) == rgnReady
            && report.phase == rgnExecInterrupted);
    REQUIRE(rgnExecutionCaptureStop(journey->plan, 65536, &journey->proof, &journey->info)
                == rgnReady
            && journey->proof);
    REQUIRE(journey->info.execution.identity == grant.identity
            && journey->info.observation.body == 42 && !journey->info.observation.hasOwner
            && journey->info.observation.state.position.x == journey->observed.state.position.x);
}
static void stopRetireOld(StoppedJourney* journey) {
    REQUIRE(rgnPlanDestroy(journey->plan) == rgnReady);
    journey->plan = NULL;
    REQUIRE(rgnAgentRequestDestroy(journey->request) == rgnReady);
    journey->request = NULL;
}
static void stopClose(StoppedJourney* journey) {
    if (journey->proof)
        REQUIRE(rgnNavigationStopDestroy(journey->proof) == rgnReady);
    if (journey->plan)
        stopRetireOld(journey);
    REQUIRE(rgnNavigationContextDestroy(journey->context) == rgnReady);
}
typedef struct StopThreadCheck {
    RgnNavigationStop* proof;
    RgnStatus status;
} StopThreadCheck;
#ifdef _WIN32
static DWORD WINAPI stopWrongThread(LPVOID argument) {
#else
static void* stopWrongThread(void* argument) {
#endif
    StopThreadCheck* check = argument;
    check->status = rgnNavigationStopDestroy(check->proof);
#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}
static void stopCases(int category) {
    for (int flying = 0; flying < (category == 2 ? 2 : 1); ++flying)
        for (int repair = 0; repair < (category == 2 ? 2 : 1); ++repair)
            for (int connectorEnabled = 0; connectorEnabled < (category == 2 ? 2 : 1);
                 ++connectorEnabled) {
                StoppedJourney journey = {0};
                stopPrepare(&journey, flying, repair);
                if (category == 1) {
                    StopThreadCheck threadResult = {journey.proof, rgnReady};
#ifdef _WIN32
                    HANDLE thread = CreateThread(NULL, 0, stopWrongThread, &threadResult, 0, NULL);
                    REQUIRE(thread && WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
                    REQUIRE(CloseHandle(thread));
#else
                    pthread_t thread;
                    REQUIRE(pthread_create(&thread, NULL, stopWrongThread, &threadResult) == 0);
                    REQUIRE(pthread_join(thread, NULL) == 0);
#endif
                    REQUIRE(threadResult.status == rgnWrongThread);
                }
                if (category == 0) {
                    stopClose(&journey);
                    continue;
                }
                if (category == 3) {
                    RgnNavigationStop* extra = NULL;
                    RgnNavigationStopInfo info;
                    REQUIRE(rgnExecutionCaptureStop(journey.plan, 0, &extra, &info)
                                == rgnMemoryLimit
                            && !extra);
                    REQUIRE(rgnExecutionCaptureStop(
                                journey.plan, journey.info.retainedBytes - 1, &extra, &info)
                                == rgnMemoryLimit
                            && !extra);
                    REQUIRE(rgnExecutionCaptureStop(
                                journey.plan, journey.info.retainedBytes, &extra, &info)
                                == rgnReady
                            && extra);
                    REQUIRE(rgnNavigationStopDestroy(extra) == rgnReady);
                }
                stopRetireOld(&journey);
                RgnAgentRequest* request = agent(journey.context, &journey.host, flying, repair);
                RgnState anchor = connectorEnabled ? initial(flying) : journey.observed.state;
                REQUIRE(rgnAgentRequestFrom(request, &anchor) == rgnReady);
                RgnNavigationProfile* connectorProfile = profile(flying, 0);
                const RgnNavigationStopConnector connector = {
                    connectorProfile, {"host.custom", 11}, 2};
                RgnNavigationStopSetupLimits setup = {13, 11};
                RgnNavigationStopSetupReport setupReport;
                if (category == 3) {
                    setup.work = 0;
                    REQUIRE(
                        rgnAgentRequestAfterStop(
                            request, journey.proof, &journey.observed, NULL, &setup, &setupReport)
                        == rgnWorkLimit);
                    setup.work = 12;
                    REQUIRE(rgnAgentRequestAfterStop(request,
                                                     journey.proof,
                                                     &journey.observed,
                                                     &connector,
                                                     &setup,
                                                     &setupReport)
                            == rgnWorkLimit);
                    setup.work = 13;
                    setup.maximumKeyBytes = 10;
                    REQUIRE(rgnAgentRequestAfterStop(request,
                                                     journey.proof,
                                                     &journey.observed,
                                                     &connector,
                                                     &setup,
                                                     &setupReport)
                            == rgnMemoryLimit);
                    setup.maximumKeyBytes = 11;
                }
                REQUIRE(
                    rgnAgentRequestAfterStop(request,
                                             category == 4 ? NULL : journey.proof,
                                             &journey.observed,
                                             connectorEnabled || category == 3 ? &connector : NULL,
                                             &setup,
                                             &setupReport)
                    == rgnReady);
                REQUIRE(setupReport.work == (connectorEnabled || category == 3 ? 13 : 1));
                REQUIRE(rgnNavigationProfileDestroy(connectorProfile) == rgnReady);
                REQUIRE(rgnNavigationStopDestroy(journey.proof) == rgnReady);
                journey.proof = NULL;
                RgnPlan* plan = NULL;
                const RgnRevision fresh = {22, 2};
                if (category == 4) {
                    RgnPlanReport report;
                    REQUIRE(rgnAgentRequestOpen(request, &fresh, CREDITS, &plan, &report)
                                == rgnInvalid
                            && !plan);
                } else if (repair) {
                    const RgnSessionRevisions versions = {{23, 2}, {24, 2}};
                    RgnSessionReport report;
                    REQUIRE(rgnAgentRequestOpenSession(
                                request, &versions, &fresh, CREDITS, &plan, &report)
                                == rgnPlanning
                            && plan);
                    readySession(plan, report);
                    driveFrom(plan, repair, journey.observed, (RgnRevision){55, 1});
                } else {
                    RgnPlanReport report;
                    REQUIRE(rgnAgentRequestOpen(request, &fresh, CREDITS, &plan, &report)
                                == rgnPlanning
                            && plan);
                    readyPlan(plan, report);
                    driveFrom(plan, repair, journey.observed, (RgnRevision){55, 1});
                }
                if (plan)
                    REQUIRE(rgnPlanDestroy(plan) == rgnReady);
                REQUIRE(rgnAgentRequestDestroy(request) == rgnReady);
                stopClose(&journey);
            }
}
typedef struct PoseCounter {
    OrientedFixture fixture;
    uint64_t calls;
} PoseCounter;
static RgnStatus countPose(void* user,
                           const RgnFollowingPoseRequest* request,
                           double time,
                           uint64_t* pose,
                           uint64_t available,
                           uint64_t* work) {
    PoseCounter* counter = user;
    ++counter->calls;
    return sampleOrientation(&counter->fixture, request, time, pose, available, work);
}
static RgnStatus orientedOpen(RgnAgentRequest* request, int repair, uint64_t work, RgnPlan** plan) {
    if (repair) {
        RgnSessionReport report;
        RgnStatus status =
            rgnAgentRequestOpenSession(request, &revisions, &requestRevision, work, plan, &report);
        if (status == rgnPlanning)
            readySession(*plan, report);
        return status;
    }
    RgnPlanReport report;
    RgnStatus status = rgnAgentRequestOpen(request, &requestRevision, work, plan, &report);
    if (status == rgnPlanning)
        readyPlan(*plan, report);
    return status;
}
static void orientedCases(int category) {
    for (int flying = 0; flying < 2; ++flying)
        for (int repair = 0; repair < 2; ++repair) {
            Host host = {0};
            OrientedFixture live = {0};
            PoseCounter snapshot = {0};
            RgnFollowingSettings settings;
            RgnOrientedFollowingOptions orientation = orientedOptions(&settings, &live);
            RgnNavigationContext* context = NULL;
            RgnNavigationContextReport setup;
            REQUIRE(create(flying, &host, &limits, &context, &setup) == rgnReady && context);
            RgnAgentRequest* request = NULL;
            REQUIRE(rgnNavigationContextAgent(context, 42, &request) == rgnReady && request);
            RgnNavigationProfile* root = profileSetup(flying, 0, &orientation);
            RgnAgentWorldInput world = {worldRevision, {0, flying ? 0 : -10, 0}, validate, &host};
            RgnAgentWorldBindings binding = {&world, &orientation.live, NULL};
            // Bind before profile in one category; profile before world in the others.
            if (category == 0)
                REQUIRE(rgnAgentRequestBindWorld(request, rgnAgentCurrentWorld, &binding)
                        == rgnReady);
            REQUIRE(rgnAgentRequestUsingProfile(request, root) == rgnReady);
            REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
            REQUIRE(rgnAgentRequestBindWorld(request, rgnAgentCurrentWorld, &binding) == rgnReady);
            const RgnSnapshotPoseHost pose = {countPose, &snapshot};
            if (repair) {
                REQUIRE(rgnAgentRequestPlanning(request, &world) == rgnReady);
                RgnPlan* missing = NULL;
                REQUIRE(orientedOpen(request, repair, CREDITS, &missing) == rgnUnsupported
                        && !missing);
                const RgnAgentWorldBindings planning = {&world, NULL, &pose};
                REQUIRE(rgnAgentRequestBindWorld(request, rgnAgentPlanningWorld, &planning)
                        == rgnReady);
            }
            RgnState from = initial(flying), goal = terminal(flying);
            if (flying) {
                from.position.y = goal.position.y = 4;
                from.position.z = goal.position.z = 4;
            }
            // A changing canonical final pose protects its junction. Exercise it
            // separately from the editable-pose following path: in a two-phase
            // guide the final pose event otherwise locks both phases correctly.
            goal.hostState = category == 3 ? 0 : poseOffset + 200000;
            REQUIRE(rgnAgentRequestFrom(request, &from) == rgnReady);
            REQUIRE(rgnAgentRequestGoal(request, &goal) == rgnReady);
            if (category == 0 || category == 4) {
                const uint64_t samples = host.samples, validations = host.validations;
                RgnPlan* refused = NULL;
                REQUIRE(rgnAgentRequestIn(request, &world) == rgnReady);
                REQUIRE(orientedOpen(request, repair, CREDITS, &refused) == rgnUnsupported
                        && !refused);
                ++orientation.live.frame.revision;
                REQUIRE(rgnAgentRequestBindWorld(request, rgnAgentCurrentWorld, &binding)
                        == rgnReady);
                REQUIRE(orientedOpen(request, repair, CREDITS, &refused) == rgnStale && !refused);
                --orientation.live.frame.revision;
                REQUIRE(rgnAgentRequestBindWorld(request, rgnAgentCurrentWorld, &binding)
                        == rgnReady);
                REQUIRE(host.samples == samples && host.validations == validations && !live.turns);
            }
            if (category == 2) {
                RgnAgentWorldBindings invalid = binding;
                invalid.snapshotPose = &pose;
                REQUIRE(rgnAgentRequestBindWorld(request, rgnAgentCurrentWorld, &invalid)
                        == rgnInvalid);
                REQUIRE(rgnAgentRequestBindWorld(request, 99, &binding) == rgnInvalid);
                RgnPlan* refused = NULL;
                const uint64_t samples = host.samples, validations = host.validations;
                REQUIRE(orientedOpen(request, repair, 0, &refused) == rgnWorkLimit && !refused);
                REQUIRE(host.samples == samples && host.validations == validations && !live.turns);
            }
            if (category == 1)
                memset(&orientation.live, 0, sizeof(orientation.live));
            RgnPlan* plan = NULL;
            REQUIRE(orientedOpen(request, repair, CREDITS, &plan) == rgnPlanning && plan);
            if (repair)
                REQUIRE(category == 3 ? snapshot.calls == 0 : snapshot.calls > 0);
            REQUIRE(rgnAgentRequestBindWorld(request, rgnAgentCurrentWorld, &binding)
                    == rgnAuthorityUnresolved);
            REQUIRE(rgnAgentRequestDestroy(request) == rgnAuthorityUnresolved);
            REQUIRE(rgnNavigationContextDestroy(context) == rgnAuthorityUnresolved);
            if (category == 0 || category == 3) {
                RgnObservation observed = {
                    .body = 42, .source = worldRevision, .version = 1, .state = from};
                const uint64_t planned = snapshot.calls;
                if (category == 3)
                    REQUIRE(orientedDrive(plan, observed, goal, &live));
                else {
                    REQUIRE(
                        followingDrive(plan, observed, goal.position, 0, NULL, &goal.hostState));
                    REQUIRE(live.turns == 0 && live.interior == 0);
                }
                REQUIRE(snapshot.calls == planned);
            }
            REQUIRE(rgnPlanDestroy(plan) == rgnReady);
            REQUIRE(rgnAgentRequestDestroy(request) == rgnReady);
            REQUIRE(rgnNavigationContextDestroy(context) == rgnReady);
        }
}
static void registeredCases(const char* category) {
    selectedFactory = rgnTestSearchCreate();
    REQUIRE(selectedFactory != NULL);
    if (!strcmp(category, "journeys")) {
        for (selectedRole = 0; selectedRole < 3; ++selectedRole)
            journeys();
        const RgnTestSearchCounts counts = rgnTestSearchCounts(selectedFactory);
        REQUIRE(counts.created >= 6 && counts.advanced && counts.copied >= 6
                && counts.destroyed == counts.created);
    } else if (!strcmp(category, "ownership")) {
        ownership();
        const RgnTestSearchCounts counts = rgnTestSearchCounts(selectedFactory);
        REQUIRE(counts.created && counts.destroyed == counts.created);
    } else if (!strcmp(category, "epochs")) {
        epochs();
    } else if (!strcmp(category, "resources")) {
        resources();
    } else if (!strcmp(category, "keys")) {
        RgnNavigationContext* invalidContext = (RgnNavigationContext*)(uintptr_t)1;
        RgnNavigationContextReport invalidReport;
        REQUIRE(rgnNavigationContextGroundWithSearchRegistry(
                    NULL, NULL, NULL, NULL, 0, NULL, NULL, NULL, &invalidContext, &invalidReport)
                    == rgnInvalid
                && !invalidContext && invalidReport.status == rgnInvalid && !invalidReport.work);
        invalidContext = (RgnNavigationContext*)(uintptr_t)1;
        REQUIRE(rgnNavigationContextVolumeWithSearchRegistry(
                    NULL, NULL, NULL, NULL, 0, NULL, NULL, NULL, &invalidContext, &invalidReport)
                    == rgnInvalid
                && !invalidContext && invalidReport.status == rgnInvalid && !invalidReport.work);
        invalidContext = (RgnNavigationContext*)(uintptr_t)1;
        REQUIRE(rgnNavigationContextCompositionWithSearchRegistry(
                    NULL, NULL, NULL, &invalidContext, &invalidReport)
                    == rgnInvalid
                && !invalidContext && invalidReport.status == rgnInvalid && !invalidReport.work);
        for (selectedRole = 0; selectedRole < 3; ++selectedRole) {
            RgnNavigationProfile* parent = profile(0, 0);
            const RgnNavigationRequest request = {.revision = {300, 1}, .repairRevision = {301, 1}};
            const RgnNavigationSections empty = {0};
            RgnNavigationSectionLimits caps = {
                .movement = {.navigation = {CREDITS, 128, 8, 128, 8, 0},
                             .inputBytes = 8192,
                             .movementBytes = 65536}};
            RgnSearchKey key = {"rgn.dijkstra", 12};
            RgnNavigationProfile* child = NULL;
            RgnNavigationSectionReport report;
            REQUIRE(rgnNavigationProfileResolveSectionsWithSearchKey(
                        parent, &request, &empty, NULL, &caps, NULL, 0, &key, &child, &report)
                        == rgnReady
                    && child);
            RgnNavigationSectionInfo info;
            REQUIRE(rgnNavigationProfileInspectSections(child, 0, &info) == rgnReady
                    && info.strategy.bytes == 12 && !memcmp(info.strategy.data, "rgn.dijkstra", 12)
                    && (info.origins.request & rgnProfileRequestStrategy));
            REQUIRE(rgnNavigationProfileInspectSections(child, 1, &info) == rgnReady
                    && info.strategy.bytes == 11 && !memcmp(info.strategy.data, "rgn.lpastar", 11));
            REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
            child = NULL;
            caps.movement.navigation.maximumStrategyKeyBytes = 1;
            REQUIRE(rgnNavigationProfileResolveSectionsWithSearchKey(
                        parent, &request, &empty, NULL, &caps, NULL, 0, &key, &child, &report)
                        == rgnMemoryLimit
                    && !child);
            caps.movement.navigation.maximumStrategyKeyBytes = 128;
            const uint32_t legacy = rgnAStar;
            RgnNavigationSections duplicate = {.strategy = &legacy};
            REQUIRE(rgnNavigationProfileResolveSectionsWithSearchKey(
                        parent, &request, &duplicate, NULL, &caps, NULL, 0, &key, &child, &report)
                        == rgnInvalid
                    && !child);
            const RgnSearchKey absent = {"test.missing", 12};
            REQUIRE(rgnNavigationProfileResolveSectionsWithSearchKey(
                        parent, &request, &empty, NULL, &caps, NULL, 0, &absent, &child, &report)
                        == rgnReady
                    && child);
            Host host = {0};
            RgnNavigationContext* context = NULL;
            RgnNavigationContextReport captured;
            REQUIRE(create(0, &host, &limits, &context, &captured) == rgnReady);
            RgnAgentRequest* demand = agent(context, &host, 0, 0);
            REQUIRE(rgnAgentRequestUsingProfile(demand, child) == rgnReady);
            REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
            child = NULL;
            const RgnTestSearchCounts before = rgnTestSearchCounts(selectedFactory);
            RgnPlan* plan = NULL;
            RgnPlanReport refused;
            REQUIRE(rgnAgentRequestOpen(demand, &requestRevision, CREDITS, &plan, &refused)
                        == rgnUnsupported
                    && !plan);
            REQUIRE(rgnTestSearchCounts(selectedFactory).created == before.created);
            REQUIRE(rgnAgentRequestDestroy(demand) == rgnReady
                    && rgnNavigationContextDestroy(context) == rgnReady);
            REQUIRE(rgnNavigationProfileDestroy(parent) == rgnReady);
        }
        keyPermission = 0;
        selectedRole = 0;
        RgnNavigationProfile* parent = profile(0, 0);
        RgnNavigationProfile* child = NULL;
        const RgnNavigationRequest request = {.revision = {300, 1}, .repairRevision = {301, 1}};
        const RgnNavigationSections empty = {0};
        const RgnNavigationSectionLimits caps = {
            .movement = {.navigation = {CREDITS, 128, 8, 128, 8, 0},
                         .inputBytes = 8192,
                         .movementBytes = 65536}};
        RgnNavigationSectionReport report;
        REQUIRE(
            rgnNavigationProfileResolveSectionsWithSearchKey(
                parent, &request, &empty, NULL, &caps, NULL, 0, &selectedSearch, &child, &report)
                == rgnRefused
            && !child && !report.movement.navigation.work);
        REQUIRE(rgnNavigationProfileDestroy(parent) == rgnReady);
        keyPermission = rgnProfileRequestStrategy;
    } else
        REQUIRE(0);
    REQUIRE(rgnTestSearchDestroy(selectedFactory) == rgnReady);
    selectedFactory = NULL;
}
#ifdef _WIN32
static DWORD WINAPI wrongRegistryThread(LPVOID unused) {
#else
static void* wrongRegistryThread(void* unused) {
#endif
    (void)unused;
    const RgnNavigationRegistries registries = {NULL, rgnTestIncrementalRegistry(selectedRepair)};
    RgnNavigationContext* context = (RgnNavigationContext*)(uintptr_t)1;
    RgnNavigationContextReport report;
    REQUIRE(rgnNavigationContextGroundWithRegistries(
                &registries, NULL, NULL, NULL, 0, NULL, NULL, NULL, &context, &report)
                == rgnWrongThread
            && !context && report.status == rgnWrongThread && !report.work);
    return 0;
}
static void incrementalBudget(void) {
    for (int flying = 0; flying < 2; ++flying) {
        Host host = {0};
        RgnNavigationContext* context;
        RgnNavigationContextReport setup;
        REQUIRE(create(flying, &host, &limits, &context, &setup) == rgnReady);
        RgnAgentRequest* request = agent(context, &host, flying, 1);
        uint64_t exact = 0;
        for (unsigned mode = 0; mode < 3; ++mode) {
            RgnPlan* plan = NULL;
            RgnSessionReport report;
            RgnStatus status = rgnAgentRequestOpenSession(request,
                                                          &revisions,
                                                          &requestRevision,
                                                          mode ? exact - (mode == 2) : CREDITS,
                                                          &plan,
                                                          &report);
            for (unsigned i = 0; i < 10000 && status == rgnPlanning; ++i)
                status = advanceSession(plan, &report);
            if (!mode)
                exact = report.plan.work;
            REQUIRE(mode < 2 ? status == rgnReady : status == rgnWorkLimit);
            if (plan)
                REQUIRE(rgnPlanDestroy(plan) == rgnReady);
        }
        REQUIRE(rgnAgentRequestDestroy(request) == rgnReady
                && rgnNavigationContextDestroy(context) == rgnReady);
    }
}
static void incrementalPublication(void) {
    for (int flying = 0; flying < 2; ++flying) {
        Host host = {.validation = rgnCollision};
        RgnNavigationContext* context;
        RgnNavigationContextReport setup;
        REQUIRE(create(flying, &host, &limits, &context, &setup) == rgnReady);
        RgnAgentRequest* request = agent(context, &host, flying, 1);
        RgnPlan* plan = NULL;
        RgnSessionReport report;
        RgnStatus status = rgnAgentRequestOpenSession(
            request, &revisions, &requestRevision, CREDITS, &plan, &report);
        for (unsigned i = 0; i < 10000 && status == rgnPlanning; ++i)
            status = advanceSession(plan, &report);
        REQUIRE(status == rgnNoPath && plan && host.validations);
        const RgnRevision grant = {45, 1};
        RgnSessionAdmissionReport admission;
        REQUIRE(rgnSessionAdmit(plan, &grant, CREDITS, &admission) != rgnReady
                && !admission.committed);
        const RgnObservation observed = {
            .source = worldRevision, .state = initial(flying), .body = 42, .version = 1};
        RgnExecutionCommand command = {0};
        RgnExecutionReport execution;
        REQUIRE(rgnExecutionPropose(plan, &observed, .125, &command, &execution) != rgnReady
                && !command.sequence);
        REQUIRE(rgnPlanDestroy(plan) == rgnReady && rgnAgentRequestDestroy(request) == rgnReady
                && rgnNavigationContextDestroy(context) == rgnReady);
    }
}
static void incrementalCases(const char* category) {
    const uint32_t strategies[] = {rgnLpaStar, rgnDStarLite, rgnDStar};
    for (unsigned backend = 0; backend < 3; ++backend) {
        selectedRepair = rgnTestIncrementalCreate(strategies[backend]);
        REQUIRE(selectedRepair != NULL);
        if (!strcmp(category, "journeys")) {
            selectedFactory = rgnTestSearchCreate();
            REQUIRE(selectedFactory != NULL);
            journeys();
            const RgnTestSearchCounts staticCounts = rgnTestSearchCounts(selectedFactory);
            REQUIRE(staticCounts.created >= 2 && staticCounts.created == staticCounts.destroyed);
            REQUIRE(rgnTestSearchDestroy(selectedFactory) == rgnReady);
            selectedFactory = NULL;
            const RgnTestIncrementalCounts counts = rgnTestIncrementalCounts(selectedRepair);
            REQUIRE(counts.created >= 2 && counts.advanced && counts.copied >= 2);
        } else if (!strcmp(category, "ownership")) {
            ownership();
#ifdef _WIN32
            HANDLE thread = CreateThread(NULL, 0, wrongRegistryThread, NULL, 0, NULL);
            REQUIRE(thread && WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0);
            CloseHandle(thread);
#else
            pthread_t thread;
            REQUIRE(pthread_create(&thread, NULL, wrongRegistryThread, NULL) == 0
                    && pthread_join(thread, NULL) == 0);
#endif
        } else if (!strcmp(category, "contracts")) {
            const RgnNavigationRegistries integrated = {0};
            Host host = {0};
            RgnNavigationContext* context;
            RgnNavigationContextReport created;
            REQUIRE(rgnNavigationContextGroundWithRegistries(&integrated,
                                                             &ground,
                                                             &groundSource,
                                                             triangles,
                                                             2,
                                                             sample,
                                                             &host,
                                                             &limits,
                                                             &context,
                                                             &created)
                        == rgnReady
                    && context);
            REQUIRE(rgnNavigationContextDestroy(context) == rgnReady);
            epochs();
            RgnNavigationContext* invalid = (RgnNavigationContext*)(uintptr_t)1;
            RgnNavigationContextReport report;
            REQUIRE(
                rgnNavigationContextCompositionWithRegistries(NULL, NULL, NULL, &invalid, &report)
                    == rgnInvalid
                && !invalid && report.status == rgnInvalid && !report.work);
        } else if (!strcmp(category, "resources")) {
            resources();
            incrementalBudget();
        } else if (!strcmp(category, "publication")) {
            incrementalPublication();
        } else
            REQUIRE(0);
        const RgnTestIncrementalCounts counts = rgnTestIncrementalCounts(selectedRepair);
        REQUIRE(counts.created == counts.destroyed);
        REQUIRE(rgnTestIncrementalDestroy(selectedRepair) == rgnReady);
        selectedRepair = NULL;
    }
}
int main(int argc, char** argv) {
    REQUIRE(argc == 2);
    if (!strcmp(argv[1], "geometry")) {
        resourceContexts = 1;
        journeys();
        selectedFactory = rgnTestSearchCreate();
        REQUIRE(selectedFactory != NULL);
        journeys();
        REQUIRE(rgnTestSearchDestroy(selectedFactory) == rgnReady);
        selectedFactory = NULL;
        return 0;
    }
    if (!strcmp(argv[1], "repair-layers")) {
        selectedFactory = rgnTestSearchCreate();
        selectedRepair = rgnTestIncrementalCreate(rgnLpaStar);
        REQUIRE(selectedFactory && selectedRepair);
        for (selectedRepairLayer = 0; selectedRepairLayer < 3; ++selectedRepairLayer) {
            journeys();
            epochs();
            incrementalPublication();
        }
        const RgnTestIncrementalCounts counts = rgnTestIncrementalCounts(selectedRepair);
        REQUIRE(counts.common >= 2 && counts.profile >= 2 && counts.request >= 2
                && counts.created == counts.destroyed);
        REQUIRE(rgnTestIncrementalDestroy(selectedRepair) == rgnReady);
        REQUIRE(rgnTestSearchDestroy(selectedFactory) == rgnReady);
        return 0;
    }
    if (!strncmp(argv[1], "incremental-", 12)) {
        incrementalCases(argv[1] + 12);
        return 0;
    }
    if (!strncmp(argv[1], "registry-", 9)) {
        registeredCases(argv[1] + 9);
        return 0;
    }
    if (!strncmp(argv[1], "stop-", 5)) {
        const char* categories[] = {"proof", "ownership", "journeys", "resources", "epochs"};
        int found = 0;
        for (int category = 0; category < 5; ++category)
            if (!strcmp(argv[1] + 5, categories[category])) {
                stopCases(category);
                found = 1;
            }
        REQUIRE(found);
        return 0;
    }
    const char* orientedCategories[] = {"values", "ownership", "resources", "journeys", "epochs"};
    for (int category = 0; category < 5; ++category)
        if (!strcmp(argv[1], orientedCategories[category]))
            orientedCases(category);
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
