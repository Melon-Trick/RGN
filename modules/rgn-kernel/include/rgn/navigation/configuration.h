// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include <rgn/motion/steering.h>
#include <rgn/motion/steering_recipe.h>
#include <rgn/motion/smoothing.h>
#include <rgn/navigation/path_following.h>
#include <rgn/planning/search.h>
#include <rgn/movement/movement_catalogue.h>
#include <string>

namespace rgn {
// Additional limits only: states/queue/retained bytes belong to SearchLimits.
// Bytes of temporary solver storage and number of distinct changed states.
// Zero is an explicit quota, never an automatic limit or an inherited default.
struct NavigationIncrementalResources {
    std::size_t maximumScratchBytes, maximumChangedStates;
};
// Inputs borrow weights and axis keys through resolve only. Published views
// borrow the immutable block owned/shared by their NavigationConfiguration.
// Without a linear strategy, oriented following selects one proposal and no
// weights. With a linear strategy, its weighted trials use an independent
// facing target and no additional linear axes. Optional avoidance uses the
// same frame and requires a phase-wide sphere for the observed body.
struct NavigationFollowingSettings {
    PathFollowingSettings selection;
    std::span<const double> weights;
    std::size_t maximumPolicyBytes;
    std::optional<PathSteeringAxes> oriented{};
};
struct NavigationSettings {
    std::string strategy;
    SearchLimits search;
    MovementChecks checks;
    MovementSequenceLimits sequence;
    MovementExecutionSettings execution;
    std::size_t maximumPathBytes;
    // Missing is valid for static attempts; incremental composition requires it.
    std::optional<NavigationIncrementalResources> incremental;
    std::optional<SteeringSettings> steering;
    std::optional<SmoothingSettings> smoothing;
    std::optional<NavigationFollowingSettings> following;
    // A configured local phase requires an exact avoidance observation.
    std::optional<AvoidancePhaseSettings> steeringAvoidance{};
    // Immutable prebuilt choice. Copies share its quota-backed keys; the recipe's
    // upstream outlives the last configuration/binding. Absence inherits in
    // overrides, never an implicit clear or permission to replace an axis.
    std::optional<SteeringRecipe> steeringRecipe{};
};
// Whole typed sections replace, never an implicit recursive merge. nullopt
// inherits; explicit zero retains its ordinary resource/physical semantics.
struct NavigationOverrides {
    std::optional<std::string> strategy;
    std::optional<SearchLimits> search;
    std::optional<MovementChecks> checks;
    std::optional<MovementSequenceLimits> sequence;
    std::optional<MovementExecutionSettings> execution;
    std::optional<std::size_t> maximumPathBytes;
    // Whole-section replacement. nullopt inherits; no implicit clearing/merge.
    std::optional<NavigationIncrementalResources> incremental;
    std::optional<SteeringSettings> steering;
    std::optional<SmoothingSettings> smoothing;
    std::optional<NavigationFollowingSettings> following;
    std::optional<AvoidancePhaseSettings> steeringAvoidance{};
    // Immutable prebuilt choice. Copies share its quota-backed keys; the recipe's
    // upstream outlives the last configuration/binding. Absence inherits in
    // overrides, never an implicit clear or permission to replace an axis.
    std::optional<SteeringRecipe> steeringRecipe{};
};
struct NavigationOverridePolicy {
    bool strategy, search, checks, sequence, execution, path;
    bool incremental{}, steering{}, smoothing{}, following{};
    bool steeringAvoidance{};
    bool steeringRecipe{};
};
enum class ConfigurationOrigin {
    common,
    profile,
    request
};
struct NavigationOrigins {
    ConfigurationOrigin strategy, search, checks, sequence, execution, path;
    // No origin when no layer supplied incremental settings.
    std::optional<ConfigurationOrigin> incremental;
    std::optional<ConfigurationOrigin> steering;
    std::optional<ConfigurationOrigin> smoothing;
    std::optional<ConfigurationOrigin> following;
    std::optional<ConfigurationOrigin> steeringAvoidance{};
    std::optional<ConfigurationOrigin> steeringRecipe{};
};
struct NavigationProvenance {
    SourceRevision effective, common;
    std::optional<SourceRevision> profile, request;
};
struct MovementDefinitionOverride {
    SourceRevision modelRevision;
    std::variant<MovementDescription, std::shared_ptr<const MovementModel>> value;
};
struct MovementObjectiveOverride {
    MovementObjective value;
    SourceRevision modelRevision;
};
struct MovementOverride {
    std::string_view key;
    std::optional<MovementDefinitionOverride> definition;
    std::optional<MovementObjectiveOverride> objective;
    std::optional<MovementGeneration> generation;
};
struct MovementRequestOverrides {
    // nullopt inherits selection; an explicit empty span disables all movements.
    std::optional<std::span<const std::string_view>> selection;
    std::span<const MovementOverride> overrides;
};
struct MovementRequestPolicy {
    bool selection, objective, generation;
};
struct MovementOrigins {
    ConfigurationOrigin definition, objective, generation;
};
struct ResolvedMovement {
    std::shared_ptr<const CatalogueMovement> entry;
    MovementOrigins origins;
};
struct MovementConfigurationProvenance {
    SourceRevision effective, catalogue, profile;
    std::optional<SourceRevision> request;
    ConfigurationOrigin selection{ConfigurationOrigin::profile};
};
struct MovementConfigurationStatistics {
    std::uint64_t work{};
    std::size_t selected{}, sharedEntries{}, changedEntries{};
    // New movement owner's bytes only. Inherited/shared storage and navigation
    // value/string/control allocations are separate, never counted as zero RSS.
    std::size_t residentBytes{}, peakBytes{}, quotaControlBytes{};
    bool sharedTable{};
};
struct NavigationResolutionLimits {
    std::size_t maximumStrategyKeyLength;
    MovementCatalogueLimits movements;
    std::size_t maximumFollowingCandidates{}, maximumFollowingBytes{};
};
struct FollowingConfigurationStatistics {
    std::uint64_t work{};
    std::size_t candidates{}, residentBytes{}, peakBytes{}, quotaControlBytes{};
    bool sharedTable{};
};
namespace navigation_detail {
struct MovementConfiguration;
struct FollowingConfiguration;
}
class NavigationConfigurationBuilder;
class NavigationConfiguration {
public:
    const NavigationSettings& values() const noexcept {
        return values_;
    }
    const NavigationOrigins& origins() const noexcept {
        return origins_;
    }
    const NavigationProvenance& provenance() const noexcept {
        return provenance_;
    }
    NavigationOverridePolicy requestPolicy() const noexcept {
        return requestPolicy_;
    }
    const std::optional<MovementRequestPolicy>& movementRequestPolicy() const noexcept {
        return movementPolicy_;
    }
    bool hasMovements() const noexcept {
        return bool(movements_);
    }
    std::span<const ResolvedMovement> movements() const noexcept;
    std::span<const MovementChoice> movementChoices() const noexcept;
    const std::optional<MovementConfigurationProvenance>& movementProvenance() const noexcept {
        return movementProvenance_;
    }
    MovementConfigurationStatistics movementStatistics() const noexcept {
        return movementStatistics_;
    }
    FollowingConfigurationStatistics followingStatistics() const noexcept {
        return followingStatistics_;
    }
    // Advanced sources already own their model selection. Preserve the
    // navigation revision and its immutable following table while omitting
    // movement selection and movement request policy from the builder input.
    // O(K) copying for K bytes of owned navigation keys, O(1) shared handles.
    NavigationConfiguration withoutMovementSelection() const {
        auto result = *this;
        result.movements_.reset();
        result.movementPolicy_.reset();
        result.movementProvenance_.reset();
        result.movementStatistics_ = {};
        return result;
    }

private:
    friend class NavigationConfigurationBuilder;
    NavigationConfiguration(NavigationSettings values,
                            NavigationOrigins origins,
                            NavigationProvenance provenance)
        : values_(std::move(values)), origins_(origins), provenance_(provenance) {}
    NavigationSettings values_;
    NavigationOrigins origins_;
    NavigationProvenance provenance_;
    NavigationOverridePolicy requestPolicy_{};
    std::optional<MovementRequestPolicy> movementPolicy_;
    std::shared_ptr<const navigation_detail::MovementConfiguration> movements_;
    std::optional<MovementConfigurationProvenance> movementProvenance_;
    MovementConfigurationStatistics movementStatistics_;
    std::shared_ptr<const navigation_detail::FollowingConfiguration> following_;
    FollowingConfigurationStatistics followingStatistics_;
};
enum class ConfigurationStatus {
    ready,
    invalidSettings,
    forbiddenOverride,
    keyLimit,
    allocationFailure,
    movement,
    resourcesRequired,
    collectionLimit,
    workLimit,
    memoryLimit,
    callbackFailure
};
struct NavigationConfigurationResult {
    ConfigurationStatus status;
    std::optional<NavigationConfiguration> configuration;
    MovementCatalogueStatus movementIssue{MovementCatalogueStatus::ready};
};
// Setup only: inputs borrowed through resolve, result owns all values/keys.
// Every supplied layer is validated, including values later overridden. Policy
// is required explicitly. No algorithm factory lookup, capability mutation, IO or live
// update; publish a new resolved revision for NEW attempts instead.
// Navigation-only: for strategy key length K, O(K) time/storage and O(1) sections.
// Movement resolution adds the table/lookup work documented at implementation.
// The key length cap
// bounds admitted characters, not allocator metadata/capacity or fixed control.
class NavigationConfigurationBuilder {
public:
    NavigationConfigurationBuilder& common(const NavigationSettings&, SourceRevision) noexcept;
    NavigationConfigurationBuilder& profile(const NavigationOverrides&, SourceRevision) noexcept;
    NavigationConfigurationBuilder& request(const NavigationOverrides&, SourceRevision) noexcept;
    NavigationConfigurationBuilder& requestPolicy(NavigationOverridePolicy) noexcept;
    // Reuse a resolved PROFILE. Request-derived snapshots cannot become a base;
    // do not chain authorities or retain a sequence of ancestor tables.
    // Exclusive with common/profile setters; an existing movement table is also
    // exclusive with another catalogue. Policies may be retained or restricted.
    NavigationConfigurationBuilder& base(const NavigationConfiguration&) noexcept;
    NavigationConfigurationBuilder&
    movements(const MovementCatalogue&,
              std::span<const std::string_view> selection,
              SourceRevision profileRevision,
              std::span<const MovementOverride> profileOverrides = {}) noexcept;
    NavigationConfigurationBuilder& movementRequest(const MovementRequestOverrides&,
                                                    SourceRevision) noexcept;
    NavigationConfigurationBuilder& movementRequestPolicy(MovementRequestPolicy) noexcept;
    // Legacy navigation-only entry point requires the resourceful overload for
    // movement/following inputs; no collection/quota bypass through this call.
    NavigationConfigurationResult resolve(SourceRevision,
                                          std::size_t maximumStrategyKeyLength) const noexcept;
    // Movement input collections/new live bytes use explicit quotas and work.
    // PMR outlives all strong/weak references; owner-thread as the catalogue.
    NavigationConfigurationResult resolve(SourceRevision,
                                          NavigationResolutionLimits,
                                          WorkBudget&,
                                          std::pmr::memory_resource&) const;

private:
    NavigationConfigurationResult
    resolveNavigation(SourceRevision,
                      std::size_t,
                      const NavigationResolutionLimits* = nullptr,
                      WorkBudget* = nullptr,
                      std::pmr::memory_resource* = nullptr) const noexcept;
    const NavigationSettings* common_{};
    const NavigationOverrides* profile_{};
    const NavigationOverrides* request_{};
    SourceRevision commonRevision_{};
    std::optional<SourceRevision> profileRevision_, requestRevision_;
    std::optional<NavigationOverridePolicy> policy_;
    const NavigationConfiguration* base_{};
    const MovementCatalogue* catalogue_{};
    std::span<const std::string_view> selection_;
    std::span<const MovementOverride> movementOverrides_;
    SourceRevision movementProfileRevision_{};
    const MovementRequestOverrides* movementRequest_{};
    std::optional<SourceRevision> movementRequestRevision_;
    std::optional<MovementRequestPolicy> movementPolicy_;
    mutable bool busy_{}, fault_{};
};
} // namespace rgn
