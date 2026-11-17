// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "profile_fixture.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void requireAt(int condition, int line) {
    if (!condition) {
        fprintf(stderr, "Section request contract failed at line %d\n", line);
        exit(1);
    }
}
#define REQUIRE(value) requireAt((value), __LINE__)
static uint32_t staticStrategy = rgnDijkstra;
static RgnNavigationChecks checks = {16384, .001, .002};
static RgnNavigationSequence sequence = {32, 32768, 65536};
static RgnNavigationExecution execution = {.01, .02, .003, .0625, 32768};
static double weights[] = {1, .5, 0};
static RgnNavigationSteering steering = {3, 8, .1, 1, 2, 4096};
static const uint32_t passes[] = {rgnSmoothGreedyShortcut, rgnSmoothCatmullRom};
static RgnSmoothingSettings smoothing = {.strategies = passes,
                                         .strategyCount = 2,
                                         .maximumPasses = 2,
                                         .maximumConfigurationBytes = 4096,
                                         .maximumAttempts = 16,
                                         .maximumSpan = 8,
                                         .maximumModels = 4,
                                         .maximumFixedJunctions = 8,
                                         .maximumScratchBytes = 65536,
                                         .maximumOutputBytes = 65536};
static RgnNavigationFollowing following = {.strategy = {"rgn.seek", 8},
                                           .weights = weights,
                                           .weightCount = 3,
                                           .lookAheadDistance = 1,
                                           .maximumPhaseCost = 64,
                                           .maximumLookAheadPhases = 2,
                                           .maximumModels = 4,
                                           .maximumFixedJunctions = 8,
                                           .maximumCandidates = 3,
                                           .maximumKeyBytes = 32,
                                           .scratchBytes = 65536,
                                           .policyBytes = 65536,
                                           .maximumRecoveryPhases = 2};
static RgnNavigationAvoidance avoiding = {{191, 1}, {.01, 16, 4, 0}};

static RgnNavigationSections sections(void) {
    return (RgnNavigationSections){.strategy = &staticStrategy,
                                   .checks = &checks,
                                   .sequence = &sequence,
                                   .execution = &execution,
                                   .steering = &steering,
                                   .smoothing = &smoothing,
                                   .following = &following,
                                   .steeringAvoidance = &avoiding};
}
static int equalKey(RgnSteeringKey value, const char* expected) {
    return value.bytes == strlen(expected) && !memcmp(value.data, expected, value.bytes);
}

static void naturalSmoothing(void) {
    REQUIRE(rgnAbiVersion() == rgnAbiCurrent && rgnSmoothNaturalCubic == 4);
    const uint32_t pass = rgnSmoothNaturalCubic;
    RgnSmoothingSettings values = smoothing;
    values.strategies = &pass;
    values.strategyCount = 1;
    values.hasNatural = 1;
    values.naturalMaximumDisplacement = .75;
    values.maximumAccelerationError = .00001;
    const RgnNavigationOptions options = {.smoothing = &values};
    RgnNavigationProfile* root = NULL;
    REQUIRE(profileRootOptions(rgnProfileRequestSmoothing, 1, &options, &root) == rgnReady);
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
    values.hasNatural = 0;
    REQUIRE(profileRootOptions(0, 0, &options, &root) == rgnInvalid && !root);
    values.hasNatural = 2;
    REQUIRE(profileRootOptions(0, 0, &options, &root) == rgnInvalid && !root);
    values.hasNatural = 1;
    values.maximumAccelerationError = NAN;
    REQUIRE(profileRootOptions(0, 0, &options, &root) == rgnInvalid && !root);
    values.maximumAccelerationError = .00001;
    values.naturalReserved = 1;
    REQUIRE(profileRootOptions(0, 0, &options, &root) == rgnInvalid && !root);
}

