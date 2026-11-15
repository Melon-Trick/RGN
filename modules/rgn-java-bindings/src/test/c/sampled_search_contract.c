// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <stdio.h>
#include <string.h>

typedef struct Host {
    RgnStatus direct;
    int validations;
} Host;

static const RgnState states[] = {{.position = {0, 0, 0}},
                                  {.position = {1, 2, 1}, .velocity = {1, 0, 0}, .hostState = 1},
                                  {.position = {3, 2, 1}, .velocity = {1, 0, 0}, .hostState = 2},
                                  {.position = {4, 0, 0}, .hostState = 3}};
static const RgnRevision world = {1, 1}, grant = {9, 1};

static RgnStatus validate(void* user,
                          uint64_t body,
                          const RgnPhase* phase,
                          const RgnBounds* bounds,
                          uint64_t trajectoryToken,
                          uint64_t available,
                          uint64_t* work) {
    Host* host = user;
    if (body != 42 || phase->contact != rgnEndpointSupport || phase->model.revision != 1
        || phase->initial.hasSupport || phase->terminal.hasSupport)
        return rgnCallbackFailure;
    if (!available)
        return rgnWorkLimit;
    ++host->validations;
    *work = 1;
    return bounds->minimum.x < 2 && bounds->maximum.x > 2 && bounds->minimum.y < 1 ? host->direct
                                                                                   : rgnReady;
}

static RgnGroundInput settings(void) {
    return (RgnGroundInput){.world = world,
                            .request = {2, 1},
                            .initial = states[0],
                            .terminal = states[3],
                            .body = 42,
                            .strategy = rgnDijkstra,
                            .maximumStep = 1,
                            .work = 4096,
                            .inputBytes = 32768,
                            .sourceStates = 4,
                            .sourceBytes = 4096,
                            .searchStates = 16,
                            .queueEntries = 32,
                            .searchBytes = 16384,
                            .pathBytes = 4096,
                            .checkBytes = 4096,
                            .sequencePhases = 4,
                            .sequenceScratchBytes = 4096,
                            .sequenceBytes = 4096,
                            .samplingBytes = 4096,
                            .movementChoices = 4};
}

static RgnStatus
open(const RgnGroundInput* input, Host* host, int corrupt, RgnPlan** plan, RgnPlanReport* report) {
    RgnSampledNode nodes[] = {
        {states[0], 0, 2}, {states[1], 2, 1}, {states[2], 3, 1}, {states[3], 4, 0}};
    RgnSampledEdge edges[] = {{3, 0}, {1, 1}, {2, 2}, {3, 3}};
    RgnSampledMove moves[] = {{{3, 1}, states[0], 0, 1, 4096, 1, 0, rgnEndpointSupport},
                              {{4, 1}, states[0], 1, 1, 4096, 2, 0, rgnEndpointSupport},
                              {{5, 1}, states[1], 2, 1, 4096, 2, 0, rgnEndpointSupport},
                              {{6, 1}, states[2], 3, 1, 4096, 2, 0, rgnEndpointSupport}};
    RgnSampledStep steps[] = {{states[3], {{0, 0, 0}, {4, 0, 0}}},
                              {states[1], {{0, 0, 0}, {1, 2, 1}}},
                              {states[2], {{1, 2, 1}, {3, 2, 1}}},
                              {states[3], {{3, 0, 0}, {4, 2, 1}}}};
    const RgnGroundHost callbacks = {.validate = validate, .user = host};
    if (corrupt == 1)
        nodes[1].firstEdge = UINT64_MAX;
    if (corrupt == 2)
        edges[1].target = UINT64_MAX;
    if (corrupt == 3)
        steps[1].terminal.velocity.x = 0;
    if (corrupt == 5)
        nodes[1].state.reserved = 1;
    if (corrupt == 6)
        nodes[1].state.hasSupport = 2;
    return rgnOpenSampledSearch(input,
                                nodes,
                                4,
                                0,
                                3,
                                edges,
                                corrupt == 4 ? UINT64_MAX : 4,
                                moves,
                                4,
                                steps,
                                4,
                                &callbacks,
                                plan,
                                report);
}

static RgnStatus advance(RgnPlan* plan, RgnPlanReport* report) {
    for (int slice = 0; slice < 8 && report->status == rgnPlanning; ++slice)
        rgnPlanAdvance(plan, 1, report);
    return report->status;
}

