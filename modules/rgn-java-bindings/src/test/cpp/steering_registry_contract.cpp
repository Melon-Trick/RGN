// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string_view>
#include <thread>

namespace {
void require(bool value, const char* message) {
    if (!value) {
        std::fprintf(stderr, "%s\n", message);
        std::exit(1);
    }
}
RgnSteeringKey key(const char* value) {
    return {value, std::strlen(value)};
}
const RgnSteeringEpoch epoch{{1, 2}, 4};
const RgnSteeringFacingSettings facingSettings{2, 4, 16};
RgnSteeringInput request() {
    RgnSteeringInput input{};
    input.configuration = {3, 4};
    input.observed.hostState = 73;
    input.epoch = &epoch;
    input.interval = .25;
    input.maximumSpeed = 10;
    input.maximumAcceleration = 100;
    input.slowingRadius = 1;
    input.maximumTerms = 3;
    input.maximumKeyBytes = 256;
    input.maximumConversionBytes = 8192;
    input.maximumScratchBytes = 8192;
    input.facing = &facingSettings;
    input.work = 4096;
    return input;
}
enum class Failure {
    none,
    work,
    memory,
    validation,
    malformed,
    exception
};
struct Host {
    RgnSteeringRegistry* registry{};
    unsigned validations{}, calculations{};
    uint64_t token{};
    Failure failure{Failure::none};
    RgnVec3 preference{1, 0, 0};
    bool angular{}, passive{}, scratch{};
    static RgnStatus validate(void* user,
                              const RgnSteeringAlgorithmInput* input,
                              const RgnSteeringAlgorithmSettings* settings,
                              uint64_t token,
                              RgnSteeringAlgorithmResult*) {
        auto& self = *static_cast<Host*>(user);
        ++self.validations;
        require(input->observed.hostState == 73 && input->epoch && input->epoch->time == 4
                    && settings->maximumSpeed == 10 && input->interval == .25,
                "native callback input and settings retain their meanings");
        uint64_t remaining{};
        require(rgnSteeringAlgorithmRemaining(token, &remaining) == rgnReady && remaining > 0,
                "validation receives the active grant");
        require(rgnSteeringAlgorithmConsume(token, 2) == rgnReady, "validation credits");
        return self.failure == Failure::validation ? rgnCallbackFailure : rgnReady;
    }
    static RgnStatus calculate(void* user,
                               const RgnSteeringAlgorithmInput* input,
                               const RgnSteeringAlgorithmSettings* settings,
                               uint64_t token,
                               RgnSteeringAlgorithmResult* output) {
        auto& self = *static_cast<Host*>(user);
        ++self.calculations;
        self.token = token;
        require(rgnSteeringRegistryDestroy(self.registry) == rgnReentrant,
                "a callback cannot retire its active registry");
        if (self.angular)
            require(input->facing && input->planeNormal && settings->facing
                        && input->planeNormal->y == 1 && input->facing->upHint
                        && input->facing->upHint->y == 1,
                    "angular metadata reaches its normalized callback");
        if (self.passive)
            require(input->drive && input->drive->kind == rgnSteeringDriveCoast,
                    "drive variant remains distinct from active zero velocity");
        if (self.failure == Failure::work)
            (void)rgnSteeringAlgorithmConsume(token, std::numeric_limits<uint64_t>::max());
        if (self.failure == Failure::memory) {
            void* scratch{};
            (void)rgnSteeringAlgorithmAllocate(token, 16384, 64, &scratch);
        }
        if (self.scratch) {
            void* scratch{};
            require(rgnSteeringAlgorithmAllocate(token, 16, alignof(uint64_t), &scratch) == rgnReady
                        && scratch,
                    "successful scratch uses the native phase resource");
            *static_cast<uint64_t*>(scratch) = 73;
        }
        if (self.failure == Failure::exception)
            throw 1;
        output->velocity = self.preference;
        output->hasVelocity = self.passive ? 0 : self.failure == Failure::malformed ? 2 : 1;
        output->passiveTranslation = self.passive;
        return rgnReady;
    }
};
struct Registry {
    RgnSteeringRegistry* handle{};
    Host host;
    explicit Registry(uint64_t strategies = 4, uint64_t keyBytes = 256, uint64_t work = 4096) {
        const RgnSteeringRegistryInput input{strategies, keyBytes, work};
        RgnSteeringRegistryReport report{};
        require(rgnSteeringRegistryCreate(&input, &handle, &report) == rgnReady && report.work == 1
                    && report.strategies == 0 && report.handleBytes,
                "create an owned registry with explicit custom setup limits");
        host.registry = handle;
    }
    RgnStatus add(const char* name = "host.preference", uint32_t axis = rgnSteeringAxisLinear) {
        const RgnSteeringAlgorithmDefinition definition{
            &host, Host::calculate, Host::validate, axis, 0};
        RgnSteeringRegistryReport report{};
        return rgnSteeringRegistryAdd(handle, key(name), &definition, &report);
    }
    ~Registry() {
        require(rgnSteeringRegistryDestroy(handle) == rgnReady, "retire the unborrowed registry");
    }
};
RgnSteeringRecipe* recipe(RgnSteeringRegistry* registry, const char* name) {
    const auto selected = key(name);
    const RgnSteeringRecipeInput input{
        .linear = &selected, .maximumKeyBytes = 128, .maximumBytes = 8192, .work = 4096};
    RgnSteeringRecipe* output{};
    RgnSteeringRecipeReport report{};
    require(rgnSteeringRecipeCreateWithRegistry(&input, registry, &output, &report) == rgnReady,
            "the recipe validates its key against the selected registry");
    return output;
}
void composition() {
    Registry registry;
    require(registry.add() == rgnReady, "register a real calculation and validator");
    auto input = request();
    const RgnSteeringTerm term{key("host.preference"), {{8, 0, 0}, nullptr}, 1};
    RgnSteeringReport report{};
    require(rgnSteeringRegistryEvaluate(registry.handle, &input, &term, 1, nullptr, &report)
                    == rgnReady
                && report.hasVelocity && report.velocity.x == 1 && registry.host.validations == 1
                && registry.host.calculations == 1,
            "weighted terms use the native regulator and the registered calculation");
    auto* selected = recipe(registry.handle, "host.preference");
    RgnSteeringExtendedComposition observed{};
    observed.axes.target.position = {8, 0, 0};
    RgnSteeringExtendedReport result{};
    require(rgnSteeringRegistryComposeRecipe(
                registry.handle, selected, &input, &observed, nullptr, &result)
                    == rgnReady
                && result.preference.velocity.x == 1,
            "owned recipes compose through the same registry");
    require(rgnSteeringRecipeCompose(selected, &input, &observed, nullptr, &result) != rgnReady,
            "a custom recipe cannot silently choose an unavailable integrated strategy");
    require(rgnSteeringRecipeDestroy(selected) == rgnReady, "destroy custom recipe");
    require(registry.add("host.angular", rgnSteeringAxisAngular) == rgnReady,
            "register angular role");
    registry.host.angular = true;
    registry.host.preference = {0, .5, 0};
    const RgnVec3 normal{0, 2, 0}, up{0, 1, 0};
    const RgnSteeringFacingObservation facing{{0, 0, 1}, {}, epoch, &up};
    const RgnSteeringFacing angular{
        key("host.angular"), &facing, &normal, nullptr, nullptr, nullptr};
    observed = {};
    observed.axes.facing = &angular;
    require(rgnSteeringRegistryCompose(registry.handle, &input, &observed, nullptr, &result)
                    == rgnReady
                && result.preference.hasAngularVelocity && !result.preference.hasVelocity
                && result.preference.angularVelocity.y == .5,
            "angular output remains an angular preference");
    registry.host.angular = false;
    registry.host.passive = true;
    require(registry.add("host.passive", rgnSteeringAxisDrive) == rgnReady, "register drive role");
    const RgnSteeringDrive drive{key("host.passive"), epoch, rgnSteeringDriveCoast, 0, {}};
    observed = {};
    observed.drive = &drive;
    require(rgnSteeringRegistryCompose(registry.handle, &input, &observed, nullptr, &result)
                    == rgnReady
                && result.passiveTranslation && !result.preference.hasVelocity,
            "passive output retains the native drive semantics");
}
void contracts() {
    Registry registry;
    require(registry.add() == rgnReady && registry.add() == rgnInvalid,
            "registration never replaces an existing calculation");
    auto input = request();
    RgnSteeringTerm term{key("host.preference"), {{8, 0, 0}, nullptr}, 0};
    const RgnSteeringTerm weighted[]{term, {key("rgn.stop"), {{8, 0, 0}, nullptr}, 1}};
    RgnSteeringReport report{};
    require(rgnSteeringRegistryEvaluate(registry.handle, &input, weighted, 2, nullptr, &report)
                    == rgnReady
                && registry.host.validations == 1 && registry.host.calculations == 0,
            "a zero weight still validates its input and skips calculation");
    registry.host.failure = Failure::validation;
    require(rgnSteeringRegistryEvaluate(registry.handle, &input, weighted, 2, nullptr, &report)
                    == rgnCallbackFailure
                && !report.hasVelocity && registry.host.calculations == 0,
            "a zero-weight validation refusal is retained");
    registry.host.failure = Failure::malformed;
    term.weight = 1;
    require(rgnSteeringRegistryEvaluate(registry.handle, &input, &term, 1, nullptr, &report)
                    == rgnInvalid
                && !report.hasVelocity,
            "malformed callback flags publish no preference");
    registry.host.failure = Failure::exception;
    require(rgnSteeringRegistryEvaluate(registry.handle, &input, &term, 1, nullptr, &report)
                    == rgnCallbackFailure
                && !report.hasVelocity,
            "a native callback exception is contained");
    registry.host.failure = Failure::none;
    require(registry.add("host.angular", rgnSteeringAxisAngular) == rgnReady,
            "angular registration");
    const auto calls = registry.host.calculations;
    term.strategy = key("host.angular");
    require(rgnSteeringRegistryEvaluate(registry.handle, &input, &term, 1, nullptr, &report)
                    == rgnInvalid
                && report.issue == rgnSteeringIncompatibleAxis
                && registry.host.calculations == calls,
            "role incompatibility is rejected by the native registry before callbacks");
}
void resources() {
    Registry count(1);
    require(count.add() == rgnReady && count.add("host.second") == rgnMemoryLimit,
            "custom entry count has a public bound");
    Registry bytes(2, 3);
    require(bytes.add() == rgnMemoryLimit, "custom key storage has a public bound");
    Registry work(2, 256, 2);
    require(work.add() == rgnWorkLimit && work.add("a") == rgnWorkLimit,
            "failed setup never renews the latched work grant");
    Registry registry;
    require(registry.add() == rgnReady, "resource calculation");
    auto input = request();
    const RgnSteeringTerm term{key("host.preference"), {{8, 0, 0}, nullptr}, 1};
    RgnSteeringReport report{};
    registry.host.scratch = true;
    require(rgnSteeringRegistryEvaluate(registry.handle, &input, &term, 1, nullptr, &report)
                    == rgnReady
                && report.scratchPeakBytes > 0,
            "callback scratch is counted by the native registry");
    registry.host.scratch = false;
    for (auto failure : {Failure::work, Failure::memory}) {
        registry.host.failure = failure;
        const auto expected = failure == Failure::work ? rgnWorkLimit : rgnMemoryLimit;
        require(rgnSteeringRegistryEvaluate(registry.handle, &input, &term, 1, nullptr, &report)
                        == expected
                    && !report.hasVelocity,
                "ignored work or scratch failure cannot publish a preference");
    }
}
struct ProgramSource {
    unsigned calls{};
    static RgnStatus acquire(void* user,
                             uint64_t branch,
                             const RgnSteeringRecipeInfo* info,
                             uint64_t,
                             uint64_t* spent,
                             RgnSteeringIssue*,
                             RgnSteeringExtendedComposition* output) {
        auto& self = *static_cast<ProgramSource*>(user);
        ++self.calls;
        require(branch == 0 && info->linear.bytes == 15,
                "only the selected custom recipe is acquired");
        *spent = 1;
        output->axes.target.position = {8, 0, 0};
        return rgnReady;
    }
};
void ownership() {
    Registry registry;
    char mutableKey[] = "host.preference";
    require(registry.add(mutableKey) == rgnReady, "lifetime calculation");
    std::memset(mutableKey, 'x', sizeof(mutableKey) - 1);
    auto input = request();
    input.observed.hasSupport = 1;
    input.observed.support = 1;
    auto* first = recipe(registry.handle, "host.preference");
    auto* last = recipe(registry.handle, "rgn.stop");
    const RgnSteeringRecipe* choices[]{first, last};
    const RgnSteeringGuardNode node{
        0, 1, {rgnSteeringSupportPresent, 0, 0}, rgnSteeringGuardPredicate, 0};
    const RgnSteeringProgramInput setup{&node, choices, 1, 2, 1, 1, 1, 8192, 2, 8192, 8192, 10000};
    RgnSteeringProgram* program{};
    RgnSteeringProgramReport built{};
    require(rgnSteeringProgramCreate(&setup, &program, &built) == rgnReady, "custom program");
    require(rgnSteeringRecipeDestroy(first) == rgnReady
                && rgnSteeringRecipeDestroy(last) == rgnReady,
            "program recipes outlive their setup handles");
    ProgramSource observed;
    const RgnSteeringDataSource source{&observed, ProgramSource::acquire};
    RgnSteeringSelectionReport result{};
    require(rgnSteeringRegistryComposeProgram(
                registry.handle, program, &input, &source, nullptr, &result)
                    == rgnReady
                && result.hasBranch && result.branch == 0
                && result.selected.preference.velocity.x == 1 && observed.calls == 1,
            "program selection and custom calculation share the chosen registry");
    uint64_t remaining{1};
    require(rgnSteeringAlgorithmRemaining(registry.host.token, &remaining) == rgnStale && !remaining
                && rgnSteeringAlgorithmConsume(registry.host.token, 0) == rgnStale,
            "the algorithm's resource token expires at callback return");
    void* expired = &remaining;
    require(rgnSteeringAlgorithmAllocate(registry.host.token, 16, 8, &expired) == rgnStale
                && !expired,
            "expired tokens cannot allocate or return an old scratch pointer");
    RgnStatus foreign{};
    std::thread([&] {
        RgnSteeringRegistryReport report{};
        foreign = rgnSteeringRegistryInspect(registry.handle, &report);
    }).join();
    require(foreign == rgnWrongThread, "registry operations remain thread-confined");
    require(rgnSteeringProgramDestroy(program) == rgnReady, "retire program");
}
}
int main(int argc, char** argv) {
    require(argc == 2, "choose registry category");
    const std::string_view category(argv[1]);
    if (category == "composition")
        composition();
    else if (category == "contracts")
        contracts();
    else if (category == "resources")
        resources();
    else if (category == "ownership")
        ownership();
    else
        require(false, "unknown registry category");
    return 0;
}
