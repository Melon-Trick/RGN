// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "profile_request_fixture.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void requireAt(int condition, int line) {
    if (!condition) {
        fprintf(stderr, "Profile steering contract failed at line %d\n", line);
        exit(1);
    }
}
#define REQUIRE(value) requireAt((value), __LINE__)
static const RgnRevision world = {190, 1}, frame = {191, 1}, execution = {192, 1};
static const RgnSteeringExtendedComposition intent = {.axes = {.target = {{8, 0, 0}, NULL}},
                                                      .linear = {"rgn.seek", 8}};
static RgnNavigationProfile* makeProfile(int avoiding, unsigned neighbors) {
    RgnNavigationProfile* root = NULL;
    REQUIRE(profileRoot(rgnProfileRequestAll, 0, NULL, 0, &root) == rgnReady);
    const RgnNavigationRequest request = {.revision = {203, 1}};
    const RgnNavigationSteering steering = {3, 8, .1, 1, 4, 65536};
    const RgnNavigationAvoidance avoidance = {.frame = {191, 1},
                                              .settings = {.trackingError = .01,
                                                           .maximumNeighbors = neighbors,
                                                           .maximumSubdivision = 24}};
    const RgnNavigationChecks checks = {65536, .001, .002};
    const RgnNavigationExecution executionSettings = {.01, .02, .003, .125, 65536};
    const RgnNavigationSections sections = {.checks = &checks,
                                            .execution = &executionSettings,
                                            .steering = &steering,
                                            .steeringAvoidance = avoiding ? &avoidance : NULL};
    const RgnNavigationSectionLimits limits = {{{8192, 128, 4, 64, 4, 8}, 4096, 32768}, 8192};
    RgnNavigationProfile* result = NULL;
    RgnNavigationSectionReport report;
    REQUIRE(rgnNavigationProfileResolveSections(
                root, &request, &sections, NULL, &limits, &result, &report)
            == rgnReady);
    REQUIRE(rgnNavigationProfileDestroy(root) == rgnReady);
    return result;
}
static RgnProfileSteeringPhaseInput phaseInput(void) {
    const RgnObservation observed = {.source = world,
                                     .body = 1,
                                     .version = 1,
                                     .state = {.support = 8, .hasSupport = 1, .hostState = 5}};
    return (RgnProfileSteeringPhaseInput){.world = world,
                                          .frame = frame,
                                          .execution = execution,
                                          .observed = observed,
                                          .movement = {"floor", 5},
                                          .duration = .5,
                                          .work = 32768,
                                          .maximumKeyBytes = 64,
                                          .maximumMovementKeyBytes = 32,
                                          .maximumConversionBytes = 65536};
}
typedef struct HostState {
    unsigned resolves, validates, boundaries;
    int blocked, endpointsOnly, reenter;
    double requestedSpeed;
    RgnState terminal;
    const RgnNavigationProfile* profile;
    const RgnProfileSteeringPhaseInput* input;
    uint64_t token;
} HostState;

