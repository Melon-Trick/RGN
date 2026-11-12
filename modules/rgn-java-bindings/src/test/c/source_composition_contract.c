// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include "search_factory_fixture.h"
#include "incremental_factory_fixture.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CREDITS 10000000
static void check(int value, int line) {
    if (!value) {
        fprintf(stderr, "source composition contract failed at line %d\n", line);
        exit(1);
    }
}
#define REQUIRE(value) check((value), __LINE__)
static const RgnRevision worldRevision = {7, 1}, requestRevision = {22, 1};
static const RgnSessionRevisions revisions = {{23, 1}, {24, 1}};
static const RgnTriangle triangles[] = {{{0, 0, -3}, {0, 0, 3}, {6, 0, 3}},
                                        {{0, 0, -3}, {6, 0, 3}, {6, 0, -3}},
                                        {{12, 0, -3}, {12, 0, 3}, {18, 0, 3}},
                                        {{12, 0, -3}, {18, 0, 3}, {18, 0, -3}}};
static const RgnGroundGeometryInput groundGeometry = {.revision = {7, 1},
                                                      .localBounds = {{-1, -1, -4}, {19, 4, 4}},
                                                      .up = rgnPositiveY,
                                                      .cellSize = .5,
                                                      .cellHeight = .125,
                                                      .bodyHeight = 1,
                                                      .bodyRadius = .125,
                                                      .climb = .25,
                                                      .inputError = 1e-5,
                                                      .slopeDegrees = 45,
                                                      .contourErrorCells = 1.3F,
                                                      .edgeLengthCells = 12,
                                                      .verticesPerPolygon = 6,
                                                      .temporaryBytes = 1 << 24,
                                                      .retainedBytes = 1 << 22,
                                                      .cells = 1 << 20};
static const RgnGroundProfileSource groundSource = {2, 1, 256, 1 << 22};
static const RgnVolumeGeometryInput volumeGeometry = {.revision = {8, 1},
                                                      .origin = {0, 2, -2},
                                                      .localBounds = {{0, 0, 0}, {16, 4, 4}},
                                                      .maximumDepth = 3,
                                                      .temporaryBytes = 1 << 20,
                                                      .retainedBytes = 1 << 20,
                                                      .cells = 1024};
static const RgnVolumeSourceLimits volumeSource = {1 << 22, 1 << 22, 128};
static const RgnVolumeVariant variant = {{0, 0, 0}, 0};
static const RgnSteeringKey surface = {"surface", 7}, space = {"space", 5},
                            transfer = {"transfer", 8};
