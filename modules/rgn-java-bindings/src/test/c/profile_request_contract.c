// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "profile_request_fixture.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void require(int condition) {
    if (!condition) {
        fputs("Profile request contract failed\n", stderr);
        exit(1);
    }
}

static RgnStatus rootProfile(uint32_t allowed, int repair, RgnNavigationProfile** output) {
    return profileRoot(allowed, repair, NULL, 0, output);
}

int main(int argc, char** argv) {
    require(argc == 2);
    const int repair = !strcmp(argv[1], "repair");
    const int permissions = !strcmp(argv[1], "permissions");
    RgnNavigationProfile* parent = NULL;
    require(rootProfile(
                permissions ? 0 : rgnProfileRequestSearch | rgnProfileRequestPath, repair, &parent)
            == rgnReady);
    RgnNavigationRequest input = {.revision = {203, 1},
                                  .sections = rgnProfileRequestSearch,
                                  .searchStates = 17,
                                  .queueEntries = 31,
                                  .searchBytes = 4096};
    if (repair)
        input.repairRevision = (RgnRevision){204, 1};
    RgnNavigationResolutionLimits limits = {4096, 128, 2, 32, 2, 0};
    RgnNavigationProfile* child = NULL;
    RgnNavigationRequestReport report;
    if (permissions) {
        require(rgnNavigationProfileResolveRequest(parent, &input, &limits, &child, &report)
                == rgnRefused);
        require(!child && !report.configuration.hasRequest && !report.hasRepair);
        input.sections = 0;
    }
    require(rgnNavigationProfileResolveRequest(parent, &input, &limits, &child, &report)
            == rgnReady);
    require(child && report.work && report.configuration.sharedMovementTable
            && report.configuration.sharedEntries == 1);
    require(report.configuration.hasRequest && report.configuration.request.identity == 203
            && report.configuration.common.identity == 200 && !report.configuration.hasProfile);
    require(report.configuration.searchStates == (permissions ? 1024 : 17)
            && report.configuration.queueEntries == (permissions ? 2048 : 31)
            && report.configuration.searchBytes == (permissions ? 1 << 22 : 4096));
    require(report.configuration.searchOrigin == (permissions ? rgnOriginCommon : rgnOriginRequest)
            && report.configuration.pathOrigin == rgnOriginCommon
            && report.configuration.pathBytes == 1 << 20);
    if (repair) {
        require(report.hasRepair && report.repair.effective.identity == 204
                && report.repair.searchStates == 17 && report.repair.sharedMovementTable);
        const uint64_t totalWork = report.work;
        RgnNavigationProfile* refused = NULL;
        limits.work = totalWork - 1;
        require(rgnNavigationProfileResolveRequest(parent, &input, &limits, &refused, &report)
                == rgnWorkLimit);
        require(!refused && !report.hasRepair && !report.configuration.hasRequest
                && report.work <= limits.work);
        limits.work = 4096;
        input.repairRevision = input.revision;
        require(rgnNavigationProfileResolveRequest(parent, &input, &limits, &refused, &report)
                == rgnInvalid);
    } else if (!strcmp(argv[1], "resources")) {
        RgnNavigationProfile* refused = NULL;
        limits.movementKeyBytes = 4;
        require(rgnNavigationProfileResolveRequest(parent, &input, &limits, &refused, &report)
                    == rgnMemoryLimit
                && !refused);
        limits.movementKeyBytes = 32;
        limits.work = 0;
        require(rgnNavigationProfileResolveRequest(parent, &input, &limits, &refused, &report)
                    == rgnWorkLimit
                && !refused && !report.work);
    } else if (!strcmp(argv[1], "lifetime")) {
        require(rgnNavigationProfileDestroy(parent) == rgnReady);
        parent = NULL;
        RgnNavigationProfile* refused = NULL;
        input.revision = (RgnRevision){205, 1};
        require(rgnNavigationProfileResolveRequest(child, &input, &limits, &refused, &report)
                    == rgnInvalid
                && !refused);
    } else if (!permissions) {
        require(rgnNavigationProfileDestroy(child) == rgnReady);
        child = NULL;
        input.sections = rgnProfileRequestPath;
        input.pathBytes = 0;
        require(rgnNavigationProfileResolveRequest(parent, &input, &limits, &child, &report)
                == rgnReady);
        require(report.configuration.pathBytes == 0 && report.configuration.searchStates == 1024
                && report.configuration.pathOrigin == rgnOriginRequest
                && report.configuration.searchOrigin == rgnOriginCommon);
        RgnNavigationProfile* refused = NULL;
        input.sections = 4;
        require(rgnNavigationProfileResolveRequest(parent, &input, &limits, &refused, &report)
                    == rgnInvalid
                && !refused && !report.work);
    }
    require(rgnNavigationProfileDestroy(child) == rgnReady);
    if (parent)
        require(rgnNavigationProfileDestroy(parent) == rgnReady);
    printf("PASS profile request %s\n", argv[1]);
    return 0;
}
