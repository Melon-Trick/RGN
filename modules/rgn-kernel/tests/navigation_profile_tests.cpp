// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/profile.h>
#include <rgn/navigation/navigation.h>
#include "support/tracking_resource.h"
#include <array>
#include <charconv>
#include <chrono>
#include <vector>
#include <cstdio>
#include <functional>
#include <stdexcept>
#include <type_traits>

namespace rgn_tests {
void profileFluent(std::string_view);
void profilePresets(std::size_t, bool);
void presetTrials(std::size_t, bool, bool);
void profilePresetChecks(std::string_view);
void profileRepairLayers(std::string_view);
void profileFollowing(std::string_view);
}

namespace {
using namespace rgn;
constexpr NavigationResolutionLimits limits{256, {8, 1024, 16, 65536}, 8, 65536};
constexpr NavigationOverridePolicy allowed{.strategy = true, .incremental = true};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
NavigationSettings settings(std::string_view strategy = searchAlgorithms::aStar) {
    NavigationSettings value{std::string(strategy),
                             {32, 64, 65536},
                             {4096, 1e-6, 1e-6},
                             {8, 4096, 4096},
                             {1e-6, 1e-6, 1e-6, .25, 4096},
                             4096};
    value.steering = SteeringSettings{10, 100, 0, 1, 4, 4096};
    return value;
}
// Fault-injection host extension, never used for motion. The callback probes
// reentrant configuration metadata access; production revision() is pure.
struct ProbeModel final : MovementModel {
    std::function<void()> callback;
    SourceRevision revision() const noexcept override {
        if (callback)
            callback();
        return {9, 1};
    }
    MovementPrediction predict(const MovementRequest&, Vec3, WorkContext&) const override {
        return {MovementStatus::unsupported, {}};
    }
    MovementSampleResult sample(const MovementCandidate&, double, WorkContext&) const override {
        return {MovementStatus::unsupported, {}};
    }
    MovementBoundsResult
    bounds(const MovementCandidate&, double, double, WorkContext&) const override {
        return {MovementStatus::unsupported, {}};
    }
};
struct RetirementResource final : std::pmr::memory_resource {
    rgn_tests::TrackingResource tracked;
    std::function<void()> retire;
    bool armed{};
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        return tracked.allocate(bytes, alignment);
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        if (armed && retire) {
            armed = false;
            retire();
        }
        tracked.deallocate(pointer, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return &other == this;
    }
};
NavigationConfiguration resolved(WorkBudget& work,
                                 std::pmr::memory_resource& memory,
                                 NavigationOverridePolicy policy = allowed,
                                 std::shared_ptr<ProbeModel> model = {},
                                 std::string_view strategy = searchAlgorithms::aStar,
                                 MovementRequestPolicy movementPolicy = {}) {
    auto common = settings(strategy);
    std::optional<MovementCatalogue> catalogue;
    const std::array<std::string_view, 1> selected{"host.probe"};
    const std::array<double, 3> durations{1, 2, 4};
    const std::array<double, 1> weights{1};
    if (model) {
        const std::array entries{MovementCatalogueInput{
            "host.probe", {9, 1}, std::shared_ptr<const MovementModel>(model), {10, durations}}};
        auto built = MovementCatalogueBuilder().entries(entries).build(
            {5, 1}, limits.movements, work, memory);
        require(bool(built.catalogue), "fixture catalogue");
        catalogue = std::move(built.catalogue);
        common.following = NavigationFollowingSettings{
            {std::string(steeringAlgorithms::seek), 1, 100, 4, 4, 4, 4, 128, 4096}, weights, 4096};
        SteeringRegistry registry;
        auto recipe = SteeringRecipeBuilder({128, 4096}, work, memory)
                          .linear(steeringAlgorithms::seek)
                          .build(registry);
        require(bool(recipe.recipe), "fixture recipe");
        common.steeringChoice = std::move(recipe.recipe);
    }
    auto builder = NavigationConfigurationBuilder().common(common, {1, 1}).requestPolicy(policy);
    if (catalogue)
        builder.movements(*catalogue, selected, {2, 1}).movementRequestPolicy(movementPolicy);
    auto result = builder.resolve({3, 1}, limits, work, memory);
    require(bool(result.configuration), "fixture resolved");
    return std::move(*result.configuration);
}
void composition() {
    static_assert(std::is_copy_constructible_v<NavigationProfile>);
    static_assert(std::is_nothrow_move_constructible_v<NavigationProfile>);
    rgn_tests::TrackingResource memory;
    WorkBudget work{100000};
    for (const auto initial : {searchAlgorithms::aStar, searchAlgorithms::dijkstra}) {
        for (const auto incremental : {searchAlgorithms::lpaStar,
                                       searchAlgorithms::dStarLite,
                                       searchAlgorithms::dStar,
                                       std::string_view("host.incremental")}) {
            auto built = NavigationProfileBuilder()
                             .configuration(resolved(work, memory, allowed, {}, initial))
                             .repair({std::string(incremental), {0, 7}, {4, 1}})
                             .build(limits, work, memory);
            require(built.status == ConfigurationStatus::ready && built.profile
                        && built.profile->repair,
                    "native chain assembles each static/incremental selection");
            const auto& profile = *built.profile;
            require(profile.configuration.values().strategy == initial
                        && profile.repair->values().strategy == incremental
                        && profile.configuration.provenance().effective == SourceRevision{3, 1}
                        && profile.repair->provenance().effective == SourceRevision{4, 1}
                        && profile.repair->provenance().request == SourceRevision{4, 1}
                        && !profile.configuration.values().incremental
                        && profile.repair->values().incremental->maximumScratchBytes == 0
                        && profile.repair->values().incremental->maximumChangedStates == 7,
                    "owned keys, revisions and explicit zero remain distinct per operation");
        }
    }
    const auto before = work.used();
    auto staticOnly = NavigationProfileBuilder()
                          .configuration(resolved(work, memory))
                          .build(limits, work, memory);
    require(staticOnly.profile && !staticOnly.profile->repair && work.used() > before,
            "static-only chain never invents incremental settings or a work grant");
}
void ownership() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{100000};
    std::optional<NavigationProfile> survivor;
    std::size_t allocations{};
    {
        NavigationProfileBuilder builder;
        builder.configuration(resolved(work, memory, allowed, std::make_shared<ProbeModel>()))
            .repair({std::string(searchAlgorithms::dStarLite), {4096, 8}, {4, 1}});
        auto result = builder.build(limits, work, memory);
        require(result.profile && result.profile->repair
                    && result.profile->repair->movementStatistics().sharedTable
                    && result.profile->repair->followingStatistics().sharedTable,
                "native profile shares tables; the new revision owns its fixed metadata");
        allocations = memory.allocations;
        const auto& a = result.profile->configuration;
        const auto& b = *result.profile->repair;
        require(a.values().following->weights.data() == b.values().following->weights.data()
                    && a.movements().front().entry == b.movements().front().entry
                    && std::get<SteeringRecipe>(*a.values().steeringChoice).axes().linear->data()
                           == std::get<SteeringRecipe>(*b.values().steeringChoice)
                                  .axes()
                                  .linear->data(),
                "following, movements and recipe each retain their shared owner");
        auto copy = *result.profile;
        survivor = std::move(copy);
    }
    require(survivor && survivor->configuration.values().following->weights.front() == 1
                && survivor->configuration.movements().front().entry->key() == "host.probe"
                && survivor->repair->values().strategy == searchAlgorithms::dStarLite
                && memory.live > 0,
            "copies and moves survive source temporaries, builder and original result");
    SteeringRegistry registry;
    NavigationBuilder builder;
    builder.configuration(survivor->configuration);
    const auto motion = builder.composeSteering(
        registry, SteeringComposition{.target = {{8, 0, 0}}}, MovementState{}, .25, work, memory);
    require(motion.status == SteeringStatus::ready && motion.velocity && motion.velocity->x > 0,
            "surviving native recipe reaches the existing steering service");
    survivor.reset();
    require(memory.live > 0, "navigation builder retains its captured configuration");
    builder = NavigationBuilder{};
    require(memory.live == 0 && memory.allocations == allocations,
            "last profile releases all quota-backed setup without a detached storage owner");
}
void permissions() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{100000};
    for (const auto policy : {NavigationOverridePolicy{},
                              NavigationOverridePolicy{.strategy = true},
                              NavigationOverridePolicy{.incremental = true}}) {
        const auto built = NavigationProfileBuilder()
                               .configuration(resolved(work, memory, policy))
                               .repair({std::string(searchAlgorithms::lpaStar), {4096, 8}, {4, 1}})
                               .build(limits, work, memory);
        require(built.status == ConfigurationStatus::forbiddenOverride && !built.profile,
                "native repair cannot expand either required permission");
    }
    auto base = resolved(work, memory);
    NavigationOverrides request;
    request.strategy = std::string(searchAlgorithms::dijkstra);
    auto requested = NavigationConfigurationBuilder()
                         .base(base)
                         .request(request, {6, 1})
                         .resolve({6, 1}, limits, work, memory);
    require(bool(requested.configuration), "request fixture");
    const auto notProfile = NavigationProfileBuilder()
                                .configuration(*requested.configuration)
                                .build(limits, work, memory);
    require(notProfile.status == ConfigurationStatus::invalidSettings && !notProfile.profile,
            "request-derived configuration cannot become a reusable native profile");
    for (const auto revision : {SourceRevision{}, SourceRevision{4, 0}, SourceRevision{3, 1}}) {
        const auto built =
            NavigationProfileBuilder()
                .configuration(base)
                .repair({std::string(searchAlgorithms::lpaStar), {4096, 8}, revision})
                .build(limits, work, memory);
        require(built.status == ConfigurationStatus::invalidSettings && !built.profile,
                "repair revision is explicit, valid and distinct from the static snapshot");
    }
    const auto built = NavigationProfileBuilder()
                           .configuration(base)
                           .repair({std::string(searchAlgorithms::lpaStar), {4096, 8}, {4, 1}})
                           .build(limits, work, memory);
    require(built.profile && built.profile->configuration.requestPolicy().strategy
                && built.profile->repair->requestPolicy().strategy
                && !built.profile->repair->requestPolicy().search
                && built.profile->configuration.origins().strategy == ConfigurationOrigin::common
                && built.profile->repair->origins().strategy == ConfigurationOrigin::request,
            "native assembly preserves permissions and exact resolution provenance");
}
void resources() {
    rgn_tests::TrackingResource memory;
    WorkBudget setup{100000};
    auto model = std::make_shared<ProbeModel>();
    auto base = resolved(setup, memory, allowed, model);
    NavigationProfileBuilder builder;
    builder.configuration(base).repair({std::string(searchAlgorithms::lpaStar), {4096, 8}, {4, 1}});
    WorkBudget empty{0};
    auto result = builder.build(limits, empty, memory);
    require(result.status == ConfigurationStatus::workLimit && !result.profile && empty.exhausted(),
            "zero work refuses before any partial publication");
    WorkBudget tooLittle{1};
    result = builder.build(limits, tooLittle, memory);
    require(!result.profile && tooLittle.exhausted(),
            "shared resolver uses the same remaining grant");
    auto small = limits;
    small.maximumStrategyKeyLength = 1;
    result = builder.build(small, setup, memory);
    require(result.status == ConfigurationStatus::keyLimit && !result.profile,
            "key cap failure does not publish a static-only fallback");
    small = limits;
    small.maximumFollowingCandidates = 0;
    result = builder.build(small, setup, memory);
    require(result.status == ConfigurationStatus::collectionLimit && !result.profile,
            "inherited following remains subject to the supplied count cap");
    small = limits;
    small.movements.maximumEntries = 0;
    result = builder.build(small, setup, memory);
    require(result.status == ConfigurationStatus::movement
                && result.movementIssue == MovementCatalogueStatus::entryLimit && !result.profile,
            "nested movement refusal is preserved atomically");
    small = limits;
    small.maximumFollowingBytes = small.movements.maximumBytes = 0;
    result = builder.build(small, setup, memory);
    require(result.profile && result.profile->repair->movementStatistics().sharedTable
                && result.profile->repair->followingStatistics().sharedTable
                && result.memory.movementResidentBytes == 0
                && result.memory.followingResidentBytes == 0,
            "unchanged tables use zero new table payload; fixed metadata uses the upstream");
    for (const bool mutate : {false, true}) {
        bool entered{}, rejected{};
        model->callback = [&] {
            if (entered)
                return;
            entered = true;
            if (mutate)
                builder.repair({std::string(searchAlgorithms::dStar), {4096, 8}, {5, 1}});
            else {
                const auto nested = builder.build(limits, setup, memory);
                rejected = nested.status == ConfigurationStatus::invalidSettings && !nested.profile;
            }
        };
        result = builder.build(limits, setup, memory);
        model->callback = {};
        require(entered && (mutate || rejected)
                    && result.status == ConfigurationStatus::invalidSettings && !result.profile,
                "reentrant metadata callbacks cannot mutate or partially publish a profile");
        result = builder.build(limits, setup, memory);
        require(result.profile
                    && result.profile->repair->values().strategy == searchAlgorithms::lpaStar,
                "explicit later build retains unchanged captured values and the same grant");
    }
}
constexpr NavigationOverridePolicy requestAllowed{.strategy = true,
                                                  .search = true,
                                                  .path = true,
                                                  .incremental = true,
                                                  .following = true,
                                                  .steeringChoice = true};
