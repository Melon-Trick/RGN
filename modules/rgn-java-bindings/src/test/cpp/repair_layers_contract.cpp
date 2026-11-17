// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
namespace {
constexpr uint64_t credits = 10000000;
void require(bool value, const char* reason) {
    if (!value)
        throw std::runtime_error(reason);
}
struct Profile {
    RgnNavigationProfile* value{};
    ~Profile() {
        if (value)
            (void)rgnNavigationProfileDestroy(value);
    }
    Profile() = default;
    Profile(const Profile&) = delete;
};
struct Fixture {
    RgnNavigationProfileInput input{};
    RgnNamedProfileMove move{};
    RgnNavigationProfileOptions options{};
    RgnNavigationProfileComposition composition{};
    RgnNavigationProfileAssembly assembly{};
    RgnNavigationRepairSelection common{{"test.common", 11}, {202, 1}, 65536, 128};
    RgnNavigationRepairSelection profile{{"test.profile", 12}, {203, 1}, 65536, 128};
    RgnNavigationRepairLayers layers{&common, &profile, 23};
    Fixture() {
        input.profile = {200, 1};
        input.catalogue = {201, 1};
        input.strategy = rgnAStar;
        input.positionError = input.velocityError = input.timeError = 1e-6;
        input.maximumStep = .125;
        input.searchStates = 1024;
        input.queueEntries = 2048;
        input.searchBytes = 1 << 20;
        input.pathBytes = input.checkBytes = 65536;
        input.sequencePhases = 128;
        input.sequenceScratchBytes = input.sequenceBytes = 65536;
        input.samplingBytes = 65536;
        input.work = credits;
        input.inputBytes = 8192;
        input.movementEntries = 1;
        input.movementKeyBytes = 128;
        input.catalogueBytes = input.selectionBytes = 8192;
        move.entry.key = {"host.move", 9};
        auto& m = move.entry.movement;
        m.model = {3, 1};
        m.speed = m.acceleration = m.range = 100;
        m.maximumDuration = 10;
        m.generationDistance = 100;
        m.duration = 2;
        m.costPerSecond = 1;
        m.metric = rgnSpatial;
        m.contact = rgnContinuousSupport;
        m.endpoints = rgnSupportRequired;
        move.entry.maximumControlAcceleration = 100;
        move.entry.hasMaximumControlAcceleration = 1;
        options.allowedRequestSections = rgnProfileRequestIncremental | rgnProfileRequestStrategy;
        composition.common = {190, 1};
        composition.effective = {200, 2};
        composition.capture = {8192, 8, 8, 8, 16, 65536};
        composition.setup = {128, 8, 65536};
        composition.maximumStrategyKeyBytes = 128;
        assembly.input = &input;
        assembly.catalogue = &move;
        assembly.catalogueCount = 1;
        assembly.selection = &move.entry.key;
        assembly.selectionCount = 1;
        assembly.options = &options;
        assembly.composition = &composition;
    }
    RgnStatus build(Profile& output, RgnNavigationCompositionReport& report) {
        return rgnNavigationProfileAssembleWithRepairLayers(
            &assembly, nullptr, nullptr, nullptr, &layers, &output.value, &report);
    }
};
RgnStatus inherit(const Profile& parent, Profile& output, RgnNavigationRequestReport& report) {
    const RgnNavigationRequest request{{300, 1}, {301, 1}};
    const RgnNavigationResolutionLimits limits{credits, 128, 8, 128, 16, 0};
    return rgnNavigationProfileResolveRequest(
        parent.value, &request, &limits, &output.value, &report);
}
void composition() {
    for (unsigned role = 0; role < 2; ++role) {
        Fixture f;
        if (!role)
            f.layers.profile = nullptr;
        Profile parent;
        RgnNavigationCompositionReport built{};
        require(f.build(parent, built) == rgnReady && parent.value, "root assembled");
        Profile inherited;
        RgnNavigationRequestReport report{};
        require(inherit(parent, inherited, report) == rgnReady && inherited.value
                    && report.hasRepair && report.configuration.effective.identity == 300
                    && report.repair.effective.identity == 301,
                "the C resolver inherits the assembled repair in its own revision");
    }
    Fixture f;
    f.assembly.composition = nullptr;
    Profile legacy;
    RgnNavigationCompositionReport report{};
    require(f.build(legacy, report) == rgnReady,
            "new declarations also use the legacy native builder");
    Profile child;
    RgnNavigationRequestReport resolved{};
    require(inherit(legacy, child, resolved) == rgnReady && child.value && resolved.hasRepair,
            "the legacy builder keeps an inheritable repair configuration");
}
void contracts() {
    Fixture f;
    Profile parent;
    RgnNavigationCompositionReport built{};
    f.options.allowedRequestSections = rgnProfileRequestStrategy;
    require(f.build(parent, built) == rgnReady,
            "internal derivation never needs an external grant");
    Fixture allowed;
    Profile denied;
    const RgnNavigationRepairSettings oldProfile{{205, 1}, rgnLpaStar, 0, 65536, 128};
    allowed.options.repair = &oldProfile;
    require(allowed.build(denied, built) == rgnInvalid && !denied.value && !built.work,
            "two profile declarations never silently override each other");
    allowed.layers.profile = nullptr;
    require(allowed.build(denied, built) == rgnReady,
            "new common can coexist with historical profile");
    Profile child;
    RgnNavigationRequestReport report{};
    require(inherit(denied, child, report) == rgnReady && child.value && report.hasRepair,
            "combined repair declarations resolve a request");
}
void resources() {
    Fixture f;
    Profile parent;
    RgnNavigationCompositionReport built{};
    require(f.build(parent, built) == rgnReady, "baseline repair assembly");
    const uint64_t exact = built.work;
    for (unsigned fault = 0; fault < 5; ++fault) {
        Fixture smaller;
        Profile failed;
        RgnNavigationCompositionReport report{};
        if (fault == 0)
            smaller.layers.maximumKeyBytes = 22;
        if (fault == 1)
            smaller.composition.setup.maximumKeyBytes = 22;
        if (fault == 2)
            smaller.composition.maximumStrategyKeyBytes = 11;
        if (fault == 3)
            smaller.input.work = exact - 1;
        if (fault == 4)
            smaller.input.work = exact;
        const auto status = smaller.build(failed, report);
        require(fault == 4 ? status == rgnReady && failed.value
                           : !failed.value && (status == rgnMemoryLimit || status == rgnWorkLimit),
                "original exact resource passes, smaller original resource refuses");
    }
}
void ownership() {
    Profile retained;
    {
        Fixture f;
        std::string common(100, 'c'), selected(100, 'p');
        f.common.strategy = {common.data(), common.size()};
        f.profile.strategy = {selected.data(), selected.size()};
        f.layers.maximumKeyBytes = f.composition.setup.maximumKeyBytes = 200;
        RgnNavigationCompositionReport report{};
        require(f.build(retained, report) == rgnReady, "long owned root");
        common.assign(100, 'x');
        selected.assign(100, 'x');
    }
    bool confined = false;
    std::thread other([&] {
        Profile rejected;
        RgnNavigationRequestReport out{};
        out.hasRepair = 1;
        confined = inherit(retained, rejected, out) == rgnWrongThread && !rejected.value
                   && !out.work && !out.hasRepair;
    });
    other.join();
    require(confined, "resolution is confined and clears the output");
    Profile child;
    RgnNavigationRequestReport report{};
    require(inherit(retained, child, report) == rgnReady && child.value && report.hasRepair,
            "long named repair is retained and inherited");
    require(rgnNavigationProfileDestroy(retained.value) == rgnReady,
            "parent can retire after pure resolution");
    retained.value = nullptr;
}
void publication() {
    Fixture f;
    f.common.revision = {};
    Profile failed;
    RgnNavigationCompositionReport built{};
    require(f.build(failed, built) == rgnInvalid && !failed.value,
            "invalid overridden common cannot publish a profile");
    Fixture empty;
    empty.layers = {nullptr, nullptr, 0};
    Profile plain;
    require(empty.build(plain, built) == rgnReady, "empty repair descriptor inherits absence");
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "repair layer category");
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
            require(false, "unknown repair layer category");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
