// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <cstdio>
#include <cmath>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {
constexpr uint64_t credits = 10000000;
void require(bool condition, const char* reason) {
    if (!condition)
        throw std::runtime_error(reason);
}
RgnSteeringKey key(std::string_view value) {
    return {value.data(), value.size()};
}
struct Registry {
    RgnSmoothingRegistry* value{};
    Registry() = default;
    explicit Registry(RgnSmoothingRegistryInput input) {
        RgnSmoothingRegistryReport report{};
        require(rgnSmoothingRegistryCreate(&input, &value, &report) == rgnReady, "create registry");
    }
    Registry(const Registry&) = delete;
    ~Registry() {
        if (value)
            (void)rgnSmoothingRegistryDestroy(value);
    }
    void close() {
        require(rgnSmoothingRegistryDestroy(value) == rgnReady, "destroy registry");
        value = nullptr;
    }
};
struct Callback {
    unsigned role{};
    std::vector<unsigned>* order{};
    RgnSmoothingRegistry* registry{};
    uint64_t token{};
    bool fail{}, overspend{}, nested{}, shortcut{};
    unsigned trials{};
};
RgnStatus keep(void* user, uint64_t token, uint64_t available, uint64_t* work) {
    auto& state = *static_cast<Callback*>(user);
    state.token = token;
    if (state.order)
        state.order->push_back(state.role);
    *work = state.overspend ? available + 1 : 0;
    if (state.nested) {
        RgnSmoothingRegistryReport report{99, 99, 99, 99};
        require(rgnSmoothingRegistryInspect(state.registry, &report) == rgnReentrant
                    && report.work == 99,
                "nested inspect leaves outputs untouched");
        require(rgnSmoothingRegistryDestroy(state.registry) == rgnReentrant,
                "callback cannot retire registry");
        require(rgnSmoothingRegistryAdd(state.registry, key("nested"), keep, user, &report)
                    == rgnReentrant,
                "callback cannot mutate registry");
    }
    RgnNavigationSmoothingInfo settings{};
    require(rgnSmoothingPassSettings(token, &settings) == rgnReady && settings.strategyCount > 0
                && settings.maximumSpan == 128 && settings.maximumModels == 8
                && settings.hasGradient && settings.gradientFidelity == 1 && settings.hasNatural
                && settings.naturalMaximumDisplacement == 4,
            "exact native pass settings and optional parameters");
    for (uint64_t index = 0; index < settings.strategyCount; ++index) {
        RgnSteeringKey selected{};
        require(rgnSmoothingPassKey(token, index, &selected) == rgnReady && selected.data
                    && selected.bytes,
                "immutable ordered pass keys");
    }
    RgnSteeringKey absent{};
    require(rgnSmoothingPassKey(token, settings.strategyCount, &absent) == rgnAbsent
                && !absent.data,
            "indexed key bound is explicit");
    if (state.fail)
        return rgnCallbackFailure;
    while (true) {
        RgnSmoothingPassInfo info{};
        const auto status = rgnSmoothingPassRead(token, &info);
        if (status != rgnReady)
            return status;
        if (info.position == info.phases)
            return rgnReady;
        RgnSmoothingPhase phase{};
        require(rgnSmoothingPassPhase(token, info.position, &phase) == rgnReady
                    && phase.end > phase.begin,
                "current physical phase accessible");
        if (state.shortcut && info.position == 0 && info.phases > 1) {
            RgnSmoothingTrial trial{};
            const auto result = rgnSmoothingPassShortcut(token, info.phases, &trial);
            require(result == rgnReady && !trial.accepted,
                    "blocked whole-route shortcut is physically refused");
            ++state.trials;
        }
        const auto kept = rgnSmoothingPassKeep(token);
        if (kept != rgnReady)
            return kept;
    }
}
struct Fixture {
    RgnPlan* plan{};
    bool session{};
    uint64_t validations{};
    RgnSessionReport episode{};
    RgnPlanReport prepared{};
    static bool intersects(const RgnBounds& bounds) {
        return bounds.minimum.x <= 9 && bounds.maximum.x >= 7 && bounds.minimum.y <= 12
               && bounds.minimum.z <= 12;
    }
    static RgnStatus
    classify(void*, const RgnBounds* bounds, uint32_t* region, uint64_t, uint64_t* work) {
        *work = 1;
        *region = !intersects(*bounds) ? rgnVolumeFree
                  : bounds->minimum.x >= 7 && bounds->maximum.x <= 9 && bounds->maximum.y <= 12
                          && bounds->maximum.z <= 12
                      ? rgnVolumeBlocked
                      : rgnVolumeMixed;
        return rgnReady;
    }
    static RgnStatus validate(void* user,
                              uint64_t body,
                              const RgnPhase* phase,
                              const RgnBounds* bounds,
                              uint64_t trajectoryToken,
                              uint64_t,
                              uint64_t* work) {
        auto& self = *static_cast<Fixture*>(user);
        ++self.validations;
        *work = 1;
        require(body == 42 && phase->model.identity == 3, "actual body/model stay selected");
        return intersects(*bounds) ? rgnCollision : rgnReady;
    }
    Fixture(std::vector<RgnSteeringKey> passes, bool repairing = false) : session(repairing) {
        RgnNavigationProfileInput input{};
        input.profile = {200, 1};
        input.catalogue = {201, 1};
        input.strategy = rgnAStar;
        input.positionError = input.velocityError = input.timeError = 1e-6;
        input.maximumStep = .125;
        input.searchStates = 1024;
        input.queueEntries = 2048;
        input.searchBytes = 1 << 22;
        input.pathBytes = input.checkBytes = 1 << 20;
        input.sequencePhases = 128;
        input.sequenceScratchBytes = input.sequenceBytes = 1 << 20;
        input.samplingBytes = 65536;
        input.work = credits;
        input.inputBytes = 65536;
        input.movementEntries = 1;
        input.movementKeyBytes = 128;
        input.catalogueBytes = input.selectionBytes = 65536;
        RgnNamedProfileMove entry{};
        entry.entry.key = key("host.volume");
        auto& move = entry.entry.movement;
        move.model = {3, 1};
        move.speed = move.acceleration = move.range = move.generationDistance = 100;
        move.maximumDuration = 10;
        move.duration = 2;
        move.costPerSecond = 1;
        move.metric = rgnSpatial;
        move.contact = rgnEndpointSupport;
        move.endpoints = rgnSupportForbidden;
        entry.entry.maximumControlAcceleration = 100;
        entry.entry.hasMaximumControlAcceleration = 1;
        RgnSmoothingSettings parameters{};
        parameters.maximumPasses = passes.size();
        parameters.maximumConfigurationBytes = 8192;
        parameters.maximumAttempts = 64;
        parameters.maximumSpan = 128;
        parameters.maximumModels = parameters.maximumFixedJunctions = 8;
        parameters.maximumScratchBytes = parameters.maximumOutputBytes = 1 << 20;
        parameters.hasGradient = parameters.hasNatural = 1;
        parameters.gradientFidelity = 1;
        parameters.gradientStep = .1;
        parameters.maximumDisplacement = 2;
        parameters.convergenceDistance = .01;
        parameters.maximumGradientIterations = 4;
        parameters.naturalMaximumDisplacement = 4;
        parameters.maximumAccelerationError = 1e-6;
        const RgnNavigationSmoothingSelection smoothing{&parameters, passes.data(), passes.size()};
        RgnNavigationProfileComposition composition{};
        composition.common = {190, 1};
        composition.effective = {200, 2};
        composition.capture = {8192, 16, 32, 32, 64, 65536};
        composition.setup = {8192, 16, 65536};
        composition.maximumStrategyKeyBytes = 128;
        composition.smoothing = &smoothing;
        const RgnNavigationRepairSettings repair{{202, 1}, rgnDStarLite, 0, 1 << 20, 1024};
        RgnNavigationProfileOptions options{};
        options.repair = repairing ? &repair : nullptr;
        RgnNavigationProfileAssembly assembly{};
        assembly.input = &input;
        assembly.catalogue = &entry;
        assembly.catalogueCount = 1;
        assembly.selection = &entry.entry.key;
        assembly.selectionCount = 1;
        assembly.options = &options;
        assembly.composition = &composition;
        RgnNavigationProfile* profile{};
        RgnNavigationCompositionReport report{};
        require(rgnNavigationProfileAssemble(&assembly, &profile, &report) == rgnReady,
                "compose real profile");
        RgnVolumeProfileRequest request{};
        request.world = {1, 1};
        request.request = {2, 1};
        request.gravity = {0, -10, 0};
        request.localBounds = {{0, 0, 0}, {16, 16, 16}};
        request.initial.position = {2, 4, 4};
        request.terminal.position = {14, 4, 4};
        request.initial.hostState = request.terminal.hostState = 11;
        request.body = 42;
        request.maximumDepth = 3;
        request.work = credits;
        request.inputBytes = 8192;
        request.volumeTemporaryBytes = request.volumeRetainedBytes = 1 << 22;
        request.volumeCells = 1 << 20;
        request.sourceBytes = request.sourceScratchBytes = 1 << 20;
        request.proposalsPerState = 1024;
        const RgnVolumeVariant variant{{0, 0, 0}, 11};
        const RgnVolumeHost host{classify, validate, this};
        RgnStatus status;
        if (session) {
            const RgnSessionRevisions revisions{{30, 1}, {40, 1}};
            status = rgnNavigationProfileOpenVolumeSession(
                profile, &request, &revisions, &variant, 1, &host, validate, this, &plan, &episode);
            for (unsigned tick = 0; status == rgnPlanning && tick < 10000; ++tick) {
                status = rgnPlanAdvance(plan, 64, &prepared);
                (void)rgnSessionReport(plan, &episode);
            }
            prepared = episode.plan;
        } else {
            status = rgnNavigationProfileOpenVolume(
                profile, &request, &variant, 1, &host, &plan, &prepared);
            for (unsigned tick = 0; status == rgnPlanning && tick < 10000; ++tick)
                status = rgnPlanAdvance(plan, 64, &prepared);
        }
        (void)rgnNavigationProfileDestroy(profile);
        require(status == rgnReady && prepared.phases > 1, "real obstacle detour prepared");
    }
    Fixture(const Fixture&) = delete;
    ~Fixture() {
        if (plan)
            (void)rgnPlanDestroy(plan);
    }
    RgnSmoothingInput input() const {
        RgnRevision current{};
        if (!session)
            require(rgnPlanSmoothingRevision(plan, &current) == rgnReady, "sequence revision");
        if (session) {
            RgnSessionSmoothingRevision revision{};
            require(rgnSessionSmoothingRevision(plan, &revision) == rgnReady,
                    "session sequence revision");
            current = revision.sequence;
        }
        RgnSmoothingInput output{};
        output.sequence = current;
        output.permissions = {8, 1};
        output.output = {current.identity, current.revision + 1};
        output.work = credits;
        output.maximumInputBytes = 8192;
        output.allowReshape = 1;
        return output;
    }
    RgnStatus smooth(Registry& registry, RgnSmoothingInput input, RgnSmoothingReport& report) {
        const uint64_t model = 0;
        input.modelPhases = &model;
        input.modelCount = 1;
        return session ? rgnSessionSmoothWithRegistry(
                             plan, episode.episode, &input, registry.value, &report)
                       : rgnPlanSmoothWithRegistry(plan, &input, registry.value, &report);
    }
};
RgnSmoothingRegistryReport add(Registry& registry, std::string_view name, Callback& callback) {
    RgnSmoothingRegistryReport result{};
    require(rgnSmoothingRegistryAdd(registry.value, key(name), keep, &callback, &result)
                == rgnReady,
            "register named callback");
    return result;
}
void composition() {
    std::vector<unsigned> order;
    Callback first{1, &order}, last{2, &order};
    Registry registry({2, 64, 8192, credits});
    add(registry, "host.first", first);
    add(registry, "host.last", last);
    RgnSteeringKey integrated{};
    require(rgnNavigationBuiltinKey(rgnAlgorithmSmoothing, rgnSmoothGreedyShortcut, &integrated)
                == rgnReady,
            "reuse native builtin catalogue");
    for (bool session : {false, true}) {
        order.clear();
        Fixture fixture({key("host.first"), integrated, key("host.last"), key("host.first")},
                        session);
        RgnSmoothingReport report{};
        require(fixture.smooth(registry, fixture.input(), report) == rgnReady && report.committed
                    && report.completedPasses == 4,
                "ordered real registry pass composition");
        require(order == std::vector<unsigned>({1, 2, 1}),
                "duplicates and distinct callbacks preserved");
    }
}
void contracts() {
    Callback callback;
    Registry registry({4, 128, 8192, credits});
    RgnSmoothingRegistryReport details{};
    require(rgnSmoothingRegistryAdd(registry.value, key("host.first"), nullptr, &callback, &details)
                == rgnInvalid,
            "null callback refused");
    add(registry, "host.first", callback);
    require(rgnSmoothingRegistryAdd(registry.value, key("host.first"), keep, &callback, &details)
                    == rgnInvalid
                && details.strategies == 1,
            "duplicate cannot replace original");
    RgnSteeringKey builtin{};
    rgnNavigationBuiltinKey(rgnAlgorithmSmoothing, rgnSmoothGreedyShortcut, &builtin);
    require(rgnSmoothingRegistryAdd(registry.value, builtin, keep, &callback, &details)
                == rgnInvalid,
            "integrated pass cannot be replaced");
    {
        Fixture missing({key("host.missing")});
        RgnSmoothingReport report{};
        require(missing.smooth(registry, missing.input(), report) == rgnUnsupported
                    && !report.committed,
                "an unknown key is not remapped to another callback");
    }
    for (bool session : {false, true}) {
        Fixture fixture({key("host.first"), key("host.first")}, session);
        auto input = fixture.input();
        RgnSmoothingReport report{};
        if (session) {
            require(rgnSessionSmoothWithRegistry(
                        fixture.plan, fixture.episode.episode + 1, &input, registry.value, &report)
                            == rgnStale
                        && !report.committed,
                    "wrong episode cannot smooth a session");
        }
        callback.fail = true;
        require(fixture.smooth(registry, input, report) == rgnCallbackFailure && !report.committed,
                "callback failure does not publish");
        callback.fail = false;
        callback.overspend = true;
        require(fixture.smooth(registry, input, report) == rgnWorkLimit && !report.committed,
                "callback cannot grow grant");
        callback.overspend = false;
        require(fixture.smooth(registry, input, report) == rgnReady && report.committed,
                "explicit retry uses same unchanged sequence");
        require(fixture.smooth(registry, input, report) == rgnStale && !report.committed,
                "stale sequence cannot publish");
    }
}
void resources() {
    Callback callback;
    RgnSmoothingRegistryReport measured{};
    {
        Registry registry({2, 128, 8192, credits});
        measured = add(registry, "host.first", callback);
    }
    for (unsigned field = 0; field < 4; ++field) {
        RgnSmoothingRegistryInput exact{1, 10, measured.logicalBytes, measured.work};
        Registry registry(exact);
        require(add(registry, "host.first", callback).work == measured.work, "exact setup grant");
        if (field == 0)
            --exact.maximumStrategies;
        if (field == 1)
            --exact.maximumKeyBytes;
        if (field == 2)
            --exact.maximumBytes;
        if (field == 3)
            --exact.work;
        Registry shortRegistry(exact);
        RgnSmoothingRegistryReport report{};
        require(rgnSmoothingRegistryAdd(
                    shortRegistry.value, key("host.first"), keep, &callback, &report)
                        == (field == 3 ? rgnWorkLimit : rgnMemoryLimit)
                    && !report.strategies && !report.logicalBytes,
                "one less setup quota cannot insert");
    }
    Registry registry({1, 128, 8192, credits});
    add(registry, "host.first", callback);
    Fixture fixture({key("host.first")});
    auto input = fixture.input();
    RgnSmoothingReport report{};
    require(fixture.smooth(registry, input, report) == rgnReady, "measure operation work");
    const auto work = report.work;
    Fixture exact({key("host.first")});
    auto same = exact.input();
    same.work = work;
    require(exact.smooth(registry, same, report) == rgnReady && report.work == work,
            "exact shared operation grant");
    Fixture shortGrant({key("host.first")});
    same = shortGrant.input();
    same.work = work - 1;
    require(shortGrant.smooth(registry, same, report) == rgnWorkLimit && !report.committed,
            "one less operation credit cannot publish");
}
void ownership() {
    Callback callback;
    Registry registry({1, 128, 8192, credits});
    callback.registry = registry.value;
    callback.nested = true;
    std::string name = "host.first";
    add(registry, name, callback);
    name.assign(name.size(), 'x');
    RgnStatus other{};
    std::thread thread([&] {
        RgnSmoothingRegistryReport report{};
        other = rgnSmoothingRegistryInspect(registry.value, &report);
    });
    thread.join();
    require(other == rgnWrongThread, "registry is owner-thread");
    Fixture fixture({key("host.first")});
    RgnSmoothingReport report{};
    require(fixture.smooth(registry, fixture.input(), report) == rgnReady && report.committed,
            "copied key and synchronous borrow");
    RgnSmoothingPassInfo stale{};
    require(rgnSmoothingPassRead(callback.token, &stale) == rgnStale,
            "pass expires at callback return");
    RgnNavigationSmoothingInfo expired{};
    require(rgnSmoothingPassSettings(callback.token, &expired) == rgnStale
                && !expired.strategyCount,
            "settings expire with their token");
    registry.close();
    RgnPhase phase{};
    require(rgnPlanPhase(fixture.plan, 0, &phase) == rgnReady, "plan retains no callback");
}
RgnVec3 add(RgnVec3 a, RgnVec3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
RgnVec3 scale(RgnVec3 value, double amount) {
    return {value.x * amount, value.y * amount, value.z * amount};
}
bool near(RgnVec3 a, RgnVec3 b) {
    return std::abs(a.x - b.x) <= 1e-6 && std::abs(a.y - b.y) <= 1e-6
           && std::abs(a.z - b.z) <= 1e-6;
}
void drive(Fixture& fixture) {
    RgnPhase first{};
    require(rgnPlanPhase(fixture.plan, 0, &first) == rgnReady, "initial movement phase");
    const RgnRevision grant{5, 1};
    RgnExecutionReport report{};
    if (fixture.session) {
        RgnSessionAdmissionReport admitted{};
        require(rgnSessionAdmit(fixture.plan, &grant, credits, &admitted) == rgnReady
                    && admitted.committed,
                "admit smoothed session after registry retirement");
        report = admitted.execution;
    } else
        require(rgnExecutionAdmit(fixture.plan, &grant, &report) == rgnReady,
                "admit smoothed plan");
    RgnObservation observed{};
    observed.source = {1, 1};
    observed.state = first.initial;
    observed.body = 42;
    observed.version = 1;
    uint64_t previous{};
    for (unsigned tick = 0; tick < 20000 && report.phase != rgnExecCompleted; ++tick) {
        RgnExecutionCommand command{};
        require(rgnExecutionPropose(fixture.plan, &observed, .125, &command, &report) == rgnReady
                    && command.sequence > previous,
                "one physical command per observation");
        previous = command.sequence;
        if (command.kind == rgnCommandBegin) {
            observed.owner = grant;
            observed.hasOwner = 1;
        } else if (command.kind == rgnCommandTransition) {
            require(near(observed.state.position, command.phase.initial.position)
                        && near(observed.state.velocity, command.phase.initial.velocity),
                    "continuous physical junction");
        } else {
            require(command.kind == rgnCommandAdvance, "normal advance command");
            RgnExecutionSamples samples{};
            require(
                rgnExecutionSample(fixture.plan, command.sequence, &observed.source, 16, &samples)
                    == rgnReady,
                "bounded native reference samples");
            const double dt = command.end - command.begin;
            const auto a = samples.begin.acceleration, b = samples.end.acceleration;
            // The fixture integrates its own state under the reported linear
            // acceleration; it does not copy reference position/velocity as a receipt.
            observed.state.position =
                add(add(observed.state.position, scale(observed.state.velocity, dt)),
                    scale(add(scale(a, 2), b), dt * dt / 6));
            observed.state.velocity = add(observed.state.velocity, scale(add(a, b), dt / 2));
            require(near(observed.state.position, samples.end.position)
                        && near(observed.state.velocity, samples.end.velocity),
                    "independent integration matches reference");
            observed.time += dt;
            if (command.phaseFinal && command.releasesAtPhaseEnd)
                observed.hasOwner = 0;
        }
        ++observed.version;
        RgnExecutionReceipt receipt{};
        receipt.observation = observed;
        receipt.execution = grant;
        receipt.sequence = command.sequence;
        receipt.disposition = rgnReceiptApplied;
        receipt.hasObservation = 1;
        require(rgnExecutionAcknowledge(fixture.plan, &receipt, &report) == rgnReady,
                "observed effect receipt");
    }
    require(report.phase == rgnExecCompleted && report.authority == rgnAuthorityFree
                && report.hasArrival && near(observed.state.position, {14, 4, 4}),
            "observed arrival and released authority");
}
void publication() {
    for (bool session : {false, true}) {
        Callback callback;
        callback.shortcut = true;
        Registry registry({1, 128, 8192, credits});
        add(registry, "host.first", callback);
        Fixture fixture({key("host.first")}, session);
        RgnSmoothingReport report{};
        require(fixture.smooth(registry, fixture.input(), report) == rgnReady && report.committed
                    && callback.trials > 0,
                "physical refusal remains a valid kept sequence");
        registry.close();
        RgnPhase phase{};
        require(rgnPlanPhase(fixture.plan, 0, &phase) == rgnReady,
                "published sequence is independent of registry lifetime");
        require(fixture.validations > 0 && report.completedPasses == 1,
                "real physical validation and native pass accounting");
        drive(fixture);
    }
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "registry category");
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
        std::printf("PASS smoothing registry %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
