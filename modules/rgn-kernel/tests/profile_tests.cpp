// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include "support/ground_scene.h"
#include "support/volume_scene.h"
#include <cstdio>
#include <limits>

namespace {
using namespace rgn;
using Issue = MovementCatalogueStatus;
constexpr std::uint64_t credits = 100000000;
constexpr NavigationResolutionLimits limits{256, {64, 4096, 256, 1 << 20}};
constexpr MovementRequestPolicy allowed{true, true, true};
const std::array<double, 3> times{1, 2, 4};
const std::array<std::string_view, 2> both{"host.other", "host.base"};
const std::array<std::string_view, 1> only{"host.base"}, opaqueKey{"host.custom"};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
NavigationSettings settings() {
    return {std::string(searchAlgorithms::aStar),
            {10000, 20000, 4 << 20},
            {1 << 20, 1e-7, 1e-7},
            {256, 4 << 20, 1 << 20},
            {1e-6, 1e-6, 1e-6, .125, 1 << 16},
            1 << 20};
}
MovementDescription description() {
    return {{20, 100, 20, 10},
            MovementMetric::spatial,
            {1, 2, 3},
            MovementContact::endpointSupport,
            EndpointSupport::any,
            {},
            {}};
}
struct Opaque final : MovementModel {
    std::shared_ptr<const MovementModel> inner = MovementBuilder(description()).build({9, 1}).model;
    SourceRevision version{9, 1};
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementPrediction predict(const MovementRequest& r, Vec3 g, WorkContext& c) const override {
        return inner->predict(r, g, c);
    }
    MovementSampleResult
    sample(const MovementCandidate& r, double t, WorkContext& c) const override {
        return inner->sample(r, t, c);
    }
    MovementBoundsResult
    bounds(const MovementCandidate& r, double a, double b, WorkContext& c) const override {
        return inner->bounds(r, a, b, c);
    }
};
struct Fixture {
    rgn_tests::TrackingResource memory;
    NavigationSettings navigation = settings();
    std::shared_ptr<Opaque> opaque = std::make_shared<Opaque>();
    std::optional<MovementCatalogue> catalogue;
    Fixture() {
        const std::array entries{
            MovementCatalogueInput{"host.base", {1, 1}, description(), {20, times}},
            MovementCatalogueInput{"host.other", {2, 1}, description(), {20, times}},
            MovementCatalogueInput{
                "host.custom", {9, 1}, std::shared_ptr<const MovementModel>(opaque), {20, times}}};
        WorkBudget setup(credits);
        auto result = MovementCatalogueBuilder().entries(entries).build(
            {30, 1}, limits.movements, setup, memory);
        require(bool(result.catalogue), "common catalogue");
        catalogue = std::move(result.catalogue);
    }
    NavigationConfigurationBuilder builder(std::span<const std::string_view> selected = both,
                                           std::span<const MovementOverride> overrides = {}) {
        return NavigationConfigurationBuilder()
            .common(navigation, {31, 1})
            .requestPolicy({true, true, true, true, true, true})
            .movements(*catalogue, selected, {40, 1}, overrides)
            .movementRequestPolicy(allowed);
    }
};
const ResolvedMovement& movement(const NavigationConfiguration& value, std::string_view name) {
    for (const auto& entry : value.movements())
        if (entry.entry->key() == name)
            return entry;
    throw std::runtime_error("missing resolved movement");
}
void modelReach() {
    Fixture f;
    WorkBudget work(credits);
    auto spec = description();
    spec.limits.maximumRange = 2.3;
    const auto automatic = MovementGeneration::automatic(times);
    const std::array entries{MovementCatalogueInput{"host.base", {1, 1}, spec, automatic}};
    auto common = MovementCatalogueBuilder().entries(entries).build(
        {30, 2}, limits.movements, work, f.memory);
    require(bool(common.catalogue), "automatic catalogue");
    f.catalogue = std::move(common.catalogue);
    const auto original = f.catalogue->find("host.base");
    require(original->choice().maximumDistance == 2.3
                && original->generation().reach == MovementReach::fromModel,
            "declared spatial reach");
    spec.limits.maximumRange = 3.1;
    std::array patch{
        MovementOverride{"host.base", MovementDefinitionOverride{{1, 2}, spec}, {}, {}}};
    auto changed = f.builder(only, patch).resolve({60, 1}, limits, work, f.memory);
    require(changed.configuration
                && changed.configuration->movementChoices().front().maximumDistance == 3.1
                && original->choice().maximumDistance == 2.3,
            "new profile derives its own reach");
    patch.front().generation = MovementGeneration{2, times};
    auto restricted = f.builder(only, patch).resolve({60, 2}, limits, work, f.memory);
    require(restricted.configuration
                && restricted.configuration->movementChoices().front().maximumDistance == 2,
            "explicit cap remains narrower");
    const std::array requests{MovementOverride{"host.base", {}, {}, automatic}};
    const MovementRequestOverrides request{std::nullopt, requests};
    require(f.builder(only, patch)
                    .movementRequest(request, {50, 1})
                    .resolve({60, 3}, limits, work, f.memory)
                    .status
                == ConfigurationStatus::forbiddenOverride,
            "automatic request cannot widen explicit cap");
    patch.front().definition =
        MovementDefinitionOverride{{9, 1}, std::shared_ptr<const MovementModel>(f.opaque)};
    patch.front().generation.reset();
    require(f.builder(only, patch).resolve({60, 4}, limits, work, f.memory).movementIssue
                == Issue::unsupported,
            "opaque replacement needs a declared cap");
    patch.front().generation = MovementGeneration{2, times};
    require(bool(f.builder(only, patch).resolve({60, 5}, limits, work, f.memory).configuration),
            "opaque replacement with explicit cap");
}
void resolution() {
    modelReach();
    Fixture f;
    WorkBudget work(credits);
    const std::array<double, 1> two{2};
    std::array<MovementOverride, 2> profile{
        {{"host.base", {}, MovementObjectiveOverride{{3, 1, 7}, {1, 2}}, {}},
         {"host.other", {}, {}, MovementGeneration{0, two}}}};
    const std::array<MovementOverride, 1> requestPatch{
        {{"host.base",
          {},
          MovementObjectiveOverride{{0, 0, -2}, {1, 3}},
          MovementGeneration{0, two}}}};
    MovementRequestOverrides request{std::span<const std::string_view>(only), requestPatch};
    auto built = f.builder(both, profile)
                     .movementRequest(request, {50, 1})
                     .resolve({60, 1}, limits, work, f.memory);
    require(built.configuration && built.status == ConfigurationStatus::ready,
            "all movement layers resolve");
    auto& c = *built.configuration;
    require(c.hasMovements() && c.movements().size() == 1
                && c.movementChoices()[0].maximumDistance == 0,
            "explicit subset and zero horizon");
    require(c.requestPolicy().search && c.movementRequestPolicy()->objective,
            "effective request policies inspectable");
    const auto& selected = movement(c, "host.base");
    const auto& d = *selected.entry->description();
    require(d.objective.costPerSecond == 0 && d.objective.fixedCost == 0
                && d.objective.priority == -2 && d.limits.maximumSpeed == 20,
            "objective override never changes physical declaration");
    require(selected.origins.definition == ConfigurationOrigin::common
                && selected.origins.objective == ConfigurationOrigin::request
                && selected.origins.generation == ConfigurationOrigin::request,
            "per-block movement provenance");
    require(c.movementProvenance()->catalogue == SourceRevision{30, 1}
                && c.movementProvenance()->profile == SourceRevision{40, 1}
                && c.movementProvenance()->request == SourceRevision{50, 1}
                && c.movementProvenance()->effective == SourceRevision{60, 1},
            "all version owners inspectable");
    require(c.movementProvenance()->selection == ConfigurationOrigin::request,
            "effective selection records its own origin");
    require(f.catalogue->find("host.base")->description()->objective.fixedCost == 2,
            "common entry not mutated");
    auto profiled = f.builder(both, profile).resolve({60, 7}, limits, work, f.memory);
    const auto& generationOnly = movement(*profiled.configuration, "host.other");
    require(generationOnly.entry->description()
                && generationOnly.entry->choice().model
                       == f.catalogue->find("host.other")->choice().model
                && generationOnly.origins.generation == ConfigurationOrigin::profile,
            "generation-only override shares model and retains declarative capability");
    const std::array<MovementOverride, 1> laterCost{
        {{"host.other", {}, MovementObjectiveOverride{{2, 0, 0}, {2, 2}}, {}}}};
    MovementRequestOverrides later{std::nullopt, laterCost};
    auto adjusted = NavigationConfigurationBuilder()
                        .base(*profiled.configuration)
                        .movementRequest(later, {50, 3})
                        .resolve({60, 8}, limits, work, f.memory);
    require(adjusted.configuration
                && movement(*adjusted.configuration, "host.other").origins.generation
                       == ConfigurationOrigin::profile,
            "later objective can use preserved declaration without losing generation provenance");
    auto ordered = f.builder().resolve({60, 2}, limits, work, f.memory);
    require(ordered.configuration && ordered.configuration->movements()[0].entry->key() == both[0],
            "selection order is preserved");
    auto empty = f.builder({}).resolve({60, 3}, limits, work, f.memory);
    require(empty.configuration && empty.configuration->hasMovements()
                && empty.configuration->movementChoices().empty(),
            "explicit empty profile, not unspecified");
    const std::array<std::string_view, 1> unknown{"absent"};
    const std::array<std::string_view, 2> duplicate{"host.base", "host.base"};
    require(f.builder(unknown).resolve({60, 4}, limits, work, f.memory).movementIssue
                == Issue::unknownKey,
            "unknown selected key refused");
    require(f.builder(duplicate).resolve({60, 4}, limits, work, f.memory).movementIssue
                == Issue::duplicateKey,
            "duplicate selection refused");
    require(f.builder().resolve({60, 4}, 256).status == ConfigurationStatus::resourcesRequired,
            "legacy entry point cannot bypass movement quotas");
    const std::array<MovementCatalogueInput, 1> added{
        {{"host.new", {3, 1}, description(), {20, times}}}};
    auto expanded = MovementCatalogueBuilder()
                        .base(*f.catalogue)
                        .entries(added)
                        .build({30, 2}, limits.movements, work, f.memory);
    auto unchanged = f.builder()
                         .movements(*expanded.catalogue, both, {40, 2})
                         .resolve({60, 5}, limits, work, f.memory);
    require(unchanged.configuration && unchanged.configuration->movements().size() == 2,
            "catalogue addition does not activate new movement");
}
void capabilities() {
    Fixture f;
    WorkBudget work(credits);
    const std::array<double, 1> one{1}, newDuration{3};
    const std::array<double, 2> amplified{1, 1};
    MovementRequestOverrides request{std::span<const std::string_view>(only), {}};
    require(f.builder(only)
                    .movementRequestPolicy({})
                    .movementRequest(request, {50, 1})
                    .resolve({60, 1}, limits, work, f.memory)
                    .status
                == ConfigurationStatus::forbiddenOverride,
            "selection permission checked even when unchanged");
    request.selection = std::span<const std::string_view>(both);
    require(f.builder(only)
                    .movementRequest(request, {50, 1})
                    .resolve({60, 1}, limits, work, f.memory)
                    .status
                == ConfigurationStatus::forbiddenOverride,
            "request cannot add catalogue capability excluded by profile");
    std::array<MovementOverride, 1> patch{
        {{"host.base", MovementDefinitionOverride{{1, 2}, description()}, {}, {}}}};
    request = {std::nullopt, patch};
    require(f.builder(only)
                    .movementRequest(request, {50, 1})
                    .resolve({60, 1}, limits, work, f.memory)
                    .status
                == ConfigurationStatus::forbiddenOverride,
            "request cannot replace physical model");
    patch[0] = {"host.base", {}, MovementObjectiveOverride{{1, 2, 3}, {1, 2}}, {}};
    require(f.builder(only)
                    .movementRequestPolicy({true, false, true})
                    .movementRequest(request, {50, 1})
                    .resolve({60, 1}, limits, work, f.memory)
                    .status
                == ConfigurationStatus::forbiddenOverride,
            "objective requires explicit permission even if equal");
    for (const auto generation :
         std::array<MovementGeneration, 3>{{{21, one}, {20, newDuration}, {20, amplified}}}) {
        patch[0] = {"host.base", {}, {}, generation};
        require(f.builder(only)
                        .movementRequest(request, {50, 1})
                        .resolve({60, 1}, limits, work, f.memory)
                        .status
                    == ConfigurationStatus::forbiddenOverride,
                "generation cannot expand horizon, durations or multiplicity");
    }
    patch[0] = {"host.base", {}, MovementObjectiveOverride{{-1, 0, 0}, {1, 2}}, {}};
    const std::array<MovementOverride, 1> validRequest{
        {{"host.base", {}, MovementObjectiveOverride{{1, 0, 0}, {1, 3}}, {}}}};
    request = {std::nullopt, validRequest};
    require(f.builder(only, patch)
                    .movementRequest(request, {50, 1})
                    .resolve({60, 1}, limits, work, f.memory)
                    .movementIssue
                == Issue::invalidSettings,
            "invalid masked profile still refuses");
    patch[0] = {"host.base",
                MovementDefinitionOverride{{1, 2}, description()},
                MovementObjectiveOverride{{1, 0, 0}, {1, 3}},
                {}};
    require(f.builder(only, patch).resolve({60, 1}, limits, work, f.memory).movementIssue
                == Issue::invalidSettings,
            "definition and objective in same layer are ambiguous");
    patch[0] = {"host.custom", {}, MovementObjectiveOverride{{1, 0, 0}, {9, 2}}, {}};
    require(f.builder(opaqueKey, patch).resolve({60, 1}, limits, work, f.memory).movementIssue
                == Issue::unsupported,
            "opaque objective cannot be interpreted");
    request = {std::nullopt, patch};
    require(f.builder(opaqueKey)
                    .movementRequest(request, {50, 1})
                    .resolve({60, 1}, limits, work, f.memory)
                    .movementIssue
                == Issue::unsupported,
            "opaque request objective cannot be silently ignored");
    patch[0] = {
        "host.base", {}, {}, MovementGeneration{std::numeric_limits<double>::infinity(), one}};
    request = {std::nullopt, {}};
    require(f.builder(only, patch)
                    .movementRequest(request, {50, 1})
                    .resolve({60, 1}, limits, work, f.memory)
                    .movementIssue
                == Issue::invalidSettings,
            "invalid generation refused");
    auto stationary = description();
    stationary.limits.maximumSpeed = 0;
    patch[0] = {"host.base", MovementDefinitionOverride{{1, 2}, stationary}, {}, {}};
    const std::array<MovementOverride, 1> cheap{
        {{"host.base", {}, MovementObjectiveOverride{{0, 0, 0}, {1, 3}}, {}}}};
    request = {std::nullopt, cheap};
    auto constrained = f.builder(only, patch)
                           .movementRequest(request, {50, 1})
                           .resolve({60, 1}, limits, work, f.memory);
    require(bool(constrained.configuration),
            "profile may supply a different complete physical declaration");
    WorkContext context{work, f.memory};
    const auto prediction = constrained.configuration->movementChoices()[0].model->predict(
        {{{0, 0, 0}, {}, {}, 0}, {{1, 0, 0}, {}, {}, 0}, {1}, 2}, {}, context);
    require(prediction.status == MovementStatus::refused
                && prediction.refusal == MovementRefusal::velocity,
            "zero cost never relaxes profile physical limits");
    patch[0] = {"host.base", {}, MovementObjectiveOverride{{1, 0, 0}, {1, 1}}, {}};
    require(f.builder(only, patch).resolve({60, 1}, limits, work, f.memory).movementIssue
                == Issue::revisionConflict,
            "new model cannot reuse inherited identity/version");
    patch[0] = {"host.other", {}, {}, MovementGeneration{1, one}};
    require(f.builder(only, patch).resolve({60, 1}, limits, work, f.memory).movementIssue
                == Issue::unknownKey,
            "unselected override is never silently ignored");
    auto extension = f.builder(opaqueKey).resolve({60, 1}, limits, work, f.memory);
    ++f.opaque->version.revision;
    require(NavigationConfigurationBuilder()
                    .base(*extension.configuration)
                    .resolve({60, 2}, limits, work, f.memory)
                    .movementIssue
                == Issue::stale,
            "shared table cannot republish a changed opaque model");
}
void lifetime() {
    Fixture f;
    f.navigation.incremental = NavigationIncrementalResources{128, 3};
    WorkBudget work(credits);
    auto profile = f.builder(only)
                       .requestPolicy({true, true, true, true, true, true, true})
                       .resolve({60, 1}, limits, work, f.memory);
    require(bool(profile.configuration), "resolved base profile");
    std::weak_ptr<const CatalogueMovement> unselected = f.catalogue->find("host.other");
    f.catalogue.reset();
    require(unselected.expired(), "profile retains selected entries, not entire catalogue");
    const auto* originalChoices = profile.configuration->movementChoices().data();
    rgn_tests::TrackingResource memory;
    auto inheritedLimits = limits;
    inheritedLimits.movements.maximumBytes = 0;
    auto shared = NavigationConfigurationBuilder()
                      .base(*profile.configuration)
                      .resolve({60, 2}, inheritedLimits, work, memory);
    NavigationOverrides resources;
    resources.incremental = NavigationIncrementalResources{0, 7};
    auto configured = NavigationConfigurationBuilder()
                          .base(*profile.configuration)
                          .request(resources, {51, 1})
                          .resolve({60, 3}, inheritedLimits, work, memory);
    require(
        configured.configuration
            && configured.configuration->movementChoices().data() == originalChoices
            && configured.configuration->values().incremental->maximumScratchBytes == 0
            && configured.configuration->origins().incremental == ConfigurationOrigin::request
            && shared.configuration
            && shared.configuration->values().incremental->maximumChangedStates == 3
            && shared.configuration->origins().incremental == ConfigurationOrigin::common
            && memory.allocations == 2,
        "incremental config uses same resolver and provenance while sharing movement payload with fixed metadata");
    require(shared.configuration && shared.configuration->movementStatistics().sharedTable
                && shared.configuration->movementChoices().data() == originalChoices
                && memory.allocations == 2,
            "profile reused without movement allocation or model reconstruction");
    MovementRequestOverrides empty{};
    auto query = NavigationConfigurationBuilder()
                     .base(*profile.configuration)
                     .movementRequest(empty, {50, 1})
                     .resolve({60, 3}, limits, work, memory);
    require(query.configuration
                && query.configuration->movementProvenance()->request == SourceRevision{50, 1},
            "empty request still records its provenance");
    require(NavigationConfigurationBuilder()
                    .base(*query.configuration)
                    .resolve({60, 4}, limits, work, memory)
                    .status
                == ConfigurationStatus::invalidSettings,
            "request snapshots cannot be chained as authority profiles");
    auto restricted = NavigationConfigurationBuilder()
                          .base(*profile.configuration)
                          .movementRequestPolicy({})
                          .resolve({60, 4}, limits, work, memory);
    require(restricted.configuration
                && NavigationConfigurationBuilder()
                           .base(*restricted.configuration)
                           .movementRequestPolicy(allowed)
                           .resolve({60, 5}, limits, work, memory)
                           .status
                       == ConfigurationStatus::forbiddenOverride,
            "inherited request policy cannot be escalated");
    const std::array<MovementOverride, 1> patch{
        {{"host.base", {}, MovementObjectiveOverride{{2, 3, 4}, {1, 2}}, {}}}};
    MovementRequestOverrides change{std::nullopt, patch};
    auto changed = NavigationConfigurationBuilder()
                       .base(*profile.configuration)
                       .movementRequest(change, {50, 2})
                       .resolve({60, 6}, limits, work, memory);
    require(changed.configuration
                && changed.configuration->movementChoices()[0].model
                       != profile.configuration->movementChoices()[0].model,
            "changed objective creates separate immutable model");
    std::shared_ptr<const MovementModel> retained =
        changed.configuration->movementChoices()[0].model;
    std::weak_ptr<const MovementModel> weak = retained;
    changed.configuration.reset();
    WorkContext context{work, memory};
    require(retained->predict({{{0, 0, 0}, {}, {}, 0}, {{1, 0, 0}, {}, {}, 0}, {1}, 2}, {}, context)
                    .program.cost
                == 7,
            "new model survives resolved table destruction");
    shared.configuration.reset();
    configured.configuration.reset();
    query.configuration.reset();
    restricted.configuration.reset();
    retained.reset();
    require(weak.expired() && memory.live > 0, "weak reference retains model allocator safely");
    weak.reset();
    require(memory.live == 0, "last model control releases movement memory");
}
void resources() {
    Fixture f;
    const std::array<double, 1> two{2};
    const std::array<MovementOverride, 1> patches{{{"host.base",
                                                    {},
                                                    MovementObjectiveOverride{{2, 3, 4}, {1, 2}},
                                                    MovementGeneration{10, two}}}};
    rgn_tests::TrackingResource memory;
    WorkBudget work(credits);
    auto good = f.builder(only, patches).resolve({60, 1}, limits, work, memory);
    require(bool(good.configuration), "resource reference profile");
    const auto stats = good.configuration->movementStatistics();
    const auto allocations = memory.allocations;
    std::printf(
        "profile selected=%zu shared=%zu changed=%zu work=%llu resident=%zu peak=%zu upstream=%zu allocations=%zu\n",
        stats.selected,
        stats.sharedEntries,
        stats.changedEntries,
        static_cast<unsigned long long>(stats.work),
        stats.residentBytes,
        stats.peakBytes,
        memory.live,
        allocations);
    good.configuration.reset();
    require(memory.live == 0, "reference output released");
    WorkBudget exact(stats.work), shortWork(stats.work - 1);
    auto cap = limits;
    cap.movements.maximumBytes = stats.peakBytes;
    require(f.builder(only, patches).resolve({60, 1}, cap, exact, memory).configuration.has_value(),
            "exact work and byte bounds pass");
    auto failed = f.builder(only, patches).resolve({60, 1}, limits, shortWork, memory);
    require(failed.movementIssue == Issue::workLimit && !failed.configuration && memory.live == 0,
            "one credit short yields no partial configuration");
    for (std::uint64_t prefix = 0; prefix < stats.work; ++prefix) {
        WorkBudget partial(prefix);
        const auto attempt = f.builder(only, patches).resolve({60, 1}, limits, partial, memory);
        require(attempt.movementIssue == Issue::workLimit && !attempt.configuration
                    && memory.live == 0,
                "every interrupted work prefix releases partial tables and models");
    }
    cap.movements.maximumBytes = stats.peakBytes - 1;
    require(f.builder(only, patches).resolve({60, 1}, cap, work, memory).movementIssue
                    == Issue::memoryLimit
                && memory.live == 0,
            "all construction scratch is quota-covered");
    for (std::size_t failure = 0; failure < allocations; ++failure) {
        rgn_tests::TrackingResource trial;
        trial.successfulLimit = failure;
        WorkBudget budget(credits);
        const auto attempt = f.builder(only, patches).resolve({60, 1}, limits, budget, trial);
        require((attempt.status == ConfigurationStatus::allocationFailure
                 || (attempt.status == ConfigurationStatus::movement
                     && attempt.movementIssue == Issue::allocationFailure))
                    && !attempt.configuration && trial.live == 0,
                "every allocation failure is atomic and leak-free");
    }
    const std::string longKey(80, 'x');
    const std::array<std::string_view, 1> longSelection{longKey};
    const std::array<MovementCatalogueInput, 1> longInput{
        {{longKey, {7, 1}, description(), {20, times}}}};
    auto longCatalogue = MovementCatalogueBuilder().entries(longInput).build(
        {30, 2}, limits.movements, work, f.memory);
    const std::array<MovementOverride, 1> longPatch{
        {{longKey, {}, MovementObjectiveOverride{{2, 0, 0}, {7, 2}}, {}}}};
    const auto longBuilder =
        NavigationConfigurationBuilder()
            .common(f.navigation, {31, 1})
            .requestPolicy({})
            .movements(*longCatalogue.catalogue, longSelection, {40, 2}, longPatch)
            .movementRequestPolicy(allowed);
    rgn_tests::TrackingResource counted;
    auto measured = longBuilder.resolve({60, 2}, limits, work, counted);
    require(bool(measured.configuration), "long-key profile");
    const auto longAllocations = counted.allocations;
    measured.configuration.reset();
    for (std::size_t failure = 0; failure < longAllocations; ++failure) {
        rgn_tests::TrackingResource trial;
        trial.successfulLimit = failure;
        WorkBudget budget(credits);
        const auto attempt = longBuilder.resolve({60, 2}, limits, budget, trial);
        require(
            (attempt.status == ConfigurationStatus::allocationFailure
             || (attempt.status == ConfigurationStatus::movement
                 && attempt.movementIssue == Issue::allocationFailure))
                && !attempt.configuration && trial.live == 0,
            "failure while copying an allocated key also releases the model and raw entry slot");
    }
    for (unsigned test = 0; test < 3; ++test) {
        auto small = limits;
        if (test == 0)
            small.movements.maximumEntries = 0;
        else if (test == 1)
            small.movements.maximumKeyBytes = 1;
        else
            small.movements.maximumDurations = 2;
        const auto attempt = f.builder(only).resolve({60, 1}, small, work, memory);
        const std::array expected{Issue::entryLimit, Issue::keyLimit, Issue::durationLimit};
        require(attempt.movementIssue == expected[test] && !attempt.configuration
                    && memory.live == 0,
                "collection bounds are explicit");
    }
    auto stable = f.builder(only).resolve({60, 1}, limits, work, memory);
    const auto before = memory.live;
    MovementRequestOverrides request{std::nullopt, patches};
    memory.refuse = true;
    const auto refused = NavigationConfigurationBuilder()
                             .base(*stable.configuration)
                             .movementRequest(request, {50, 1})
                             .resolve({60, 2}, limits, work, memory);
    memory.refuse = false;
    require(refused.status == ConfigurationStatus::allocationFailure && !refused.configuration
                && stable.configuration->movementChoices()[0].model->revision()
                       == SourceRevision{1, 1}
                && memory.live == before,
            "failed query leaves original profile intact");
}
void finish(NavigationPlan& plan) {
    for (unsigned i = 0; i < 10000 && plan.report().phase == NavigationPhase::planning; ++i)
        plan.advance(64);
}
void integration() {
    rgn_tests::GroundScene scene;
    WorkBudget work(credits);
    SearchRegistry registry;
    auto navigation = settings();
    const std::array<std::string_view, 3> names{"one", "two", "three"};
    std::array<MovementCatalogueInput, 3> inputs;
    for (std::size_t i = 0; i < inputs.size(); ++i)
        inputs[i] = {names[i],
                     scene.choices[i].model->revision(),
                     scene.choices[i].model,
                     {scene.choices[i].maximumDistance, scene.choices[i].durations}};
    auto available = MovementCatalogueBuilder().entries(inputs).build(
        {70, 1}, limits.movements, work, scene.memory);
    auto configured = NavigationConfigurationBuilder()
                          .common(navigation, {71, 1})
                          .requestPolicy({})
                          .movements(*available.catalogue, names, {72, 1})
                          .movementRequestPolicy(allowed)
                          .resolve({73, 1}, limits, work, scene.memory);
    require(bool(configured.configuration), "Ground profile resolved");
    const MovementState first{{1, 0, 0}, {}, MovementSupport{1}, 0},
        last{{7, 0, 0}, {}, MovementSupport{2}, 0};
    auto planned = NavigationBuilder()
                       .body({1}, scene.host)
                       .configuration(*configured.configuration)
                       .search(registry)
                       .ground(*scene.mesh, scene.host, {.75, 1}, {1000, 1 << 22})
                       .build(first, last, {74, 1}, work, scene.memory);
    require(bool(planned.plan), "Ground builder consumes profile choices directly");
    configured.configuration.reset();
    available.catalogue.reset();
    finish(*planned.plan);
    require(planned.plan->report().phase == NavigationPhase::ready && planned.plan->takeSequence(),
            "Ground plan owns resolved configuration through preparation");
    Fixture f;
    auto empty = f.builder({}).resolve({60, 1}, limits, work, f.memory);
    const auto ambiguous = NavigationBuilder()
                               .body({1}, scene.host)
                               .configuration(*empty.configuration)
                               .search(registry)
                               .movements({})
                               .ground(*scene.mesh, scene.host, {.75, 1}, {1000, 1 << 22})
                               .build(first, last, {75, 1}, work, scene.memory);
    require(!ambiguous.plan && ambiguous.problem.issue == NavigationIssue::invalidSettings,
            "explicit empty raw choices cannot override empty resolved table");
    struct Advanced final : MovementSource {
        mutable unsigned calls{};
        SourceRevision revision() const noexcept override {
            ++calls;
            return {1, 1};
        }
        MovementNodeResult state(SearchState, WorkContext&) override {
            ++calls;
            return {SearchSourceStatus::invalid, {}};
        }
        SearchSourceStatus expand(SearchState, MovementTransitionSink&, WorkContext&) override {
            ++calls;
            return SearchSourceStatus::invalid;
        }
        MovementLookup describe(SearchAction, WorkContext&) override {
            ++calls;
            return {SearchSourceStatus::invalid, {}};
        }
    } source;
    WorkBudget untouched(credits);
    const auto rejected = NavigationBuilder()
                              .body({1}, scene.host)
                              .configuration(*empty.configuration)
                              .search(registry)
                              .source(source, {0}, {1})
                              .build(first, last, {76, 1}, untouched, scene.memory);
    require(!rejected.plan && rejected.problem.issue == NavigationIssue::unsupported
                && source.calls == 0 && untouched.used() == 0,
            "unapplied profile on advanced source rejected before callbacks/work");
    rgn_tests::BoxVolumeGeometry geometry;
    SparseVolumeBuilder provider;
    rgn_tests::BoxWorld world;
    world.field = {0, -10, 0};
    world.shape = studio::simulation::BodyBoxes({.2, .2, .2});
    auto volume = provider.build(geometry,
                                 {rgn_tests::box({0, 0, 0}, {16, 16, 16}), {}, {80, 1}},
                                 VolumeSettings(3),
                                 {1 << 20, 1 << 22, 1 << 20},
                                 work,
                                 f.memory);
    auto airborne = description();
    airborne.limits = {100, 100, 100, 10};
    airborne.endpoints = EndpointSupport::forbidden;
    airborne.maximumControlAcceleration = 100;
    const std::array<double, 1> duration{2};
    const std::array<MovementCatalogueInput, 1> flight{
        {{"host.air", {81, 1}, airborne, {100, duration}}}};
    auto air =
        MovementCatalogueBuilder().entries(flight).build({82, 1}, limits.movements, work, f.memory);
    const std::array<std::string_view, 1> airKeys{"host.air"};
    auto airProfile = NavigationConfigurationBuilder()
                          .common(navigation, {83, 1})
                          .requestPolicy({})
                          .movements(*air.catalogue, airKeys, {84, 1})
                          .movementRequestPolicy(allowed)
                          .resolve({85, 1}, limits, work, f.memory);
    const std::array<VolumeMovementVariant, 1> variants{{{{}, 0}}};
    auto airPlan =
        NavigationBuilder()
            .body({1}, world)
            .configuration(*airProfile.configuration)
            .search(registry)
            .volume(*volume.volume, variants, {1 << 20, 1 << 20, 1024})
            .build({{2, 4, 4}, {}, {}, 0}, {{14, 4, 4}, {}, {}, 0}, {86, 1}, work, f.memory);
    require(bool(airPlan.plan), "Volume builder uses the same profile pipeline");
    finish(*airPlan.plan);
    require(airPlan.plan->report().phase == NavigationPhase::ready && airPlan.plan->takeSequence(),
            "Volume profile movement physically prepared under gravity");
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one profile category");
        const std::string_view category = argv[1];
        if (category == "resolution")
            resolution();
        else if (category == "capabilities")
            capabilities();
        else if (category == "lifetime")
            lifetime();
        else if (category == "resources")
            resources();
        else if (category == "integration")
            integration();
        else
            throw std::runtime_error("unknown profile category");
        std::printf("profile %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "profile: %s\n", e.what());
        return 1;
    }
}
