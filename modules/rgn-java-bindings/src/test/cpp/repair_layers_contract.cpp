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
RgnNavigationSectionLimits requestLimits(uint64_t work = credits) {
    RgnNavigationSectionLimits cap{};
    cap.movement.navigation = {work, 128, 8, 128, 16, 0};
    cap.movement.inputBytes = 8192;
    cap.movement.movementBytes = 65536;
    return cap;
}
RgnStatus request(const Profile& parent,
                  Profile& output,
                  RgnNavigationSectionReport& report,
                  const RgnNavigationRepairOverride* choice,
                  const RgnSearchKey* strategy = nullptr,
                  const RgnNavigationSections* supplied = nullptr,
                  RgnNavigationSectionLimits cap = requestLimits(),
                  RgnNavigationRequest version = {{300, 1}, {301, 1}}) {
    const RgnNavigationSections empty{};
    return rgnNavigationProfileResolveSectionsWithStrategies(parent.value,
                                                             &version,
                                                             supplied ? supplied : &empty,
                                                             nullptr,
                                                             &cap,
                                                             nullptr,
                                                             0,
                                                             strategy,
                                                             choice,
                                                             &output.value,
                                                             &report);
}
void inspect(const Profile& value, std::string_view key, uint32_t origin, uint64_t revision) {
    RgnNavigationSectionInfo info{};
    require(rgnNavigationProfileInspectSections(value.value, 1, &info) == rgnReady
                && std::string_view(info.strategy.data, info.strategy.bytes) == key,
            "actual native repair key");
    RgnNavigationRepairProvenance choice{};
    require(rgnNavigationProfileInspectRepairChoice(value.value, &choice) == rgnReady
                && choice.origin == origin && choice.revision.identity == revision
                && !choice.reserved,
            "external native repair provenance");
}
void composition() {
    for (unsigned role = 0; role < 2; ++role) {
        Fixture f;
        if (!role)
            f.layers.profile = nullptr;
        Profile parent;
        RgnNavigationCompositionReport built{};
        require(f.build(parent, built) == rgnReady && parent.value, "root assembled");
        inspect(parent, role ? "test.profile" : "test.common", role, role ? 203 : 202);
        Profile inherited;
        RgnNavigationSectionReport report{};
        require(request(parent, inherited, report, nullptr) == rgnReady, "request inherits repair");
        inspect(inherited, role ? "test.profile" : "test.common", role, role ? 203 : 202);
        Profile chosen;
        const RgnNavigationRepairOverride choice{{"test.request", 12}, 0, 0};
        const RgnSearchKey search{"rgn.dijkstra", 12};
        require(request(parent, chosen, report, &choice, &search) == rgnReady,
                "static and repair overrides coexist without conflating their keys");
        inspect(chosen, "test.request", rgnOriginRequest, 301);
        RgnNavigationSectionInfo info{};
        require(rgnNavigationProfileInspectSections(chosen.value, 0, &info) == rgnReady
                    && std::string_view(info.strategy.data, info.strategy.bytes) == "rgn.dijkstra",
                "static selection remains independent");
    }
    Fixture f;
    f.assembly.composition = nullptr;
    Profile legacy;
    RgnNavigationCompositionReport report{};
    require(f.build(legacy, report) == rgnReady,
            "new declarations also use the legacy native builder");
    inspect(legacy, "test.profile", rgnOriginProfile, 203);
}
void contracts() {
    Fixture f;
    Profile parent;
    RgnNavigationCompositionReport built{};
    f.options.allowedRequestSections = rgnProfileRequestStrategy;
    require(f.build(parent, built) == rgnReady,
            "internal derivation never needs an external grant");
    const RgnNavigationRepairOverride unread{
        {reinterpret_cast<const char*>(uintptr_t{1}), 1}, 0, 0};
    Profile denied;
    RgnNavigationSectionReport report{};
    require(request(parent, denied, report, &unread) == rgnRefused && !denied.value
                && !report.movement.navigation.work,
            "Incremental permission is checked before touching a repair key");
    Fixture allowed;
    allowed.options.allowedRequestSections = rgnProfileRequestIncremental;
    Profile root;
    require(allowed.build(root, built) == rgnReady, "incremental grant root");
    const RgnNavigationRepairOverride choice{{"test.request", 12}, 0, 0};
    require(request(root, denied, report, &choice) == rgnReady,
            "incremental block grant authorizes repair");
    require(rgnNavigationProfileDestroy(denied.value) == rgnReady, "request released");
    denied.value = nullptr;
    const RgnNavigationIncremental old{rgnLpaStar, 0, 0, 0};
    const RgnNavigationSections duplicate{.incremental = &old};
    require(request(root, denied, report, &unread, nullptr, &duplicate) == rgnInvalid
                && !denied.value && !report.movement.navigation.work,
            "duplicate repair rejected before key decode");
    require(
        request(
            root, denied, report, &unread, nullptr, nullptr, requestLimits(), {{300, 1}, {203, 1}})
                == rgnInvalid
            && !denied.value,
        "old repair revision rejected before key decode");
    const RgnNavigationRepairSettings oldProfile{{205, 1}, rgnLpaStar, 0, 65536, 128};
    allowed.options.repair = &oldProfile;
    require(allowed.build(denied, built) == rgnInvalid && !denied.value && !built.work,
            "two profile declarations never silently override each other");
    allowed.layers.profile = nullptr;
    require(allowed.build(denied, built) == rgnReady,
            "new common can coexist with historical profile");
    inspect(denied, "rgn.lpastar", rgnOriginProfile, 205);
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
    Profile failed;
    RgnNavigationSectionReport report{};
    const RgnNavigationRepairOverride choice{{"test.request", 12}, 0, 0};
    auto cap = requestLimits();
    cap.movement.navigation.maximumStrategyKeyBytes = 11;
    require(request(parent, failed, report, &choice, nullptr, nullptr, cap) == rgnMemoryLimit
                && !failed.value,
            "request key cap is not inferred from received bytes");
    cap = requestLimits();
    require(request(parent, failed, report, &choice, nullptr, nullptr, cap) == rgnReady,
            "request work baseline");
    const auto work = report.movement.navigation.work;
    require(rgnNavigationProfileDestroy(failed.value) == rgnReady, "baseline request released");
    failed.value = nullptr;
    cap.movement.navigation.work = work;
    require(request(parent, failed, report, &choice, nullptr, nullptr, cap) == rgnReady,
            "exact original request grant");
    require(rgnNavigationProfileDestroy(failed.value) == rgnReady, "exact request released");
    failed.value = nullptr;
    --cap.movement.navigation.work;
    require(request(parent, failed, report, &choice, nullptr, nullptr, cap) == rgnWorkLimit
                && !failed.value,
            "one less request credit fails without publication");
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
    inspect(retained, std::string(100, 'p'), rgnOriginProfile, 203);
    std::thread other([&] {
        RgnNavigationRepairProvenance out{{99, 99}, 99, 99};
        require(rgnNavigationProfileInspectRepairChoice(retained.value, &out) == rgnWrongThread
                    && !out.revision.identity && !out.origin,
                "inspection confined and output cleared");
    });
    other.join();
    Profile child;
    RgnNavigationSectionReport report{};
    require(request(retained, child, report, nullptr) == rgnReady, "inherited child");
    require(rgnNavigationProfileDestroy(retained.value) == rgnReady,
            "parent can retire after pure resolution");
    retained.value = nullptr;
    inspect(child, std::string(100, 'p'), rgnOriginProfile, 203);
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
    RgnNavigationRepairProvenance info{{99, 99}, 99, 99};
    require(rgnNavigationProfileInspectRepairChoice(plain.value, &info) == rgnUnsupported
                && !info.revision.identity && !info.origin && !info.reserved,
            "absence is explicit, never a guessed origin");
    const RgnNavigationRepairOverride unread{
        {reinterpret_cast<const char*>(uintptr_t{1}), 1}, 0, 0};
    RgnNavigationSectionReport report{};
    require(
        request(plain, failed, report, &unread, nullptr, nullptr, requestLimits(), {{300, 1}, {}})
                == rgnUnsupported
            && !failed.value && !report.movement.navigation.work,
        "a request cannot create a repair policy on a static-only root");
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
