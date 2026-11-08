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
    uint32_t blocked, missingPort, overspend;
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
    require(target == from + 1 && action == firstAction + 2 * from + 1,
            "lookup receives the selected parallel action");
    if (topology->missingPort)
        return rgnMissingData;
    *output = (RgnRegionalPort){.departure = 1,
                                .arrival = 2,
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
    puts("regional C: two strategies, parallel ports, copy, lookup and revision refusals");
}