static RgnStatus resolve(void* user,
                         const RgnSteeringLocomotion* input,
                         RgnState* endpoint,
                         uint64_t available,
                         uint64_t* work) {
    HostState* host = user;
    REQUIRE(available && input->velocity && input->maximumSpeed == 3);
    ++host->resolves;
    host->requestedSpeed = input->velocity->x;
    *endpoint = input->observed.state;
    endpoint->velocity = *input->velocity;
    // A constant-acceleration cubic exactly realizes the selected preference.
    endpoint->position.x +=
        (input->observed.state.velocity.x + input->velocity->x) * input->duration / 2;
    endpoint->position.y +=
        (input->observed.state.velocity.y + input->velocity->y) * input->duration / 2;
    endpoint->position.z +=
        (input->observed.state.velocity.z + input->velocity->z) * input->duration / 2;
    host->terminal = *endpoint;
    *work = 1;
    return rgnReady;
}
static RgnStatus validate(void* user,
                          const RgnSteeringLocomotion* input,
                          const RgnPhase* phase,
                          uint64_t token,
                          RgnSteeringPhaseProof* proof,
                          uint64_t available,
                          uint64_t* work) {
    HostState* host = user;
    ++host->validates;
    REQUIRE(available && phase->model.identity == 3);
    RgnReferenceSample sample;
    REQUIRE(rgnSteeringTrajectorySample(token, phase->duration / 2, &sample) == rgnReady);
    host->token = token;
    if (host->reenter) {
        RgnPlan* nested = (RgnPlan*)1;
        RgnSteeringSelectedPhaseReport report;
        REQUIRE(rgnNavigationProfilePrepareSteeringPhase(host->profile,
                                                         host->input,
                                                         &intent,
                                                         NULL,
                                                         NULL,
                                                         NULL,
                                                         NULL,
                                                         NULL,
                                                         NULL,
                                                         &nested,
                                                         &report)
                    == rgnReentrant
                && !nested);
    }
    *work = 1;
    *proof = (RgnSteeringPhaseProof){input->observed.source,
                                     host->endpointsOnly ? rgnSteeringEndpointsOnly
                                                         : rgnSteeringWholeMovement,
                                     0};
    return host->blocked ? rgnCollision : rgnReady;
}
static RgnStatus boundary(void* user,
                          const RgnSteeringLocomotion* input,
                          const RgnPhase* phase,
                          uint64_t token,
                          const RgnRevision* permit,
                          uint64_t available,
                          uint64_t* work) {
    HostState* host = user;
    ++host->boundaries;
    RgnReferenceSample sample;
    REQUIRE(available && permit->identity == 193
            && rgnSteeringTrajectorySample(token, phase->duration, &sample) == rgnReady);
    REQUIRE(input->observed.source.identity == world.identity);
    *work = 1;
    return rgnReady;
}
static RgnStatus prepare(const RgnNavigationProfile* profile,
                         const RgnProfileSteeringPhaseInput* input,
                         HostState* state,
                         const RgnAvoidanceAttempt* avoidance,
                         const RgnSteeringBoundary* retained,
                         RgnPlan** plan,
                         RgnSteeringSelectedPhaseReport* report) {
    const RgnSteeringPhaseHost host = {resolve, validate, state};
    RgnStatus status = rgnNavigationProfilePrepareSteeringPhase(
        profile, input, &intent, NULL, NULL, &host, NULL, avoidance, retained, plan, report);
    return status;
}
static RgnAvoidanceSnapshot* population(RgnObservation observed, int neighbor, RgnRevision source) {
    const RgnAvoidanceSnapshotInput input = {.world = source,
                                             .population = {194, observed.version},
                                             .frame = frame,
                                             .coverage = {{-100, -100, -100}, {100, 100, 100}},
                                             .sampledAt = observed.time,
                                             .validUntil = observed.time,
                                             .horizon = .5,
                                             .maximumActorSpeed = 3,
                                             .maximumActorRadius = .2,
                                             .clearance = .01,
                                             .sideAxis = {0, 0, 1},
                                             .perpendicularTolerance = 1e-10,
                                             .normalInset = 1e-10,
                                             .maximumViolation = 1e-9,
                                             .work = 32768,
                                             .maximumBytes = 1 << 20,
                                             .maximumActors = 4,
                                             .maximumLeafActors = 2};
    observed.source = source;
    RgnAvoidanceSnapshotActor actors[2] = {
        {.observation = observed, .envelope = {{-.1, -.1, -.1}, {.1, .1, .1}}, .hasVelocity = 1}};
    actors[0].envelope.minimum.x += observed.state.position.x;
    actors[0].envelope.maximum.x += observed.state.position.x;
    actors[1] = actors[0];
    actors[1].observation.body = 2;
    actors[1].observation.state.position.x += 2.3;
    actors[1].observation.state.velocity = (RgnVec3){0, 0, 0};
    actors[1].envelope.minimum.x += 2.3;
    actors[1].envelope.maximum.x += 2.3;
    RgnAvoidanceSnapshot* snapshot = NULL;
    RgnAvoidanceSnapshotReport report;
    REQUIRE(rgnAvoidanceSnapshotBuild(&input, actors, neighbor ? 2 : 1, &snapshot, &report)
            == rgnReady);
    return snapshot;
}
static void selection(void) {
    RgnNavigationProfile* profile = makeProfile(0, 0);
    RgnProfileSteeringPhaseInput input = phaseInput();
    HostState host = {0};
    RgnPlan* plan = NULL;
    RgnSteeringSelectedPhaseReport report;
    input.movement = (RgnSteeringKey){"other", 5};
    REQUIRE(prepare(profile, &input, &host, NULL, NULL, &plan, &report) == rgnUnsupported && !plan
            && !host.resolves && !host.validates);
    input.movement = (RgnSteeringKey){"floor", 5};
    REQUIRE(prepare(profile, &input, &host, NULL, NULL, &plan, &report) == rgnReady && plan
            && report.phase.hasExecution && host.requestedSpeed == 3);
    REQUIRE(rgnPlanDestroy(plan) == rgnReady);
    double response = .5;
    RgnSteeringExtendedComposition changed = intent;
    changed.planeResponseTime = &response;
    RgnSteeringPhaseHost callbacks = {resolve, validate, &host};
    REQUIRE(rgnNavigationProfilePrepareSteeringPhase(
                profile, &input, &changed, NULL, NULL, &callbacks, NULL, NULL, NULL, &plan, &report)
                == rgnInvalid
            && !plan && host.resolves == 1);
    REQUIRE(rgnNavigationProfileDestroy(profile) == rgnReady);
}
static void physics(void) {
    RgnNavigationProfile* profile = makeProfile(1, 4);
    RgnProfileSteeringPhaseInput input = phaseInput();
    HostState host = {0};
    RgnPlan* plan = NULL;
    RgnSteeringSelectedPhaseReport report;
    REQUIRE(prepare(profile, &input, &host, NULL, NULL, &plan, &report) == rgnMissingData && !plan
            && !host.resolves);
    RgnAvoidanceSnapshot* snapshot = population(input.observed, 1, world);
    RgnAvoidanceAttempt avoidance = {.snapshot = snapshot, .selfHullCoversPhase = 1};
    RgnStatus status = prepare(profile, &input, &host, &avoidance, NULL, &plan, &report);
    if (status != rgnReady)
        fprintf(stderr,
                "physics status %u work %llu speed %g\n",
                status,
                (unsigned long long)report.phase.work,
                host.requestedSpeed);
    REQUIRE(status == rgnReady && plan && host.requestedSpeed < 3 && host.validates == 1);
    RgnReferenceSample sample;
    REQUIRE(rgnSteeringTrajectorySample(host.token, 0, &sample) == rgnStale);
    REQUIRE(rgnPlanDestroy(plan) == rgnReady);
    host.blocked = 1;
    REQUIRE(prepare(profile, &input, &host, &avoidance, NULL, &plan, &report) == rgnCollision
            && !plan && !report.phase.hasExecution);
    host.blocked = 0;
    host.endpointsOnly = 1;
    REQUIRE(prepare(profile, &input, &host, &avoidance, NULL, &plan, &report) != rgnReady && !plan);
    avoidance.selfHullCoversPhase = 0;
    REQUIRE(prepare(profile, &input, &host, &avoidance, NULL, &plan, &report) == rgnUnsupported
            && !plan);
    REQUIRE(rgnAvoidanceSnapshotDestroy(snapshot) == rgnReady);
    snapshot = population(input.observed, 1, (RgnRevision){190, 2});
    avoidance.snapshot = snapshot;
    avoidance.selfHullCoversPhase = 1;
    REQUIRE(prepare(profile, &input, &host, &avoidance, NULL, &plan, &report) == rgnStale && !plan);
    REQUIRE(rgnAvoidanceSnapshotDestroy(snapshot) == rgnReady);
    REQUIRE(rgnNavigationProfileDestroy(profile) == rgnReady);
}
static void resources(void) {
    RgnNavigationProfile* profile = makeProfile(0, 0);
    RgnProfileSteeringPhaseInput input = phaseInput();
    HostState host = {0};
    RgnPlan* plan = NULL;
    RgnSteeringSelectedPhaseReport report;
    input.work = 0;
    REQUIRE(prepare(profile, &input, &host, NULL, NULL, &plan, &report) == rgnWorkLimit && !plan
            && !host.resolves && !host.validates);
    input = phaseInput();
    input.maximumMovementKeyBytes = 4;
    REQUIRE(prepare(profile, &input, &host, NULL, NULL, &plan, &report) == rgnMemoryLimit && !plan
            && !host.resolves);
    input = phaseInput();
    input.maximumKeyBytes = 4;
    REQUIRE(prepare(profile, &input, &host, NULL, NULL, &plan, &report) != rgnReady && !plan
            && !host.resolves);
    REQUIRE(rgnNavigationProfileDestroy(profile) == rgnReady);
    profile = makeProfile(1, 0);
    input = phaseInput();
    RgnAvoidanceSnapshot* snapshot = population(input.observed, 1, world);
    const RgnAvoidanceAttempt avoiding = {.snapshot = snapshot, .selfHullCoversPhase = 1};
    REQUIRE(prepare(profile, &input, &host, &avoiding, NULL, &plan, &report) != rgnReady && !plan);
    RgnPhasePermitInput permit = {0};
    RgnAvoidanceAttempt unsupported = avoiding;
    unsupported.permit = &permit;
    REQUIRE(prepare(profile, &input, &host, &unsupported, NULL, &plan, &report) == rgnUnsupported
            && !plan);
    REQUIRE(rgnAvoidanceSnapshotDestroy(snapshot) == rgnReady);
    REQUIRE(rgnNavigationProfileDestroy(profile) == rgnReady);
}
static RgnNavigationProfile* makeConfiguredProfile(void) {
    const RgnSteeringKey seek = {"rgn.seek", 8};
    const RgnSteeringRecipeInput recipeInput = {
        .linear = &seek, .maximumKeyBytes = 128, .maximumBytes = 8192, .work = 2048};
    RgnSteeringRecipe* recipe = NULL;
    RgnSteeringRecipeReport recipeReport;
    REQUIRE(rgnSteeringRecipeCreate(&recipeInput, &recipe, &recipeReport) == rgnReady && recipe);
    RgnSteeringRecipe* captured = NULL;
    REQUIRE(rgnSteeringRecipeShare(recipe, &captured) == rgnReady && captured);
    REQUIRE(rgnSteeringRecipeDestroy(recipe) == rgnReady);
    recipe = captured;
    const RgnNavigationSteering steering = {3, 8, .1, 1, 4, 65536};
    const RgnNavigationChecks checks = {65536, .001, .002};
    const RgnNavigationExecution executionSettings = {.01, .02, .003, .125, 65536};
    RgnNavigationSections sections = {.checks = &checks,
                                      .execution = &executionSettings,
                                      .steering = &steering,
                                      .steeringRecipe = recipe};
    RgnNavigationProfileSections caps = {.values = &sections};
    RgnNavigationProfile* profile = NULL;
    REQUIRE(profileRootConfigured(
                rgnProfileRequestSteeringRecipe, 0, NULL, 0, NULL, NULL, &caps, &profile)
                == rgnMemoryLimit
            && !profile);
    caps.maximumKeyBytes = 128;
    const RgnNavigationProfileComposition composition = {.common = {190, 1},
                                                         .effective = {200, 2},
                                                         .capture = {8192, 16, 32, 32, 64, 65536},
                                                         .setup = {4096, 8, 65536},
                                                         .maximumStrategyKeyBytes = 128};
    RgnNavigationCompositionReport compositionReport;
    const RgnNavigationSections additions = {.steering = &steering, .steeringRecipe = recipe};
    sections.steering = NULL;
    sections.steeringRecipe = NULL;
    REQUIRE(profileRootComposedSections(rgnProfileRequestSteeringRecipe,
                                        0,
                                        &caps,
                                        &composition,
                                        &additions,
                                        &profile,
                                        &compositionReport,
                                        100000,
                                        262144)
                == rgnReady
            && profile && compositionReport.compositionWork >= 3);
    REQUIRE(rgnSteeringRecipeDestroy(recipe) == rgnReady);
    RgnNavigationSectionInfo info;
    REQUIRE(rgnNavigationProfileInspectSections(profile, 0, &info) == rgnReady);
    REQUIRE((info.origins.profile & rgnProfileRequestSteeringRecipe)
            && info.steeringRecipe.linear.bytes == 8
            && !memcmp(info.steeringRecipe.linear.data, "rgn.seek", 8));
    return profile;
}
static void lifetimeOf(RgnNavigationProfile* profile) {
    RgnProfileSteeringPhaseInput input = phaseInput();
    HostState host = {.reenter = 1, .profile = profile, .input = &input};
    RgnPlan* plan = NULL;
    RgnSteeringSelectedPhaseReport report;
    REQUIRE(prepare(profile, &input, &host, NULL, NULL, &plan, &report) == rgnReady && plan);
    REQUIRE(rgnNavigationProfileDestroy(profile) == rgnReady);
    RgnExecutionCommand command;
    RgnExecutionReport executionReport;
    REQUIRE(rgnExecutionPropose(plan, &input.observed, .125, &command, &executionReport) == rgnReady
            && command.sequence && command.kind == rgnCommandBegin);
    // One existing owner, free -> pending; no new profile or execution is opened.
    REQUIRE(executionReport.authority != rgnAuthorityFree);
    REQUIRE(rgnPlanDestroy(plan) != rgnReady); // An outstanding host effect cannot disappear.
    RgnObservation observed = input.observed;
    observed.owner = command.execution;
    observed.hasOwner = 1;
    ++observed.version;
    RgnExecutionReceipt receipt = {.observation = observed,
                                   .execution = command.execution,
                                   .sequence = command.sequence,
                                   .disposition = rgnReceiptApplied,
                                   .hasObservation = 1};
    REQUIRE(rgnExecutionAcknowledge(plan, &receipt, &executionReport) == rgnReady);
    REQUIRE(rgnExecutionInterrupt(plan, &executionReport) == rgnReady);
    REQUIRE(rgnExecutionPropose(plan, &observed, .125, &command, &executionReport) == rgnReady
            && command.kind == rgnCommandInterrupt);
    observed.hasOwner = 0;
    observed.owner = (RgnRevision){0, 0};
    ++observed.version;
    receipt = (RgnExecutionReceipt){.observation = observed,
                                    .execution = command.execution,
                                    .sequence = command.sequence,
                                    .disposition = rgnReceiptApplied,
                                    .hasObservation = 1};
    REQUIRE(rgnExecutionAcknowledge(plan, &receipt, &executionReport) == rgnReady);
    REQUIRE(rgnPlanDestroy(plan) == rgnReady);
}
static void lifetime(void) {
    lifetimeOf(makeProfile(0, 0));
    lifetimeOf(makeConfiguredProfile());
}
static void continuation(void) {
    RgnNavigationProfile* profile = makeProfile(1, 4);
    RgnProfileSteeringPhaseInput input = phaseInput();
    RgnAvoidanceSnapshot* snapshot = population(input.observed, 0, world);
    RgnAvoidanceAttempt avoiding = {.snapshot = snapshot, .selfHullCoversPhase = 1};
    HostState state = {0};
    const RgnSteeringPhaseHost host = {resolve, validate, &state};
    const RgnSteeringBoundary retained = {{193, 1}, boundary};
    RgnPlan* plan = NULL;
    RgnSteeringSelectedPhaseReport report;
    REQUIRE(prepare(profile, &input, &state, &avoiding, &retained, &plan, &report) == rgnReady
            && plan);
    REQUIRE(rgnNavigationProfileDestroy(profile) == rgnReady);
    REQUIRE(rgnAvoidanceSnapshotDestroy(snapshot) == rgnReady);
    RgnExecutionProposalDetails proposal;
    RgnRevision permit;
    RgnExecutionReport executionReport;
    REQUIRE(rgnExecutionProposeWithBoundary(
                plan, &input.observed, .125, NULL, &proposal, &permit, &executionReport)
            == rgnReady);
    RgnSteeringFrontier frontier;
    RgnExecutionCommand command;
    REQUIRE(rgnSteeringContinueProfilePhase(
                plan, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &command, &permit, &report)
                == rgnAbsent
            && !command.sequence);
    RgnObservation observed = input.observed;
    observed.owner = proposal.command.execution;
    observed.hasOwner = 1;
    ++observed.version;
    RgnExecutionReceipt receipt = {.observation = observed,
                                   .execution = proposal.command.execution,
                                   .sequence = proposal.command.sequence,
                                   .disposition = rgnReceiptApplied,
                                   .hasObservation = 1};
    REQUIRE(rgnExecutionAcknowledgeWithBoundary(
                plan, &receipt, NULL, &retained.permit, &executionReport)
            == rgnReady);
    for (unsigned i = 0; i < 4; ++i) {
        REQUIRE(rgnExecutionProposeWithBoundary(
                    plan, &observed, .125, NULL, &proposal, &permit, &executionReport)
                == rgnReady);
        RgnExecutionSamples samples;
        REQUIRE(rgnExecutionSample(plan, proposal.command.sequence, &world, 256, &samples)
                == rgnReady);
        observed.state.position = samples.end.position;
        observed.state.velocity = samples.end.velocity;
        observed.state.hostState = samples.end.hostState;
        observed.time = proposal.command.end;
        ++observed.version;
        receipt.observation = observed;
        receipt.sequence = proposal.command.sequence;
        REQUIRE(rgnExecutionAcknowledgeWithBoundary(
                    plan, &receipt, NULL, &retained.permit, &executionReport)
                == rgnReady);
    }
    REQUIRE(rgnSteeringReadFrontier(plan, &frontier) == rgnReady && frontier.observed.time == .5);
    const RgnProfileSteeringNextPhase next = {frame, execution, observed.version, {"floor", 5}, .5};
    snapshot = population(frontier.observed, 0, world);
    avoiding.snapshot = snapshot;
    RgnStatus status = rgnSteeringContinueProfilePhase(
        plan, &next, &intent, NULL, NULL, &host, &avoiding, NULL, &command, &permit, &report);
    if (status != rgnReady)
        fprintf(stderr, "continuation status %u\n", status);
    REQUIRE(status == rgnReady && command.kind == rgnCommandTransition
            && command.execution.identity == execution.identity && !permit.identity
            && report.phase.work <= input.work);
    REQUIRE(rgnAvoidanceSnapshotDestroy(snapshot) == rgnReady);
    // Refused transition settles without accepting another phase.
    receipt.observation = observed;
    receipt.sequence = command.sequence;
    receipt.disposition = rgnReceiptDeclined;
    REQUIRE(rgnExecutionAcknowledgeWithBoundary(
                plan, &receipt, NULL, &retained.permit, &executionReport)
            == rgnReady);
    REQUIRE(rgnExecutionInterrupt(plan, &executionReport) == rgnReady);
    REQUIRE(rgnExecutionProposeWithBoundary(
                plan, &observed, .125, NULL, &proposal, &permit, &executionReport)
            == rgnReady);
    observed.hasOwner = 0;
    observed.owner = (RgnRevision){0, 0};
    ++observed.version;
    receipt = (RgnExecutionReceipt){.observation = observed,
                                    .execution = proposal.command.execution,
                                    .sequence = proposal.command.sequence,
                                    .disposition = rgnReceiptApplied,
                                    .hasObservation = 1};
    REQUIRE(rgnExecutionAcknowledgeWithBoundary(
                plan, &receipt, NULL, &retained.permit, &executionReport)
            == rgnReady);
    REQUIRE(rgnPlanDestroy(plan) == rgnReady);
}
int main(int argc, char** argv) {
    REQUIRE(argc == 2);
    if (!strcmp(argv[1], "selection"))
        selection();
    else if (!strcmp(argv[1], "physics"))
        physics();
    else if (!strcmp(argv[1], "resources"))
        resources();
    else if (!strcmp(argv[1], "lifetime"))
        lifetime();
    else if (!strcmp(argv[1], "continuation"))
        continuation();
    else
        REQUIRE(0);
    puts("PASS profile steering contract");
    return 0;
}