NavigationProfile requestRoot(WorkBudget& work,
                              std::pmr::memory_resource& memory,
                              bool repair = true,
                              NavigationOverridePolicy policy = requestAllowed,
                              std::shared_ptr<ProbeModel> model = {}) {
    if (!model)
        model = std::make_shared<ProbeModel>();
    NavigationProfileBuilder builder;
    builder.configuration(
        resolved(work, memory, policy, model, searchAlgorithms::aStar, {true, true, true}));
    if (repair)
        builder.repair({std::string(searchAlgorithms::lpaStar), {4096, 8}, {4, 1}});
    auto built = builder.build(limits, work, memory);
    require(bool(built.profile), "request root");
    return std::move(*built.profile);
}
void requestResolution() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{100000};
    auto root = requestRoot(work, memory);
    NavigationOverrides changes;
    changes.strategy = std::string(searchAlgorithms::dijkstra);
    changes.search = SearchLimits{19, 40, 32768};
    const auto inherited = root.request(
        {changes, {10, 1}, NavigationRepairRequest{{11, 1}, {}}}, limits, work, memory);
    require(inherited.profile && inherited.profile->repair
                && inherited.profile->configuration.values().strategy == searchAlgorithms::dijkstra
                && inherited.profile->repair->values().strategy == searchAlgorithms::lpaStar
                && inherited.profile->configuration.values().search.maximumStates == 19
                && inherited.profile->repair->values().search.maximumStates == 19
                && root.configuration.values().strategy == searchAlgorithms::aStar,
            "static and inherited repair selections derive from the unchanged original root");
    const NavigationRepairRequest selected{
        {13, 1}, NavigationRepairOverride{searchAlgorithms::dStarLite, {0, 3}}};
    auto explicitChoice = root.request({changes, {12, 1}, selected}, limits, work, memory);
    require(explicitChoice.profile
                && explicitChoice.profile->repair->values().strategy == searchAlgorithms::dStarLite
                && explicitChoice.profile->repair->values().incremental->maximumScratchBytes == 0
                && explicitChoice.profile->configuration.provenance().request
                       == SourceRevision{12, 1}
                && explicitChoice.profile->repair->provenance().request == SourceRevision{13, 1}
                && explicitChoice.profile->configuration.provenance().common
                       == explicitChoice.profile->repair->provenance().common,
            "typed override, zero, and independent revisions keep the same root provenance");
    require(explicitChoice.memory.movementResidentBytes == 0
                && explicitChoice.memory.followingResidentBytes == 0
                && explicitChoice.profile->configuration.movementStatistics().sharedTable
                && explicitChoice.profile->repair->followingStatistics().sharedTable,
            "unchanged inherited payload is shared and not counted as new table memory");
    auto staticRoot = requestRoot(work, memory, false);
    auto staticOnly = staticRoot.request({changes, {10, 1}}, limits, work, memory);
    require(staticOnly.profile && !staticOnly.profile->repair,
            "static-only request has one result");
    root.externalRequestPolicy = NavigationOverridePolicy{.incremental = true};
    const NavigationOverrides empty;
    auto inheritedRestricted =
        root.request({empty, {14, 1}, NavigationRepairRequest{{15, 1}, {}}}, limits, work, memory);
    require(inheritedRestricted.profile
                && inheritedRestricted.profile->repair->values().strategy
                       == searchAlgorithms::lpaStar
                && !inheritedRestricted.profile->permitsRequest(
                    NavigationOverridePolicy{.strategy = true}),
            "inherited repair succeeds without granting external static strategy access");
    auto replaced = root.request({empty, {12, 1}, selected}, limits, work, memory);
    require(replaced.profile
                && replaced.profile->repair->values().strategy == searchAlgorithms::dStarLite
                && replaced.profile->repairProvenance->origin == ConfigurationOrigin::request,
            "repair replacement uses incremental permission independently of static strategy");
    root.externalRequestPolicy = NavigationOverridePolicy{};
    auto immutableRepair =
        root.request({empty, {14, 1}, NavigationRepairRequest{{15, 1}, {}}}, limits, work, memory);
    require(immutableRepair.profile && immutableRepair.profile->externalRequestPolicy
                && !immutableRepair.profile->permitsRequest(
                    NavigationOverridePolicy{.incremental = true}),
            "unchanged repair is inherited even when callers cannot replace it");
    auto forbiddenRepair = root.request({empty, {12, 1}, selected}, limits, work, memory);
    require(forbiddenRepair.status == ConfigurationStatus::forbiddenOverride
                && !forbiddenRepair.profile,
            "explicit repair replacement cannot use internal repair permissions");
}
void requestPermissions() {
    // A root may need internal repair grants while callers receive only one
    // external section. Exercise each pair, not just the common search/path pair.
    constexpr std::array members{&NavigationOverridePolicy::strategy,
                                 &NavigationOverridePolicy::search,
                                 &NavigationOverridePolicy::checks,
                                 &NavigationOverridePolicy::sequence,
                                 &NavigationOverridePolicy::execution,
                                 &NavigationOverridePolicy::path,
                                 &NavigationOverridePolicy::incremental,
                                 &NavigationOverridePolicy::steering,
                                 &NavigationOverridePolicy::smoothing,
                                 &NavigationOverridePolicy::following,
                                 &NavigationOverridePolicy::steeringAvoidance,
                                 &NavigationOverridePolicy::steeringChoice};
    rgn_tests::TrackingResource memory;
    WorkBudget work{100000};
    auto root = requestRoot(work, memory);
    for (std::size_t granted = 0; granted < members.size(); ++granted) {
        NavigationOverridePolicy external{};
        external.*members[granted] = true;
        root.externalRequestPolicy = external;
        for (std::size_t requested = 0; requested < members.size(); ++requested) {
            NavigationOverridePolicy section{};
            section.*members[requested] = true;
            require(root.permitsRequest(section) == (granted == requested),
                    "profile preflight never leaks a different or internal section grant");
        }
    }
    root.externalRequestPolicy.reset();
    require(root.permitsRequest(NavigationOverridePolicy{.strategy = true, .incremental = true}),
            "legacy C++ profile retains its explicit configuration policy");
    const NavigationOverrides empty;
    for (const auto bad : {SourceRevision{},
                           SourceRevision{10, 0},
                           root.configuration.provenance().effective,
                           root.repair->provenance().effective}) {
        require(!root.validRequestRevisions(bad, SourceRevision{11, 1}),
                "preflight rejects invalid or previously published static revision");
        auto result =
            root.request({empty, bad, NavigationRepairRequest{{11, 1}, {}}}, limits, work, memory);
        require(result.status == ConfigurationStatus::invalidSettings && !result.profile,
                "request uses the same revision preflight as transport");
    }
    require(!root.validRequestRevisions({10, 1}, {})
                && !root.validRequestRevisions({10, 1}, SourceRevision{10, 1}),
            "repair presence and distinct request revisions are required");
    auto limited = requestRoot(work, memory, true, allowed);
    NavigationOverrides forbidden;
    forbidden.search = SearchLimits{1, 1, 1};
    auto refused = limited.request(
        {forbidden, {10, 1}, NavigationRepairRequest{{11, 1}, {}}}, limits, work, memory);
    require(refused.status == ConfigurationStatus::forbiddenOverride && !refused.profile,
            "paired resolution never expands root permissions");
    NavigationOverrides ambiguous;
    ambiguous.incremental = NavigationIncrementalResources{4096, 8};
    refused = root.request(
        {ambiguous, {10, 1}, NavigationRepairRequest{{11, 1}, {}}}, limits, work, memory);
    require(refused.status == ConfigurationStatus::invalidSettings && !refused.profile,
            "incremental selection has one typed request role");
    auto child =
        root.request({empty, {10, 1}, NavigationRepairRequest{{11, 1}, {}}}, limits, work, memory);
    require(child.profile && !child.profile->validRequestRevisions({12, 1}, SourceRevision{13, 1}),
            "a resolved request cannot become another request base");
    refused = child.profile->request(
        {empty, {12, 1}, NavigationRepairRequest{{13, 1}, {}}}, limits, work, memory);
    require(refused.status == ConfigurationStatus::invalidSettings && !refused.profile,
            "nested requests never accumulate ancestor layers");
}
struct RequestInput {
    std::array<double, 2> weights{.75, .25}, durations{2, 4};
    NavigationOverrides changes;
    std::array<MovementOverride, 1> patches;
    MovementRequestOverrides movements;
    RequestInput(const NavigationProfile& root)
        : patches{MovementOverride{.key = "host.probe",
                                   .generation = MovementGeneration{5, durations}}},
          movements{{}, patches} {
        changes.following = *root.configuration.values().following;
        changes.following->weights = weights;
    }
    NavigationProfileRequest view() const {
        return {changes, {10, 1}, NavigationRepairRequest{{11, 1}, {}}, &movements};
    }
};
void requestLifetime() {
    rgn_tests::TrackingResource memory;
    {
        WorkBudget work{100000};
        NavigationOverridePolicy selected{.search = true};
        auto built = NavigationProfileBuilder()
                         .configuration(resolved(work, memory, requestAllowed))
                         .externalRequestPolicy(selected)
                         .repair({std::string(searchAlgorithms::lpaStar), {4096, 8}, {4, 1}})
                         .build(limits, work, memory);
        selected.search = false;
        require(bool(built.profile), "external-policy builder publication");
        auto retained = *built.profile;
        built.profile.reset();
        require(retained.permitsRequest(NavigationOverridePolicy{.search = true})
                    && !retained.permitsRequest(NavigationOverridePolicy{.strategy = true}),
                "builder captures caller policy by value and profile copies own it");
        NavigationOverrides patch;
        patch.search = SearchLimits{19, 40, 32768};
        auto child = retained.request(
            {patch, {10, 1}, NavigationRepairRequest{{11, 1}, {}}}, limits, work, memory);
        require(child.profile && child.profile->externalRequestPolicy
                    && child.profile->permitsRequest(NavigationOverridePolicy{.search = true})
                    && !child.profile->permitsRequest(NavigationOverridePolicy{.strategy = true}),
                "resolved requests retain exactly the captured caller policy");
    }
    WorkBudget work{100000};
    std::optional<NavigationProfile> survivor;
    {
        auto root = requestRoot(work, memory);
        RequestInput input(root);
        auto result = root.request(input.view(), limits, work, memory);
        if (!result.profile)
            std::fprintf(stderr,
                         "request status=%u movement=%u\n",
                         unsigned(result.status),
                         unsigned(result.movementIssue));
        require(result.profile && result.profile->repair
                    && !result.profile->configuration.movementStatistics().sharedTable
                    && !result.profile->repair->followingStatistics().sharedTable,
                "requested payloads have surviving independent quota owners");
        require(result.memory.movementResidentBytes
                        == result.profile->configuration.movementStatistics().residentBytes
                               + result.profile->repair->movementStatistics().residentBytes
                    && result.memory.followingResidentBytes
                           == result.profile->configuration.followingStatistics().residentBytes
                                  + result.profile->repair->followingStatistics().residentBytes,
                "native totals describe both published tables");
        auto copy = *result.profile;
        survivor = std::move(copy);
    }
    require(survivor && survivor->configuration.values().following->weights[1] == .25
                && survivor->repair->values().following->weights[0] == .75
                && survivor->configuration.movementChoices().front().durations[1] == 4
                && survivor->repair->movementChoices().front().maximumDistance == 5
                && std::get<SteeringRecipe>(*survivor->configuration.values().steeringChoice)
                           .axes()
                           .linear
                       == steeringAlgorithms::seek,
            "both results survive parent, input arrays, original result, and a copy/move");
    survivor.reset();
    require(memory.live == 0, "all request, root and quota owners release at the last copy");
}
void requestResources() {
    rgn_tests::TrackingResource memory;
    {
        WorkBudget setup{100000};
        auto model = std::make_shared<ProbeModel>();
        auto restricted = requestRoot(setup, memory, true, requestAllowed, model);
        restricted.externalRequestPolicy = NavigationOverridePolicy{};
        std::size_t callbacks{};
        model->callback = [&] { ++callbacks; };
        std::array<NavigationOverrides, 11> patches;
        patches[0].strategy = std::string(searchAlgorithms::dijkstra);
        patches[1].search = SearchLimits{0, 0, 0};
        patches[2].checks = MovementChecks{0, 0, 0};
        patches[3].sequence = MovementSequenceLimits{0, 0, 0};
        patches[4].execution = MovementExecutionSettings{0, 0, 0, 0, 0};
        patches[5].maximumPathBytes = 0;
        patches[6].steering = SteeringSettings{};
        patches[7].smoothing = SmoothingSettings{};
        patches[8].following = NavigationFollowingSettings{};
        patches[9].steeringAvoidance = AvoidancePhaseSettings{};
        patches[10].steeringChoice = *restricted.configuration.values().steeringChoice;
        const auto allocations = memory.allocations;
        memory.refuse = true;
        for (const auto& patch : patches) {
            WorkBudget zero{0};
            const auto refused = restricted.request(
                {patch, {10, 1}, NavigationRepairRequest{{11, 1}, {}}}, limits, zero, memory);
            require(refused.status == ConfigurationStatus::forbiddenOverride && !refused.profile
                        && zero.used() == 0 && callbacks == 0 && memory.allocations == allocations,
                    "external refusals precede validation, work, allocation and model callbacks");
        }
        const NavigationOverrides empty;
        WorkBudget zero{0};
        auto refused = restricted.request(
            {empty,
             {10, 1},
             NavigationRepairRequest{
                 {11, 1}, NavigationRepairOverride{searchAlgorithms::dStarLite, {4096, 8}}}},
            limits,
            zero,
            memory);
        require(refused.status == ConfigurationStatus::forbiddenOverride && !refused.profile
                    && zero.used() == 0 && callbacks == 0 && memory.allocations == allocations,
                "repair override refusal also precedes every resource consumer");
        model->callback = {};
        memory.refuse = false;
    }
    WorkBudget setup{100000};
    auto model = std::make_shared<ProbeModel>();
    auto root = requestRoot(setup, memory, true, requestAllowed, model);
    RequestInput input(root);
    const auto baseline = memory.live, beforeAllocations = memory.allocations;
    WorkBudget ample{100000};
    auto measured = root.request(input.view(), limits, ample, memory);
    if (!measured.profile)
        std::fprintf(stderr,
                     "request status=%u movement=%u\n",
                     unsigned(measured.status),
                     unsigned(measured.movementIssue));
    require(bool(measured.profile), "calibration request");
    const auto totals = measured.memory;
    const auto allocations = memory.allocations - beforeAllocations;
    const auto work = ample.used();
    require(totals.movementPeakBytes >= totals.movementResidentBytes
                && totals.followingPeakBytes >= totals.followingResidentBytes
                && totals.movementResidentBytes > 0 && totals.followingResidentBytes > 0,
            "combined peaks include the two live payloads");
    measured.profile.reset();
    require(memory.live == baseline, "calibration storage retired");
    for (const auto bound : {std::uint64_t{0}, work - 1}) {
        WorkBudget budget{bound};
        auto result = root.request(input.view(), limits, budget, memory);
        require(!result.profile && budget.exhausted() && memory.live == baseline,
                "exhausted cumulative grant never publishes either snapshot");
    }
    for (const bool following : {false, true}) {
        auto capped = limits;
        if (following)
            capped.maximumFollowingBytes = totals.followingPeakBytes - 1;
        else
            capped.movements.maximumBytes = totals.movementPeakBytes - 1;
        auto result = root.request(input.view(), capped, setup, memory);
        require(!result.profile && memory.live == baseline
                    && (following
                            ? result.status == ConfigurationStatus::memoryLimit
                            : result.status == ConfigurationStatus::movement
                                  && result.movementIssue == MovementCatalogueStatus::memoryLimit),
                "one byte below combined peak refuses atomically and preserves the cause");
        if (following)
            capped.maximumFollowingBytes = totals.followingPeakBytes;
        else
            capped.movements.maximumBytes = totals.movementPeakBytes;
        result = root.request(input.view(), capped, setup, memory);
        require(bool(result.profile),
                "measured combined ceiling suffices without a retry in kernel");
        result.profile.reset();
    }
    for (std::size_t failure = 0; failure < allocations; ++failure) {
        memory.successfulLimit = memory.allocations + failure;
        WorkBudget budget{100000};
        auto result = root.request(input.view(), limits, budget, memory);
        memory.successfulLimit = std::numeric_limits<std::size_t>::max();
        require(
            !result.profile && memory.live == baseline
                && (result.status == ConfigurationStatus::allocationFailure
                    || (result.status == ConfigurationStatus::movement
                        && result.movementIssue == MovementCatalogueStatus::allocationFailure)),
            "each PMR allocation fault releases both temporary results and reports allocation failure");
    }
    WorkBudget exhaustedByHost{100000};
    model->callback = [&] { static_cast<void>(exhaustedByHost.consume(exhaustedByHost.limit())); };
    const NavigationOverrides unchanged;
    auto refused = root.request({unchanged, {10, 1}, NavigationRepairRequest{{11, 1}, {}}},
                                limits,
                                exhaustedByHost,
                                memory);
    model->callback = {};
    require(!refused.profile && exhaustedByHost.exhausted() && memory.live == baseline,
            "callback exhaustion is latched across the operation without a hidden grant");
}

