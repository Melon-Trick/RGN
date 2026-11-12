// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <stdio.h>
#include <stdlib.h>

enum {
    regions = 12,
    firstAction = 90
};

typedef struct Topology {
    uint64_t anchorCalls, portCalls;
    uint32_t blocked, missingPort, overspend, physical, nativeEntry, repair;
} Topology;

static void require(int condition, const char* detail) {
    if (!condition) {
        fprintf(stderr, "%s\n", detail);
        exit(1);
    }
}

static RgnStatus
evaluate(void* user, uint64_t state, double* heuristic, uint64_t available, uint64_t* work) {
    const Topology* topology = user;
    require(rgnRegionalRouteDestroy(NULL) == rgnReentrant, "query callback guard");
    *work = topology->overspend ? available + 1 : 1;
    if (state >= regions)
        return rgnMissingData;
    *heuristic = (double)(regions - 1 - state);
    return rgnReady;
}

static RgnStatus expand(void* user,
                        uint64_t state,
                        RgnRegionalRouteEdge* edges,
                        uint64_t capacity,
                        uint64_t* count,
                        uint64_t available,
                        uint64_t* work) {
    const Topology* topology = user;
    (void)available;
    *work = 1;
    *count = 0;
    if (topology->blocked)
        return rgnReady;
    if (capacity < 2)
        return rgnMemoryLimit;
    edges[0] = (RgnRegionalRouteEdge){state + 1, firstAction + 2 * state, 3, 1, 0};
    edges[1] = (RgnRegionalRouteEdge){state + 1, firstAction + 2 * state + 1, 1, 0, 0};
    *count = 2;
    return rgnReady;
}

static RgnStatus
anchor(void* user, uint64_t state, RgnRegionalAnchor* output, uint64_t available, uint64_t* work) {
    Topology* topology = user;
    (void)available;
    ++topology->anchorCalls;
    *work = 1;
    *output = (RgnRegionalAnchor){{100 + state, 1}, 0};
    return rgnReady;
}

static RgnStatus port(void* user,
                      uint64_t from,
                      uint64_t target,
                      uint64_t action,
                      RgnRegionalPort* output,
                      uint64_t available,
                      uint64_t* work) {
    Topology* topology = user;
    (void)available;
    ++topology->portCalls;
    *work = 1;
    const uint64_t preferred = firstAction + 2 * from + 1;
    require(target == from + 1
                && (action == preferred || (topology->repair && action + 1 == preferred)),
            "lookup receives the selected parallel action");
    if (topology->missingPort)
        return rgnMissingData;
    *output = (RgnRegionalPort){.departure = 1,
                                .arrival = topology->physical ? 1 : 2,
                                .present = 1,
                                .move = {.model = {action, 1},
                                         .speed = 2,
                                         .acceleration = 4,
                                         .range = 4,
                                         .maximumDuration = 2,
                                         .duration = 2,
                                         .metric = rgnSpatial,
                                         .contact = rgnEndpointSupport,
                                         .endpoints = rgnSupportAny}};
    if (topology->nativeEntry)
        output->arrival = 0;
    if (topology->repair && action == preferred)
        output->move.range = .125;
    return rgnReady;
}

static RgnRegionalRouteInput settings(uint32_t strategy) {
    return (RgnRegionalRouteInput){.topology = {3, 1},
                                   .goal = regions - 1,
                                   .body = 4,
                                   .work = 4096,
                                   .maximumStates = 32,
                                   .maximumQueuedEntries = 32,
                                   .maximumSearchBytes = 1 << 18,
                                   .maximumEdgesPerExpansion = 2,
                                   .maximumEdgeBytes = 2 * sizeof(RgnRegionalRouteEdge),
                                   .maximumPathBytes = 4096,
                                   .strategy = strategy,
                                   .complete = 1};
}

static RgnStatus finish(RgnRegionalRoute* route, RgnStatus status, RgnRegionalRouteReport* report) {
    for (unsigned step = 0; status == rgnPlanning && step < 32; ++step)
        status = rgnRegionalRouteAdvance(route, 1, report);
    return status;
}

