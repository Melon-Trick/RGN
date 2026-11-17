// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/movement_selection.h>
#include <rgn/navigation/profile.h>
#include "support/tracking_resource.h"
#include <array>
#include <cstdio>
#include <limits>
#include <stdexcept>

namespace {
using namespace rgn;
constexpr std::uint64_t credits = 100000;
constexpr MovementSelectionLimits captureLimits{16, 1024, 16, 65536};
constexpr NavigationResolutionLimits resolveLimits{256, {16, 1024, 16, 65536}};
const std::array<double, 3> times{1, 2, 4};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
MovementDescription description() {
    return {{20, 100, 100, 10},
            MovementMetric::spatial,
            {1, 2, 3},
            MovementContact::endpointSupport,
            EndpointSupport::any,
            {},
            {}};
}
NavigationSettings settings() {
    return {"host.search",
            {1024, 2048, 65536},
            {65536, 1e-7, 1e-7},
            {16, 65536, 65536},
            {1e-6, 1e-6, 1e-6, .125, 65536},
            65536};
}
MovementCatalogue catalogue(std::pmr::memory_resource& memory) {
    const std::array rows{
        MovementCatalogueInput{"x", {9, 1}, description(), {100, times}},
        MovementCatalogueInput{std::string_view("long.key.payload.for.selection.capture"),
                               {10, 1},
                               description(),
                               {100, times}}};
    WorkBudget work(credits);
    auto result = MovementCatalogueBuilder().entries(rows).build(
        {11, 1}, resolveLimits.movements, work, memory);
    require(bool(result.catalogue), "catalogue fixture");
    return *result.catalogue;
}
NavigationConfigurationResult resolve(const MovementSelection& selection,
                                      WorkBudget& work,
                                      std::pmr::memory_resource& memory,
                                      MovementRequestPolicy policy = {true, true, true}) {
    auto common = settings();
    auto builder = NavigationConfigurationBuilder()
                       .common(common, {1, 1})
                       .requestPolicy({})
                       .movementRequestPolicy(policy);
    selection.configure(builder, {2, 1});
    return builder.resolve({4, 1}, resolveLimits, work, memory);
}
void capture() {
    rgn_tests::TrackingResource memory;
    {
        auto source = catalogue(memory);
        std::array<std::string, 2> names{"x", "long.key.payload.for.selection.capture"};
        std::array<std::string_view, 2> keys{names[0], names[1]};
        std::array<double, 2> durations{2, 4};
        const std::array patches{MovementOverride{keys[0],
                                                  {},
                                                  MovementObjectiveOverride{{3, 4, 5}, {9, 2}},
                                                  MovementGeneration{50, durations}}};
        WorkBudget work(credits);
        auto result = captureMovementSelection(source, keys, patches, captureLimits, work, memory);
        require(result.status == ConfigurationStatus::ready && result.selection,
                "selection published");
        const auto& value = *result.selection;
        require(value.statistics().movementItems == 3 && value.statistics().durations == 2,
                "combined item/duration accounting");
        names = {"changed", "changed"};
        durations = {8, 9};
        require(value.keys()[0] == "x"
                    && value.keys()[1] == "long.key.payload.for.selection.capture"
                    && value.overrides()[0].key == "x"
                    && value.overrides()[0].generation->durations[0] == 2,
                "SSO/long keys and durations owned");
        auto configured = resolve(value, work, memory);
        require(configured.configuration && configured.configuration->movementChoices().size() == 2,
                "real native resolver consumes selection");
        require(
            configured.configuration->movements()[0].entry->description()->objective.priority == 5
                || configured.configuration->movements()[1].entry->description()->objective.priority
                       == 5,
            "typed objective preserved");
    }
    require(memory.live == 0, "capture owners released");
}
void contracts() {
    rgn_tests::TrackingResource memory;
    {
        auto source = catalogue(memory);
        WorkBudget work(credits);
        const std::array<std::string_view, 1> unknown{"unknown"};
        auto captured = captureMovementSelection(source, unknown, {}, captureLimits, work, memory);
        require(bool(captured.selection), "capture freezes, not semantic lookup");
        auto refused = resolve(*captured.selection, work, memory);
        require(!refused.configuration
                    && refused.movementIssue == MovementCatalogueStatus::unknownKey,
                "resolver remains authority for keys");
        auto empty = captureMovementSelection(source, {}, {}, captureLimits, work, memory);
        require(bool(empty.selection), "explicit empty selection captured");
        auto disabled = resolve(*empty.selection, work, memory);
        require(disabled.configuration && disabled.configuration->hasMovements()
                    && disabled.configuration->movementChoices().empty(),
                "empty disables, not implicit catalogue activation");
        const std::array<std::string_view, 1> key{"x"};
        auto invalid = description();
        invalid.limits.maximumSpeed = -1;
        const std::array patches{
            MovementOverride{"x", MovementDefinitionOverride{{9, 2}, invalid}, {}, {}}};
        auto data = captureMovementSelection(source, key, patches, captureLimits, work, memory);
        require(bool(data.selection), "invalid physical definition is only frozen");
        auto checked = resolve(*data.selection, work, memory);
        require(!checked.configuration, "freezing never certifies physical parameters");
    }
    require(memory.live == 0, "refused resolutions leak no snapshot");
}
void resources() {
    rgn_tests::TrackingResource sourceMemory, memory;
    auto source = catalogue(sourceMemory);
    const std::array<std::string_view, 1> keys{"x"};
    const std::array<double, 2> durations{1, 2};
    const std::array patches{MovementOverride{"x", {}, {}, MovementGeneration{50, durations}}};
    WorkBudget work(credits);
    auto initial = captureMovementSelection(source, keys, patches, captureLimits, work, memory);
    require(bool(initial.selection), "measure selection");
    const auto creationAllocations = memory.allocations;
    const auto measured = initial.statistics;
    initial.selection.reset();
    require(memory.live == 0, "measured attempt releases allocations");
    {
        constexpr std::string_view longKey = "long.key.payload.for.selection.capture";
        const std::array<std::string_view, 2> both{"x", longKey};
        const auto input = captureMovementSelection(source, both, {}, captureLimits, work, memory);
        require(bool(input.selection), "two differently sized selected keys");
        const auto configured = resolve(*input.selection, work, memory);
        require(bool(configured.configuration), "resolved lookup fixture");
        const auto& profile = *configured.configuration;
        WorkBudget absent(2);
        const auto missing = profile.findMovement("none", absent);
        require(missing.status == SearchSourceStatus::unsupported && !missing.entry
                    && absent.used() == 2 && !absent.exhausted(),
                "different lengths cost only a credit per entry");
        WorkBudget exactLookup(2 + longKey.size());
        const auto found = profile.findMovement(longKey, exactLookup);
        require(found.status == SearchSourceStatus::ready && found.entry->key() == longKey
                    && exactLookup.used() == exactLookup.limit(),
                "debit the full equal length only after the metadata");
        WorkBudget shortLookup(exactLookup.used() - 1);
        const auto denied = profile.findMovement(longKey, shortLookup);
        require(denied.status == SearchSourceStatus::workLimit && !denied.entry
                    && shortLookup.used() == 2 && shortLookup.exhausted(),
                "short budget publishes no entry and latches exhaustion");
    }
    auto exact = captureLimits;
    exact.maximumBytes = measured.peakBytes;
    WorkBudget exactWork(measured.work);
    auto fitted = captureMovementSelection(source, keys, patches, exact, exactWork, memory);
    require(fitted.selection && fitted.statistics.peakBytes == measured.peakBytes,
            "exact byte/work grant");
    fitted.selection.reset();
    auto less = exact;
    --less.maximumBytes;
    require(captureMovementSelection(source, keys, patches, less, work, memory).status
                == ConfigurationStatus::memoryLimit,
            "one byte short");
    WorkBudget shortWork(measured.work - 1);
    require(captureMovementSelection(source, keys, patches, exact, shortWork, memory).status
                == ConfigurationStatus::workLimit,
            "one credit short");
    less = captureLimits;
    less.maximumItems = 1;
    require(captureMovementSelection(source, keys, patches, less, work, memory).status
                == ConfigurationStatus::collectionLimit,
            "keys plus patches share item cap");
    less = captureLimits;
    less.maximumKeyBytes = 1;
    require(captureMovementSelection(source, keys, patches, less, work, memory).status
                == ConfigurationStatus::keyLimit,
            "aggregate key bytes");
    less = captureLimits;
    less.maximumDurations = 1;
    require(captureMovementSelection(source, keys, patches, less, work, memory).status
                == ConfigurationStatus::collectionLimit,
            "duration cap");
    WorkBudget zero(0);
    const auto allocations = memory.allocations;
    require(captureMovementSelection(source, keys, patches, captureLimits, zero, memory).status
                    == ConfigurationStatus::workLimit
                && memory.allocations == allocations,
            "zero work allocates no payload or controller");
    require(memory.live == 0, "all refused drafts retired");
    for (std::size_t successful = 0; successful <= creationAllocations; ++successful) {
        rgn_tests::TrackingResource failing;
        failing.successfulLimit = successful;
        WorkBudget attempt(credits);
        auto result =
            captureMovementSelection(source, keys, patches, captureLimits, attempt, failing);
        if (successful < creationAllocations)
            require(!result.selection && result.status == ConfigurationStatus::allocationFailure,
                    "each upstream failure refuses atomically");
        else
            require(result.selection && result.status == ConfigurationStatus::ready,
                    "all measured allocations admitted");
        result.selection.reset();
        require(failing.live == 0, "partial failure releases all allocations");
    }
}
struct Opaque final : MovementModel {
    explicit Opaque(std::shared_ptr<const MovementModel> model)
        : model_(std::move(model)), revision_(model_->revision()) {}
    void revise(SourceRevision revision) noexcept {
        revision_ = revision;
    }
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    MovementPrediction
    predict(const MovementRequest& r, Vec3 gravity, WorkContext& c) const override {
        return model_->predict(r, gravity, c);
    }
    MovementSampleResult
    sample(const MovementCandidate& r, double time, WorkContext& c) const override {
        return model_->sample(r, time, c);
    }
    MovementBoundsResult
    bounds(const MovementCandidate& r, double begin, double end, WorkContext& c) const override {
        return model_->bounds(r, begin, end, c);
    }

private:
    std::shared_ptr<const MovementModel> model_;
    SourceRevision revision_;
};
void ownership() {
    rgn_tests::TrackingResource memory;
    std::optional<MovementSelection> retained;
    std::weak_ptr<Opaque> weak;
    {
        auto source = catalogue(memory);
        auto extension =
            std::make_shared<Opaque>(MovementBuilder(description()).build({12, 1}).model);
        weak = extension;
        const std::array<std::string_view, 1> keys{"x"};
        const std::array patches{MovementOverride{
            "x",
            MovementDefinitionOverride{{12, 1}, std::shared_ptr<const MovementModel>(extension)},
            {},
            {}}};
        WorkBudget work(credits);
        auto result = captureMovementSelection(source, keys, patches, captureLimits, work, memory);
        retained = std::move(result.selection);
        require(bool(retained), "opaque patch captured");
    }
    require(!weak.expired() && retained->keys()[0] == "x",
            "catalogue and definition outlive all input owners");
    {
        auto copy = *retained;
        retained.reset();
        auto moved = std::move(copy);
        require(copy.keys()[0] == "x" && moved.overrides()[0].definition.has_value(),
                "cheap copies and rvalue captures preserve valid snapshots");
        WorkBudget work(credits);
        auto configured = resolve(moved, work, memory);
        require(configured.configuration
                    && configured.configuration->movementChoices()[0].model->revision()
                           == SourceRevision{12, 1},
                "resolver retains exact extension after sources close");
        const auto& profile = *configured.configuration;
        const auto found = profile.findMovement("x", work);
        auto extension = weak.lock();
        require(found.status == SearchSourceStatus::ready
                    && found.entry->choice().model == extension,
                "resolved reference identifies the captured opaque model");
        extension->revise({12, 2});
        const auto stale = profile.findMovement("x", work);
        require(stale.status == SearchSourceStatus::stale && !stale.entry,
                "a changed host revision cannot be captured from an older selection");
        extension.reset();
        configured.configuration.reset();
        require(!weak.expired(), "selection still owns extension");
    }
    require(weak.expired() && memory.live == 0,
            "final snapshot releases extension and allocation owner");
}
void consumers() {
    rgn_tests::TrackingResource memory;
    {
        auto source = catalogue(memory);
        const std::array<std::string_view, 1> keys{"x"};
        const std::array<double, 2> timesForProfile{2, 4};
        const std::array patches{MovementOverride{"x",
                                                  {},
                                                  MovementObjectiveOverride{{2, 3, 7}, {9, 2}},
                                                  MovementGeneration{50, timesForProfile}}};
        WorkBudget work(credits);
        auto input = captureMovementSelection(source, keys, patches, captureLimits, work, memory);
        auto configuration = resolve(*input.selection, work, memory);
        require(bool(configuration.configuration), "real selected configuration");
        auto built = NavigationProfileBuilder()
                         .configuration(*configuration.configuration)
                         .build(resolveLimits, work, memory);
        require(bool(built.profile), "existing profile builder consumes selected configuration");
        input.selection.reset();
        configuration.configuration.reset();
        NavigationOverrides unchanged;
        const std::array<double, 1> requestTimes{4};
        const std::array changed{MovementOverride{"x",
                                                  {},
                                                  MovementObjectiveOverride{{3, 4, 8}, {9, 3}},
                                                  MovementGeneration{40, requestTimes}}};
        const MovementRequestOverrides request{std::nullopt, changed};
        auto child =
            built.profile->request({unchanged, {3, 1}, {}, &request}, resolveLimits, work, memory);
        require(child.profile
                    && child.profile->configuration.movementChoices()[0].durations.size() == 1
                    && child.profile->configuration.movementChoices()[0].maximumDistance == 40
                    && child.profile->configuration.movements()[0].origins.objective
                           == ConfigurationOrigin::request,
                "native request constraints and provenance");
        require(built.profile->configuration.movementChoices()[0].maximumDistance == 50,
                "root remains unchanged");
        const std::array expanded{
            MovementOverride{"x", {}, {}, MovementGeneration{51, requestTimes}}};
        const MovementRequestOverrides forbidden{std::nullopt, expanded};
        require(!built.profile
                     ->request({unchanged, {5, 1}, {}, &forbidden}, resolveLimits, work, memory)
                     .profile,
                "request cannot expand admitted generation");
    }
    require(memory.live == 0, "profiles/requests and selections release all resources");
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one selection category");
        const std::string_view category = argv[1];
        if (category == "capture")
            capture();
        else if (category == "contracts")
            contracts();
        else if (category == "resources")
            resources();
        else if (category == "ownership")
            ownership();
        else if (category == "consumers")
            consumers();
        else
            require(false, "unknown category");
        std::printf("movement selection %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "movement selection: %s\n", error.what());
        return 1;
    }
}