void storageSharing() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{100000};
    {
        auto source = resolved(work, memory, requestAllowed, std::make_shared<ProbeModel>());
        const auto* values = &source.values();
        const auto allocations = memory.allocations;
        auto copy = source;
        auto moved = std::move(copy);
        require(&copy.values() == values && &moved.values() == values,
                "move and copy retain the same immutable values, including the source");
        for (std::size_t i = 0; i < 256; ++i) {
            auto current = source;
            current = std::move(moved);
            require(&current.values() == values && &moved.values() == values,
                    "assignments acquire the same owner without invalidating views");
        }
        require(memory.allocations == allocations,
                "copy/move acquisition allocates no state, key or table");
        NavigationOverrides patch;
        patch.search = SearchLimits{3, 6, 4096};
        auto next = NavigationConfigurationBuilder()
                        .base(source)
                        .request(patch, {10, 1})
                        .resolve({10, 1}, limits, work, memory);
        require(next.configuration && &next.configuration->values() != values
                    && source.values().search.maximumStates == 32
                    && next.configuration->values().search.maximumStates == 3
                    && next.configuration->provenance().request == SourceRevision{10, 1},
                "new revisions publish a distinct state and never mutate the shared source");
    }
    require(memory.live == 0, "last shared state releases all its payload and metadata");
}
void storageBuilder() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{100000};
    {
        NavigationBuilder builder;
        NavigationConfigurationBuilder pending;
        {
            auto source = resolved(work, memory, allowed, std::make_shared<ProbeModel>());
            builder.configuration(source);
            pending.base(std::move(source));
            auto replacement = settings();
            replacement.steering->maximumSpeed = 0;
            auto stopped = NavigationConfigurationBuilder()
                               .common(replacement, {20, 1})
                               .requestPolicy({})
                               .resolve({21, 1}, limits, work, memory);
            require(bool(stopped.configuration), "replacement fixture");
            source = std::move(*stopped.configuration);
        }
        auto copy = builder;
        auto moved = std::move(copy);
        SteeringRegistry registry;
        const SteeringComposition input{.target = {{8, 0, 0}}};
        const auto result =
            moved.composeSteering(registry, input, MovementState{}, .25, work, memory);
        require(result.status == SteeringStatus::ready && result.velocity && result.velocity->x > 0,
                "builder captured the chosen state before source reassignment and destruction");
        auto derived = pending.resolve({30, 1}, limits, work, memory);
        require(derived.configuration
                    && derived.configuration->values().steering->maximumSpeed == 10,
                "base captures its snapshot across source move, reassignment and destruction");
        auto temporary = NavigationBuilder().configuration(
            resolved(work, memory, allowed, std::make_shared<ProbeModel>()));
        const auto usable =
            temporary.composeSteering(registry, input, MovementState{}, .25, work, memory);
        require(usable.status == SteeringStatus::ready && usable.velocity && usable.velocity->x > 0,
                "fluent temporary inputs survive until the later operation");
    }
    require(memory.live == 0, "all builder copies release their retained snapshots");
}
void storageProjection() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{100000};
    std::weak_ptr<const CatalogueMovement> entry;
    {
        std::optional<NavigationConfiguration> source{
            resolved(work, memory, allowed, std::make_shared<ProbeModel>())};
        entry = source->movements().front().entry;
        const auto version = source->provenance().effective;
        const auto* weights = source->values().following->weights.data();
        auto projected = source->withoutMovementSelection();
        require(!projected.hasMovements() && !projected.movementRequestPolicy()
                    && !projected.movementProvenance()
                    && projected.movementStatistics().selected == 0
                    && projected.provenance().effective == version
                    && projected.values().following->weights.data() == weights,
                "explicit projection omits only the movement selection and retains other owners");
        source.reset();
        require(entry.expired() && projected.values().following->weights.front() == 1
                    && std::get<SteeringRecipe>(*projected.values().steeringChoice).axes().linear
                           == steeringAlgorithms::seek,
                "projection does not keep its parent or unused movement table alive");
    }
    entry.reset();
    require(memory.live == 0, "projection and weak control reclaim on the durable upstream");
}
void storageResources() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{100000};
    auto values = settings();
    auto builder = NavigationConfigurationBuilder().common(values, {1, 1}).requestPolicy({});
    const auto allocations = memory.allocations;
    WorkBudget empty{0};
    const auto noWork = builder.resolve({2, 1}, limits, empty, memory);
    require(noWork.status == ConfigurationStatus::workLimit && !noWork.configuration
                && memory.allocations == allocations,
            "empty grant allocates no draft");
    memory.refuse = true;
    const auto failed = builder.resolve({2, 1}, limits, work, memory);
    require(failed.status == ConfigurationStatus::allocationFailure && !failed.configuration
                && memory.live == 0,
            "metadata allocation failure cannot publish a snapshot");
    memory.refuse = false;
    {
        auto ready = builder.resolve({2, 1}, limits, work, memory);
        require(ready.configuration && memory.live > 0
                    && ready.configuration->movementStatistics().residentBytes == 0
                    && ready.configuration->followingStatistics().residentBytes == 0,
                "fixed metadata has a durable upstream even without table payload");
        const auto allocated = memory.allocations;
        memory.refuse = true;
        auto copy = *ready.configuration;
        auto capture = NavigationBuilder().configuration(copy);
        require(memory.allocations == allocated && &copy.values() == &ready.configuration->values(),
                "capture/copy does not allocate even if the upstream currently refuses");
        bool rejected{};
        try {
            static_cast<void>(copy.withoutMovementSelection());
        } catch (const std::bad_alloc&) {
            rejected = true;
        }
        memory.refuse = false;
        require(rejected && &copy.values() == &ready.configuration->values(),
                "failed explicit projection preserves the original immutable state");
    }
    require(memory.live == 0, "metadata owner is released after the last capture");
    RetirementResource retiring;
    {
        auto selected = resolved(work, retiring);
        auto replacementValues = settings();
        replacementValues.maximumPathBytes = 0;
        auto replacement = NavigationConfigurationBuilder()
                               .common(replacementValues, {100, 1})
                               .requestPolicy({})
                               .resolve({101, 1}, limits, work, retiring);
        require(bool(replacement.configuration), "retirement replacement");
        bool observed{};
        retiring.retire = [&] {
            auto duringRetirement = selected;
            observed = duringRetirement.values().maximumPathBytes == 0;
        };
        retiring.armed = true;
        selected = *replacement.configuration;
        require(observed,
                "copy assignment publishes a complete owner before retiring its predecessor");
        NavigationBuilder capture;
        {
            auto orphan = resolved(work, retiring);
            capture.configuration(orphan);
        }
        SteeringRegistry registry;
        SteeringComposition input{.target = {{8, 0, 0}}};
        input.linear = steeringAlgorithms::seek;
        bool refused{};
        retiring.retire = [&] {
            const auto nested =
                capture.composeSteering(registry, input, MovementState{}, .25, work, retiring);
            refused = nested.status == SteeringStatus::invalidInput;
        };
        retiring.armed = true;
        capture.configuration(*replacement.configuration);
        retiring.retire = {};
        const auto normal =
            capture.composeSteering(registry, input, MovementState{}, .25, work, retiring);
        require(
            refused && normal.status == SteeringStatus::ready && normal.velocity,
            "capture retirement refuses nested operations then permits a fresh explicit operation");
    }
    require(retiring.tracked.live == 0, "retired controls leave no detached owner");
}