static int apply(RgnPlan* plan,
                 RgnObservation* observed,
                 uint32_t kind,
                 const RgnState* destination,
                 int final,
                 RgnExecutionReport* report) {
    RgnExecutionCommand command;
    if (rgnExecutionPropose(plan, observed, 1, &command, report) != rgnReady
        || command.kind != kind)
        return 0;
    ++observed->version;
    if (kind == rgnCommandBegin) {
        observed->owner = grant;
        observed->hasOwner = 1;
    } else if (kind == rgnCommandAdvance) {
        if (command.releasesAtPhaseEnd != final)
            return 0;
        observed->time += 1;
        observed->state = *destination;
        observed->hasOwner = !final;
    }
    const RgnExecutionReceipt receipt = {.observation = *observed,
                                         .execution = grant,
                                         .sequence = command.sequence,
                                         .disposition = rgnReceiptApplied,
                                         .hasObservation = 1};
    return rgnExecutionAcknowledge(plan, &receipt, report) == rgnReady;
}

static int route(void) {
    const RgnGroundInput input = settings();
    Host host = {.direct = rgnCollision};
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    if (open(&input, &host, 0, &plan, &report) != rgnPlanning || !plan || host.validations
        || advance(plan, &report) != rgnReady || report.phases != 3 || report.cost != 6
        || report.duration != 3 || host.validations < 7)
        return 0;
    for (uint64_t index = 0; index < 3; ++index) {
        RgnPhase phase;
        if (rgnPlanPhase(plan, index, &phase) != rgnReady || phase.model.identity != index + 4
            || phase.initial.hostState != index || phase.terminal.hostState != index + 1
            || phase.terminal.velocity.x != states[index + 1].velocity.x)
            return 0;
    }
    RgnExecutionReport execution;
    RgnObservation observed = {.source = world, .state = states[0], .body = 42, .version = 1};
    if (rgnExecutionAdmit(plan, &grant, &execution) != rgnReady
        || !apply(plan, &observed, rgnCommandBegin, NULL, 0, &execution))
        return 0;
    for (uint64_t index = 0; index < 3; ++index) {
        if (index && !apply(plan, &observed, rgnCommandTransition, NULL, 0, &execution))
            return 0;
        if (!apply(plan, &observed, rgnCommandAdvance, &states[index + 1], index == 2, &execution))
            return 0;
    }
    return execution.phase == rgnExecCompleted && execution.hasArrival
           && rgnPlanDestroy(plan) == rgnReady;
}

static int refusals(void) {
    const RgnGroundInput input = settings();
    Host host = {.direct = rgnMissingData};
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    const int corruptions[] = {1, 2, 3, 5, 6};
    for (unsigned index = 0; index < sizeof(corruptions) / sizeof(corruptions[0]); ++index) {
        const int corrupt = corruptions[index];
        if (open(&input, &host, corrupt, &plan, &report) != rgnInvalid || plan || host.validations)
            return 0;
    }
    RgnExecutionReport execution;
    return open(&input, &host, 0, &plan, &report) == rgnPlanning && plan
           && advance(plan, &report) == rgnMissingData && report.phases == 0
           && rgnExecutionAdmit(plan, &grant, &execution) != rgnReady
           && rgnPlanDestroy(plan) == rgnReady;
}

static int resources(void) {
    RgnGroundInput input = settings();
    Host host = {0};
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    if (open(&input, &host, 4, &plan, &report) != rgnMemoryLimit || plan || host.validations)
        return 0;
    input.sourceBytes = 1;
    if (open(&input, &host, 0, &plan, &report) != rgnMemoryLimit || plan || host.validations)
        return 0;
    input = settings();
    input.work = 1;
    return open(&input, &host, 0, &plan, &report) == rgnWorkLimit && !plan && !host.validations;
}

int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    const int passed = strcmp(argv[1], "route") == 0       ? route()
                       : strcmp(argv[1], "refusals") == 0  ? refusals()
                       : strcmp(argv[1], "resources") == 0 ? resources()
                                                           : 0;
    if (!passed)
        fprintf(stderr, "sampled search contract: %s failed\n", argv[1]);
    return passed ? 0 : 1;
}