static void journey(uint32_t strategy) {
    Topology topology = {0};
    const RgnRegionalRouteHost host = {evaluate, expand, anchor, port, &topology};
    const RgnRegionalRouteInput input = settings(strategy);
    RgnRegionalRouteReport report;
    RgnRegionalRoute* route = NULL;
    RgnStatus status = rgnRegionalRouteOpen(&input, &host, &route, &report);
    require(route && finish(route, status, &report) == rgnReady && report.pathSteps == regions
                && report.cost == regions - 1 && report.peakSearchBytes <= input.maximumSearchBytes,
            "native search selects the cheaper parallel ports");
    require(!topology.anchorCalls && !topology.portCalls, "search consults topology only");
    RgnSessionPathStep path[regions] = {{.state = UINT64_MAX}};
    require(rgnRegionalRouteCopy(route, path, regions - 1, &report) == rgnMemoryLimit
                && path[0].state == UINT64_MAX,
            "short path copy has no writes");
    require(rgnRegionalRouteCopy(route, path, regions, &report) == rgnReady && !path[0].hasAction
                && path[1].hasAction && path[1].action == firstAction + 1,
            "complete guide keeps its selected action");
    RgnRegionalRouteStep selected;
    const RgnRevision window = {50, 1};
    require(rgnRegionalRouteResolve(route, 4, &window, 0, &selected, &report) == rgnReady
                && selected.initial.region.identity == 104
                && selected.terminal.region.identity == 105 && selected.hasPort
                && selected.model.identity == firstAction + 9
                && selected.window.identity == window.identity && topology.anchorCalls == 2
                && topology.portCalls == 1,
            "lookup resolves only the selected step");
    const RgnRevision newer = {3, 2};
    require(rgnRegionalRoutePublishRevision(route, &newer) == rgnReady
                && rgnRegionalRouteResolve(route, 4, &window, 0, &selected, &report) == rgnStale
                && topology.anchorCalls == 2 && !selected.hasPort,
            "publishing a revision invalidates cached IDs before callbacks");
    require(rgnRegionalRouteDestroy(route) == rgnReady, "destroy the owner");
}

static void refusal(RgnRegionalRouteInput input, Topology topology, RgnStatus expected) {
    const RgnRegionalRouteHost host = {evaluate, expand, anchor, port, &topology};
    RgnRegionalRoute* route = NULL;
    RgnRegionalRouteReport report;
    const RgnStatus status = rgnRegionalRouteOpen(&input, &host, &route, &report);
    require(finish(route, status, &report) == expected && !topology.anchorCalls
                && !topology.portCalls,
            "search distinguishes explicit refusal from complete exhaustion");
    if (route)
        require(rgnRegionalRouteDestroy(route) == rgnReady, "destroy the refused route");
}

typedef struct Detail {
    RgnRegionalLocalNode nodes[2];
    RgnRegionalLocalEdge edges[2];
    uint64_t first, calls;
    RgnStatus failure;
} Detail;

static RgnStatus load(void* user,
                      const RgnRevision* region,
                      RgnRegionalLocalView* output,
                      uint64_t bytes,
                      uint64_t available,
                      uint64_t* work) {
    Detail* detail = user;
    (void)bytes;
    (void)available;
    require(region->identity == detail->first + detail->calls++ && region->revision == 1,
            "load exactly the selected region revisions in order");
    require(rgnRegionalRouteDestroy(NULL) == rgnReentrant, "load callback guard");
    *work = 1;
    if (detail->failure == rgnMissingData)
        return rgnMissingData;
    const double x = (double)region->identity;
    const RgnMove model = {.model = {region->identity, 1},
                           .speed = 2,
                           .acceleration = 4,
                           .range = 4,
                           .maximumDuration = 2,
                           .duration = 2,
                           .metric = rgnSpatial,
                           .contact = rgnEndpointSupport};
    detail->nodes[0] = (RgnRegionalLocalNode){.state.position = {x, 0, 0}, .edgeCount = 1};
    detail->nodes[1] =
        (RgnRegionalLocalNode){.state.position = {x + .25, 0, 0}, .firstEdge = 1, .edgeCount = 1};
    detail->edges[0] = (RgnRegionalLocalEdge){1, model};
    detail->edges[1] = (RgnRegionalLocalEdge){0, model};
    *output = (RgnRegionalLocalView){.region = *region,
                                     .bounds = {{x - .5, -1, -1}, {x + .5, 1, 1}},
                                     .nodes = detail->nodes,
                                     .edges = detail->edges,
                                     .nodeCount = 2,
                                     .edgeCount = 2,
                                     .complete = 1};
    if (detail->failure == rgnStale)
        ++output->region.revision;
    return rgnReady;
}