std::size_t positive(std::string_view text) {
    std::size_t value{};
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
    require(parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size() && value,
            "positive explicit profile count");
    return value;
}
// Test-only micro-driver: the caller supplies rounds AND batch. One reusable
// vector owns batch*sizeof(configuration) inline bytes, plus selected payloads.
// No queries, IO files, implicit retries or renewed runtime work grants.
void copyProfile(std::size_t rounds, std::size_t batch) {
    require(rounds <= std::numeric_limits<std::size_t>::max() / batch
                && batch
                       <= std::numeric_limits<std::size_t>::max() / sizeof(NavigationConfiguration),
            "profile counters fit");
    rgn_tests::TrackingResource memory;
    WorkBudget setup{100000};
    auto policy = requestAllowed;
    policy.smoothing = true;
    auto root = requestRoot(setup, memory, false, policy);
    NavigationOverrides patch;
    SmoothingSettings smoothing{"", 8, 8, 8, 8, 4096, 4096};
    smoothing.chain = {std::string(smoothingAlgorithms::greedyShortcut),
                       std::string(smoothingAlgorithms::catmullRom)};
    smoothing.maximumPasses = 2;
    patch.smoothing = std::move(smoothing);
    auto configured = root.request({patch, {10, 1}}, limits, setup, memory);
    require(bool(configured.profile), "copy profile configuration");
    const auto& original = configured.profile->configuration;
    const auto perCopy =
        original.values().strategy.size() + original.values().smoothing->chain.size();
    require(rounds * batch <= std::numeric_limits<std::uint64_t>::max() / perCopy,
            "profile checksum fits");
    std::vector<NavigationConfiguration> copies;
    copies.reserve(batch);
    const auto allocated = memory.allocations;
    std::uint64_t checksum{};
    const auto begin = std::chrono::steady_clock::now();
    for (std::size_t round = 0; round < rounds; ++round) {
        for (std::size_t i = 0; i < batch; ++i)
            copies.push_back(original);
        for (const auto& copy : copies) {
            NavigationBuilder builder;
            builder.configuration(copy);
            checksum += copy.values().strategy.size() + copy.values().smoothing->chain.size();
        }
        copies.clear();
    }
    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
                             std::chrono::steady_clock::now() - begin)
                             .count();
    require(checksum == rounds * batch * perCopy, "all copied configuration values were observed");
    std::printf("copies=%zu batch=%zu elapsedNs=%lld configurationSize=%zu profileSize=%zu "
                "batchInlineBytes=%zu pmrCopyAllocations=%zu checksum=%llu\n",
                rounds * batch,
                batch,
                static_cast<long long>(elapsed),
                sizeof(NavigationConfiguration),
                sizeof(NavigationProfile),
                batch * sizeof(NavigationConfiguration),
                memory.allocations - allocated,
                static_cast<unsigned long long>(checksum));
}

} // namespace
int main(int argc, char** argv) {
    try {
        if (argc == 4 && std::string_view(argv[1]) == "copy-profile") {
            copyProfile(positive(argv[2]), positive(argv[3]));
            return 0;
        }
        if (argc == 3
            && (std::string_view(argv[1]) == "explicit" || std::string_view(argv[1]) == "preset")) {
            rgn_tests::profilePresets(positive(argv[2]), std::string_view(argv[1]) == "preset");
            return 0;
        }
        if (argc == 3
            && (std::string_view(argv[1]) == "trips" || std::string_view(argv[1]) == "frames")) {
            rgn_tests::presetTrials(positive(argv[2]), true, std::string_view(argv[1]) == "frames");
            return 0;
        }
        require(argc == 2, "one native profile category");
        const std::string_view category(argv[1]);
        if (category.starts_with("preset-"))
            rgn_tests::profilePresetChecks(category.substr(7));
        else if (category.starts_with("repair-layers-"))
            rgn_tests::profileRepairLayers(category.substr(14));
        else if (category.starts_with("following-"))
            rgn_tests::profileFollowing(category.substr(10));
        else if (category.starts_with("fluent-"))
            rgn_tests::profileFluent(category.substr(7));
        else if (category == "composition")
            composition();
        else if (category == "ownership")
            ownership();
        else if (category == "permissions")
            permissions();
        else if (category == "resources")
            resources();
        else if (category == "request-resolution")
            requestResolution();
        else if (category == "request-permissions")
            requestPermissions();
        else if (category == "request-lifetime")
            requestLifetime();
        else if (category == "request-resources")
            requestResources();
        else if (category == "storage-sharing")
            storageSharing();
        else if (category == "storage-builder")
            storageBuilder();
        else if (category == "storage-projection")
            storageProjection();
        else if (category == "storage-resources")
            storageResources();
        else
            require(false, "unknown native profile category");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
