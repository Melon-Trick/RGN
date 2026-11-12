// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace {
constexpr uint64_t credits = 10000000;
constexpr std::array<uint64_t, 3> ids{0, uint64_t{1} << 40, (uint64_t{1} << 63) + 7};
constexpr std::array<uint64_t, 2> actions{0, (uint64_t{1} << 63) + 91};
constexpr RgnRevision worldRevision{7, 1}, requestRevision{30, 1};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
template <class T, auto retire>
struct Owner {
    T* value{};
    Owner() = default;
    Owner(const Owner&) = delete;
    ~Owner() {
        if (value)
            (void)retire(value);
    }
    void close() {
        require(retire(value) == rgnReady, "accepted destruction");
        value = nullptr;
    }
};
using Catalogue = Owner<RgnMovementCatalogue, rgnMovementCatalogueDestroy>;
using Context = Owner<RgnNavigationContext, rgnNavigationContextDestroy>;
using Request = Owner<RgnAgentRequest, rgnAgentRequestDestroy>;
using Profile = Owner<RgnNavigationProfile, rgnNavigationProfileDestroy>;
using Plan = Owner<RgnPlan, rgnPlanDestroy>;

void createCatalogue(Catalogue& owner) {
    RgnMovementDescription physical{100,
                                    100,
                                    100,
                                    10,
                                    1,
                                    0,
                                    100,
                                    0,
                                    rgnSpatial,
                                    rgnEndpointSupport,
                                    rgnSupportForbidden,
                                    1,
                                    0,
                                    nullptr};
    const double duration = 1;
    // Input order intentionally differs from the immutable sorted directory.
    const RgnMovementCatalogueRow rows[] = {
        {{"beta", 4}, {{4, 1}, &physical, nullptr}, {100, &duration, 1}},
        {{"alpha", 5}, {{3, 1}, &physical, nullptr}, {100, &duration, 1}}};
    RgnMovementCatalogueInput input{};
    input.entries = rows;
    input.entryCount = 2;
    input.revision = {201, 1};
    input.maximumEntries = input.maximumDurations = 2;
    input.maximumKeyBytes = 64;
    input.maximumBytes = input.conversionBytes = 65536;
    input.work = credits;
    RgnMovementCatalogueReport report{};
    require(rgnMovementCatalogueCreate(&input, &owner.value, &report) == rgnReady,
            "owned source model directory");
}
struct ProfileSetup {
    RgnNavigationProfileInput input{};
    RgnNavigationRepairSettings repair{{202, 1}, rgnLpaStar, 0, 65536, 8};
    RgnNavigationProfileOptions options{};
    RgnNavigationProfileAssembly assembly{};
    explicit ProfileSetup(bool repairing = false, uint32_t strategy = rgnAStar) {
        input.profile = {200, 1};
        input.strategy = strategy;
        input.positionError = input.velocityError = input.timeError = 1e-6;
        input.maximumStep = .125;
        input.searchStates = 32;
        input.queueEntries = 64;
        input.searchBytes = 1 << 20;
        input.pathBytes = input.checkBytes = input.sequenceScratchBytes = input.sequenceBytes =
            65536;
        input.sequencePhases = 16;
        input.samplingBytes = 65536;
        input.work = credits;
        input.inputBytes = 65536;
        if (repairing)
            options.repair = &repair;
        assembly.input = &input;
        assembly.options = &options;
    }
    RgnStatus build(Profile& owner, RgnNavigationCompositionReport& report) {
        return rgnNavigationProfileAssembleForSource(
            &assembly, nullptr, nullptr, nullptr, &owner.value, &report);
    }
};
struct Host {
    std::array<RgnState, 3> states{};
    RgnRevision version{22, 1};
    uint64_t calls{}, validations{}, expansions{}, descriptions{}, lastToken{}, originalActions{};
    uint32_t exhaustionCode = rgnSearchSourceReady;
    bool blocked{}, badModel{}, badState{}, badEndpoint{}, throwState{}, noEdges{}, exhaustWork{},
        exhaustScratch{}, staleOnExpand{}, reenter{}, reemit{}, throwRevision{};
    RgnNavigationContext* context{};
    bool reentryChecked{};
    Host() {
        for (std::size_t i = 0; i < states.size(); ++i) {
            states[i].position.x = 2 * static_cast<double>(i);
            states[i].hostState = 9;
        }
        states[1].velocity.x = .25;
    }
    static std::size_t ordinal(uint64_t id) {
        for (std::size_t i = 0; i < ids.size(); ++i)
            if (ids[i] == id)
                return i;
        return ids.size();
    }
    static RgnRevision revision(void* user) {
        const auto& host = *static_cast<Host*>(user);
        if (host.throwRevision)
            throw std::runtime_error("source metadata error");
        return host.version;
    }
    void callback(uint64_t token) {
        ++calls;
        lastToken = token;
        require(rgnSearchConsume(token, 1) == rgnReady, "host cooperative credit");
        if (reenter) {
            require(rgnNavigationContextDestroy(context) == rgnReentrant,
                    "context reentry refused");
            RgnStatus peer = rgnReady;
            std::thread worker([&] { peer = rgnSearchConsume(token, 1); });
            worker.join();
            require(peer == rgnStale, "callback token stays on its thread");
            auto* untouched = context;
            RgnNavigationContextReport report{};
            report.work = 999;
            require(rgnNavigationContextSource(
                        nullptr, nullptr, 0, 0, nullptr, nullptr, &untouched, &report)
                            == rgnReentrant
                        && untouched == context && report.work == 999,
                    "reentrant source capture preserves outputs before validation");
            reentryChecked = true;
        }
    }
    static RgnStatus state(void* user, uint64_t token, uint64_t id, RgnMovementNodeResult* result) {
        auto& host = *static_cast<Host*>(user);
        host.callback(token);
        if (host.throwState)
            throw std::runtime_error("source callback error");
        const auto index = ordinal(id);
        *result = {rgnSearchSourceReady,
                   index < ids.size() ? 1u : 0u,
                   index < ids.size() ? host.states[index] : RgnState{}};
        if (host.badState)
            result->hasState = 2;
        if (host.exhaustWork)
            (void)rgnSearchConsume(token, UINT64_MAX);
        if (host.exhaustScratch) {
            void* buffer{};
            (void)rgnSearchScratchAllocate(token, UINT64_MAX - 7, 8, &buffer);
        }
        return rgnReady;
    }
    RgnMovementTransition transition(std::size_t index) const {
        auto terminal = states[index + 1];
        if (badEndpoint)
            terminal.position.x += .25;
        return {ids[index],
                ids[index + 1],
                actions[index],
                badModel ? 99u : 1u,
                {states[index], terminal, 42, 2}};
    }
    static RgnStatus
    describe(void* user, uint64_t token, uint64_t action, RgnMovementLookup* result) {
        auto& host = *static_cast<Host*>(user);
        host.callback(token);
        ++host.descriptions;
        for (std::size_t i = 0; i < actions.size(); ++i)
            if (actions[i] == action) {
                *result = {rgnSearchSourceReady, 1, host.transition(i)};
                host.originalActions |= uint64_t{1} << i;
                return rgnReady;
            }
        *result = {rgnSearchSourceInvalid, 0, {}};
        return rgnReady;
    }
    static RgnStatus
    enumerate(void* user, uint64_t token, uint64_t id, uint32_t* result, bool incoming) {
        auto& host = *static_cast<Host*>(user);
        host.callback(token);
        ++host.expansions;
        *result = rgnSearchSourceReady;
        if (host.staleOnExpand)
            ++host.version.revision;
        const auto i = ordinal(id);
        if (!host.noEdges && i < ids.size() && (incoming ? i > 0 : i + 1 < ids.size())) {
            const auto proposal = host.transition(incoming ? i - 1 : i);
            const auto status = rgnMovementSourceEmit(token, &proposal);
            if (status != rgnReady && status != rgnRefused)
                return status;
        }
        return rgnReady;
    }
    static RgnStatus expand(void* user, uint64_t token, uint64_t id, uint32_t* result) {
        return enumerate(user, token, id, result, false);
    }
    static RgnStatus incoming(void* user, uint64_t token, uint64_t id, uint32_t* result) {
        return enumerate(user, token, id, result, true);
    }
    static RgnStatus presence(void* user, uint64_t token, uint64_t id, RgnSearchPresence* result) {
        auto& host = *static_cast<Host*>(user);
        host.callback(token);
        *result = {rgnSearchSourceReady, ordinal(id) < ids.size() ? 1u : 0u};
        return rgnReady;
    }
    static uint32_t exhaustion(void* user) {
        return static_cast<Host*>(user)->exhaustionCode;
    }
    RgnMovementSourceCallbacks callbacks(bool revisable = true) {
        return {this,
                revision,
                state,
                expand,
                describe,
                revisable ? presence : nullptr,
                revisable ? incoming : nullptr,
                exhaustion};
    }
    static RgnStatus validate(void* user,
                              uint64_t body,
                              const RgnPhase* phase,
                              const RgnBounds*,
                              uint64_t trajectoryToken,
                              uint64_t available,
                              uint64_t* used) {
        auto& host = *static_cast<Host*>(user);
        ++host.validations;
        require(body == 42 && phase->model.identity == 4,
                "selected sorted catalogue model reaches physics");
        if (host.reemit) {
            const auto edge = host.transition(0);
            require(rgnMovementSourceEmit(host.lastToken, &edge) == rgnReentrant,
                    "downstream validator cannot recursively emit into its active sink");
        }
        if (!available)
            return rgnWorkLimit;
        *used = 1;
        return host.blocked ? rgnRefused : rgnReady;
    }
    RgnAgentWorldInput world(RgnRevision revision = worldRevision) {
        return {revision, {}, validate, this};
    }
};
RgnNavigationContextLimits caps() {
    return {0, 0, 0, 65536, credits, sizeof(RgnMovementSourceCallbacks)};
}
RgnStatus create(Context& context,
                 Catalogue& catalogue,
                 Host& host,
                 RgnNavigationContextReport& report,
                 bool revisable = true,
                 RgnNavigationContextLimits limits = caps()) {
    auto source = host.callbacks(revisable);
    const auto status = rgnNavigationContextSource(
        &source, catalogue.value, ids[0], ids[2], nullptr, &limits, &context.value, &report);
    host.context = context.value;
    source = {}; // Context must retain its own descriptors, not this stack view.
    return status;
}
void request(Request& result, Context& context, Host& host, Profile& profile, bool repairing) {
    require(rgnNavigationContextAgent(context.value, 42, &result.value) == rgnReady,
            "source request");
    require(rgnAgentRequestUsingProfile(result.value, profile.value) == rgnReady,
            "snapshot source profile");
    auto world = host.world();
    require(rgnAgentRequestIn(result.value, &world) == rgnReady, "current physical world");
    if (repairing)
        require(rgnAgentRequestPlanning(result.value, &world) == rgnReady,
                "planning physical snapshot");
    require(rgnAgentRequestFrom(result.value, &host.states[0]) == rgnReady
                && rgnAgentRequestGoal(result.value, &host.states[2]) == rgnReady,
            "canonical requested physical endpoints");
}
RgnStatus
run(Request& request, Plan& plan, bool repairing, RgnPlanReport& report, uint64_t work = credits) {
    RgnStatus status;
    if (repairing) {
        const RgnSessionRevisions revisions{{22, 1}, {24, 1}};
        RgnSessionReport session{};
        status = rgnAgentRequestOpenSession(
            request.value, &revisions, &requestRevision, work, &plan.value, &session);
        report = session.plan;
    } else
        status = rgnAgentRequestOpen(request.value, &requestRevision, work, &plan.value, &report);
    for (unsigned i = 0; status == rgnPlanning && i < 64; ++i)
        status = rgnPlanAdvance(plan.value, 4, &report);
    require(status == report.status, "source report agrees with result");
    return status;
}
void drive(Plan& plan, Host& host, bool repairing, RgnRevision world = worldRevision) {
    const RgnRevision grant{70, 1};
    RgnExecutionReport report{};
    if (repairing) {
        RgnSessionAdmissionReport admission{};
        require(rgnSessionAdmit(plan.value, &grant, credits, &admission) == rgnReady
                    && admission.committed,
                "source session authority admitted");
        report = admission.execution;
    } else
        require(rgnExecutionAdmit(plan.value, &grant, &report) == rgnReady,
                "source static authority admitted");
    RgnObservation observed{};
    observed.body = 42;
    observed.source = world;
    observed.version = 1;
    observed.state = host.states[0];
    unsigned advances{};
    for (unsigned tick = 0; report.phase != rgnExecCompleted && tick < 128; ++tick) {
        RgnExecutionCommand command{};
        require(rgnExecutionPropose(plan.value, &observed, .125, &command, &report) == rgnReady
                    && command.sequence != 0,
                "one source command");
        observed.owner = grant;
        observed.hasOwner = 1;
        if (command.kind == rgnCommandAdvance) {
            ++advances;
            RgnExecutionSamples samples{};
            require(rgnExecutionSample(plan.value, command.sequence, &world, 64, &samples)
                        == rgnReady,
                    "prepared source model sample");
            const auto dt = command.end - command.begin;
            observed.state.position.x +=
                observed.state.velocity.x * dt
                + (2 * samples.begin.acceleration.x + samples.end.acceleration.x) * dt * dt / 6;
            observed.state.velocity.x +=
                (samples.begin.acceleration.x + samples.end.acceleration.x) * dt / 2;
            observed.time += dt;
            if (command.phaseFinal && command.releasesAtPhaseEnd)
                observed.hasOwner = 0;
        } else
            require(command.kind == rgnCommandBegin || command.kind == rgnCommandTransition,
                    "known authority operation");
        ++observed.version;
        RgnExecutionReceipt receipt{};
        receipt.observation = observed;
        receipt.execution = grant;
        receipt.sequence = command.sequence;
        receipt.disposition = rgnReceiptApplied;
        receipt.hasObservation = 1;
        require(rgnExecutionAcknowledge(plan.value, &receipt, &report) == rgnReady,
                "observed source receipt");
    }
    require(advances > 0 && report.phase == rgnExecCompleted && report.hasArrival
                && !report.arrival.hasOwner && std::abs(report.arrival.state.position.x - 4) < 1e-6
                && std::abs(report.arrival.state.velocity.x) < 1e-6,
            "source physical journey completes and releases authority");
}
struct Fixture {
    Host host;
    Catalogue catalogue;
    Context context;
    Profile profile;
    Request agent;
    RgnNavigationContextReport report{};
    Fixture(bool repairing = false,
            bool revisable = true,
            uint32_t strategy = rgnAStar,
            uint32_t repairStrategy = rgnLpaStar) {
        createCatalogue(catalogue);
        require(create(context, catalogue, host, report, revisable) == rgnReady,
                "source context capture");
        ProfileSetup setup(repairing, strategy);
        setup.repair.strategy = repairStrategy;
        RgnNavigationCompositionReport profileReport{};
        require(setup.build(profile, profileReport) == rgnReady,
                "profile without resolved movements");
        RgnMovementConfigurationReport movement{};
        require(rgnNavigationProfileInspectMovements(profile.value, &movement) == rgnReady
                    && !movement.catalogue.identity && movement.selected == 0,
                "absence of movement configuration, not selected empty catalogue");
        request(agent, context, host, profile, repairing);
    }
};
void composition() {
    for (unsigned kind = 0; kind < 4; ++kind) {
        const bool repairing = kind >= 2;
        Fixture fixture(repairing,
                        repairing,
                        kind == 1 ? rgnDijkstra : rgnAStar,
                        kind == 3 ? rgnDStarLite : rgnLpaStar);
        fixture.catalogue.close();
        fixture.profile.close();
        Plan plan;
        RgnPlanReport report{};
        const auto status = run(fixture.agent, plan, repairing, report);
        if (status != rgnReady)
            std::fprintf(stderr,
                         "journey %u status %u phases %llu\n",
                         kind,
                         status,
                         static_cast<unsigned long long>(report.phases));
        require(status == rgnReady, "host physical source path");
        if (!repairing)
            require(report.phases == 2 && report.duration == 4,
                    "source duration survives generation defaults");
        if (repairing) {
            std::array<RgnSessionPathStep, 3> steps{};
            RgnSessionPath path{};
            require(rgnSessionCopyPathSteps(plan.value, steps.data(), steps.size(), 65536, &path)
                        == rgnReady,
                    "copy sparse source path");
            require(steps[0].state == ids[0] && !steps[0].hasAction && steps[1].state == ids[1]
                        && steps[1].action == actions[0] && steps[1].hasAction
                        && steps[2].state == ids[2] && steps[2].action == actions[1],
                    "all ID/action bits survive including zero");
        }
        drive(plan, fixture.host, repairing);
        require(fixture.host.validations > 0 && fixture.host.descriptions > 0
                    && fixture.host.originalActions == 3,
                "common preparation reproduces source transitions");
    }
}
void contracts() {
    Catalogue catalogue;
    createCatalogue(catalogue);
    Host host;
    auto callbacks = host.callbacks();
    callbacks.describe = nullptr;
    auto limits = caps();
    Context context;
    RgnNavigationContextReport report{};
    require(rgnNavigationContextSource(
                &callbacks, catalogue.value, 0, ids[2], nullptr, &limits, &context.value, &report)
                    == rgnInvalid
                && !context.value && host.calls == 0,
            "missing callback refuses before calls");
    for (unsigned error = 0; error < 10; ++error) {
        Fixture fixture(error == 6, false);
        fixture.host.badModel = error == 0;
        fixture.host.badState = error == 1;
        fixture.host.badEndpoint = error == 2;
        fixture.host.throwState = error == 3;
        fixture.host.blocked = error == 4;
        fixture.host.noEdges = error == 5;
        fixture.host.reemit = error == 7;
        fixture.host.throwRevision = error == 8;
        if (error == 9)
            fixture.host.version = {};
        fixture.host.exhaustionCode = rgnSearchSourceMissingData;
        Plan plan;
        RgnPlanReport result{};
        const std::array expected{rgnInvalid,
                                  rgnInvalid,
                                  rgnInvalid,
                                  rgnCallbackFailure,
                                  rgnMissingData,
                                  rgnMissingData,
                                  rgnUnsupported,
                                  rgnInvalid,
                                  rgnCallbackFailure,
                                  rgnInvalid};
        const auto code = run(fixture.agent, plan, error == 6, result);
        if (code != expected[error])
            std::fprintf(stderr, "contract %u got %u expected %u\n", error, code, expected[error]);
        require(code == expected[error], "source contract refusal keeps exact failure");
    }
    ProfileSetup setup;
    Profile profile;
    RgnNavigationCompositionReport composed{};
    setup.input.catalogue = {201, 1};
    require(setup.build(profile, composed) == rgnInvalid && !profile.value,
            "source profile rejects competing catalogue metadata");
    setup.input.catalogue = {};
    RgnSteeringKey selected{"beta", 4};
    setup.assembly.selection = &selected;
    setup.assembly.selectionCount = 1;
    require(setup.build(profile, composed) == rgnInvalid && !profile.value,
            "source profile never strips selected movements");
    for (bool emptySelection : {false, true}) {
        Fixture fixture;
        ProfileSetup generated;
        generated.input.catalogue = {201, 1};
        generated.input.movementEntries = 2;
        generated.input.movementKeyBytes = 64;
        generated.input.catalogueBytes = generated.input.selectionBytes = 65536;
        generated.assembly.selection = emptySelection ? nullptr : &selected;
        generated.assembly.selectionCount = emptySelection ? 0 : 1;
        RgnMovementCatalogueUse available{fixture.catalogue.value, nullptr, 0, 2};
        Profile configured;
        require(rgnNavigationProfileAssembleWithCatalogue(&generated.assembly,
                                                          nullptr,
                                                          nullptr,
                                                          nullptr,
                                                          nullptr,
                                                          &available,
                                                          &configured.value,
                                                          &composed)
                    == rgnReady,
                "existing generated profile preserves its selection semantics");
        require(rgnAgentRequestUsingProfile(fixture.agent.value, configured.value) == rgnReady,
                "stage generated profile explicitly");
        Plan plan;
        RgnPlanReport result{};
        require(run(fixture.agent, plan, false, result) == rgnUnsupported
                    && fixture.host.calls == 0,
                "advanced source refuses resolved selection, including empty, before callbacks");
    }
    Fixture tagged;
    require(rgnAgentRequestFromDomain(tagged.agent.value, rgnSourceGround, &tagged.host.states[0])
                == rgnReady,
            "stage explicit endpoint domain");
    Plan plan;
    RgnPlanReport result{};
    require(run(tagged.agent, plan, false, result) == rgnUnsupported && tagged.host.calls == 0,
            "advanced source does not invent a Ground endpoint domain");
    Fixture wrongRevision(true);
    const RgnSessionRevisions unrelated{{23, 1}, {24, 1}};
    RgnSessionReport session{};
    Plan refused;
    require(rgnAgentRequestOpenSession(wrongRevision.agent.value,
                                       &unrelated,
                                       &requestRevision,
                                       credits,
                                       &refused.value,
                                       &session)
                    == rgnStale
                && !refused.value && wrongRevision.host.calls == 0,
            "session source identity must be the host revision, not a generated-source revision");

    // Only the four required callbacks: absence of optional completeness metadata
    // preserves the finite native default, rather than missing data or success.
    auto minimal = host.callbacks(false);
    minimal.exhaustion = nullptr;
    require(
        rgnNavigationContextSource(
            &minimal, catalogue.value, ids[0], ids[2], nullptr, &limits, &context.value, &report)
            == rgnReady,
        "minimal static source capture");
    host.noEdges = true;
    ProfileSetup minimalSetup;
    require(minimalSetup.build(profile, composed) == rgnReady, "minimal source profile");
    Request minimalRequest;
    request(minimalRequest, context, host, profile, false);
    Plan noPath;
    require(run(minimalRequest, noPath, false, result) == rgnNoPath,
            "finite exhausted source reports no path when optional metadata is absent");
}
void resources() {
    Catalogue catalogue;
    createCatalogue(catalogue);
    Host host;
    RgnNavigationContextReport baseline{};
    {
        Context context;
        require(create(context, catalogue, host, baseline) == rgnReady, "capture baseline");
    }
    auto limits = caps();
    limits.maximumBytes = baseline.peakBytes;
    limits.work = baseline.work;
    {
        Context context;
        RgnNavigationContextReport report{};
        require(create(context, catalogue, host, report, true, limits) == rgnReady,
                "capture exact bytes and work");
    }
    for (unsigned shortage = 0; shortage < 3; ++shortage) {
        Context context;
        auto insufficient = limits;
        if (shortage == 0)
            --insufficient.maximumBytes;
        if (shortage == 1)
            --insufficient.work;
        if (shortage == 2)
            --insufficient.inputBytes;
        RgnNavigationContextReport report{};
        require(create(context, catalogue, host, report, true, insufficient)
                        == (shortage == 1 ? rgnWorkLimit : rgnMemoryLimit)
                    && !context.value,
                "capture one short refuses without publication");
    }
    require(host.calls == 0, "source capture has no physical callback");
    for (bool scratch : {false, true}) {
        Fixture fixture;
        fixture.host.exhaustScratch = scratch;
        fixture.host.exhaustWork = !scratch;
        Plan plan;
        RgnPlanReport report{};
        require(run(fixture.agent, plan, false, report)
                    == (scratch ? rgnMemoryLimit : rgnWorkLimit),
                "ignored callback resource refusal stays latched");
    }
    uint64_t measured{};
    {
        Fixture fixture;
        Plan plan;
        RgnPlanReport report{};
        require(run(fixture.agent, plan, false, report) == rgnReady, "planning work baseline");
        measured = report.work;
    }
    for (bool shortGrant : {false, true}) {
        Fixture fixture;
        Plan plan;
        RgnPlanReport report{};
        require(run(fixture.agent, plan, false, report, measured - (shortGrant ? 1 : 0))
                    == (shortGrant ? rgnWorkLimit : rgnReady),
                "planning exact work and one short");
    }
}
void ownership() {
    Fixture fixture;
    fixture.host.reenter = true;
    require(rgnNavigationContextDestroy(fixture.context.value) == rgnAuthorityUnresolved,
            "request retains context callbacks");
    RgnStatus wrongThread{};
    std::thread worker(
        [&] { wrongThread = rgnAgentRequestGoal(fixture.agent.value, &fixture.host.states[2]); });
    worker.join();
    require(wrongThread == rgnWrongThread, "request confined to owner thread");
    Plan plan;
    RgnPlanReport report{};
    require(run(fixture.agent, plan, false, report) == rgnReady && fixture.host.reentryChecked,
            "callbacks survive reentry refusals");
    require(rgnAgentRequestDestroy(fixture.agent.value) == rgnAuthorityUnresolved
                && rgnAgentRequestGoal(fixture.agent.value, &fixture.host.states[2])
                       == rgnAuthorityUnresolved,
            "plan pins request and source");
    uint64_t untouched = 999;
    const auto token = fixture.host.lastToken;
    require(rgnSearchRemaining(token, &untouched) == rgnStale && untouched == 999
                && rgnMovementSourceEmit(token, nullptr) == rgnStale,
            "callback token and sink expired");
    plan.close();
    fixture.agent.close();
    fixture.context.close();
    require(rgnSearchConsume(token, 1) == rgnStale, "retired source does not revive tokens");
}
void publication() {
    {
        Fixture fixture;
        fixture.host.staleOnExpand = true;
        Plan plan;
        RgnPlanReport report{};
        require(run(fixture.agent, plan, false, report) == rgnStale, "source drift stops search");
    }
    {
        Fixture fixture;
        Plan plan;
        RgnPlanReport report{};
        require(run(fixture.agent, plan, false, report) == rgnReady,
                "static candidate before source drift");
        const auto callbacks = fixture.host.calls;
        ++fixture.host.version.revision;
        // A prepared sequence owns its model and no longer borrows the search
        // topology. Topology-only change is not a changed physical world. Match
        // native execution semantics instead of inventing an admission guard.
        drive(plan, fixture.host, false);
        require(fixture.host.calls == callbacks,
                "published sequence uses its prepared models without querying changed topology");
    }
    Fixture fixture(true);
    Plan plan;
    RgnPlanReport report{};
    require(run(fixture.agent, plan, true, report) == rgnReady, "initial source session");
    std::array<Host, 2> snapshots;
    snapshots[0].blocked = true;
    for (unsigned epoch = 2; epoch <= 3; ++epoch) {
        auto& snapshot = snapshots[epoch - 2];
        RgnSessionChange change{
            {22, 1}, {24, epoch - 1}, {24, epoch}, {30, epoch}, {7, epoch}, credits, 65536};
        RgnRepairReport repaired{};
        require(
            rgnSessionRepair(
                plan.value, &change, ids.data(), ids.size(), Host::validate, &snapshot, &repaired)
                    == rgnReady
                && repaired.committed,
            "explicit source repair adopted");
        // Publish the current world separately after native snapshot adoption.
        // Previous planning userdata stays immutable until its view is retired.
        fixture.host.blocked = snapshot.blocked;
        require(rgnSessionPublishWorld(plan.value, change.world) == rgnReady,
                "explicit current-world epoch publication");
        auto status = repaired.session.plan.status;
        for (unsigned i = 0; status == rgnPlanning && i < 64; ++i)
            status = rgnPlanAdvance(plan.value, 4, &report);
        if (status != (fixture.host.blocked ? rgnNoPath : rgnReady))
            std::fprintf(stderr,
                         "repair epoch %u status %u disposition %u committed %u\n",
                         epoch,
                         status,
                         repaired.disposition,
                         repaired.committed);
        require(status == (fixture.host.blocked ? rgnNoPath : rgnReady),
                "physical block and reopen repair the same source");
    }
    drive(plan, fixture.host, true, {7, 3});
    plan.close(); // Retire the snapshot borrowers before their stack userdata.
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one test category");
        const std::string_view category(argv[1]);
        if (category == "composition")
            composition();
        else if (category == "contracts")
            contracts();
        else if (category == "resources")
            resources();
        else if (category == "ownership")
            ownership();
        else if (category == "publication")
            publication();
        else
            require(false, "unknown category");
        std::printf("PASS physical movement source %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