static RgnStatus validate(void* user,
                          uint64_t body,
                          const RgnPhase* phase,
                          const RgnBounds* bounds,
                          uint64_t trajectoryToken,
                          uint64_t available,
                          uint64_t* work) {
    (void)user;
    (void)phase;
    (void)bounds;
    (void)available;
    require(body == 4, "physical plan uses the guide body");
    *work = 1;
    return rgnReady;
}

static RgnRegionalPlanInput physicalSettings(void) {
    return (RgnRegionalPlanInput){.world = {49, 1},
                                  .window = {50, 1},
                                  .maximumStep = .25,
                                  .positionError = .001,
                                  .velocityError = .001,
                                  .timeError = .001,
                                  .work = 100000,
                                  .maximumTransferBytes = 4096,
                                  .maximumLoadBytes = 4096,
                                  .searchStates = 32,
                                  .queueEntries = 32,
                                  .searchBytes = 65536,
                                  .pathBytes = 4096,
                                  .checkBytes = 4096,
                                  .sequencePhases = 8,
                                  .sequenceScratchBytes = 65536,
                                  .sequenceBytes = 65536,
                                  .samplingBytes = 4096,
                                  .strategy = rgnAStar};
}

static void physical(void) {
    Topology topology = {.physical = 1};
    const RgnRegionalRouteHost host = {evaluate, expand, anchor, port, &topology};
    const RgnRegionalRouteInput input = settings(rgnDijkstra);
    RgnRegionalRouteReport guide;
    RgnRegionalRoute* route = NULL;
    const RgnStatus opened = rgnRegionalRouteOpen(&input, &host, &route, &guide);
    require(route && finish(route, opened, &guide) == rgnReady, "guide for physical step");
    RgnRegionalPlanInput physical = physicalSettings();
    const RgnGroundHost world = {.validate = validate};
    Detail detail = {.first = 104};
    RgnRegionalPlanReport result;
    RgnPlan* plan = NULL;
    RgnStatus status =
        rgnRegionalRouteRefine(route, 4, &physical, load, &detail, &world, &plan, &result);
    require((status == rgnPlanning || status == rgnReady) && plan && detail.calls == 2
                && !result.finalStep && result.detailResidentBytes > 0
                && result.detailResidentBytes <= result.detailPeakBytes
                && result.detailPeakBytes <= physical.maximumLoadBytes,
            "one bounded native window and no global arrival");
    const uint64_t detailPeak = result.detailPeakBytes;
    RgnPlanReport planReport;
    RgnPlan* final = NULL;
    detail = (Detail){.first = 110};
    const RgnStatus last =
        rgnRegionalRouteRefine(route, 10, &physical, load, &detail, &world, &final, &result);
    require((last == rgnPlanning || last == rgnReady) && final && detail.calls == 2
                && result.finalStep && detailPeak == result.detailPeakBytes,
            "detail peak is independent of the selected region index");
    require(rgnPlanDestroy(final) == rgnReady, "release final step");
    detail = (Detail){.first = 104, .failure = rgnMissingData};
    require(rgnRegionalRouteRefine(route, 4, &physical, load, &detail, &world, &final, &result)
                    == rgnMissingData
                && !final && detail.calls == 1,
            "missing detail stops after first load");
    detail = (Detail){.first = 104, .failure = rgnStale};
    require(rgnRegionalRouteRefine(route, 4, &physical, load, &detail, &world, &final, &result)
                    == rgnStale
                && !final && detail.calls == 1,
            "stale detail stops after first load");
    physical.maximumLoadBytes = 0;
    detail = (Detail){.first = 104};
    require(rgnRegionalRouteRefine(route, 4, &physical, load, &detail, &world, &final, &result)
                    == rgnMemoryLimit
                && !final && detail.calls == 1,
            "window memory limit is explicit");
    require(rgnRegionalRouteDestroy(route) == rgnReady, "release guide before plan search");
    for (unsigned step = 0; status == rgnPlanning && step < 32; ++step)
        status = rgnPlanAdvance(plan, 1, &planReport);
    require(status == rgnReady && rgnPlanAdvance(plan, 0, &planReport) == rgnReady
                && planReport.phases == 3,
            "owned plan keeps both local edges and the port after guide and transfer expire");
    require(rgnPlanDestroy(plan) == rgnReady, "destroy the physical plan");
}

