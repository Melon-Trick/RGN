// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "profile_request_fixture.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void require(int condition) {
    if (!condition) {
        fputs("Movement request contract failed\n", stderr);
        exit(1);
    }
}
static RgnNavigationRequest navigation = {.revision = {203, 1}};
static RgnMovementResolutionLimits limits = {{8192, 128, 4, 64, 4, 0}, 4096, 32768};

static RgnMovementRequestReport accepted(RgnNavigationProfile* parent,
                                         const RgnMovementRequest* input,
                                         RgnNavigationProfile** child) {
    RgnMovementRequestReport report;
    require(rgnNavigationProfileResolveMovementRequest(
                parent, &navigation, input, &limits, child, &report)
            == rgnReady);
    require(*child && report.navigation.status == rgnReady
            && report.navigation.work <= limits.navigation.work
            && report.tablesPeakBytes <= limits.movementBytes);
    return report;
}
static void refused(RgnNavigationProfile* parent,
                    const RgnMovementRequest* input,
                    RgnStatus expected,
                    uint32_t issue) {
    RgnNavigationProfile* child = NULL;
    RgnMovementRequestReport report;
    require(rgnNavigationProfileResolveMovementRequest(
                parent, &navigation, input, &limits, &child, &report)
            == expected);
    require(!child && report.navigation.status == expected && report.movementIssue == issue
            && !report.configuration.hasRequest && !report.repair.hasRequest
            && !report.navigation.configuration.hasRequest);
}
int main(int argc, char** argv) {
    require(argc == 2);
    const int repair = !strcmp(argv[1], "repair");
    const RgnMovementRequestPolicy permissions = {1, 1, 1, 0};
    RgnNavigationProfile* parent = NULL;
    require(profileRoot(0, repair, &permissions, 1, &parent) == rgnReady);
    if (repair)
        navigation.repairRevision = (RgnRevision){204, 1};
    const RgnSteeringKey floor = {"floor", 5};
    RgnMovementRequest input = {0};
    RgnNavigationProfile* child = NULL;
    RgnMovementRequestReport report = accepted(parent, &input, &child);
    require(report.configuration.selected == 2 && report.configuration.sharedTable
            && report.configuration.sharedEntries == 2 && report.configuration.hasRequest
            && !report.tablesResidentBytes);
    require(rgnNavigationProfileDestroy(child) == rgnReady);
    RgnMovementObjective objective = {{3, 2}, 0, 0, -7, 0};
    RgnMovementOverride change = {floor, &objective, NULL};
    input.overrides = &change;
    input.overrideCount = 1;
    if (!strcmp(argv[1], "selection")) {
        input = (RgnMovementRequest){.hasSelection = 1, .selection = &floor, .selectionCount = 1};
        report = accepted(parent, &input, &child);
        require(report.configuration.selected == 1 && report.configuration.sharedEntries == 1
                && !report.configuration.changedEntries
                && report.configuration.selectionOrigin == rgnOriginRequest);
        require(rgnNavigationProfileDestroy(child) == rgnReady);
        input.selection = NULL;
        input.selectionCount = 0;
        report = accepted(parent, &input, &child);
        require(!report.configuration.selected && !report.configuration.sharedTable);
        require(rgnNavigationProfileDestroy(child) == rgnReady);
        const RgnSteeringKey duplicates[] = {floor, floor};
        input.selection = duplicates;
        input.selectionCount = 2;
        refused(parent, &input, rgnInvalid, rgnMovementIssueDuplicateKey);
        const RgnSteeringKey unknown = {"unknown", 7};
        input.selection = &unknown;
        input.selectionCount = 1;
        refused(parent, &input, rgnRefused, rgnMovementIssueUnknownKey);
        RgnNavigationProfile* restricted = NULL;
        require(profileRoot(0, 0, &permissions, 0, &restricted) == rgnReady);
        const RgnSteeringKey excluded = {"other", 5};
        input.selection = &excluded;
        refused(restricted, &input, rgnRefused, rgnMovementIssueUnknownKey);
        require(rgnNavigationProfileDestroy(restricted) == rgnReady);
    } else if (!strcmp(argv[1], "objective")) {
        report = accepted(parent, &input, &child);
        require(report.configuration.changedEntries == 1 && report.configuration.sharedEntries == 1
                && report.configuration.request.identity == 203);
        require(rgnNavigationProfileDestroy(child) == rgnReady);
        objective.model = (RgnRevision){3, 1};
        refused(parent, &input, rgnInvalid, rgnMovementIssueRevisionConflict);
        objective.model = (RgnRevision){4, 1};
        refused(parent, &input, rgnInvalid, rgnMovementIssueRevisionConflict);
        objective.model = (RgnRevision){3, 2};
        objective.costPerSecond = -1;
        refused(parent, &input, rgnInvalid, rgnMovementIssueInvalid);
        objective.costPerSecond = NAN;
        refused(parent, &input, rgnInvalid, rgnMovementIssueInvalid);
        objective.costPerSecond = 0;
        RgnNavigationProfile* denied = NULL;
        require(profileRoot(0, 0, NULL, 1, &denied) == rgnReady);
        refused(denied, &input, rgnRefused, rgnMovementIssueInvalid);
        require(rgnNavigationProfileDestroy(denied) == rgnReady);
    } else if (!strcmp(argv[1], "generation")) {
        double duration[] = {2, 2};
        RgnMovementGeneration generation = {4, duration, 1};
        change.objective = NULL;
        change.generation = &generation;
        report = accepted(parent, &input, &child);
        require(report.configuration.changedEntries == 1
                && report.configuration.sharedEntries == 1);
        require(rgnNavigationProfileDestroy(child) == rgnReady);
        generation.maximumDistance = 9;
        refused(parent, &input, rgnRefused, rgnMovementIssueInvalid);
        generation.maximumDistance = 4;
        generation.durationCount = 2;
        refused(parent, &input, rgnRefused, rgnMovementIssueInvalid);
        generation.durationCount = 1;
        duration[0] = 1;
        refused(parent, &input, rgnRefused, rgnMovementIssueInvalid);
        duration[0] = 0;
        refused(parent, &input, rgnInvalid, rgnMovementIssueInvalid);
        generation.durations = NULL;
        refused(parent, &input, rgnInvalid, rgnMovementIssueNone);
        RgnNavigationProfile* denied = NULL;
        require(profileRoot(0, 0, NULL, 1, &denied) == rgnReady);
        generation.durations = duration;
        duration[0] = 2;
        refused(denied, &input, rgnRefused, rgnMovementIssueInvalid);
        require(rgnNavigationProfileDestroy(denied) == rgnReady);
    } else if (!strcmp(argv[1], "resources") || repair) {
        report = accepted(parent, &input, &child);
        require(report.configuration.changedEntries == 1
                && report.configuration.sharedEntries == 1);
        if (repair) {
            require(report.navigation.hasRepair && report.repair.request.identity == 204
                    && report.repair.changedEntries == 1 && report.repair.sharedEntries == 1);
        }
        require(rgnNavigationProfileDestroy(child) == rgnReady);
        const uint64_t peak = report.tablesPeakBytes, work = report.navigation.work;
        limits.movementBytes = peak;
        report = accepted(parent, &input, &child);
        require(rgnNavigationProfileDestroy(child) == rgnReady);
        limits.movementBytes = peak - 1;
        refused(parent, &input, rgnMemoryLimit, rgnMovementIssueMemoryLimit);
        limits.movementBytes = 32768;
        limits.navigation.work = work - 1;
        refused(parent, &input, rgnWorkLimit, rgnMovementIssueWorkLimit);
        limits.navigation.work = 8192;
        limits.inputBytes = 0;
        refused(parent, &input, rgnMemoryLimit, rgnMovementIssueNone);
        limits.inputBytes = 4096;
        report = accepted(parent, &input, &child);
        require(rgnNavigationProfileDestroy(parent) == rgnReady);
        parent = NULL;
        RgnNavigationRequest another = navigation;
        another.revision = (RgnRevision){205, 1};
        if (repair)
            another.repairRevision = (RgnRevision){206, 1};
        RgnNavigationProfile* refusedChild = NULL;
        RgnNavigationRequestReport refusedReport;
        require(rgnNavigationProfileResolveRequest(
                    child, &another, &limits.navigation, &refusedChild, &refusedReport)
                    == rgnInvalid
                && !refusedChild);
        require(rgnNavigationProfileDestroy(child) == rgnReady);
    } else {
        require(0);
    }
    if (parent)
        require(rgnNavigationProfileDestroy(parent) == rgnReady);
    printf("PASS movement request %s\n", argv[1]);
    return 0;
}
