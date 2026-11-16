// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "profile_request_fixture.h"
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
static RgnNavigationRequest navigation = {.revision = {203, 1}};
static RgnNavigationSectionLimits limits = {{{8192, 128, 4, 64, 4, 8}, 4096, 32768}, 8192};
static uint32_t staticStrategy = rgnDijkstra;
static RgnNavigationChecks checks = {16384, .001, .002};
static RgnNavigationSequence sequence = {32, 32768, 65536};
static RgnNavigationExecution execution = {.01, .02, .003, .0625, 32768};
static RgnNavigationIncremental incremental = {rgnLpaStar, 0, 65536, 127};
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
static RgnNavigationSectionReport accepted(RgnNavigationProfile* root,
                                           const RgnNavigationSections* input,
                                           RgnNavigationProfile** child) {
    RgnNavigationSectionReport report;
    REQUIRE(
        rgnNavigationProfileResolveSections(root, &navigation, input, NULL, &limits, child, &report)
        == rgnReady);
    REQUIRE(*child && report.movement.navigation.status == rgnReady);
    REQUIRE(report.followingPeakBytes <= limits.followingBytes);
    return report;
}
static void
refused(RgnNavigationProfile* root, const RgnNavigationSections* input, RgnStatus expected) {
    RgnNavigationProfile* child = NULL;
    RgnNavigationSectionReport report;
    memset(&report, 0x55, sizeof(report));
    REQUIRE(rgnNavigationProfileResolveSections(
                root, &navigation, input, NULL, &limits, &child, &report)
            == expected);
    REQUIRE(!child && report.movement.navigation.status == expected);
    REQUIRE(!report.configuration.present && !report.repair.present && !report.following.candidates
            && !report.movement.navigation.configuration.hasRequest);
}
static int equalKey(RgnSteeringKey value, const char* expected) {
    return value.bytes == strlen(expected) && !memcmp(value.data, expected, value.bytes);
}
static void inspect(RgnNavigationProfile* child, int repair) {
    RgnNavigationSectionInfo info;
    REQUIRE(rgnNavigationProfileInspectSections(child, repair, &info) == rgnReady);
    REQUIRE(equalKey(info.strategy, repair ? "rgn.lpastar" : "rgn.dijkstra"));
    REQUIRE(info.checks.positionError == .001 && info.checks.velocityError == .002);
    REQUIRE(info.execution.positionError == .01 && info.execution.velocityError == .02
            && info.execution.maximumStep == .0625 && info.execution.samplingBytes == 32768);
    REQUIRE(info.sequence.phases == 32 && info.sequence.scratchBytes == 32768
            && info.sequence.bytes == 65536);
    REQUIRE(info.steering.maximumSpeed == 3 && info.steering.maximumAcceleration == 8
            && info.steering.arrivalRadius == .1);
    REQUIRE(equalKey(info.following.strategy, "rgn.seek") && info.following.weightCount == 3
            && info.following.weights[1] == .5 && info.following.maximumRecoveryPhases == 2);
    REQUIRE(info.smoothing.strategyCount == 2 && info.smoothing.maximumSpan == 8
            && info.steeringAvoidance.frame.identity == 191);
    RgnSteeringKey key;
    REQUIRE(rgnNavigationProfileSmoothingKey(child, repair, 0, &key) == rgnReady
            && equalKey(key, "rgn.greedy-shortcut"));
    REQUIRE(rgnNavigationProfileSmoothingKey(child, repair, 1, &key) == rgnReady
            && equalKey(key, "rgn.catmull-rom"));
    REQUIRE(rgnNavigationProfileSmoothingKey(child, repair, 2, &key) == rgnAbsent && !key.data);
    if (repair)
        REQUIRE(info.incrementalScratchBytes == 65536 && info.incrementalChangedStates == 127);
}
static void orientedSections(void) {
    const RgnVec3 normal = {0, 1, 0}, reversal = {1, 0, 0};
    const RgnFollowingSettings initial = {.strategy = {"rgn.seek", 8},
                                          .weights = weights,
                                          .lookAheadDistance = 1,
                                          .maximumPhaseCost = 64,
                                          .maximumSpeed = 3,
                                          .maximumAcceleration = 8,
                                          .slowingRadius = 1,
                                          .weightCount = 3,
                                          .maximumLookAheadPhases = 2,
                                          .maximumModels = 4,
                                          .maximumFixedJunctions = 8,
                                          .maximumCandidates = 3,
                                          .maximumKeyBytes = 32,
                                          .maximumScratchBytes = 65536,
                                          .maximumPolicyBytes = 65536,
                                          .maximumConfigurationBytes = 65536,
                                          .maximumSteeringTerms = 1};
    const RgnNavigationOptions options = {.following = &initial};
    const RgnProfileOrientation orientation = {
        .frame = {191, 1},
        .axes = {.facing = {"rgn.face-target", 15},
                 .angular = {1, 2, 4},
                 .facingTarget = rgnFollowingFaceIndependent}};
    RgnNavigationProfile* root = NULL;
    REQUIRE(
        profileRootOptions(rgnProfileRequestFollowing, 0, NULL, 0, &options, &orientation, &root)
        == rgnReady);
    const RgnNavigationFollowingAxes axes = {.radial = {"rgn.arrive", 10},
                                             .tangential = {"rgn.strafe", 10},
                                             .facing = {"rgn.look-ahead", 14},
                                             .tangentNormal = &normal,
                                             .facingNormal = &normal,
                                             .reversalAxis = &reversal};
    const RgnNavigationFollowing selection = {.maximumPhaseCost = 64,
                                              .maximumModels = 4,
                                              .maximumFixedJunctions = 8,
                                              .maximumCandidates = 1,
                                              .maximumKeyBytes = 32,
                                              .scratchBytes = 65536,
                                              .policyBytes = 65536,
                                              .axes = &axes};
    const RgnNavigationSections input = {.following = &selection};
    RgnNavigationProfile* child = NULL;
    accepted(root, &input, &child);
    RgnNavigationSectionInfo info, parent;
    REQUIRE(rgnNavigationProfileInspectSections(child, 0, &info) == rgnReady);
    REQUIRE(rgnNavigationProfileInspectSections(root, 0, &parent) == rgnReady);
    REQUIRE(info.following.axesPresent == 15 && !info.following.weightCount
            && equalKey(info.following.radial, "rgn.arrive")
            && equalKey(info.following.tangential, "rgn.strafe")
            && equalKey(info.following.facing, "rgn.look-ahead")
            && info.following.tangentNormal.y == 1 && info.following.reversalAxis.x == 1);
    REQUIRE(info.steering.maximumSpeed == parent.steering.maximumSpeed
            && !(info.origins.request & rgnProfileRequestSteering));
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
    REQUIRE(rgnNavigationProfileInspectSections(child, 0, &info) == rgnReady
            && equalKey(info.following.facing, "rgn.look-ahead"));
    REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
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
    REQUIRE(profileRootOptions(rgnProfileRequestSmoothing, 1, NULL, 0, &options, NULL, &root)
            == rgnReady);
    RgnNavigationSectionInfo info;
    REQUIRE(rgnNavigationProfileInspectSections(root, 0, &info) == rgnReady
            && info.smoothing.hasNatural && info.smoothing.naturalMaximumDisplacement == .75
            && info.smoothing.maximumAccelerationError == .00001);
    RgnNavigationSections input = {.smoothing = &values};
    RgnNavigationProfile* child = NULL;
    navigation.repairRevision = (RgnRevision){204, 1};
    accepted(root, &input, &child);
    navigation.repairRevision = (RgnRevision){0};
    values.naturalMaximumDisplacement = .125;
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
    REQUIRE(rgnNavigationProfileInspectSections(child, 1, &info) == rgnReady
            && info.smoothing.naturalMaximumDisplacement == .75
            && (info.origins.request & rgnProfileRequestSmoothing));
    RgnSteeringKey key;
    REQUIRE(rgnNavigationProfileSmoothingKey(child, 1, 0, &key) == rgnReady
            && equalKey(key, "rgn.natural-cubic"));
    REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
    REQUIRE(profileRoot(0, 0, NULL, 0, &root) == rgnReady);
    refused(root, &input, rgnRefused);
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
    values.hasNatural = 0;
    REQUIRE(profileRootOptions(0, 0, NULL, 0, &options, NULL, &root) == rgnInvalid && !root);
    values.hasNatural = 2;
    REQUIRE(profileRootOptions(0, 0, NULL, 0, &options, NULL, &root) == rgnInvalid && !root);
    values.hasNatural = 1;
    values.maximumAccelerationError = NAN;
    REQUIRE(profileRootOptions(0, 0, NULL, 0, &options, NULL, &root) == rgnInvalid && !root);
    values.maximumAccelerationError = .00001;
    values.naturalReserved = 1;
    REQUIRE(profileRootOptions(0, 0, NULL, 0, &options, NULL, &root) == rgnInvalid && !root);
}