static RgnPlan* prepareInWorld(RgnRegionalRoute* route,
                               RgnRegionalWorld* world,
                               uint64_t index,
                               uint64_t* detailBytes) {
    RgnRegionalPlanInput input = physicalSettings();
    input.window.revision = index + 1;
    Detail detail = {.first = 100 + index};
    RgnRegionalPlanReport report;
    RgnPlan* plan = NULL;
    RgnStatus status =
        rgnRegionalRouteRefineInWorld(route, index, &input, load, &detail, world, &plan, &report);
    require(plan && detail.calls == 2, "shared world plan owns one window");
    for (unsigned step = 0; status == rgnPlanning && step < 32; ++step)
        status = rgnPlanAdvance(plan, 1, &report.plan);
    require(status == rgnReady, "prepare shared world plan");
    *detailBytes = report.detailResidentBytes;
    return plan;
}

static void continuation(void) {
    Topology topology = {.physical = 1};
    const RgnRegionalRouteHost host = {evaluate, expand, anchor, port, &topology};
    const RgnGroundHost validator = {.validate = validate};
    const RgnRegionalRouteInput input = settings(rgnDijkstra);
    RgnRegionalRoute* route = NULL;
    RgnRegionalRouteReport guide;
    const RgnStatus opened = rgnRegionalRouteOpen(&input, &host, &route, &guide);
    require(route && finish(route, opened, &guide) == rgnReady, "guide for continuation");
    const RgnRegionalPlanInput physical = physicalSettings();
    RgnRegionalWorld* world = NULL;
    RgnRegionalWorld* distinct = NULL;
    require(rgnRegionalWorldCreate(&physical.world, &physical.gravity, &validator, &world)
                    == rgnReady
                && rgnRegionalWorldCreate(&physical.world, &physical.gravity, &validator, &distinct)
                       == rgnReady,
            "two worlds with the same revision remain distinct owners");
    uint64_t currentBytes, nextBytes;
    RgnPlan* current = prepareInWorld(route, world, 4, &currentBytes);
    RgnPlan* other = prepareInWorld(route, distinct, 5, &nextBytes);
    RgnPlan* next = prepareInWorld(route, world, 5, &nextBytes);
    require(rgnRegionalRouteDestroy(route) == rgnReady
                && rgnRegionalWorldDestroy(world) == rgnAuthorityUnresolved,
            "world stays borrowed after guide destruction");
    const RgnRevision execution = {52, 1}, permit = {53, 1};
    RgnExecutionReport active;
    require(rgnExecutionAdmit(current, &execution, &active) == rgnReady,
            "admit original authority");
    const uint64_t limit = currentBytes + nextBytes;
    require(rgnRegionalExecutionStage(current, other, &permit, limit) == rgnInvalid
                && rgnPlanDestroy(other) == rgnReady
                && rgnRegionalWorldDestroy(distinct) == rgnReady,
            "equal revision cannot substitute for shared world identity");
    RgnPlanReport stillPrepared;
    require(rgnRegionalExecutionStage(current, next, &permit, limit - 1) == rgnMemoryLimit
                && rgnPlanAdvance(next, 0, &stillPrepared) == rgnReady,
            "short shared quota does not consume successor");
    uint64_t retained;
    require(rgnRegionalExecutionStage(current, next, &permit, limit) == rgnReady
                && rgnPlanAdvance(next, 0, &stillPrepared) == rgnInvalid
                && rgnPlanDestroy(next) == rgnReady
                && rgnRegionalExecutionResidentBytes(current, &retained) == rgnReady
                && retained == limit,
            "successful transfer leaves only a destructible handle and retains both windows");
    RgnRegionalExecutionFrontier frontier = {.recoveryNeeded = 1};
    require(rgnRegionalExecutionFrontier(current, &frontier) == rgnAbsent
                && !frontier.recoveryNeeded,
            "staging alone does not publish a settled frontier");
    const RgnObservation initial = {
        .body = 4, .source = {49, 1}, .version = 1, .state.position = {104, 0, 0}};
    const RgnRevision renewed = {53, 2};
    RgnExecutionCommand command = {.sequence = 1};
    require(rgnRegionalExecutionProposeContinuation(current, &initial, &renewed, &command, &active)
                    == rgnReady
                && !command.sequence && active.event == rgnEventIgnored,
            "early renewal issues no command");
    const uint64_t work = active.work;
    require(rgnRegionalExecutionProposeContinuation(current, &initial, &renewed, &command, &active)
                    == rgnReady
                && active.work == work,
            "early renewal spends no execution work");
    RgnRegionalStopped stopped;
    const RgnRegionalStoppedInput departure = {.previous = current, .observation = initial};
    Detail unused = {0};
    RgnRegionalPlanReport refused;
    RgnPlan* resumed = NULL;
    require(rgnRegionalExecutionStopped(current, &stopped) == rgnAbsent
                && rgnRegionalRouteRefineFromStop(
                       NULL, &physical, load, &unused, world, &departure, &resumed, &refused)
                       == rgnAuthorityUnresolved
                && !resumed && !unused.calls,
            "a plan without a confirmed stop cannot load a regional departure");
    require(rgnExecutionPropose(current, &initial, .25, &command, &active) == rgnReady
                && command.kind == rgnCommandBegin && command.sequence,
            "begin before observing a release");
    RgnObservation observed = initial;
    observed.owner = execution;
    observed.hasOwner = 1;
    ++observed.version;
    RgnExecutionReceipt receipt = {.observation = observed,
                                   .execution = execution,
                                   .sequence = command.sequence,
                                   .disposition = rgnReceiptApplied,
                                   .hasObservation = 1,
                                   .regionalRevision = command.regionalRevision};
    require(rgnExecutionAcknowledge(current, &receipt, &active) == rgnReady
                && active.phase == rgnExecActive
                && rgnExecutionInterrupt(current, &active) == rgnReady
                && rgnExecutionPropose(current, &observed, .25, &command, &active) == rgnReady
                && command.kind == rgnCommandInterrupt && command.sequence
                && rgnRegionalExecutionStopped(current, &stopped) == rgnAbsent,
            "a pending interruption does not prove a stop");
    observed.owner = (RgnRevision){0};
    observed.hasOwner = 0;
    ++observed.version;
    receipt.observation = observed;
    receipt.sequence = command.sequence;
    receipt.regionalRevision = command.regionalRevision;
    require(rgnExecutionAcknowledge(current, &receipt, &active) == rgnReady
                && active.phase == rgnExecInterrupted
                && rgnRegionalExecutionStopped(current, &stopped) == rgnReady
                && stopped.observation.version == observed.version && stopped.topologyIdentity == 3
                && stopped.destination == regions - 1 && !stopped.observation.hasOwner
                && rgnRegionalExecutionResidentBytes(current, &retained) == rgnReady && !retained,
            "the observed stop keeps its destination after releasing both windows");
    require(rgnPlanDestroy(current) == rgnReady && rgnRegionalWorldDestroy(world) == rgnReady,
            "world releases after all plans and their windows");
}

