// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/domain.h>
#include <rgn/navigation/execution.h>
#include <rgn/motion/steering.h>
#include <rgn/motion/steering_program.h>
#include <rgn/motion/smoothing.h>
#include <rgn/navigation/path_following.h>
#include <rgn/planning/search.h>
#include <rgn/planning/movement_route.h>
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
    bool useSteeringProgram{};
};
enum class NavigationPartialMode {
    disabled,
    disconnected,
    missingData,
    either
};
struct NavigationPartialSettings {
    NavigationPartialMode mode{NavigationPartialMode::disabled};
    std::shared_ptr<const MovementModel> hold;
    double holdDuration{}, minimumProgress{};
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
    // Whole immutable recipe/program choice. Copies share inherited payloads;
    // every upstream outlives the last configuration/binding. Absence inherits
    // in overrides, never an implicit clear or permission to replace an axis.
    std::optional<SteeringChoice> steeringChoice{};
    NavigationRoutingDomains routingDomains{NavigationRoutingDomains::groundAndVolume};
    std::optional<MovementRouteSelection> routePreference{};
    std::optional<NavigationPartialSettings> partialRoute{};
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
    // Whole immutable recipe/program choice, with one permission and origin.
    // Absence inherits; a value replaces the entire choice, never its physics.
    std::optional<SteeringChoice> steeringChoice{};
    // A profile can narrow the common set. Request overrides cannot change it.
    std::optional<NavigationRoutingDomains> routingDomains{};
    std::optional<MovementRouteSelection> routePreference{};
    std::optional<NavigationPartialSettings> partialRoute{};
};
struct NavigationOverridePolicy {
    bool strategy, search, checks, sequence, execution, path;
    bool incremental{}, steering{}, smoothing{}, following{};
    bool steeringAvoidance{};
    bool steeringChoice{};
    bool routePreference{};
    bool partialRoute{};
    // Fixed section inclusion: O(1) time/stack, no allocation or lookup.
    // Permission alone does not certify values, capabilities or physical safety.
    [[nodiscard]] bool permits(NavigationOverridePolicy requested) const noexcept;
    [[nodiscard]] bool permits(const NavigationOverrides& requested) const noexcept;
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
    std::optional<ConfigurationOrigin> steeringChoice{};
    ConfigurationOrigin routingDomains{ConfigurationOrigin::common};
    std::optional<ConfigurationOrigin> routePreference{};
    std::optional<ConfigurationOrigin> partialRoute{};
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
struct ResolvedMovementLookup {
    SearchSourceStatus status;
    const CatalogueMovement* entry{};
};
[[nodiscard]] SearchSourceStatus checkDistinctMovementChoice(std::span<const MovementChoice>,
                                                             const MovementChoice&,
                                                             WorkBudget&) noexcept;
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
struct ConfigurationInput;
}
class NavigationConfigurationBuilder;
class NavigationConfiguration {
    // Builder-only mutable draft; no handle escapes until all steps complete.
    struct State {
        State(NavigationSettings settings,
              NavigationOrigins sourceOrigins,
              NavigationProvenance sourceProvenance,
              std::pmr::memory_resource& resource)
            : values(std::move(settings)), origins(sourceOrigins), provenance(sourceProvenance),
              upstream(&resource) {}
        NavigationSettings values;
        NavigationOrigins origins;
        NavigationProvenance provenance;
        NavigationOverridePolicy requestPolicy{};
        std::optional<MovementRequestPolicy> movementPolicy;
        std::shared_ptr<const navigation_detail::MovementConfiguration> movements;
        std::optional<MovementConfigurationProvenance> movementProvenance;
        MovementConfigurationStatistics movementStatistics;
        std::shared_ptr<const navigation_detail::FollowingConfiguration> following;
        FollowingConfigurationStatistics followingStatistics;
        std::pmr::memory_resource* upstream;
    };

public:
    // O(1) acquisitions, no allocation or key/pass copy. Final release includes
    // destruction of the last state's values/tables and allocator/model costs.
    NavigationConfiguration(const NavigationConfiguration&) noexcept = default;
    NavigationConfiguration& operator=(const NavigationConfiguration& other) noexcept {
        auto previous = other.data_;
        data_.swap(previous);
        return *this;
    }
    // Move also shares: moved-from views remain usable, never a null snapshot.
    NavigationConfiguration(NavigationConfiguration&& other) noexcept : data_(other.data_) {}
    NavigationConfiguration& operator=(NavigationConfiguration&& other) noexcept {
        return operator=(static_cast<const NavigationConfiguration&>(other));
    }
    const NavigationSettings& values() const noexcept {
        return data_->values;
    }
    const NavigationOrigins& origins() const noexcept {
        return data_->origins;
    }
    const NavigationProvenance& provenance() const noexcept {
        return data_->provenance;
    }
    NavigationOverridePolicy requestPolicy() const noexcept {
        return data_->requestPolicy;
    }
    const std::optional<MovementRequestPolicy>& movementRequestPolicy() const noexcept {
        return data_->movementPolicy;
    }
    bool hasMovements() const noexcept {
        return bool(data_->movements);
    }
    bool sharesMovementSelection(const NavigationConfiguration& other) const noexcept {
        return data_->movements == other.data_->movements;
    }
    std::span<const ResolvedMovement> movements() const noexcept;
    // The returned entry borrows this configuration.
    [[nodiscard]] ResolvedMovementLookup findMovement(std::string_view, WorkBudget&) const noexcept;
    std::span<const MovementChoice> movementChoices() const noexcept;
    const std::optional<MovementConfigurationProvenance>& movementProvenance() const noexcept {
        return data_->movementProvenance;
    }
    MovementConfigurationStatistics movementStatistics() const noexcept {
        return data_->movementStatistics;
    }
    FollowingConfigurationStatistics followingStatistics() const noexcept {
        return data_->followingStatistics;
    }
    // Explicit projection, not copy-on-write: O(S) owned settings copy and one
    // state/control allocation on the same durable upstream, O(1) table handles.
    // Does not retain its parent or the omitted movement table.
    NavigationConfiguration withoutMovementSelection() const {
        auto state = std::allocate_shared<State>(
            std::pmr::polymorphic_allocator<State>(data_->upstream), *data_);
        state->movements.reset();
        state->movementPolicy.reset();
        state->movementProvenance.reset();
        state->movementStatistics = {};
        return NavigationConfiguration(std::move(state));
    }

private:
    friend class NavigationConfigurationBuilder;
    explicit NavigationConfiguration(std::shared_ptr<const State> data) noexcept
        : data_(std::move(data)) {}
    std::shared_ptr<const State> data_;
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
enum class NavigationCaptureMemory {
    wholeCapture,
    copiedInputs
};
// Aggregate limits across all supplied layers. Existing catalogue/base/recipe/
// model owners are shared. copiedInputs charges fixed storage separately.
struct NavigationCaptureLimits {
    std::size_t maximumKeyBytes, maximumPasses, maximumWeights, maximumMovementItems,
        maximumDurations, maximumBytes;
    NavigationCaptureMemory memory{NavigationCaptureMemory::wholeCapture};
};
struct NavigationCaptureStatistics {
    std::uint64_t work{};
    std::size_t keyBytes{}, passes{}, weights{}, movementItems{}, durations{};
    std::size_t residentBytes{}, peakBytes{}, quotaControlBytes{};
    // Fixed capture object, excluding allocator metadata. Zero in wholeCapture.
    std::size_t captureControlBytes{};
};
class NavigationConfigurationInput;
struct NavigationConfigurationCapture;
// Setup only: unresolved inputs borrowed through resolve; base captures its
// immutable snapshot. Result owns/shares all values/keys. Every resourceful
// snapshot retains an upstream allocation even when no tables are configured.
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
    // All borrowed inputs must remain valid/unchanged through capture. This
    // freezes data only: permissions, revisions and model validity are resolved
    // later. Captured inputs retain their upstream, not a work grant.
    NavigationConfigurationCapture
    capture(NavigationCaptureLimits, WorkBudget&, std::pmr::memory_resource&) const noexcept;

private:
    friend class NavigationConfigurationInput;
    struct Draft {
        ConfigurationStatus status;
        std::shared_ptr<NavigationConfiguration::State> data;
        MovementCatalogueStatus movementIssue{MovementCatalogueStatus::ready};
    };
    static NavigationConfigurationResult publish(Draft) noexcept;
    Draft resolveNavigation(SourceRevision,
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
    std::optional<NavigationConfiguration> base_;
    const MovementCatalogue* catalogue_{};
    std::span<const std::string_view> selection_;
    std::span<const MovementOverride> movementOverrides_;
    SourceRevision movementProfileRevision_{};
    const MovementRequestOverrides* movementRequest_{};
    std::optional<SourceRevision> movementRequestRevision_;
    std::optional<MovementRequestPolicy> movementPolicy_;
    mutable bool busy_{}, fault_{};
};

// Immutable, transferable input composition. Copies share all captured data.
// Upstreams and shared host extensions outlive the last copy. A moved-from
// input rejects resolve. No registry, live body/world, grant or authority retained.
class NavigationConfigurationInput {
public:
    NavigationConfigurationResult resolve(SourceRevision,
                                          NavigationResolutionLimits,
                                          WorkBudget&,
                                          std::pmr::memory_resource&) const noexcept;

private:
    friend class NavigationConfigurationBuilder;
    friend class NavigationProfileBuilder;
    NavigationConfigurationResult resolveProfile(NavigationOverrides,
                                                 SourceRevision profile,
                                                 SourceRevision effective,
                                                 NavigationResolutionLimits,
                                                 WorkBudget&,
                                                 std::pmr::memory_resource&) const noexcept;
    NavigationConfigurationResult resolveLayers(NavigationOverrides*,
                                                SourceRevision profile,
                                                SourceRevision effective,
                                                NavigationResolutionLimits,
                                                WorkBudget&,
                                                std::pmr::memory_resource&) const noexcept;
    explicit NavigationConfigurationInput(
        std::shared_ptr<const navigation_detail::ConfigurationInput> data) noexcept
        : data_(std::move(data)) {}
    std::shared_ptr<const navigation_detail::ConfigurationInput> data_;
};
struct NavigationConfigurationCapture {
    ConfigurationStatus status;
    std::optional<NavigationConfigurationInput> input;
    NavigationCaptureStatistics statistics;
};
} // namespace rgn
