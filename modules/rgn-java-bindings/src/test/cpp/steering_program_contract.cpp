// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <stdexcept>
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
struct Recipes {
    std::array<RgnSteeringRecipe*, 3> owners{};
    std::array<const RgnSteeringRecipe*, 3> handles{};
    Recipes() {
        const char* names[]{"rgn.seek", "rgn.arrive", "rgn.seek"};
        for (std::size_t i = 0; i < owners.size(); ++i) {
            auto linear = key(names[i]);
            RgnSteeringRecipeInput input{};
            input.linear = &linear;
            input.maximumKeyBytes = 128;
            input.maximumBytes = 8192;
            input.work = 10000;
            RgnSteeringRecipeReport report{};
            require(rgnSteeringRecipeCreate(&input, &owners[i], &report) == rgnReady,
                    "create recipe input owners");
            handles[i] = owners[i];
        }
    }
    void close() {
        for (auto& handle : owners)
            if (handle) {
                require(rgnSteeringRecipeDestroy(handle) == rgnReady, "close recipe source");
                handle = nullptr;
            }
    }
    ~Recipes() {
        close();
    }
};
struct Fixture {
    Recipes recipes;
    std::array<RgnSteeringGuardNode, 2> nodes{
        RgnSteeringGuardNode{0, 1, {rgnSteeringSupportPresent, 0, 0}, rgnSteeringGuardPredicate, 0},
        RgnSteeringGuardNode{1, 2, {rgnSteeringSupportAny, 1, 2}, rgnSteeringGuardPredicate, 0}};
    RgnSteeringProgramInput input() const {
        return {nodes.data(), recipes.handles.data(), 2, 3, 2, 2, 1, 8192, 3, 8192, 8192, 10000};
    }
};
struct Owner {
    RgnSteeringProgram* handle{};
    RgnSteeringProgramReport report{};
    explicit Owner(RgnSteeringProgramInput input) {
        require(rgnSteeringProgramCreate(&input, &handle, &report) == rgnReady && handle,
                "create native program");
    }
    ~Owner() {
        if (handle)
            require(rgnSteeringProgramDestroy(handle) == rgnReady, "close native program");
    }
};
const RgnSteeringEpoch epoch{{1, 1}, 2};
RgnSteeringInput request() {
    RgnSteeringInput input{};
    input.configuration = {5, 1};
    input.epoch = &epoch;
    input.interval = .25;
    input.maximumSpeed = 10;
    input.maximumAcceleration = 100;
    input.slowingRadius = 1;
    input.maximumTerms = 4;
    input.maximumKeyBytes = 128;
    input.maximumConversionBytes = 8192;
    input.maximumScratchBytes = 8192;
    input.work = 10000;
    return input;
}
struct Observations {
    std::array<RgnSteeringExtendedComposition, 3> values{};
    uint64_t calls{}, last{}, spent{3};
    RgnStatus status{rgnReady};
    RgnSteeringIssue issue{};
    unsigned throws{};
    RgnSteeringProgram* active{};
    Observations() {
        values[0].axes.target.position = {9, 0, 0};
        values[1].axes.target.position = {0, 0, 9};
        values[2].axes.target.position = {-9, 0, 0};
    }
    static RgnStatus acquire(void* user,
                             uint64_t branch,
                             const RgnSteeringRecipeInfo* recipe,
                             uint64_t,
                             uint64_t* spent,
                             RgnSteeringIssue* issue,
                             RgnSteeringExtendedComposition* output) {
        auto& self = *static_cast<Observations*>(user);
        ++self.calls;
        self.last = branch;
        *spent = self.spent;
        *issue = self.issue;
        require(branch < self.values.size() && recipe && recipe->linear.data,
                "only a kernel-selected in-range branch with its recipe");
        if (self.active) {
            RgnSteeringProgramInfo untouched{42, 0, 0, 0};
            require(rgnSteeringProgramDestroy(self.active) == rgnReentrant,
                    "callback cannot retire the active C owner");
            require(rgnSteeringProgramInspect(self.active, &untouched) == rgnReentrant
                        && untouched.choices == 42,
                    "reentrant output remains untouched");
        }
        if (self.throws == 1)
            throw std::bad_alloc();
        if (self.throws == 2)
            throw std::runtime_error("callback exception");
        *output = self.values[branch];
        return self.status;
    }
    RgnSteeringDataSource view() {
        return {this, &acquire};
    }
};
void axes() {
    Fixture f;
    Owner owner(f.input());
    RgnSteeringProgramInfo info{};
    require(rgnSteeringProgramInspect(owner.handle, &info) == rgnReady && info.choices == 3
                && info.conditions == 2 && info.nodes == 2
                && info.maximumKeyBytes == std::strlen("rgn.arrive"),
            "inspect program counts");
    RgnSteeringRecipeInfo choice{};
    require(rgnSteeringProgramChoice(owner.handle, 1, &choice) == rgnReady
                && std::string_view(choice.linear.data, choice.linear.bytes) == "rgn.arrive",
            "inspect inherited immutable recipe keys");
    RgnSteeringGuardNode node{};
    require(rgnSteeringProgramGuard(owner.handle, 1, &node) == rgnReady && node.parent == 1
                && node.end == 2 && node.predicate.hasMaximumSpeed
                && node.predicate.maximumSpeed == 2 && !node.reserved,
            "inspect native copied guard");
    require(rgnSteeringProgramChoice(owner.handle, 3, &choice) == rgnAbsent && !choice.linear.data
                && rgnSteeringProgramGuard(owner.handle, 2, &node) == rgnAbsent,
            "out-of-range inspections are absent and clear outputs");
    auto input = f.input();
    input.nodeCount = 0;
    input.nodes = nullptr;
    input.choiceCount = 1;
    input.maximumConditions = input.maximumNodes = input.maximumDepth = 0;
    Owner fallback(input);
    Observations source;
    auto data = source.view();
    auto call = request();
    RgnSteeringSelectionReport result{};
    require(rgnSteeringProgramComposeSource(fallback.handle, &call, &data, nullptr, &result)
                    == rgnReady
                && result.hasBranch && result.branch == 0,
            "unconditional explicit fallback works");
}
void acquisition() {
    Fixture f;
    Owner owner(f.input());
    Observations source;
    auto data = source.view();
    // The arrival target is halfway within its slowing radius. Seek maintains cruise speed.
    const std::array<RgnVec3, 3> expected{{{10, 0, 0}, {0, 0, 5}, {-10, 0, 0}}};
    for (unsigned branch = 0; branch < 3; ++branch) {
        auto input = request();
        input.slowingRadius = 18;
        input.observed.hasSupport = branch == 0;
        input.observed.support = 1;
        input.observed.velocity.x = branch == 2 ? 3 : 0;
        RgnSteeringSelectionReport result{};
        require(rgnSteeringProgramComposeSource(owner.handle, &input, &data, nullptr, &result)
                        == rgnReady
                    && result.hasBranch && result.branch == branch && source.last == branch
                    && source.calls == branch + 1,
                "one acquired branch in native condition order");
        const auto& preference = result.selected.preference;
        const auto& velocity = expected[branch];
        require(preference.hasVelocity && preference.velocity.x == velocity.x
                    && preference.velocity.y == velocity.y && preference.velocity.z == velocity.z
                    && preference.configuration.identity == input.configuration.identity
                    && preference.configuration.revision == input.configuration.revision,
                "the acquired target uses the selected seek or arrival settings and revision");
    }
    auto input = request();
    source.active = owner.handle;
    RgnSteeringSelectionReport result{};
    require(rgnSteeringProgramComposeSource(owner.handle, &input, &data, nullptr, &result)
                    == rgnReady
                && result.branch == 1 && source.calls == 4,
            "rejected nested C operation cannot retire an owner or corrupt valid observations");
}
void validity() {
    Fixture f;
    RgnSteeringProgram* failed{};
    RgnSteeringProgramReport report{};
    for (unsigned fault = 0; fault < 4; ++fault) {
        auto nodes = f.nodes;
        if (fault == 0)
            nodes[0].parent = 1;
        if (fault == 1)
            nodes[1].end = 99;
        if (fault == 2)
            nodes[1].reserved = 1;
        if (fault == 3)
            nodes[1].kind = 99;
        auto input = f.input();
        input.nodes = nodes.data();
        require(rgnSteeringProgramCreate(&input, &failed, &report) == rgnInvalid && !failed
                    && !report.guardResidentBytes && !report.programResidentBytes,
                "invalid forest never publishes a program or owned bytes");
    }
    Owner owner(f.input());
    Observations source;
    auto data = source.view();
    auto input = request();
    RgnSteeringSelectionReport result{};
    source.values[1].linear = key("rgn.seek");
    require(rgnSteeringProgramComposeSource(owner.handle, &input, &data, nullptr, &result)
                    == rgnInvalid
                && result.hasBranch && result.branch == 1 && source.calls == 1
                && !result.selected.preference.hasVelocity,
            "chosen recipe cannot be replaced");
    source.values[1].linear = {};
    source.status = rgnMissingData;
    source.issue = rgnSteeringMissingTargetMotion;
    require(rgnSteeringProgramComposeSource(owner.handle, &input, &data, nullptr, &result)
                    == rgnMissingData
                && result.hasBranch && result.branch == 1
                && result.selected.preference.issue == rgnSteeringMissingTargetMotion,
            "callback failure keeps exact status/issue and branch before any epoch");
    source.status = rgnReady;
    require(rgnSteeringProgramComposeSource(owner.handle, &input, &data, nullptr, &result)
                == rgnInvalid,
            "ready with contradictory issue refuses");
    source.issue = 0;
    source.status = 999;
    require(rgnSteeringProgramComposeSource(owner.handle, &input, &data, nullptr, &result)
                == rgnInvalid,
            "unknown callback status refuses");
}
void resources() {
    Fixture f;
    Owner baseline(f.input());
    auto exact = f.input();
    exact.work = baseline.report.work;
    exact.maximumGuardBytes = baseline.report.guardPeakBytes;
    exact.maximumBytes = baseline.report.programPeakBytes;
    exact.maximumConversionBytes = baseline.report.conversionPeakBytes;
    Owner bounded(exact);
    for (unsigned shortage = 0; shortage < 4; ++shortage) {
        auto input = exact;
        if (shortage == 0)
            --input.work;
        if (shortage == 1)
            --input.maximumGuardBytes;
        if (shortage == 2)
            --input.maximumBytes;
        if (shortage == 3)
            --input.maximumConversionBytes;
        RgnSteeringProgram* failed{};
        RgnSteeringProgramReport report{};
        require(rgnSteeringProgramCreate(&input, &failed, &report)
                        == (shortage == 0 ? rgnWorkLimit : rgnMemoryLimit)
                    && !failed && !report.guardResidentBytes && !report.programResidentBytes,
                "one below each exact setup bound refuses atomically");
    }
    Observations source;
    auto data = source.view();
    auto input = request();
    RgnSteeringSelectionReport result{};
    require(rgnSteeringProgramComposeSource(bounded.handle, &input, &data, nullptr, &result)
                == rgnReady,
            "runtime resource witness");
    const auto credits = result.selected.preference.work;
    input.work = credits;
    require(rgnSteeringProgramComposeSource(bounded.handle, &input, &data, nullptr, &result)
                == rgnReady,
            "exact callback/conversion/bind/evaluation grant fits");
    --input.work;
    require(rgnSteeringProgramComposeSource(bounded.handle, &input, &data, nullptr, &result)
                    == rgnWorkLimit
                && result.hasBranch && !result.selected.preference.hasVelocity,
            "one runtime credit less");
    input = request();
    source.spent = input.work;
    require(rgnSteeringProgramComposeSource(bounded.handle, &input, &data, nullptr, &result)
                    == rgnWorkLimit
                && !result.selected.preference.hasVelocity,
            "declared callback overspend latches refusal");
    source.spent = 2;
    for (unsigned fault : {1u, 2u}) {
        source.throws = fault;
        require(rgnSteeringProgramComposeSource(bounded.handle, &input, &data, nullptr, &result)
                        == (fault == 1 ? rgnAllocationFailure : rgnCallbackFailure)
                    && result.hasBranch && !result.selected.preference.hasVelocity
                    && result.selected.preference.work >= source.spent,
                "exceptions retain declared callback debit and do not publish preference");
    }
    std::printf(
        "program work=%llu guards=%llu program=%llu conversion=%llu handle=%llu compose=%llu\n",
        (unsigned long long)baseline.report.work,
        (unsigned long long)baseline.report.guardPeakBytes,
        (unsigned long long)baseline.report.programPeakBytes,
        (unsigned long long)baseline.report.conversionPeakBytes,
        (unsigned long long)baseline.report.handleBytes,
        (unsigned long long)credits);
}
void ownership() {
    RgnSteeringProgram* shared{};
    {
        Fixture f;
        Owner owner(f.input());
        f.recipes.close();
        f.nodes.fill({});
        RgnSteeringProgramInfo info{};
        require(rgnSteeringProgramInspect(owner.handle, &info) == rgnReady && info.nodes == 2,
                "program owns nodes and acquired recipes after source closure");
        require(rgnSteeringProgramShare(owner.handle, &shared) == rgnReady && shared,
                "share immutable program payload");
    }
    std::thread other([&] {
        RgnSteeringProgramInfo info{};
        require(rgnSteeringProgramInspect(shared, &info) == rgnWrongThread && !info.choices
                    && rgnSteeringProgramDestroy(shared) == rgnWrongThread,
                "foreign thread cannot inspect or close the owner");
    });
    other.join();
    Observations source;
    auto data = source.view();
    auto input = request();
    RgnSteeringSelectionReport result{};
    require(rgnSteeringProgramComposeSource(shared, &input, &data, nullptr, &result) == rgnReady
                && result.branch == 1,
            "shared program works after all source owners retire");
    require(rgnSteeringProgramDestroy(shared) == rgnReady, "close last program owner");
}
} // namespace
int main(int argc, char** argv) {
    require(argc == 2, "choose program contract category");
    const std::string_view name(argv[1]);
    if (name == "axes")
        axes();
    else if (name == "acquisition")
        acquisition();
    else if (name == "validity")
        validity();
    else if (name == "resources")
        resources();
    else if (name == "ownership")
        ownership();
    else
        require(false, "unknown category");
    return 0;
}