typedef struct NativeDetail {
    uint64_t first, loads, samples;
    uint32_t ground;
    RgnStatus failure;
    RgnRegionalGroundView groundView;
    RgnRegionalVolumeView volumeView;
} NativeDetail;

static RgnStatus sampleGround(void* user,
                              uint32_t polygon,
                              const RgnVec3* point,
                              RgnState* state,
                              uint64_t available,
                              uint64_t* work) {
    NativeDetail* detail = user;
    (void)polygon;
    (void)available;
    ++detail->samples;
    *work = 1;
    *state = (RgnState){.position = {point->x, .5, point->z}, .support = 7, .hasSupport = 1};
    return rgnReady;
}

static RgnStatus classifyVolume(
    void* user, const RgnBounds* bounds, uint32_t* kind, uint64_t available, uint64_t* work) {
    NativeDetail* detail = user;
    (void)bounds;
    (void)available;
    ++detail->samples;
    *work = 1;
    *kind = rgnVolumeFree;
    return detail->failure == rgnMissingData ? rgnMissingData : rgnReady;
}

static RgnStatus loadGeometry(void* user,
                              const RgnRevision* region,
                              RgnRegionalNativeView* output,
                              uint64_t bytes,
                              uint64_t available,
                              uint64_t* work) {
    NativeDetail* detail = user;
    (void)bytes;
    (void)available;
    require(region->identity == detail->first + detail->loads++,
            "only the two selected native regions load");
    *work = 1;
    const double x = 2 * (double)(region->identity - 100);
    *output = (RgnRegionalNativeView){
        .region = *region, .bounds = {{x, 0, 0}, {x + 2, 2, 2}}, .translation = {x, 0, 0}};
    if (detail->failure == rgnStale)
        ++output->region.revision;
    static const RgnTriangle floor[] = {{{0, 0, 0}, {0, 0, 2}, {2, 0, 0}},
                                        {{2, 0, 0}, {0, 0, 2}, {2, 0, 2}}};
    static const RgnGroundInput mesh = {.localBounds = {{-.5, -1, -.5}, {2.5, 2, 2.5}},
                                        .up = rgnPositiveY,
                                        .cellSize = .25,
                                        .cellHeight = .125,
                                        .bodyHeight = 1,
                                        .bodyRadius = .125,
                                        .climb = .25,
                                        .inputError = .00001,
                                        .slopeDegrees = 45,
                                        .contourErrorCells = 1.3F,
                                        .edgeLengthCells = 12,
                                        .verticesPerPolygon = 6,
                                        .edgeSpacing = 1,
                                        .projectionDistance = 1,
                                        .meshTemporaryBytes = 1 << 20,
                                        .meshRetainedBytes = 1 << 20,
                                        .meshCells = 4096,
                                        .sourceStates = 1024,
                                        .sourceBytes = 1 << 20,
                                        .movementChoices = 1};
    static const RgnState anchors[] = {{.position = {.5, .5, .5}, .support = 7, .hasSupport = 1},
                                       {.position = {1.5, .5, .5}, .support = 7, .hasSupport = 1}};
    static const RgnMove groundMove = {.model = {80, 1},
                                       .speed = 2,
                                       .acceleration = 4,
                                       .range = 4,
                                       .maximumDuration = 2,
                                       .generationDistance = 2,
                                       .duration = 2,
                                       .costPerSecond = 1,
                                       .metric = rgnSpatial,
                                       .contact = rgnContinuousSupport,
                                       .endpoints = rgnSupportRequired};
    static const RgnVolumeVariant variant = {0};
    static const RgnVolumeMove volumeMove = {.movement = {.model = {81, 1},
                                                          .speed = 2,
                                                          .acceleration = 4,
                                                          .range = 4,
                                                          .maximumDuration = 2,
                                                          .generationDistance = 2,
                                                          .duration = 2,
                                                          .costPerSecond = 1,
                                                          .metric = rgnSpatial,
                                                          .contact = rgnEndpointSupport},
                                             .maximumControlAcceleration = 8};
    if (detail->ground) {
        detail->groundView = (RgnRegionalGroundView){
            &mesh, floor, anchors, &groundMove, 2, 2, 1, sampleGround, detail};
        output->ground = &detail->groundView;
    } else {
        detail->volumeView =
            (RgnRegionalVolumeView){.geometry = {.localBounds = {{0, 0, 0}, {2, 2, 2}},
                                                 .maximumDepth = 2,
                                                 .temporaryBytes = 1 << 20,
                                                 .retainedBytes = 1 << 20,
                                                 .cells = 4096,
                                                 .sourceBytes = 1 << 20,
                                                 .sourceScratchBytes = 1 << 16,
                                                 .proposalsPerState = 128},
                                    .entry.position = {.5, .5, .5},
                                    .exit.position = {1.5, .5, .5},
                                    .variants = &variant,
                                    .moves = &volumeMove,
                                    .variantCount = 1,
                                    .moveCount = 1,
                                    .classify = classifyVolume,
                                    .user = detail};
        output->volume = &detail->volumeView;
    }
    return rgnReady;
}