static void resolution(void) {
    naturalSmoothing();
    double flee = 2, targetAcceleration = 4, tangent = -2, plane = 1, rendezvous = 2,
           springDistance = 2;
    const RgnSteeringPredictionSettings prediction = {1, &targetAcceleration};
    const RgnSteeringRangeSettings range = {0, 2, 4, 2};
    const RgnSteeringFacingSettings facing = {1, 2, 4};
    const RgnSteeringSpringSettings spring = {2, 1, .125, &springDistance};
    steering.fleeDistance = &flee;
    steering.prediction = &prediction;
    steering.range = &range;
    steering.tangentialSpeed = &tangent;
    steering.facing = &facing;
    steering.planeResponseTime = &plane;
    steering.rendezvousResponseTime = &rendezvous;
    steering.spring = &spring;
    smoothing.hasGradient = 1;
    smoothing.gradientFidelity = 1;
    smoothing.gradientStep = .125;
    smoothing.maximumDisplacement = 1;
    smoothing.convergenceDistance = .01;
    smoothing.maximumGradientIterations = 4;
    RgnNavigationProfile* root = NULL;
    REQUIRE(profileRoot(rgnProfileRequestAll, 1, NULL, 0, &root) == rgnReady);
    navigation.repairRevision = (RgnRevision){204, 1};
    RgnNavigationSections input = sections();
    input.incremental = &incremental;
    RgnNavigationProfile* child = NULL;
    const RgnNavigationSectionReport report = accepted(root, &input, &child);
    const uint32_t expected = rgnProfileRequestStrategy | rgnProfileRequestChecks
                              | rgnProfileRequestSequence | rgnProfileRequestExecution
                              | rgnProfileRequestSteering | rgnProfileRequestSmoothing
                              | rgnProfileRequestFollowing | rgnProfileRequestSteeringAvoidance;
    REQUIRE((report.configuration.request & expected) == expected);
    REQUIRE(!(report.configuration.present & rgnProfileRequestSteeringRecipe)
            && !(report.configuration.request & rgnProfileRequestSteeringRecipe));
    REQUIRE(report.repair.request & rgnProfileRequestIncremental);
    REQUIRE(!report.following.sharedTable && !report.repairFollowing.sharedTable
            && report.following.candidates == 3);
    inspect(child, 0);
    inspect(child, 1);
    RgnNavigationSectionInfo all;
    REQUIRE(rgnNavigationProfileInspectSections(child, 0, &all) == rgnReady
            && all.steering.present == 1023 && all.steering.fleeDistance == 2
            && all.steering.maximumPredictionTime == 1
            && all.steering.maximumTargetAcceleration == 4 && all.steering.tangentialSpeed == -2
            && all.steering.range.responseTime == 2 && all.steering.facing.maximumSpeed == 2
            && all.steering.planeResponseTime == 1 && all.steering.rendezvousResponseTime == 2
            && all.steering.springPreferredDistance == 2 && all.smoothing.hasGradient
            && all.smoothing.maximumGradientIterations == 4);
    const uint64_t peak = report.followingPeakBytes, work = report.movement.navigation.work;
    REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
    limits.followingBytes = peak;
    accepted(root, &input, &child);
    REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
    limits.followingBytes = peak - 1;
    refused(root, &input, rgnMemoryLimit);
    limits.followingBytes = 8192;
    limits.movement.navigation.work = work - 1;
    refused(root, &input, rgnWorkLimit);
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
    limits.movement.navigation.work = 8192;
    navigation.repairRevision = (RgnRevision){0};
    orientedSections();
}
static void permissions(void) {
    RgnNavigationProfile* root = NULL;
    REQUIRE(profileRoot(0, 1, NULL, 0, &root) == rgnReady);
    navigation.repairRevision = (RgnRevision){204, 1};
    RgnNavigationSections input = {.strategy = &staticStrategy};
    refused(root, &input, rgnRefused);
    input = (RgnNavigationSections){.incremental = &incremental};
    refused(root, &input, rgnRefused);
    input = (RgnNavigationSections){.checks = &checks};
    refused(root, &input, rgnRefused);
    input = (RgnNavigationSections){0};
    RgnNavigationProfile* child = NULL;
    accepted(root, &input, &child);
    RgnNavigationSectionInfo repairInfo;
    REQUIRE(rgnNavigationProfileInspectSections(child, 1, &repairInfo) == rgnReady
            && (repairInfo.origins.present & rgnProfileRequestIncremental));
    REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
    root = NULL;
    REQUIRE(profileRoot(rgnProfileRequestIncremental, 1, NULL, 0, &root) == rgnReady);
    input = (RgnNavigationSections){.incremental = &incremental};
    child = NULL;
    accepted(root, &input, &child);
    REQUIRE(rgnNavigationProfileInspectSections(child, 1, &repairInfo) == rgnReady
            && (repairInfo.origins.present & rgnProfileRequestIncremental));
    REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
    input = (RgnNavigationSections){.strategy = &staticStrategy};
    refused(root, &input, rgnRefused);
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
    root = NULL;
    REQUIRE(profileRoot(rgnProfileRequestAll, 0, NULL, 0, &root) == rgnReady);
    navigation.repairRevision = (RgnRevision){0};
    input = (RgnNavigationSections){.incremental = &incremental};
    refused(root, &input, rgnUnsupported);
    input = sections();
    execution.maximumStep = NAN;
    refused(root, &input, rgnInvalid);
    execution.maximumStep = .0625;
    following.weightCount = 0;
    refused(root, &input, rgnInvalid);
    following.weightCount = 3;
    RgnNavigationSectionInfo info;
    REQUIRE(rgnNavigationProfileInspectSections(root, 0, &info) == rgnReady
            && equalKey(info.strategy, "rgn.astar") && info.execution.maximumStep == .125);
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
}
static void resources(void) {
    RgnNavigationProfile* root = NULL;
    REQUIRE(profileRoot(rgnProfileRequestAll, 0, NULL, 0, &root) == rgnReady);
    RgnNavigationSections input = sections();
    limits.followingBytes = 0;
    refused(root, &input, rgnMemoryLimit);
    limits.followingBytes = 8192;
    limits.movement.navigation.followingCandidates = 2;
    refused(root, &input, rgnMemoryLimit);
    limits.movement.navigation.followingCandidates = 8;
    limits.movement.navigation.maximumStrategyKeyBytes = 4;
    refused(root, &input, rgnMemoryLimit);
    limits.movement.navigation.maximumStrategyKeyBytes = 128;
    limits.movement.navigation.work = 0;
    refused(root, &input, rgnWorkLimit);
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
}
static void lifetime(void) {
    RgnNavigationProfile* root = NULL;
    REQUIRE(profileRoot(rgnProfileRequestAll, 0, NULL, 0, &root) == rgnReady);
    RgnNavigationSections input = sections();
    RgnNavigationProfile* child = NULL;
    accepted(root, &input, &child);
    weights[1] = .25;
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
    inspect(child, 0);
    refused(child, &input, rgnInvalid);
    RgnNavigationSectionInfo info;
    memset(&info, 0x55, sizeof(info));
    REQUIRE(rgnNavigationProfileInspectSections(child, 1, &info) == rgnAbsent
            && !info.origins.present && !info.following.weights);
    REQUIRE(rgnNavigationProfileInspectSections(child, 2, &info) == rgnInvalid);
    REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
}
static RgnStatus sample(void* user,
                        uint32_t polygon,
                        const RgnVec3* point,
                        RgnState* output,
                        uint64_t available,
                        uint64_t* work) {
    (void)user;
    (void)polygon;
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    *output = (RgnState){.position = {point->x, .5, point->z}, .support = 1, .hasSupport = 1};
    return rgnReady;
}
static RgnStatus validate(void* user,
                          uint64_t body,
                          const RgnPhase* phase,
                          const RgnBounds* bounds,
                          uint64_t available,
                          uint64_t* work) {
    (void)user;
    (void)bounds;
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    return body == 42 && phase->model.identity == 3 ? rgnReady : rgnRefused;
}
static RgnPlan* open(RgnNavigationProfile* profile, RgnPlanReport* report) {
    static const RgnTriangle triangles[] = {{{0, 0, -3}, {0, 0, 3}, {8, 0, 3}},
                                            {{0, 0, -3}, {8, 0, 3}, {8, 0, -3}}};
    const RgnGroundProfileSource source = {1, 1, 1024, 1 << 22};
    const RgnGroundProfileRequest request = {
        .world = {1, 1},
        .request = {2, 1},
        .gravity = {0, -10, 0},
        .localBounds = {{-1, -1, -4}, {9, 4, 4}},
        .initial = {.position = {1, .5, 0}, .support = 1, .hasSupport = 1},
        .terminal = {.position = {7, .5, 0}, .support = 1, .hasSupport = 1},
        .body = 42,
        .up = rgnPositiveY,
        .cellSize = .25,
        .cellHeight = .125,
        .bodyHeight = 1,
        .bodyRadius = .125,
        .climb = .25,
        .inputError = 1e-5,
        .slopeDegrees = 45,
        .contourErrorCells = 1.3,
        .edgeLengthCells = 12,
        .verticesPerPolygon = 6,
        .work = 4000000,
        .inputBytes = 4096,
        .meshTemporaryBytes = 1 << 24,
        .meshRetainedBytes = 1 << 22,
        .meshCells = 1 << 20};
    const RgnGroundHost host = {sample, validate, NULL};
    RgnPlan* plan = NULL;
    RgnStatus status = rgnNavigationProfileOpenGround(
        profile, &source, &request, triangles, 2, &host, NULL, &plan, report);
    REQUIRE(status == report->status);
    for (int i = 0; i < 128 && report->status == rgnPlanning; ++i)
        REQUIRE(rgnPlanAdvance(plan, 64, report) == report->status);
    return plan;
}
static void drive(RgnPlan* plan) {
    const RgnRevision grant = {50, 1};
    RgnExecutionReport report;
    REQUIRE(rgnExecutionAdmit(plan, &grant, &report) == rgnReady);
    RgnObservation observed = {.source = {1, 1},
                               .state = {.position = {1, .5, 0}, .support = 1, .hasSupport = 1},
                               .body = 42,
                               .version = 1};
    unsigned advances = 0;
    for (unsigned i = 0; i < 80 && report.phase != rgnExecCompleted; ++i) {
        RgnExecutionCommand command;
        REQUIRE(rgnExecutionPropose(plan, &observed, .125, &command, &report) == rgnReady
                && command.sequence);
        observed.owner = grant;
        observed.hasOwner = 1;
        if (command.kind == rgnCommandAdvance) {
            ++advances;
            RgnExecutionSamples samples;
            REQUIRE(command.end - command.begin <= .0625);
            REQUIRE(rgnExecutionSample(plan, command.sequence, &observed.source, 16, &samples)
                    == rgnReady);
            double step = command.end - command.begin;
            double a = samples.begin.acceleration.x, b = samples.end.acceleration.x;
            observed.state.position.x +=
                observed.state.velocity.x * step + (2 * a + b) * step * step / 6;
            observed.state.velocity.x += (a + b) * step / 2;
            observed.time += step;
            if (command.phaseFinal && command.releasesAtPhaseEnd) {
                observed.hasOwner = 0;
                // A measured deviation inside execution tolerance (.01) but
                // outside preparation tolerance (.001) is accepted as observed.
                observed.state.position.x += .005;
            }
        } else
            REQUIRE(command.kind == rgnCommandBegin);
        ++observed.version;
        const RgnExecutionReceipt receipt = {.observation = observed,
                                             .execution = grant,
                                             .sequence = command.sequence,
                                             .disposition = rgnReceiptApplied,
                                             .hasObservation = 1};
        REQUIRE(rgnExecutionAcknowledge(plan, &receipt, &report) == rgnReady);
    }
    REQUIRE(advances == 32 && report.phase == rgnExecCompleted
            && report.authority == rgnAuthorityFree && report.hasArrival
            && fabs(report.arrival.state.position.x - 7.005) < 1e-9);
}
static void integration(void) {
    RgnNavigationProfile* root = NULL;
    REQUIRE(profileRoot(rgnProfileRequestAll, 0, NULL, 0, &root) == rgnReady);
    RgnNavigationSections input = {
        .checks = &checks, .sequence = &sequence, .execution = &execution};
    RgnNavigationProfile* child = NULL;
    accepted(root, &input, &child);
    RgnPlanReport report;
    RgnPlan* plan = open(child, &report);
    REQUIRE(report.status == rgnReady && report.phases);
    REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
    drive(plan);
    REQUIRE(rgnPlanDestroy(plan) == rgnReady);
    sequence.phases = 0;
    accepted(root, &input, &child);
    plan = open(child, &report);
    REQUIRE(report.status == rgnMemoryLimit);
    if (plan)
        REQUIRE(rgnPlanDestroy(plan) == rgnReady);
    REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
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
    if (category == 0 || category == 3) {
        memset(searchKey, 'x', sizeof(searchKey) - 1);
        memset(repairKey, 'x', sizeof(repairKey) - 1);
        memset(first, 'x', sizeof(first) - 1);
        memset(second, 'x', sizeof(second) - 1);
        parameters.maximumSpan = 999;
        RgnNavigationSectionInfo info;
        REQUIRE(rgnNavigationProfileInspectSections(root, 0, &info) == rgnReady
                && equalKey(info.strategy, "rgn.dijkstra") && info.checks.positionError == .001
                && info.execution.maximumStep == .0625 && info.following.weights[1] == .5
                && info.smoothing.maximumSpan == 8 && info.smoothing.hasNatural
                && info.smoothing.maximumAccelerationError == .00001
                && info.steeringAvoidance.frame.identity == 191
                && (info.origins.profile & rgnProfileRequestChecks)
                && (info.origins.profile & rgnProfileRequestStrategy)
                && (info.origins.profile & rgnProfileRequestSmoothing)
                && (info.origins.profile & rgnProfileRequestSteering)
                && (info.origins.profile & rgnProfileRequestSteeringAvoidance)
                && info.steering.maximumSpeed == 3
                && !(info.origins.request & rgnProfileRequestChecks));
        REQUIRE(rgnNavigationProfileInspectSections(root, 1, &info) == rgnReady
                && equalKey(info.strategy, "rgn.dstarlite"));
        RgnSteeringKey pass;
        REQUIRE(rgnNavigationProfileSmoothingKey(root, 0, 0, &pass) == rgnReady
                && equalKey(pass, "rgn.greedy-shortcut"));
        REQUIRE(rgnNavigationProfileSmoothingKey(root, 0, 1, &pass) == rgnReady
                && equalKey(pass, "rgn.natural-cubic"));
        if (category == 3) {
            RgnNavigationRequest request = {.revision = {204, 1}, .repairRevision = {205, 1}};
            RgnNavigationResolutionLimits resources = {10000, 128, 2, 64, 2, 32};
            RgnNavigationRequestReport requestReport;
            RgnNavigationProfile* child = NULL;
            REQUIRE(rgnNavigationProfileResolveRequest(
                        root, &request, &resources, &child, &requestReport)
                        == rgnReady
                    && child);
            REQUIRE(requestReport.configuration.common.identity == 190
                    && requestReport.configuration.profile.identity == 200
                    && requestReport.configuration.profile.revision == 1
                    && requestReport.configuration.effective.identity == 204);
            REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
            root = child;
            REQUIRE(rgnNavigationProfileSmoothingKey(root, 1, 1, &pass) == rgnReady
                    && equalKey(pass, "rgn.natural-cubic"));
        }
    } else if (category == 1) {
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
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnReady
                && root);
        RgnNavigationRequest request = {
            .revision = {204, 1}, .repairRevision = {205, 1}, .sections = rgnProfileRequestSearch};
        RgnNavigationResolutionLimits resources = {10000, 128, 2, 64, 2, 32};
        RgnNavigationRequestReport requestReport;
        RgnNavigationProfile* child = NULL;
        REQUIRE(
            rgnNavigationProfileResolveRequest(root, &request, &resources, &child, &requestReport)
                == rgnRefused
            && !child);
        request.sections = 0;
        request.revision = composition.effective;
        REQUIRE(
            rgnNavigationProfileResolveRequest(root, &request, &resources, &child, &requestReport)
                == rgnInvalid
            && !child);
        REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
        root = NULL;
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
        request.revision = (RgnRevision){204, 1};
        REQUIRE(
            rgnNavigationProfileResolveRequest(root, &request, &resources, &child, &requestReport)
                == rgnReady
            && child);
        REQUIRE(!requestReport.configuration.common.identity
                && !requestReport.configuration.common.revision);
        REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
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
    } else if (category == 4) {
        RgnPlanReport planReport;
        RgnPlan* plan = open(root, &planReport);
        REQUIRE(planReport.status == rgnReady && planReport.phases && plan);
        REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
        root = NULL;
        RgnRevision current;
        REQUIRE(rgnPlanSmoothingRevision(plan, &current) == rgnReady);
        const uint64_t model = 0;
        const RgnSmoothingInput input = {.sequence = current,
                                         .permissions = {210, 1},
                                         .output = {current.identity, current.revision + 1},
                                         .modelPhases = &model,
                                         .modelCount = 1,
                                         .maximumInputBytes = 8192,
                                         .work = 100000,
                                         .allowReshape = 1};
        RgnSmoothingReport smoothed;
        REQUIRE(rgnPlanSmooth(plan, &input, &smoothed) == rgnReady && smoothed.committed
                && smoothed.completedPasses == 2);
        drive(plan);
        REQUIRE(rgnPlanDestroy(plan) == rgnReady);
        search.maximumStates = 0;
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnReady
                && root);
        plan = open(root, &planReport);
        REQUIRE(planReport.status == rgnMemoryLimit);
        if (plan)
            REQUIRE(rgnPlanDestroy(plan) == rgnReady);
        REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
        root = NULL;
        search.maximumStates = 1024;
        search.strategy = (RgnSteeringKey){"host.search", 11};
        REQUIRE(profileRootComposedSections(
                    0, 0, &configuration, &composition, &additions, &root, &report, 100000, 262144)
                    == rgnReady
                && root);
        plan = open(root, &planReport);
        REQUIRE(planReport.status == rgnUnsupported);
        if (plan)
            REQUIRE(rgnPlanDestroy(plan) == rgnReady);
    }
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
}
static void recoverySections(int category) {
    char key[] = "rgn.seek";
    double weightsValue[] = {1, .5, 0};
    RgnNavigationFollowing selected = following;
    selected.strategy = (RgnSteeringKey){key, sizeof(key) - 1};
    selected.weights = weightsValue;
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
    if (category == 0 || category == 3) {
        if (category == 3) {
            key[0] = 'X';
            weightsValue[0] = 99;
            settings.recovery.afterDeviation = rgnRecoveryStop;
        }
        for (uint32_t repair = 0; repair < 2; ++repair) {
            RgnNavigationSectionInfo info;
            REQUIRE(rgnNavigationProfileInspectSections(root, repair, &info) == rgnReady);
            REQUIRE(info.execution.hasRecovery && info.execution.recovery.hasRejoin
                    && info.execution.recovery.maximumPositionError == .2
                    && info.execution.recovery.maximumVelocityError == .3
                    && info.execution.recovery.afterDeviation == rgnRecoveryReplan
                    && info.execution.recovery.afterStaleInput == rgnRecoveryWaitForObservation
                    && info.execution.recovery.rejoinDuringPhase == 1
                    && (info.origins.profile & rgnProfileRequestExecution)
                    && (info.origins.profile & rgnProfileRequestFollowing)
                    && info.following.maximumRecoveryPhases == 4
                    && equalKey(info.following.strategy, "rgn.seek")
                    && info.following.weights[0] == 1);
        }
    } else if (category == 1) {
        navigation.repairRevision = (RgnRevision){204, 1};
        RgnNavigationSections replacement = {.execution = &execution};
        RgnNavigationProfile* child = NULL;
        accepted(root, &replacement, &child);
        RgnNavigationSectionInfo info;
        REQUIRE(rgnNavigationProfileInspectSections(child, 0, &info) == rgnReady
                && !info.execution.hasRecovery
                && (info.origins.request & rgnProfileRequestExecution));
        REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
        replacement.following = &selected;
        refused(root, &replacement, rgnRefused);
        navigation.repairRevision = (RgnRevision){0};
    } else if (category == 4) {
        RgnPlanReport planReport;
        RgnPlan* plan = open(root, &planReport);
        REQUIRE(planReport.status == rgnReady && planReport.phases);
        drive(plan);
        REQUIRE(rgnPlanDestroy(plan) == rgnReady);
    }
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
    return profileRootConfiguredImpl(permissions,
                                     1,
                                     NULL,
                                     0,
                                     legacy,
                                     NULL,
                                     selected,
                                     output,
                                     &composition,
                                     report,
                                     work,
                                     262144,
                                     NULL,
                                     &extra);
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
    if (category == 4)
        values.following = NULL;
    RgnNavigationProfileSections common = {&values, 128, 8, 65536};
    RgnNavigationProfile* root = NULL;
    RgnNavigationCompositionReport report;
    REQUIRE(commonRoot(
                &common, NULL, rgnProfileRequestExecution, &report, &root, 100000, 8, 65536, NULL)
                == rgnReady
            && root);
    const uint64_t used = report.work, followingBytes = report.followingPeakBytes;
    if (category == 3) {
        commonWeights[0] = 99;
        selectedExecution.recovery.afterDeviation = rgnRecoveryStop;
    }
    if (category == 0 || category == 3) {
        for (uint32_t repair = 0; repair < 2; ++repair) {
            RgnNavigationSectionInfo info;
            REQUIRE(rgnNavigationProfileInspectSections(root, repair, &info) == rgnReady);
            REQUIRE(info.execution.hasRecovery
                    && info.execution.recovery.afterDeviation == rgnRecoveryReplan
                    && info.execution.recovery.afterStaleInput == rgnRecoveryWaitForObservation
                    && !(info.origins.profile & rgnProfileRequestExecution)
                    && !(info.origins.request & rgnProfileRequestExecution)
                    && info.following.weights[0] == 1 && info.following.maximumRecoveryPhases == 4
                    && !(info.origins.profile & rgnProfileRequestFollowing));
        }
    } else if (category == 1) {
        navigation.repairRevision = (RgnRevision){204, 1};
        RgnNavigationSections replace = {.execution = &execution};
        RgnNavigationProfile* child = NULL;
        accepted(root, &replace, &child);
        RgnNavigationSectionInfo info;
        REQUIRE(rgnNavigationProfileInspectSections(child, 0, &info) == rgnReady
                && !info.execution.hasRecovery
                && (info.origins.request & rgnProfileRequestExecution));
        REQUIRE(rgnNavigationProfileDestroy(child) == rgnReady);
        navigation.repairRevision = (RgnRevision){0};
    } else if (category == 4) {
        RgnPlanReport planned;
        RgnPlan* plan = open(root, &planned);
        REQUIRE(planned.status == rgnReady);
        drive(plan);
        REQUIRE(rgnPlanDestroy(plan) == rgnReady);
    }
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
    const char* categories[] = {
        "resolution", "permissions", "resources", "lifetime", "integration"};
    for (int category = 0; category < 5; ++category)
        if (!strcmp(argv[1], categories[category])) {
            composed(category);
            recoverySections(category);
            commonSections(category);
        }
    if (!strcmp(argv[1], "resolution"))
        resolution();
    else if (!strcmp(argv[1], "permissions"))
        permissions();
    else if (!strcmp(argv[1], "resources"))
        resources();
    else if (!strcmp(argv[1], "lifetime"))
        lifetime();
    else if (!strcmp(argv[1], "integration"))
        integration();
    else
        REQUIRE(0);
    puts("PASS section request contract");
    return 0;
}