static const RgnNavigationContextLimits contextLimits = {16, 16, 16, 1 << 20, CREDITS, 65536};
static int sharedCatalogue;
static RgnTestSearchFactory* selectedFactory;
static RgnTestIncrementalFactory* selectedRepair;
static int selectedRepairLayer = -1;
static RgnStatus captureComposition(const RgnNavigationSourceComposition* input,
                                    const RgnNavigationContextLimits* limits,
                                    RgnNavigationContext** output,
                                    RgnNavigationContextReport* report) {
    if (selectedRepair) {
        const RgnNavigationRegistries registries = {NULL,
                                                    rgnTestIncrementalRegistry(selectedRepair)};
        return rgnNavigationContextCompositionWithRegistries(
            &registries, input, limits, output, report);
    }
    return selectedFactory
               ? rgnNavigationContextCompositionWithSearchRegistry(
                     rgnTestSearchRegistry(selectedFactory), input, limits, output, report)
               : rgnNavigationContextComposition(input, limits, output, report);
}
typedef struct Host {
    unsigned acquisitions, samples, classifications, validations;
    unsigned body42, body43, multiple;
    int malformed, badPolicy, blocked;
    RgnStatus acquireStatus;
    RgnNavigationContext* context;
} Host;
static RgnStatus
acquire(void* user, uint64_t body, RgnRevision* policy, uint64_t available, uint64_t* work) {
    Host* host = user;
    ++host->acquisitions;
    REQUIRE(body == 42 || body == 43);
    if (host->context)
        REQUIRE(rgnNavigationContextDestroy(host->context) == rgnReentrant);
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    *policy = (RgnRevision){body, host->badPolicy ? 0 : 1};
    return host->acquireStatus;
}
static RgnStatus sample(void* user,
                        uint64_t body,
                        const RgnRevision* policy,
                        uint32_t polygon,
                        const RgnVec3* point,
                        RgnState* states,
                        uint64_t capacity,
                        uint64_t* count,
                        uint64_t available,
                        uint64_t* work) {
    Host* host = user;
    (void)polygon;
    ++host->samples;
    REQUIRE(policy->identity == body && policy->revision == 1);
    if (body == 42)
        ++host->body42;
    else
        ++host->body43;
    REQUIRE(capacity == 2);
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    *count = host->malformed == 1 ? capacity + 1 : 2;
    states[0] = (RgnState){
        .position = {point->x, .5, point->z}, .support = point->x < 8 ? 1 : 2, .hasSupport = 1};
    states[1] = states[0];
    states[1].velocity.x = .1;
    if (host->malformed == 2)
        states[1].reserved = 1;
    ++host->multiple;
    return rgnReady;
}
static RgnStatus classify(
    void* user, const RgnBounds* bounds, uint32_t* region, uint64_t available, uint64_t* work) {
    Host* host = user;
    ++host->classifications;
    REQUIRE(bounds->minimum.x == 0 && bounds->maximum.x == 16);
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
    REQUIRE(body == 42 || body == 43);
    REQUIRE(rgnPlanDestroy(NULL) == rgnReentrant);
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    if (phase->model.identity == 3)
        return phase->initial.support == phase->terminal.support ? rgnReady : rgnCollision;
    if (phase->model.identity == 5) {
        REQUIRE(!phase->initial.hasSupport && !phase->terminal.hasSupport
                && bounds->minimum.y >= 2);
        return rgnReady;
    }
    REQUIRE(phase->model.identity == 4);
    if (phase->initial.hasSupport && (body == 43 || host->blocked) && phase->initial.position.x < 4)
        return rgnCollision;
    return rgnReady;
}
typedef struct Setup {
    RgnGroundSamplingProvider sampling;
    RgnGroundMeshSource groundGeometry;
    RgnVolumeGeometrySource volumeGeometry;
    RgnNavigationGroundDomain ground;
    RgnNavigationVolumeDomain volume;
    RgnNavigationSourcePort ports[6];
    RgnNavigationSourceTransfer transfers[3];
    RgnNavigationSourceComposition input;
} Setup;
static void setup(Setup* s, Host* host) {
    *s = (Setup){0};
    s->sampling = (RgnGroundSamplingProvider){acquire, sample, host, 2, 2 * sizeof(RgnState)};
    s->groundGeometry = (RgnGroundMeshSource){.kind = rgnGeometryConstruct,
                                              .build = &groundGeometry,
                                              .triangles = triangles,
                                              .triangleCount = 4};
    s->volumeGeometry = (RgnVolumeGeometrySource){
        .kind = rgnGeometryConstruct, .build = &volumeGeometry, .classify = classify, .user = host};
    s->ground =
        (RgnNavigationGroundDomain){&s->groundGeometry, &groundSource, &s->sampling, &surface, 1};
    s->volume = (RgnNavigationVolumeDomain){.geometry = &s->volumeGeometry,
                                            .source = &volumeSource,
                                            .variants = &variant,
                                            .variantCount = 1,
                                            .movements = &space,
                                            .movementCount = 1,
                                            .translation = {0, 2, -2}};
    s->ports[0] = (RgnNavigationSourcePort){
        rgnSourceGround, 0, {.position = {3, .5, 0}, .support = 1, .hasSupport = 1}};
    s->ports[1] = (RgnNavigationSourcePort){rgnSourceVolume, 0, {.position = {3, 1, 2}}};
    s->ports[2] = s->ports[0];
    s->ports[2].state.position.x = 5;
    s->ports[3] = s->ports[1];
    s->ports[3].state.position.x = 5;
    s->ports[4] = s->ports[1];
    s->ports[4].state.position.x = 13;
    s->ports[5] = s->ports[0];
    s->ports[5].state.position.x = 13;
    s->ports[5].state.support = 2;
    s->transfers[0] = (RgnNavigationSourceTransfer){0, 1, transfer, 2};
    s->transfers[1] = (RgnNavigationSourceTransfer){2, 3, transfer, 2};
    s->transfers[2] = (RgnNavigationSourceTransfer){4, 5, transfer, 2};
    s->input = (RgnNavigationSourceComposition){&s->ground,
                                                &s->volume,
                                                s->ports,
                                                s->transfers,
                                                6,
                                                3,
                                                rgnSourceGround,
                                                rgnSourceGround,
                                                {16, 16, 16, 1024, 1 << 23, 1 << 23}};
}
static RgnStatus assembleProfileWithRouting(int alternate,
                                            const RgnProfileMovementExtensions* extensions,
                                            uint32_t commonDomains,
                                            uint32_t profileDomains,
                                            uint64_t bytes,
                                            uint64_t work,
                                            RgnNavigationProfile** result,
                                            RgnNavigationCompositionReport* report) {
    const RgnNavigationProfileInput input = {.profile = {200, alternate ? 2 : 1},
                                             .catalogue = {201, 1},
                                             .strategy = alternate ? rgnDijkstra : rgnAStar,
                                             .positionError = 1e-6,
                                             .velocityError = 1e-6,
                                             .timeError = 1e-6,
                                             .maximumStep = .125,
                                             .searchStates = 4096,
                                             .queueEntries = 8192,
                                             .searchBytes = 1 << 24,
                                             .pathBytes = 1 << 20,
                                             .checkBytes = 1 << 20,
                                             .sequencePhases = 128,
                                             .sequenceScratchBytes = 1 << 20,
                                             .sequenceBytes = 1 << 20,
                                             .samplingBytes = 65536,
                                             .work = work,
                                             .inputBytes = bytes,
                                             .movementEntries = 3,
                                             .movementKeyBytes = 64,
                                             .catalogueBytes = 8192,
                                             .selectionBytes = 8192};
    RgnNamedProfileMove moves[3] = {0};
    const RgnSteeringKey keys[] = {surface, space, transfer};
    for (unsigned i = 0; i < 3; ++i) {
        moves[i].entry.key = keys[i];
        moves[i].entry.movement =
            (RgnMove){.model = {i == 0   ? 3
                                : i == 1 ? 5
                                         : 4,
                                1},
                      .speed = 40,
                      .acceleration = 100,
                      .range = 20,
                      .maximumDuration = 2,
                      .generationDistance = i == 0   ? 3
                                            : i == 1 ? 12
                                                     : 0,
                      .duration = 2,
                      .costPerSecond = 1,
                      .metric = rgnSpatial,
                      .contact = i == 0 ? rgnContinuousSupport : rgnEndpointSupport,
                      .endpoints = i == 0   ? rgnSupportRequired
                                   : i == 1 ? rgnSupportForbidden
                                            : rgnSupportAny};
        moves[i].entry.maximumControlAcceleration = 100;
        moves[i].entry.hasMaximumControlAcceleration = 1;
    }
    const RgnNavigationRepairSettings repair = {{202, 1}, rgnLpaStar, 0, 1 << 24, 1024};
    const RgnNavigationProfileOptions options = {.repair = &repair};
    const RgnNavigationProfileAssembly assembly = {.input = &input,
                                                   .catalogue = moves,
                                                   .catalogueCount = 3,
                                                   .selection = keys,
                                                   .selectionCount = 3,
                                                   .options = &options};
    if (sharedCatalogue) {
        RgnMovementCatalogueRow rows[3] = {0};
        RgnMovementDescription descriptions[3] = {0};
        REQUIRE(!extensions || (!extensions->transferCount && !extensions->modelCount));
        for (unsigned index = 0; index < 3; ++index) {
            const RgnMove* move = &moves[index].entry.movement;
            descriptions[index] = (RgnMovementDescription){
                .maximumSpeed = move->speed,
                .maximumAcceleration = move->acceleration,
                .maximumRange = move->range,
                .maximumDuration = move->maximumDuration,
                .costPerSecond = move->costPerSecond,
                .fixedCost = move->fixedCost,
                .maximumControlAcceleration = moves[index].entry.maximumControlAcceleration,
                .priority = move->priority,
                .metric = move->metric,
                .contact = move->contact,
                .endpoints = move->endpoints,
                .hasMaximumControlAcceleration = 1};
            rows[index] = (RgnMovementCatalogueRow){keys[index],
                                                    {move->model, &descriptions[index], NULL},
                                                    {move->generationDistance, &move->duration, 1}};
        }
        const RgnMovementCatalogueInput source = {.entries = rows,
                                                  .entryCount = 3,
                                                  .revision = {201, 1},
                                                  .maximumEntries = 3,
                                                  .maximumKeyBytes = 64,
                                                  .maximumDurations = 3,
                                                  .maximumBytes = 8192,
                                                  .conversionBytes = 8192,
                                                  .work = CREDITS};
        RgnMovementCatalogue* catalogue = NULL;
        RgnMovementCatalogueReport built;
        REQUIRE(rgnMovementCatalogueCreate(&source, &catalogue, &built) == rgnReady);
        RgnNavigationProfileAssembly owned = assembly;
        owned.catalogue = NULL;
        owned.catalogueCount = 0;
        const RgnMovementCatalogueUse use = {catalogue, NULL, 0, 3};
        const RgnNavigationProfilePolicies policies = {commonDomains, profileDomains, 0, 0};
        const RgnStatus status = rgnNavigationProfileAssembleWithCatalogue(
            &owned, NULL, &policies, NULL, NULL, &use, result, report);
        REQUIRE(rgnMovementCatalogueDestroy(catalogue) == rgnReady);
        return status;
    }
    if (selectedRepair) {
        const RgnNavigationRepairSelection repair = {{"test.repair", 11}, {202, 1}, 1 << 24, 1024};
        const RgnNavigationProfileOptions options = {
            .allowedRequestSections = selectedRepairLayer >= 0 ? rgnProfileRequestIncremental : 0};
        const RgnNavigationProfileComposition composition = {
            .common = {190, 1},
            .effective = {200, alternate ? 4 : 3},
            .capture = {8192, 8, 8, 8, 16, 65536},
            .setup = {4096, 8, 65536},
            .maximumStrategyKeyBytes = 128,
            .repair = selectedRepairLayer >= 0 ? NULL : &repair};
        RgnNavigationProfileAssembly selected = assembly;
        selected.options = &options;
        selected.composition = &composition;
        if (selectedRepairLayer >= 0)
            return rgnTestRepairLayersAssemble(&selected,
                                               extensions,
                                               NULL,
                                               NULL,
                                               selectedRepairLayer,
                                               1 << 24,
                                               1024,
                                               result,
                                               report);
        return rgnNavigationProfileAssembleWithMovementModels(
            &selected, extensions, result, report);
    }
    if (selectedFactory) {
        const RgnSearchKey key = {"test.native", 11};
        const RgnNavigationProfileSearchKeys keys = {&key, NULL};
        const RgnNavigationSections empty = {0};
        const RgnNavigationProfileSections common = {&empty, 128, 0, 0};
        const RgnNavigationProfileComposition composition = {.common = {190, 1},
                                                             .effective = {200, alternate ? 4 : 3},
                                                             .capture = {8192, 8, 8, 8, 16, 65536},
                                                             .setup = {4096, 8, 65536},
                                                             .maximumStrategyKeyBytes = 128};
        RgnNavigationProfileAssembly selected = assembly;
        selected.common = &common;
        selected.composition = &composition;
        const RgnNavigationProfilePolicies policies = {commonDomains, profileDomains, 0, 0};
        return rgnNavigationProfileAssembleWithSearchKeys(
            &selected, extensions, &policies, &keys, result, report);
    }
    if (commonDomains || profileDomains)
        return rgnNavigationProfileAssembleWithRoutingDomains(
            &assembly, extensions, commonDomains, profileDomains, result, report);
    return rgnNavigationProfileAssembleWithMovementModels(&assembly, extensions, result, report);
}
static RgnStatus assembleProfileWithExtensions(int alternate,
                                               const RgnProfileMovementExtensions* extensions,
                                               uint64_t bytes,
                                               uint64_t work,
                                               RgnNavigationProfile** result,
                                               RgnNavigationCompositionReport* report) {
    return assembleProfileWithRouting(alternate, extensions, 0, 0, bytes, work, result, report);
}
static RgnStatus assembleProfile(int alternate,
                                 const RgnProfileGravityTransfer* transfers,
                                 uint64_t count,
                                 uint64_t bytes,
                                 uint64_t work,
                                 RgnNavigationProfile** result,
                                 RgnNavigationCompositionReport* report) {
    const RgnProfileMovementExtensions extensions = {transfers, NULL, count, 0};
    return assembleProfileWithExtensions(alternate, &extensions, bytes, work, result, report);
}
static RgnNavigationProfile* profile(int alternate) {
    RgnNavigationProfile* result = NULL;
    RgnNavigationCompositionReport report;
    REQUIRE(assembleProfile(alternate, NULL, 0, 8192, CREDITS, &result, &report) == rgnReady
            && result);
    return result;
}
static void gravityTable(void) {
    RgnProfileGravityTransfer transfer = {2, {0, 16}, {-16, 0}, {0, 16}, {0, 16}};
    RgnNavigationProfile* profile = NULL;
    RgnNavigationCompositionReport report;
    REQUIRE(assembleProfile(0, &transfer, 1, 8192, CREDITS, &profile, &report) == rgnReady
            && profile);
    const uint64_t exact = report.work;
    REQUIRE(rgnNavigationProfileDestroy(profile) == rgnReady && exact > 0);
    REQUIRE(assembleProfile(0, &transfer, 1, 8192, exact, &profile, &report) == rgnReady);
    REQUIRE(rgnNavigationProfileDestroy(profile) == rgnReady);
    REQUIRE(assembleProfile(0, &transfer, 1, 8192, exact - 1, &profile, &report) == rgnWorkLimit
            && !profile);
    REQUIRE(assembleProfile(0, &transfer, 1, sizeof(transfer) - 1, CREDITS, &profile, &report)
                == rgnMemoryLimit
            && !profile && report.work == 0);
    REQUIRE(assembleProfile(0, NULL, 1, 8192, CREDITS, &profile, &report) == rgnInvalid
            && !profile);
    RgnProfileGravityTransfer invalid[] = {transfer, transfer};
    REQUIRE(assembleProfile(0, invalid, 2, 8192, CREDITS, &profile, &report) == rgnInvalid
            && !profile);
    invalid[1].catalogueIndex = 1;
    REQUIRE(assembleProfile(0, invalid, 2, 8192, CREDITS, &profile, &report) == rgnInvalid
            && !profile);
    transfer.catalogueIndex = 3;
    REQUIRE(assembleProfile(0, &transfer, 1, 8192, CREDITS, &profile, &report) == rgnInvalid
            && !profile);
}
static RgnStatus rejectedPrediction(void* user,
                                    const RgnHostMovementRequest* request,
                                    const RgnVec3* gravity,
                                    uint64_t available,
                                    RgnHostMovementPrediction* output,
                                    uint64_t* work) {
    (void)user;
    (void)request;
    (void)gravity;
    (void)available;
    (void)output;
    (void)work;
    return rgnUnsupported;
}
static RgnStatus rejectedSample(void* user,
                                const RgnHostMovementCandidate* candidate,
                                double elapsed,
                                uint64_t available,
                                RgnHostMovementSample* output,
                                uint64_t* work) {
    (void)user;
    (void)candidate;
    (void)elapsed;
    (void)available;
    (void)output;
    (void)work;
    return rgnUnsupported;
}
static RgnStatus rejectedBounds(void* user,
                                const RgnHostMovementCandidate* candidate,
                                double begin,
                                double end,
                                uint64_t available,
                                RgnBounds* output,
                                uint64_t* work) {
    (void)user;
    (void)candidate;
    (void)begin;
    (void)end;
    (void)available;
    (void)output;
    (void)work;
    return rgnUnsupported;
}
static void hostTable(void) {
    const RgnHostMovementDefinition definition = {.model = {4, 2},
                                                  .predict = rejectedPrediction,
                                                  .evaluate = rejectedSample,
                                                  .enclose = rejectedBounds};
    RgnHostMovementModel* model = NULL;
    uint64_t required = 0;
    REQUIRE(rgnHostMovementModelCreate(&definition, 0, &model, &required) == rgnMemoryLimit
            && !model && required > 0);
    uint64_t bytes = 0;
    REQUIRE(rgnHostMovementModelCreate(&definition, required - 1, &model, &bytes) == rgnMemoryLimit
            && !model && bytes == required);
    REQUIRE(rgnHostMovementModelCreate(&definition, required, &model, &bytes) == rgnReady && model
            && bytes == required);
    const RgnProfileHostMovement hosted = {2, model, 0, 2};
    RgnProfileMovementExtensions extensions = {.models = &hosted, .modelCount = 1};
    RgnNavigationProfile* resolved = NULL;
    RgnNavigationCompositionReport report;
    REQUIRE(assembleProfileWithExtensions(0, &extensions, 8192, CREDITS, &resolved, &report)
                == rgnReady
            && resolved);
    const uint64_t exact = report.work;
    REQUIRE(rgnHostMovementModelDestroy(model) == rgnAuthorityUnresolved);
    REQUIRE(rgnNavigationProfileDestroy(resolved) == rgnReady);
    REQUIRE(assembleProfileWithExtensions(0, &extensions, 8192, exact, &resolved, &report)
                == rgnReady
            && resolved);
    REQUIRE(rgnNavigationProfileDestroy(resolved) == rgnReady);
    REQUIRE(assembleProfileWithExtensions(0, &extensions, 8192, exact - 1, &resolved, &report)
                == rgnWorkLimit
            && !resolved);
    REQUIRE(assembleProfileWithExtensions(
                0, &extensions, sizeof(hosted) - 1, CREDITS, &resolved, &report)
                == rgnMemoryLimit
            && !resolved && !report.work);
    const RgnProfileHostMovement repeated[] = {hosted, hosted};
    extensions.models = repeated;
    extensions.modelCount = 2;
    REQUIRE(assembleProfileWithExtensions(0, &extensions, 8192, CREDITS, &resolved, &report)
                == rgnInvalid
            && !resolved);
    const RgnProfileGravityTransfer conflicting = {2, {0, 16}, {-16, 0}, {0, 16}, {0, 16}};
    extensions = (RgnProfileMovementExtensions){&conflicting, &hosted, 1, 1};
    REQUIRE(assembleProfileWithExtensions(0, &extensions, 8192, CREDITS, &resolved, &report)
                == rgnInvalid
            && !resolved);
    REQUIRE(rgnHostMovementModelDestroy(model) == rgnReady);
}
static RgnAgentRequest*
agent(RgnNavigationContext* context, Host* host, uint64_t body, int repair, int domain) {
    RgnAgentRequest* request = NULL;
    REQUIRE(rgnNavigationContextAgent(context, body, &request) == rgnReady);
    RgnNavigationProfile* p = profile(body == 43);
    REQUIRE(rgnAgentRequestUsingProfile(request, p) == rgnReady);
    REQUIRE(rgnNavigationProfileDestroy(p) == rgnReady);
    const RgnAgentWorldInput world = {worldRevision, {0, -10, 0}, validate, host};
    REQUIRE(rgnAgentRequestIn(request, &world) == rgnReady);
    if (repair)
        REQUIRE(rgnAgentRequestPlanning(request, &world) == rgnReady);
    const RgnState start = {
        .position = {1, domain == rgnSourceVolume ? 1 : .5, domain == rgnSourceVolume ? 2 : 0},
        .hasSupport = domain == rgnSourceGround,
        .support = 1};
    RgnState goal = start;
    goal.position.x = domain == rgnSourceVolume ? 13 : 15;
    if (domain == rgnSourceGround)
        goal.support = 2;
    REQUIRE(rgnAgentRequestFrom(request, &start) == rgnReady);
    REQUIRE(rgnAgentRequestGoal(request, &goal) == rgnReady);
    return request;
}
static RgnStatus
open(RgnAgentRequest* request, int repair, uint64_t work, RgnPlan** plan, RgnPlanReport* report) {
    if (!repair)
        return rgnAgentRequestOpen(request, &requestRevision, work, plan, report);
    RgnSessionReport session;
    const RgnStatus status =
        rgnAgentRequestOpenSession(request, &revisions, &requestRevision, work, plan, &session);
    *report = session.plan;
    return status;
}
static RgnStatus finish(RgnPlan* plan, RgnPlanReport* report, RgnStatus status) {
    for (unsigned i = 0; status == rgnPlanning && i < 10000; ++i)
        status = rgnPlanAdvance(plan, 64, report);
    return status;
}
static void release(RgnPlan* plan, RgnAgentRequest* request, RgnNavigationContext* context) {
    if (plan)
        REQUIRE(rgnPlanDestroy(plan) == rgnReady);
    REQUIRE(rgnAgentRequestDestroy(request) == rgnReady);
    REQUIRE(rgnNavigationContextDestroy(context) == rgnReady);
}
static void
integrateAxis(double* position, double* velocity, double first, double last, double dt) {
    *position += *velocity * dt + (2 * first + last) * dt * dt / 6;
    *velocity += (first + last) * dt / 2;
}
static void drive(RgnPlan* plan, uint64_t body, int repair) {
    const RgnRevision grant = {45, 1};
    RgnExecutionReport report;
    if (repair) {
        RgnSessionAdmissionReport admission;
        REQUIRE(rgnSessionAdmit(plan, &grant, CREDITS, &admission) == rgnReady
                && admission.committed);
        report = admission.execution;
    } else
        REQUIRE(rgnExecutionAdmit(plan, &grant, &report) == rgnReady);
    RgnObservation observed = {.source = worldRevision,
                               .state = {.position = {1, .5, 0}, .support = 1, .hasSupport = 1},
                               .body = body,
                               .version = 1};
    unsigned advances = 0, transfers = 0;
    for (unsigned tick = 0; tick < 10000 && report.phase != rgnExecCompleted; ++tick) {
        RgnExecutionCommand command;
        REQUIRE(rgnExecutionPropose(plan, &observed, .125, &command, &report) == rgnReady
                && command.sequence);
        observed.owner = grant;
        observed.hasOwner = 1;
        if (command.kind == rgnCommandAdvance) {
            ++advances;
            if (command.phase.model.identity == 4)
                ++transfers;
            RgnExecutionSamples samples;
            REQUIRE(rgnExecutionSample(plan, command.sequence, &worldRevision, 64, &samples)
                    == rgnReady);
            const double dt = command.end - command.begin;
            // Cubic fixture acceleration is affine: integrate it exactly. Poses
            // and velocities in receipts never copy a planner target/sample.
            integrateAxis(&observed.state.position.x,
                          &observed.state.velocity.x,
                          samples.begin.acceleration.x,
                          samples.end.acceleration.x,
                          dt);
            integrateAxis(&observed.state.position.y,
                          &observed.state.velocity.y,
                          samples.begin.acceleration.y,
                          samples.end.acceleration.y,
                          dt);
            integrateAxis(&observed.state.position.z,
                          &observed.state.velocity.z,
                          samples.begin.acceleration.z,
                          samples.end.acceleration.z,
                          dt);
            observed.time += dt;
            // Host contacts come from the two fixture platforms, including
            // takeoff and landing; no candidate support ID is trusted here.
            observed.state.hasSupport =
                fabs(observed.state.position.y - .5) < 1e-6
                && fabs(observed.state.velocity.y) < 1e-6 && observed.state.position.z >= -3
                && observed.state.position.z <= 3
                && ((observed.state.position.x >= 0 && observed.state.position.x <= 6)
                    || (observed.state.position.x >= 12 && observed.state.position.x <= 18));
            observed.state.support =
                observed.state.hasSupport ? (observed.state.position.x < 8 ? 1 : 2) : 0;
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
    REQUIRE(advances && transfers && report.phase == rgnExecCompleted && report.hasArrival
            && !report.arrival.hasOwner);
    REQUIRE(fabs(observed.state.position.x - 15) < 1e-6
            && fabs(observed.state.position.y - .5) < 1e-6 && fabs(observed.state.position.z) < 1e-6
            && observed.state.hasSupport && observed.state.support == 2
            && fabs(observed.state.velocity.x) < 1e-6 && fabs(observed.state.velocity.y) < 1e-6
            && fabs(observed.state.velocity.z) < 1e-6);
}
static void consumeJourneys(RgnNavigationContext* context, Host* host) {
    const unsigned classified = host->classifications;
    for (unsigned body = 42; body < 44; ++body)
        for (int repair = 0; repair < 2; ++repair) {
            RgnAgentRequest* request = agent(context, host, body, repair, rgnSourceGround);
            RgnPlan* plan;
            RgnPlanReport report;
            RgnStatus status = open(request, repair, CREDITS, &plan, &report);
            status = finish(plan, &report, status);
            if (status != rgnReady)
                fprintf(stderr,
                        "body=%u repair=%d status=%u work=%llu\n",
                        body,
                        repair,
                        status,
                        (unsigned long long)report.work);
            REQUIRE(status == rgnReady && report.phases > 2);
            RgnNavigationSourceCompositionReport stats;
            REQUIRE(rgnPlanSourceComposition(plan, &stats) == rgnReady && stats.ports == 6
                    && stats.transfers == 3 && stats.retainedBytes);
            unsigned departures = 0;
            for (uint64_t i = 0; i < report.phases; ++i) {
                RgnPhase phase;
                REQUIRE(rgnPlanPhase(plan, i, &phase) == rgnReady);
                if (phase.model.identity == 4 && phase.initial.hasSupport) {
                    ++departures;
                    REQUIRE(phase.initial.position.x == (body == 42 ? 3 : 5));
                    REQUIRE(phase.terminal.position.y == 3 && phase.terminal.position.z == 0);
                }
            }
            REQUIRE(departures == 1 && host->classifications == classified);
            drive(plan, body, repair);
            REQUIRE(rgnPlanDestroy(plan) == rgnReady
                    && rgnAgentRequestDestroy(request) == rgnReady);
        }
    REQUIRE(host->acquisitions == 4 && host->body42 && host->body43 && host->multiple);
}
static void journeys(void) {
    Host host = {0};
    Setup s;
    setup(&s, &host);
    RgnNavigationContext* context;
    RgnNavigationContextReport created;
    REQUIRE(captureComposition(&s.input, &contextLimits, &context, &created) == rgnReady);
    if (selectedFactory)
        REQUIRE(rgnTestSearchDestroy(selectedFactory) == rgnAuthorityUnresolved);
    // Mutate setup arrays after capture: no borrowed DTO table survives creation.
    s.ports[0].state.position.x = 999;
    s.transfers[0].movement = (RgnSteeringKey){NULL, 0};
    consumeJourneys(context, &host);
    REQUIRE(rgnNavigationContextDestroy(context) == rgnReady);
}
static void ownership(void) {
    Host host = {0};
    Setup s;
    setup(&s, &host);
    RgnNavigationContext* context;
    RgnNavigationContextReport created;
    REQUIRE(captureComposition(&s.input, &contextLimits, &context, &created) == rgnReady);
    host.context = context;
    RgnAgentRequest* request = agent(context, &host, 42, 0, rgnSourceGround);
    REQUIRE(rgnNavigationContextDestroy(context) == rgnAuthorityUnresolved);
    RgnPlan* plan;
    RgnPlanReport report;
    RgnStatus status = open(request, 0, CREDITS, &plan, &report);
    REQUIRE(status == rgnPlanning && rgnAgentRequestDestroy(request) == rgnAuthorityUnresolved);
    REQUIRE(finish(plan, &report, status) == rgnReady);
    REQUIRE(rgnPlanDestroy(plan) == rgnReady);
    for (int mode = 0; mode < 4; ++mode) {
        host.acquireStatus = mode == 0 ? rgnUnsupported : rgnReady;
        host.badPolicy = mode == 1;
        host.malformed = mode >= 2 ? mode - 1 : 0;
        status = open(request, 0, CREDITS, &plan, &report);
        status = finish(plan, &report, status);
        REQUIRE(status == (mode == 0 ? rgnUnsupported : rgnCallbackFailure));
        if (plan)
            REQUIRE(rgnPlanDestroy(plan) == rgnReady);
    }
    release(NULL, request, context);
    for (int mode = 0; mode < 2; ++mode) {
        Host untouched = {0};
        setup(&s, &untouched);
        const RgnSteeringKey unknown = {"unknown", 7};
        s.ground.movements = &unknown;
        if (mode)
            s.ground.movementCount = 0;
        REQUIRE(captureComposition(&s.input, &contextLimits, &context, &created) == rgnReady);
        request = agent(context, &untouched, 42, 0, rgnSourceGround);
        RgnStatus status = open(request, 0, CREDITS, &plan, &report);
        if (!mode)
            REQUIRE(status == rgnInvalid && !plan && !untouched.acquisitions && !untouched.samples);
        else {
            // Empty role means no intra-Ground movement, never catalogue activation.
            REQUIRE(status == rgnPlanning && plan);
            REQUIRE(finish(plan, &report, status) == rgnNoPath && untouched.acquisitions == 1);
        }
        release(plan, request, context);
    }
}
static void resources(void) {
    Host host = {0};
    Setup s;
    setup(&s, &host);
    RgnNavigationContext* context;
    RgnNavigationContextReport created;
    REQUIRE(captureComposition(&s.input, &contextLimits, &context, &created) == rgnReady);
    const uint64_t setupWork = created.work, setupBytes = created.peakBytes;
    RgnAgentRequest* request = agent(context, &host, 42, 0, rgnSourceGround);
    uint64_t exact = 0;
    RgnNavigationSourceCompositionReport measured;
    for (int mode = 0; mode < 3; ++mode) {
        RgnPlan* plan;
        RgnPlanReport report;
        RgnStatus status = open(request, 0, mode ? exact - (mode == 2) : CREDITS, &plan, &report);
        status = finish(plan, &report, status);
        if (!mode) {
            exact = report.work;
            REQUIRE(rgnPlanSourceComposition(plan, &measured) == rgnReady);
        }
        REQUIRE(status == (mode == 2 ? rgnWorkLimit : rgnReady));
        if (plan)
            REQUIRE(rgnPlanDestroy(plan) == rgnReady);
    }
    release(NULL, request, context);
    // Verify the two source caps are passed literally, not the old 4/2 DTO caps.
    for (int kind = 0; kind < 2; ++kind)
        for (int shortBy = 0; shortBy < 2; ++shortBy) {
            setup(&s, &host);
            if (kind == 0)
                s.input.limits.maximumRetainedBytes = measured.peakRetainedBytes - shortBy;
            else
                s.input.limits.maximumScratchBytes = measured.peakScratchBytes - shortBy;
            REQUIRE(captureComposition(&s.input, &contextLimits, &context, &created) == rgnReady);
            request = agent(context, &host, 42, 0, rgnSourceGround);
            RgnPlan* plan;
            RgnPlanReport report;
            RgnStatus status = open(request, 0, CREDITS, &plan, &report);
            REQUIRE(status == (shortBy ? rgnMemoryLimit : rgnPlanning));
            release(plan, request, context);
        }
    setup(&s, &host);
    RgnNavigationContextLimits cap = contextLimits;
    cap.work = setupWork;
    cap.maximumBytes = setupBytes;
    REQUIRE(captureComposition(&s.input, &cap, &context, &created) == rgnReady);
    REQUIRE(rgnNavigationContextDestroy(context) == rgnReady);
    cap.work--;
    REQUIRE(captureComposition(&s.input, &cap, &context, &created) == rgnWorkLimit && !context);
    cap.work = setupWork;
    cap.maximumBytes--;
    REQUIRE(captureComposition(&s.input, &cap, &context, &created) == rgnMemoryLimit && !context);
    for (int mode = 0; mode < 5; ++mode) {
        setup(&s, &host);
        cap = contextLimits;
        const unsigned classified = host.classifications;
        if (mode == 0)
            s.input.limits.maximumTransfers = 2;
        if (mode == 1)
            s.input.portCount = UINT64_MAX;
        if (mode == 2)
            cap.inputBytes = 0;
        if (mode == 3)
            s.sampling.maximumConversionBytes--;
        if (mode == 4)
            cap.work = 0;
        REQUIRE(captureComposition(&s.input, &cap, &context, &created)
                    == (mode == 4 ? rgnWorkLimit : rgnMemoryLimit)
                && !context && classified == host.classifications);
    }
    printf("composition setup-work=%llu capture-bytes=%llu plan-work=%llu\n",
           (unsigned long long)setupWork,
           (unsigned long long)setupBytes,
           (unsigned long long)exact);
}
static void frames(void) {
    Host host = {0};
    Setup s;
    RgnNavigationContext* context;
    RgnNavigationContextReport created;
    for (unsigned domain = rgnSourceGround; domain <= rgnSourceVolume; ++domain) {
        setup(&s, &host);
        s.input.portCount = s.input.transferCount = 0;
        s.input.initialDomain = s.input.terminalDomain = domain;
        if (domain == rgnSourceGround)
            s.input.volume = NULL;
        else
            s.input.ground = NULL;
        REQUIRE(captureComposition(&s.input, &contextLimits, &context, &created) == rgnReady);
        RgnAgentRequest* request = agent(context, &host, 42, 0, domain);
        if (domain == rgnSourceGround) {
            RgnState goal = {.position = {5, .5, 0}, .support = 1, .hasSupport = 1};
            REQUIRE(rgnAgentRequestGoal(request, &goal) == rgnReady);
        }
        RgnPlan* plan;
        RgnPlanReport report;
        const RgnState start =
            domain == rgnSourceGround
                ? (RgnState){.position = {1, .5, 0}, .hasSupport = 1, .support = 1}
                : (RgnState){.position = {1, 1, 2}};
        const unsigned absent = domain == rgnSourceGround ? rgnSourceVolume : rgnSourceGround;
        REQUIRE(rgnAgentRequestFromDomain(request, absent, &start) == rgnReady);
        const unsigned acquisitions = host.acquisitions;
        REQUIRE(open(request, 0, CREDITS, &plan, &report) == rgnUnsupported && !plan
                && host.acquisitions == acquisitions);
        REQUIRE(rgnAgentRequestFromDomain(request, domain, &start) == rgnReady);
        REQUIRE(rgnAgentRequestFromDomain(request, UINT32_MAX, &start) == rgnInvalid);
        RgnStatus status = open(request, 0, CREDITS, &plan, &report);
        REQUIRE(finish(plan, &report, status) == rgnReady);
        RgnPhase phase;
        REQUIRE(rgnPlanPhase(plan, 0, &phase) == rgnReady);
        REQUIRE(phase.initial.position.y == (domain == rgnSourceGround ? .5 : 3)
                && phase.initial.position.z == 0);
        REQUIRE(rgnAgentRequestGoalDomain(request, domain, &start) == rgnAuthorityUnresolved);
        release(plan, request, context);
    }
    const RgnPlacementRotation invalid = {0};
    setup(&s, &host);
    s.volume.frame = &invalid;
    unsigned classified = host.classifications;
    REQUIRE(captureComposition(&s.input, &contextLimits, &context, &created) == rgnInvalid
            && !context && classified == host.classifications);
    setup(&s, &host);
    s.ports[1].state.hasSupport = 1;
    REQUIRE(captureComposition(&s.input, &contextLimits, &context, &created) == rgnInvalid
            && !context);
}
static void domains(void) {
    RgnNavigationCompositionReport resolved;
    RgnNavigationProfile* profile = NULL;
    REQUIRE(assembleProfileWithRouting(
                0, NULL, rgnRoutingGround, rgnRoutingBoth, 8192, CREDITS, &profile, &resolved)
                == rgnRefused
            && !profile);
    REQUIRE(assembleProfileWithRouting(0, NULL, 0, UINT32_MAX, 8192, CREDITS, &profile, &resolved)
                == rgnInvalid
            && !profile && !resolved.work);
    Host host = {0};
    Setup s;
    setup(&s, &host);
    RgnNavigationContext* context;
    RgnNavigationContextReport captured;
    REQUIRE(captureComposition(&s.input, &contextLimits, &context, &captured) == rgnReady);
    for (uint32_t selection = rgnRoutingVolume; selection >= rgnRoutingGround; --selection) {
        REQUIRE(
            assembleProfileWithRouting(0, NULL, 0, selection, 8192, CREDITS, &profile, &resolved)
            == rgnReady);
        uint32_t effective = 0;
        REQUIRE(rgnNavigationProfileRoutingDomains(profile, &effective) == rgnReady
                && effective == selection);
        RgnAgentRequest* request = agent(context, &host, 42, 0, rgnSourceGround);
        REQUIRE(rgnAgentRequestUsingProfile(request, profile) == rgnReady);
        REQUIRE(rgnNavigationProfileDestroy(profile) == rgnReady);
        RgnPlan* plan;
        RgnPlanReport report;
        const unsigned acquisitions = host.acquisitions;
        if (selection == rgnRoutingVolume) {
            REQUIRE(open(request, 0, CREDITS, &plan, &report) == rgnUnsupported && !plan
                    && host.acquisitions == acquisitions);
            const RgnState start = {.position = {3, 1, 2}};
            const RgnState end = {.position = {13, 1, 2}};
            REQUIRE(rgnAgentRequestFromDomain(request, rgnSourceVolume, &start) == rgnReady);
            REQUIRE(rgnAgentRequestGoalDomain(request, rgnSourceVolume, &end) == rgnReady);
        } else {
            const RgnState end = {.position = {5, .5, 0}, .support = 1, .hasSupport = 1};
            REQUIRE(rgnAgentRequestGoal(request, &end) == rgnReady);
        }
        RgnStatus status = open(request, 0, CREDITS, &plan, &report);
        REQUIRE(finish(plan, &report, status) == rgnReady);
        RgnNavigationSourceCompositionReport stats;
        REQUIRE(rgnPlanSourceComposition(plan, &stats) == rgnReady && stats.ports == 3
                && stats.transfers == 0);
        REQUIRE(host.acquisitions == acquisitions + (selection == rgnRoutingGround ? 1 : 0));
        REQUIRE(rgnPlanDestroy(plan) == rgnReady);
        REQUIRE(rgnAgentRequestDestroy(request) == rgnReady);
    }
    REQUIRE(rgnNavigationContextDestroy(context) == rgnReady);
}
static void repair(void) {
    Host host = {0};
    Setup s;
    setup(&s, &host);
    RgnNavigationContext* context;
    RgnNavigationContextReport created;
    REQUIRE(captureComposition(&s.input, &contextLimits, &context, &created) == rgnReady);
    RgnAgentRequest* request = agent(context, &host, 42, 1, rgnSourceGround);
    Host initialSnapshot = {0};
    const RgnAgentWorldInput initialWorld = {
        worldRevision, {0, -10, 0}, validate, &initialSnapshot};
    REQUIRE(rgnAgentRequestPlanning(request, &initialWorld) == rgnReady);
    RgnPlan* plan;
    RgnPlanReport report;
    RgnStatus status = open(request, 1, CREDITS, &plan, &report);
    REQUIRE(finish(plan, &report, status) == rgnReady);
    const RgnRevision grant = {45, 1};
    RgnSessionAdmissionReport admission;
    REQUIRE(rgnSessionAdmit(plan, &grant, CREDITS, &admission) == rgnReady && admission.committed);
    RgnObservation observed = {.source = worldRevision,
                               .state = {.position = {1, .5, 0}, .support = 1, .hasSupport = 1},
                               .body = 42,
                               .version = 1};
    RgnExecutionCommand begin;
    RgnExecutionReport execution;
    REQUIRE(rgnExecutionPropose(plan, &observed, .125, &begin, &execution) == rgnReady
            && begin.kind == rgnCommandBegin && begin.sequence);
    RgnExecutionReceipt receipt = {
        .execution = grant, .sequence = begin.sequence, .disposition = rgnReceiptUnknown};
    REQUIRE(rgnExecutionAcknowledge(plan, &receipt, &execution) == rgnReady
            && execution.authority == rgnAuthorityUnknown);
    uint64_t ids[6] = {UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX};
    RgnSessionSourcePortsReport ports;
    REQUIRE(rgnSessionSourcePorts(plan, ids, 5, &ports) == rgnMemoryLimit && ports.ports == 6
            && ports.source.identity == revisions.source.identity);
    for (unsigned i = 0; i < 6; ++i)
        REQUIRE(ids[i] == UINT64_MAX);
    REQUIRE(rgnSessionSourcePorts(plan, ids, 6, &ports) == rgnReady && ports.source.revision == 1);
    for (unsigned i = 0; i < 6; ++i)
        for (unsigned j = 0; j < i; ++j)
            REQUIRE(ids[i] != ids[j]);
    // Never mutate a retained planning snapshot. Publish a distinct validator,
    // then separately update the observed live world after adoption succeeds.
    Host closed = {.blocked = 1};
    const RgnSessionChange change = {.source = {23, 1},
                                     .fromGraph = {24, 1},
                                     .toGraph = {24, 2},
                                     .world = {7, 2},
                                     .request = {22, 2},
                                     .work = CREDITS,
                                     .inputBytes = 1024};
    RgnRepairReport changed;
    status = rgnSessionRepair(plan, &change, ids, 6, validate, &closed, &changed);
    REQUIRE(status == rgnReady && changed.committed);
    host.blocked = 1;
    REQUIRE(rgnSessionPublishWorld(plan, change.world) == rgnReady);
    report = changed.session.plan;
    REQUIRE(finish(plan, &report, report.status) == rgnReady);
    REQUIRE(rgnSessionSourcePorts(plan, ids, 6, &ports) == rgnReady && ports.source.revision == 1);
    unsigned departures = 0;
    for (uint64_t i = 0; i < report.phases; ++i) {
        RgnPhase phase;
        REQUIRE(rgnPlanPhase(plan, i, &phase) == rgnReady);
        if (phase.model.identity == 4 && phase.initial.hasSupport) {
            ++departures;
            REQUIRE(phase.initial.position.x == 5);
        }
    }
    REQUIRE(departures == 1);
    const RgnRevision replacement = {45, 2};
    REQUIRE(rgnSessionAdmit(plan, &replacement, CREDITS, &admission) == rgnAuthorityUnresolved
            && !admission.committed);
    RgnExecutionCommand deferred;
    REQUIRE(rgnExecutionPropose(plan, &observed, .125, &deferred, &execution) == rgnReady
            && !deferred.sequence && execution.authority == rgnAuthorityUnknown);
    observed.owner = grant;
    observed.hasOwner = 1;
    ++observed.version;
    receipt.observation = observed;
    receipt.hasObservation = 1;
    receipt.disposition = rgnReceiptApplied;
    REQUIRE(rgnExecutionAcknowledge(plan, &receipt, &execution) == rgnReady);
    REQUIRE(rgnExecutionInterrupt(plan, &execution) == rgnReady);
    observed.source = change.world;
    REQUIRE(rgnExecutionPropose(plan, &observed, .125, &deferred, &execution) == rgnReady
            && deferred.kind == rgnCommandInterrupt && deferred.sequence);
    observed.hasOwner = 0;
    ++observed.version;
    receipt.observation = observed;
    receipt.sequence = deferred.sequence;
    REQUIRE(rgnExecutionAcknowledge(plan, &receipt, &execution) == rgnReady
            && execution.authority == rgnAuthorityFree && execution.phase == rgnExecInterrupted);
    release(plan, request, context);
}
static void buildResidents(Host* host, RgnGroundMesh** mesh, RgnVolume** volume) {
    const RgnGroundMeshBuildInput ground = {
        &groundGeometry, triangles, 4, CREDITS, sizeof(triangles), NULL, 0, 0};
    RgnGroundMeshBuildReport groundReport;
    REQUIRE(rgnGroundMeshBuild(&ground, mesh, &groundReport) == rgnReady && *mesh);
    const RgnVolumeBuildInput space = {volumeGeometry.revision,
                                       volumeGeometry.origin,
                                       volumeGeometry.localBounds,
                                       volumeGeometry.maximumDepth,
                                       0,
                                       volumeGeometry.temporaryBytes,
                                       volumeGeometry.retainedBytes,
                                       volumeGeometry.cells,
                                       CREDITS};
    RgnVolumeBuildReport volumeReport;
    REQUIRE(rgnVolumeBuild(&space, classify, host, volume, &volumeReport) == rgnReady && *volume);
}
static void residentSetup(
    Setup* input, Host* host, unsigned mask, const RgnGroundMesh* mesh, const RgnVolume* volume) {
    setup(input, host);
    if (mask & 1)
        input->groundGeometry =
            (RgnGroundMeshSource){.kind = rgnGeometryResident, .resident = mesh};
    if (mask & 2)
        input->volumeGeometry =
            (RgnVolumeGeometrySource){.kind = rgnGeometryResident, .resident = volume};
}
static void residentJourneys(void) {
    for (unsigned mask = 0; mask < 4; ++mask) {
        Host buildHost = {0}, firstHost = {0}, secondHost = {0};
        RgnGroundMesh* mesh;
        RgnVolume* volume;
        buildResidents(&buildHost, &mesh, &volume);
        Setup firstSetup, secondSetup;
        residentSetup(&firstSetup, &firstHost, mask, mesh, volume);
        residentSetup(&secondSetup, &secondHost, mask, mesh, volume);
        RgnNavigationContext *first, *second;
        RgnNavigationContextReport a, b;
        REQUIRE(captureComposition(&firstSetup.input, &contextLimits, &first, &a) == rgnReady);
        REQUIRE(captureComposition(&secondSetup.input, &contextLimits, &second, &b) == rgnReady);
        REQUIRE(a.geometryRetainedBytes == b.geometryRetainedBytes
                && a.geometryControlBytes == b.geometryControlBytes);
        REQUIRE(rgnGroundMeshDestroy(mesh) == rgnReady && rgnVolumeDestroy(volume) == rgnReady);
        if (mask & 2)
            REQUIRE(firstHost.classifications == 0 && secondHost.classifications == 0);
        consumeJourneys(first, &firstHost);
        consumeJourneys(second, &secondHost);
        REQUIRE(rgnNavigationContextDestroy(first) == rgnReady
                && rgnNavigationContextDestroy(second) == rgnReady);
    }
}
static void residentBranches(void) {
    Host buildHost = {0};
    RgnGroundMesh* mesh;
    RgnVolume* volume;
    buildResidents(&buildHost, &mesh, &volume);
    for (unsigned fault = 0; fault < 8; ++fault) {
        Host host = {0};
        Setup input;
        setup(&input, &host);
        switch (fault) {
            case 0:
                input.groundGeometry.resident = mesh;
                break;
            case 1:
                input.groundGeometry.kind = rgnGeometryResident;
                input.groundGeometry.resident = mesh;
                break;
            case 2:
                input.groundGeometry.kind = 99;
                break;
            case 3:
                input.groundGeometry.reserved = 1;
                break;
            case 4:
                input.volumeGeometry.resident = volume;
                break;
            case 5:
                input.volumeGeometry.kind = rgnGeometryResident;
                input.volumeGeometry.resident = volume;
                break;
            case 6:
                input.volumeGeometry.kind = 99;
                break;
            case 7:
                input.volumeGeometry.reserved = 1;
                break;
        }
        RgnNavigationContext* context = NULL;
        RgnNavigationContextReport report;
        REQUIRE(captureComposition(&input.input, &contextLimits, &context, &report) == rgnInvalid
                && !context);
        REQUIRE(report.status == rgnInvalid && host.classifications == 0 && host.acquisitions == 0);
    }
    REQUIRE(rgnGroundMeshDestroy(mesh) == rgnReady && rgnVolumeDestroy(volume) == rgnReady);
}
static void residentResources(void) {
    Host buildHost = {0}, host = {0};
    RgnGroundMesh* mesh;
    RgnVolume* volume;
    buildResidents(&buildHost, &mesh, &volume);
    Setup input;
    residentSetup(&input, &host, 3, mesh, volume);
    RgnNavigationContext* context;
    RgnNavigationContextReport report;
    REQUIRE(captureComposition(&input.input, &contextLimits, &context, &report) == rgnReady);
    const uint64_t exact = report.work;
    REQUIRE(rgnNavigationContextDestroy(context) == rgnReady);
    for (unsigned fault = 0; fault < 4; ++fault) {
        RgnNavigationContextLimits caps = contextLimits;
        caps.work = exact;
        if (fault == 1)
            caps.work = exact - 1;
        if (fault == 2)
            caps.inputBytes = 0;
        if (fault == 3)
            caps.maximumBytes = 0;
        const RgnStatus expected = fault == 0   ? rgnReady
                                   : fault == 1 ? rgnWorkLimit
                                                : rgnMemoryLimit;
        REQUIRE(captureComposition(&input.input, &caps, &context, &report) == expected
                && report.status == expected);
        if (fault == 0)
            REQUIRE(context && rgnNavigationContextDestroy(context) == rgnReady);
        else
            REQUIRE(!context);
        REQUIRE(host.classifications == 0 && host.acquisitions == 0);
    }
    REQUIRE(rgnGroundMeshDestroy(mesh) == rgnReady && rgnVolumeDestroy(volume) == rgnReady);
}

int main(int argc, char** argv) {
    REQUIRE(argc == 2);
    if (!strcmp(argv[1], "resident-journeys")) {
        residentJourneys();
        return 0;
    }
    if (!strcmp(argv[1], "resident-branches")) {
        residentBranches();
        return 0;
    }
    if (!strcmp(argv[1], "resident-resources")) {
        residentResources();
        return 0;
    }
    if (!strcmp(argv[1], "repair-layers")) {
        selectedRepair = rgnTestIncrementalCreate(rgnLpaStar);
        REQUIRE(selectedRepair != NULL);
        for (selectedRepairLayer = 0; selectedRepairLayer < 3; ++selectedRepairLayer) {
            journeys();
            repair();
        }
        const RgnTestIncrementalCounts counts = rgnTestIncrementalCounts(selectedRepair);
        REQUIRE(counts.common && counts.profile && counts.request && counts.mutated >= 3
                && counts.created == counts.destroyed);
        REQUIRE(rgnTestIncrementalDestroy(selectedRepair) == rgnReady);
        return 0;
    }
    if (!strncmp(argv[1], "incremental-", 12)) {
        const uint32_t strategies[] = {rgnLpaStar, rgnDStarLite, rgnDStar};
        for (unsigned backend = 0; backend < 3; ++backend) {
            selectedRepair = rgnTestIncrementalCreate(strategies[backend]);
            REQUIRE(selectedRepair != NULL);
            if (!strcmp(argv[1] + 12, "journeys"))
                journeys();
            else if (!strcmp(argv[1] + 12, "repair"))
                repair();
            else
                REQUIRE(0);
            const RgnTestIncrementalCounts counts = rgnTestIncrementalCounts(selectedRepair);
            REQUIRE(counts.created && counts.advanced && counts.copied
                    && counts.created == counts.destroyed);
            if (!strcmp(argv[1] + 12, "repair"))
                REQUIRE(counts.mutated);
            REQUIRE(rgnTestIncrementalDestroy(selectedRepair) == rgnReady);
            selectedRepair = NULL;
        }
        return 0;
    }
    if (!strcmp(argv[1], "catalogue")) {
        sharedCatalogue = 1;
        journeys();
        repair();
        printf("composition owned catalogue: passed\n");
        return 0;
    }
    if (!strcmp(argv[1], "registry")) {
        selectedFactory = rgnTestSearchCreate();
        REQUIRE(selectedFactory != NULL);
        journeys();
        const RgnTestSearchCounts counts = rgnTestSearchCounts(selectedFactory);
        REQUIRE(counts.created >= 2 && counts.advanced && counts.copied
                && counts.created == counts.destroyed);
        REQUIRE(rgnTestSearchDestroy(selectedFactory) == rgnReady);
        return 0;
    }
    if (!strcmp(argv[1], "journeys"))
        journeys();
    else if (!strcmp(argv[1], "ownership"))
        ownership();
    else if (!strcmp(argv[1], "resources"))
        resources();
    else if (!strcmp(argv[1], "frames"))
        frames();
    else if (!strcmp(argv[1], "domains"))
        domains();
    else if (!strcmp(argv[1], "host-table"))
        hostTable();
    else if (!strcmp(argv[1], "gravity-table"))
        gravityTable();
    else if (!strcmp(argv[1], "repair"))
        repair();
    else
        REQUIRE(0);
    printf("composition %s: passed\n", argv[1]);
    return 0;
}