static void composed(int category) {
    if (category == 0) {
        RgnSteeringKey key;
        REQUIRE(rgnNavigationBuiltinKey(rgnAlgorithmSearch, rgnDijkstra, &key) == rgnReady
                && equalKey(key, "rgn.dijkstra"));
        REQUIRE(rgnNavigationBuiltinKey(rgnAlgorithmIncremental, rgnDStarLite, &key) == rgnReady
                && equalKey(key, "rgn.dstarlite"));
        REQUIRE(rgnNavigationBuiltinKey(rgnAlgorithmSmoothing, rgnSmoothNaturalCubic, &key)
                    == rgnReady
                && equalKey(key, "rgn.natural-cubic"));
        REQUIRE(rgnNavigationBuiltinKey(rgnAlgorithmSmoothing, 3, &key) == rgnUnsupported
                && !key.data && !key.bytes);
        REQUIRE(rgnNavigationBuiltinKey(99, 0, &key) == rgnUnsupported && !key.data && !key.bytes);
    }
    char searchKey[] = "rgn.dijkstra";
    char repairKey[] = "rgn.dstarlite";
    char first[] = "rgn.greedy-shortcut", second[] = "rgn.natural-cubic";
    RgnSteeringKey selectedPasses[] = {{first, sizeof(first) - 1}, {second, sizeof(second) - 1}};
    RgnNavigationSearchSelection search = {{searchKey, sizeof(searchKey) - 1}, 1024, 2048, 1 << 22};
    RgnNavigationRepairSelection repair = {
        {repairKey, sizeof(repairKey) - 1}, {202, 1}, 1 << 22, 1024};
    RgnSmoothingSettings parameters = smoothing;
    parameters.strategies = NULL;
    parameters.strategyCount = 0;
    parameters.hasNatural = 1;
    parameters.naturalMaximumDisplacement = 1;
    parameters.maximumAccelerationError = .00001;
    RgnNavigationSmoothingSelection chain = {&parameters, selectedPasses, 2};
    RgnNavigationProfileComposition composition = {.common = {190, 1},
                                                   .effective = {200, 2},
                                                   .capture = {8192, 16, 32, 32, 64, 65536},
                                                   .setup = {4096, 8, 65536},
                                                   .maximumStrategyKeyBytes = 128,
                                                   .search = &search,
                                                   .repair = &repair,
                                                   .smoothing = &chain};
    RgnNavigationSections sectionsValue = sections();
    sectionsValue.strategy = NULL;
    sectionsValue.smoothing = NULL;
    RgnNavigationProfileSections configuration = {&sectionsValue, 128, 32, 65536};
    RgnNavigationProfile* root = NULL;
    RgnNavigationCompositionReport report;
    if (category == 0) {
        REQUIRE(
            profileRootComposed(0, 0, &configuration, &composition, &root, &report, 100000, 262144)
                == rgnReady
            && root);
        REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
        root = NULL;
    }
    RgnNavigationSections additions = {.steering = sectionsValue.steering,
                                       .steeringAvoidance = sectionsValue.steeringAvoidance};
    sectionsValue.steering = NULL;
    sectionsValue.steeringAvoidance = NULL;
    REQUIRE(profileRootComposedSections(
                0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                == rgnReady
            && root && report.status == rgnReady);
    REQUIRE(report.work && report.captureWork && report.compositionWork && report.passes == 2
            && report.captureWeights == 3 && report.captureMovementItems == 1
            && !report.captureDurations && !report.capturePasses && report.captureKeyBytes
            && report.captureQuotaControlBytes && report.compositionQuotaControlBytes
            && report.movementIssue == rgnMovementIssueNone
            && report.keyBytes
                   == sizeof(searchKey) + sizeof(repairKey) + sizeof(first) + sizeof(second) - 4
            && report.captureResidentBytes && report.compositionResidentBytes
            && report.movementResidentBytes && report.followingResidentBytes);
    if (category == 1) {
        REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
        root = NULL;
        for (unsigned collision = 0; collision < 2; ++collision) {
            sectionsValue.steering = collision == 0 ? additions.steering : NULL;
            sectionsValue.steeringAvoidance = collision == 1 ? additions.steeringAvoidance : NULL;
            REQUIRE(
                profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnInvalid
                && !root);
        }
        sectionsValue.steering = NULL;
        sectionsValue.steeringAvoidance = NULL;
        additions.strategy = &staticStrategy;
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnUnsupported
                && !root);
        additions.strategy = NULL;
        additions.steering = NULL;
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnInvalid
                && !root);
        additions.steering = &steering;
        sectionsValue.strategy = &staticStrategy;
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnInvalid
                && !root);
        sectionsValue.strategy = NULL;
        sectionsValue.smoothing = &smoothing;
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnInvalid
                && !root);
        sectionsValue.smoothing = NULL;
        REQUIRE(profileRootComposedSections(
                    0, 1, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnInvalid
                && !root);
        parameters.strategies = passes;
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnInvalid
                && !root);
        parameters.strategies = NULL;
        chain.passCount = 0;
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnInvalid
                && !root);
        chain.passCount = 2;
        repair.revision = composition.effective;
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnInvalid
                && !root);
        repair.revision = (RgnRevision){202, 1};
        RgnNavigationProfileComposition invalid = composition;
        invalid.effective = (RgnRevision){0};
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &invalid, &additions, &root, &report, 100000, 262144)
                    == rgnInvalid
                && !root);
        invalid = composition;
        invalid.common = (RgnRevision){0};
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &invalid, &additions, &root, &report, 100000, 262144)
                    == rgnReady
                && root);
        REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
        return;
    } else if (category == 2) {
        const uint64_t work = report.work, bytes = report.conversionPeakBytes;
        printf("composed work=%llu inputPeak=%llu capturePeak=%llu setupPeak=%llu\n",
               (unsigned long long)work,
               (unsigned long long)bytes,
               (unsigned long long)report.capturePeakBytes,
               (unsigned long long)report.compositionPeakBytes);
        REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
        root = NULL;
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, work, bytes)
                    == rgnReady
                && root);
        REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
        root = NULL;
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, work - 1, bytes)
                    == rgnWorkLimit
                && !root);
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, work, bytes - 1)
                    == rgnMemoryLimit
                && !root);
        for (int bound = 0; bound < 8; ++bound) {
            RgnNavigationProfileComposition limited = composition;
            if (bound == 0)
                limited.capture.maximumBytes = 0;
            if (bound == 1)
                limited.capture.maximumMovementItems = 0;
            if (bound == 2)
                limited.capture.maximumWeights = 0;
            if (bound == 3)
                limited.setup.maximumBytes = 0;
            if (bound == 4)
                limited.setup.maximumKeyBytes = 0;
            if (bound == 5)
                limited.setup.maximumPasses = 1;
            if (bound == 6)
                limited.capture.maximumKeyBytes = 0;
            if (bound == 7)
                limited.maximumStrategyKeyBytes = 0;
            REQUIRE(profileRootComposedSections(
                        0, 0, &configuration, &limited, &additions, &root, &report, 100000, 262144)
                        == rgnMemoryLimit
                    && !root);
        }
        parameters.maximumConfigurationBytes =
            sizeof(selectedPasses) + sizeof(first) + sizeof(second) - 2;
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnReady
                && root);
        REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
        root = NULL;
        --parameters.maximumConfigurationBytes;
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnMemoryLimit
                && !root);
        return;
    }
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
}
static void recoverySections(int category) {
    RgnNavigationFollowing selected = following;
    selected.maximumRecoveryPhases = 4;
    RgnNavigationExecution settings = execution;
    settings.hasRecovery = 1;
    settings.recovery =
        (RgnNavigationRecovery){1, rgnRecoveryReplan, rgnRecoveryWaitForObservation, 1, .2, .3};
    RgnNavigationSections additions = {
        .steering = &steering, .following = &selected, .execution = &settings};
    RgnNavigationProfileComposition composition = {.common = {190, 1},
                                                   .effective = {200, 2},
                                                   .capture = {8192, 16, 32, 32, 64, 65536},
                                                   .setup = {4096, 8, 65536, 3},
                                                   .maximumStrategyKeyBytes = 128};
    RgnNavigationProfile* root = NULL;
    RgnNavigationCompositionReport report;
    REQUIRE(profileRootComposedSections(rgnProfileRequestExecution,
                                        1,
                                        NULL,
                                        &composition,
                                        &additions,
                                        &root,
                                        &report,
                                        100000,
                                        262144)
                == rgnReady
            && root);
    const uint64_t work = report.work, peak = report.compositionPeakBytes;
    REQUIRE(report.followingWeights == 3 && peak && report.followingResidentBytes);
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
    if (category == 2) {
        root = NULL;
        REQUIRE(profileRootComposedSections(
                    0, 1, NULL, &composition, &additions, &root, &report, work, 262144)
                    == rgnReady
                && root);
        REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
        root = NULL;
        REQUIRE(profileRootComposedSections(
                    0, 1, NULL, &composition, &additions, &root, &report, work - 1, 262144)
                    == rgnWorkLimit
                && !root);
        composition.setup.maximumBytes = peak;
        REQUIRE(profileRootComposedSections(
                    0, 1, NULL, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnReady
                && root);
        REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
        root = NULL;
        composition.setup.maximumBytes = peak - 1;
        REQUIRE(profileRootComposedSections(
                    0, 1, NULL, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnMemoryLimit
                && !root);
        composition.setup.maximumBytes = 65536;
        composition.setup.maximumFollowingWeights = 2;
        REQUIRE(profileRootComposedSections(
                    0, 1, NULL, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnMemoryLimit
                && !root);
        composition.setup.maximumFollowingWeights = 3;
        settings.hasRecovery = 2;
        REQUIRE(profileRootComposedSections(
                    0, 1, NULL, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnInvalid
                && !root);
        settings.hasRecovery = 1;
        settings.recovery.afterDeviation = 99;
        REQUIRE(profileRootComposedSections(
                    0, 1, NULL, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnInvalid
                && !root);
        settings.recovery.afterDeviation = rgnRecoveryReplan;
        settings.recovery.maximumVelocityError = NAN;
        REQUIRE(profileRootComposedSections(
                    0, 1, NULL, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnInvalid
                && !root);
    }
}
static RgnStatus commonRoot(const RgnNavigationProfileSections* common,
                            const RgnNavigationProfileSections* selected,
                            uint32_t permissions,
                            RgnNavigationCompositionReport* report,
                            RgnNavigationProfile** output,
                            uint64_t work,
                            uint64_t candidates,
                            uint64_t bytes,
                            const RgnNavigationOptions* legacy) {
    const RgnNavigationProfileComposition composition = {.common = {190, 1},
                                                         .effective = {200, 2},
                                                         .capture = {8192, 16, 32, 32, 64, 65536},
                                                         .setup = {4096, 8, 65536, 32},
                                                         .maximumStrategyKeyBytes = 128};
    const RgnNavigationProfileAssembly extra = {
        .common = common, .maximumFollowingCandidates = candidates, .maximumFollowingBytes = bytes};
    return assembleProfileFixture(
        permissions, 1, legacy, selected, output, &composition, report, work, 262144, NULL, &extra);
}
static void commonSections(int category) {
    double commonWeights[] = {1, .5, 0};
    RgnNavigationFollowing selectedFollowing = following;
    selectedFollowing.weights = commonWeights;
    selectedFollowing.maximumRecoveryPhases = 4;
    RgnNavigationExecution selectedExecution = {
        .positionError = .01,
        .velocityError = .02,
        .timeError = .003,
        .maximumStep = .0625,
        .samplingBytes = 32768,
        .hasRecovery = 1,
        .recovery = {1, rgnRecoveryReplan, rgnRecoveryWaitForObservation, 0, .2, .3}};
    RgnNavigationSections values = {.checks = &checks,
                                    .sequence = &sequence,
                                    .execution = &selectedExecution,
                                    .steering = &steering,
                                    .following = &selectedFollowing};
    RgnNavigationProfileSections common = {&values, 128, 8, 65536};
    RgnNavigationProfile* root = NULL;
    RgnNavigationCompositionReport report;
    REQUIRE(commonRoot(
                &common, NULL, rgnProfileRequestExecution, &report, &root, 100000, 8, 65536, NULL)
                == rgnReady
            && root);
    const uint64_t used = report.work, followingBytes = report.followingPeakBytes;
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
    root = NULL;
    if (category == 2) {
        REQUIRE(commonRoot(&common, NULL, 0, &report, &root, used, 8, followingBytes, NULL)
                    == rgnReady
                && root);
        REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
        root = NULL;
        REQUIRE(commonRoot(&common, NULL, 0, &report, &root, used - 1, 8, followingBytes, NULL)
                    == rgnWorkLimit
                && !root);
        REQUIRE(commonRoot(&common, NULL, 0, &report, &root, 100000, 2, 65536, NULL)
                    == rgnMemoryLimit
                && !root);
        REQUIRE(commonRoot(&common, NULL, 0, &report, &root, 100000, 8, followingBytes - 1, NULL)
                    == rgnMemoryLimit
                && !root);
        REQUIRE(commonRoot(&common, NULL, 0, &report, &root, 100000, 0, 65536, NULL)
                    == rgnMemoryLimit
                && !root);
        common.maximumFollowingBytes = followingBytes - 1;
        REQUIRE(commonRoot(&common, NULL, 0, &report, &root, 100000, 8, 65536, NULL)
                    == rgnMemoryLimit
                && !root);
        common.maximumFollowingBytes = 65536;
        RgnNavigationSections profileValues = {.execution = &execution};
        const RgnNavigationProfileSections profile = {&profileValues, 128, 8, 65536};
        selectedExecution.maximumStep = NAN;
        REQUIRE(commonRoot(&common, &profile, 0, &report, &root, 100000, 8, 65536, NULL)
                    == rgnInvalid
                && !root);
        selectedExecution.maximumStep = .0625;
        const uint32_t strategy = rgnAStar;
        const RgnNavigationIncremental incrementalValues = {rgnLpaStar, 0, 65536, 128};
        values.strategy = &strategy;
        values.incremental = &incrementalValues;
        REQUIRE(commonRoot(&common, NULL, 0, &report, &root, 100000, 8, 65536, NULL) == rgnInvalid
                && !root);
        values.strategy = NULL;
        values.incremental = NULL;
    }
    if (category == 0) {
        const RgnFollowingSettings inactive = {0};
        const RgnNavigationOptions legacy = {.following = &inactive};
        REQUIRE(commonRoot(&common, NULL, 0, &report, &root, 100000, 8, 65536, &legacy) == rgnReady
                && root);
        REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
    }
}
int main(int argc, char** argv) {
    REQUIRE(argc == 2);
    const char* categories[] = {"resolution", "permissions", "resources"};
    for (int category = 0; category < 3; ++category)
        if (!strcmp(argv[1], categories[category])) {
            if (category == 0)
                naturalSmoothing();
            composed(category);
            if (category != 0)
                recoverySections(category);
            commonSections(category);
            puts("PASS section request contract");
            return 0;
        }
    REQUIRE(0);
    return 1;
}