static void nativeGeometry(uint32_t ground) {
    Topology topology = {.nativeEntry = 1};
    const RgnRegionalRouteHost host = {evaluate, expand, anchor, port, &topology};
    const RgnRegionalRouteInput input = settings(rgnDijkstra);
    RgnRegionalRoute* route = NULL;
    RgnRegionalRouteReport guide;
    const RgnStatus opened = rgnRegionalRouteOpen(&input, &host, &route, &guide);
    require(route && finish(route, opened, &guide) == rgnReady, "guide for native detail");
    RgnRegionalPlanInput physical = physicalSettings();
    physical.maximumLoadBytes = 1 << 21;
    physical.work = 1000000;
    physical.searchStates = 2048;
    physical.queueEntries = 2048;
    physical.searchBytes = 1 << 21;
    const RgnGroundHost validator = {.validate = validate};
    RgnRegionalWorld* world = NULL;
    require(rgnRegionalWorldCreate(&physical.world, &physical.gravity, &validator, &world)
                == rgnReady,
            "open native detail world");
    NativeDetail detail = {.first = 104, .ground = ground};
    RgnRegionalPlanReport result;
    RgnPlan* plan = NULL;
    RgnStatus status = rgnRegionalRouteRefineGeometry(
        route, 4, &physical, loadGeometry, &detail, world, &plan, &result);
    if (!plan)
        fprintf(stderr,
                "native detail open %u status=%u work=%llu bytes=%llu\n",
                ground,
                status,
                (unsigned long long)result.plan.work,
                (unsigned long long)result.detailPeakBytes);
    require(plan && detail.loads == 2 && detail.samples > 0 && result.detailResidentBytes > 0
                && result.detailPeakBytes <= physical.maximumLoadBytes,
            "prepare native geometry under window quota");
    const uint64_t samples = detail.samples;
    for (unsigned i = 0; status == rgnPlanning && i < 2048; ++i)
        status = rgnPlanAdvance(plan, 1, &result.plan);
    if (status != rgnReady)
        fprintf(stderr, "native detail search %u status=%u\n", ground, status);
    RgnPhase first;
    require(status == rgnReady && detail.samples == samples
                && rgnPlanPhase(plan, 0, &first) == rgnReady && first.initial.position.x == 8.5,
            "native plan uses transformed anchors without borrowed callbacks");
    require(rgnPlanDestroy(plan) == rgnReady, "close native geometry plan");
    detail = (NativeDetail){.first = 104, .ground = ground, .failure = rgnStale};
    require(rgnRegionalRouteRefineGeometry(
                route, 4, &physical, loadGeometry, &detail, world, &plan, &result)
                    == rgnStale
                && !plan && detail.samples == 0,
            "reject stale descriptor before building");
    if (!ground) {
        detail = (NativeDetail){.first = 104, .failure = rgnMissingData};
        require(rgnRegionalRouteRefineGeometry(
                    route, 4, &physical, loadGeometry, &detail, world, &plan, &result)
                        == rgnMissingData
                    && !plan && detail.loads == 1,
                "missing volume data stops the window load");
    }
    detail = (NativeDetail){.first = 104, .ground = ground};
    physical.maximumLoadBytes = 1;
    require(rgnRegionalRouteRefineGeometry(
                route, 4, &physical, loadGeometry, &detail, world, &plan, &result)
                    == rgnMemoryLimit
                && !plan && detail.loads == 1,
            "shared window memory refusal stops after one load");
    require(rgnRegionalRouteDestroy(route) == rgnReady
                && rgnRegionalWorldDestroy(world) == rgnReady,
            "native detail failures release partial geometry");
}

