// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void require(int value, const char* message) {
    if (!value) {
        fprintf(stderr, "%s\n", message);
        exit(1);
    }
}
static RgnSteeringKey key(const char* value) {
    return (RgnSteeringKey){value, strlen(value)};
}
static int near(RgnVec3 value, double x, double y, double z) {
    const double tolerance = 1e-11;
    return fabs(value.x - x) < tolerance && fabs(value.y - y) < tolerance
           && fabs(value.z - z) < tolerance;
}

int main(void) {
    const RgnSteeringEpoch epoch = {{1, 1}, 2};
    const RgnSteeringRangeSettings range = {6, 7, 8, 2};
    const RgnSteeringFacingSettings facingSettings = {2, 4, 100};
    const double tangentialSpeed = 2.5;
    RgnSteeringInput input = {.configuration = {5, 2},
                              .epoch = &epoch,
                              .interval = .25,
                              .maximumSpeed = 10,
                              .maximumAcceleration = 100,
                              .slowingRadius = 1,
                              .range = &range,
                              .tangentialSpeed = &tangentialSpeed,
                              .facing = &facingSettings,
                              .maximumTerms = 3,
                              .maximumKeyBytes = 32,
                              .maximumConversionBytes = 512,
                              .work = 256};
    RgnSteeringTerm terms[] = {
        {key("rgn.seek"), {{10, 0, 0}, NULL}, 1},
        {key("rgn.seek"), {{0, 0, 10}, NULL}, 3},
    };
    RgnSteeringReport report;
    require(rgnSteeringEvaluate(&input, terms, 2, &report) == rgnReady && report.hasVelocity
                && !report.hasAngularVelocity && near(report.velocity, 2.5, 0, 7.5)
                && report.configuration.revision == 2 && report.hasEpoch && report.epoch.time == 2
                && report.conversionPeakBytes > 0 && report.work > 0,
            "weighted native preference and wire provenance");
    const RgnVec3 normal = {0, 1, 0};
    const RgnSteeringFacingObservation facingObservation = {.forward = {0, 0, 1}, .epoch = epoch};
    const RgnSteeringFacing facing = {
        .strategy = key("rgn.face-target"), .observed = &facingObservation, .planeNormal = &normal};
    RgnSteeringTargetMotion drift = {.velocity = {.5, 0, .25},
                                     .frame = {1, 1},
                                     .observation = {2, 1},
                                     .sampledAt = 2,
                                     .validUntil = 3};
    RgnSteeringComposition composition = {.target = {{9, 0, 0}, &drift},
                                          .radial = key("rgn.maintain-range"),
                                          .tangential = key("rgn.strafe"),
                                          .tangentNormal = &normal,
                                          .facing = &facing};
    require(rgnSteeringCompose(&input, &composition, &report) == rgnReady && report.hasVelocity
                && report.hasAngularVelocity && near(report.velocity, 1.5, 0, -2.25)
                && near(report.angularVelocity, 0, atan(1.), 0) && report.conversionPeakBytes == 0,
            "composition matches kernel and uses fixed conversion storage");
    drift.sampledAt = 0;
    drift.validUntil = 1;
    require(rgnSteeringCompose(&input, &composition, &report) == rgnStale
                && report.issue == rgnSteeringStaleTarget && !report.hasVelocity
                && !report.hasAngularVelocity,
            "expired target fails without a partial preference");
    composition.target.motion = NULL;
    composition.radial = key("rgn.seek");
    require(rgnSteeringCompose(&input, &composition, &report) == rgnInvalid
                && report.issue == rgnSteeringIncompatibleAxis && !report.hasAngularVelocity,
            "linear strategy is incompatible with the radial slot");
    terms[1].strategy = key("unknown");
    terms[1].weight = 0;
    require(rgnSteeringEvaluate(&input, terms, 2, &report) == rgnUnsupported
                && report.issue == rgnSteeringUnknownStrategy && !report.hasVelocity,
            "zero weight still validates the strategy key");
    input.maximumConversionBytes = 0;
    require(rgnSteeringEvaluate(&input, terms, 2, &report) == rgnMemoryLimit
                && report.conversionPeakBytes == 0 && !report.hasVelocity,
            "conversion refusal precedes allocation");
    input.maximumConversionBytes = 512;
    input.work = 2 + 2 * strlen("rgn.seek");
    terms[1].strategy = key("rgn.seek");
    require(rgnSteeringEvaluate(&input, terms, 2, &report) == rgnWorkLimit
                && report.work == input.work && !report.hasVelocity,
            "transport and kernel spend one grant");
    return 0;
}