static void repairPort(void) {
    Topology topology = {.physical = 1, .repair = 1};
    const RgnRegionalRouteHost host = {evaluate, expand, anchor, port, &topology};
    const RgnGroundHost validator = {.validate = validate};
    RgnRegionalRepairInput repair = {.query = {71, 1},
                                     .configuration = {72, 1},
                                     .physical = physicalSettings(),
                                     .maximumExclusions = 1,
                                     .maximumExclusionBytes = 4096};
    RgnRegionalRouteInput input = settings(rgnDijkstra);
    input.start = 4;
    input.work = repair.physical.work;
    RgnRegionalWorld* world = NULL;
    require(
        rgnRegionalWorldCreate(&repair.physical.world, &repair.physical.gravity, &validator, &world)
            == rgnReady,
        "create physical repair world");
    RgnRegionalRoute* route = NULL;
    RgnRegionalRouteReport guide;
    RgnStatus status = rgnRegionalRepairOpen(&input, &host, &repair, world, &route, &guide);
    require(route && finish(route, status, &guide) == rgnReady, "prepare repair guide");
    const uint64_t originalWork = guide.work;
    Detail detail = {.first = 104};
    RgnPlan* attempt = NULL;
    RgnRegionalPlanReport report;
    const RgnRevision window = {50, 1};
    status = rgnRegionalRepairRefine(route, 0, &window, load, NULL, &detail, &attempt, &report);
    require(attempt && detail.calls == 2 && report.route.work > originalWork,
            "refinement consumes the same route grant");
    require(rgnRegionalRouteDestroy(route) == rgnAuthorityUnresolved,
            "failed proof borrows its repair view");
    for (unsigned i = 0; status == rgnPlanning && i < 32; ++i)
        status = rgnPlanAdvance(attempt, 1, &report.plan);
    require(status == rgnNoPath && rgnRegionalRepairExclude(route, attempt, &guide) == rgnReady
                && guide.status == rgnStale && guide.work > originalWork,
            "only complete search failure excludes the selected port");
    require(rgnRegionalRepairExclude(route, attempt, &guide) == rgnStale
                && rgnPlanDestroy(attempt) == rgnReady,
            "cannot use the same proof twice");
    const uint64_t beforeRestart = guide.work;
    status = rgnRegionalRepairRestart(route, input.start, &guide);
    require(finish(route, status, &guide) == rgnReady && guide.work > beforeRestart,
            "explicit restart does not reset work");
    RgnSessionPathStep path[regions];
    require(rgnRegionalRouteCopy(route, path, regions, &guide) == rgnReady
                && path[1].action == firstAction + 2 * input.start
                && path[2].action == firstAction + 2 * (input.start + 1) + 1,
            "preserve parallel and unrelated actions");
    require(rgnRegionalRouteDestroy(route) == rgnReady
                && rgnRegionalWorldDestroy(world) == rgnReady,
            "release the repair view and world");
}

int main(void) {
    journey(rgnAStar);
    journey(rgnDijkstra);
    RgnRegionalRouteInput input = settings(rgnAStar);
    refusal(input, (Topology){.blocked = 1}, rgnNoPath);
    input.complete = 0;
    refusal(input, (Topology){.blocked = 1}, rgnMissingData);
    input.maximumEdgesPerExpansion = 1;
    refusal(input, (Topology){0}, rgnMemoryLimit);
    refusal(input, (Topology){.overspend = 1}, rgnWorkLimit);
    physical();
    continuation();
    nativeGeometry(1);
    nativeGeometry(0);
    repairPort();
    puts("regional C: exact ports, bounded windows, shared world and staged successor");
}
