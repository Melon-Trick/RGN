// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/configuration.h>

namespace rgn {
class QuotaResource;
struct NavigationRepairSettings {
    std::string strategy;
    NavigationIncrementalResources resources;
    SourceRevision revision;
};
// Borrowed key is consumed synchronously by request, never retained.
struct NavigationRepairOverride {
    std::string_view strategy;
    NavigationIncrementalResources resources;
};
struct NavigationRepairRequest {
    SourceRevision revision;
    std::optional<NavigationRepairOverride> settings;
};
struct NavigationProfileRequest {
    const NavigationOverrides& configuration;
    SourceRevision revision;
    std::optional<NavigationRepairRequest> repair{};
    const MovementRequestOverrides* movements{};
};
// New published PMR table payload only, excluding inherited blocks, recipe,
// standard value allocations, upstream metadata and quota controllers.
// Zero on failure means no published tables, never zero temporary memory/work.
struct NavigationProfileMemory {
    std::size_t movementResidentBytes{}, movementPeakBytes{};
    std::size_t followingResidentBytes{}, followingPeakBytes{};
};
// External selection lineage; distinct from the internal request used to derive
// the repair snapshot. Revision identifies the chosen repair declaration.
struct NavigationRepairProvenance {
    ConfigurationOrigin origin;
    SourceRevision revision;
};
struct NavigationProfileBuild;
// Pure, transferable configuration values. No active body, observation, query,
// registry or execution authority. Each configuration retains its own revision.
// Immutable shared tables require their upstream to outlive every copy.
struct NavigationProfile {
    NavigationConfiguration configuration;
    // The snapshot itself shares its state; no second wrapper/control owner.
    std::optional<NavigationConfiguration> repair;
    // Absent for manually assembled legacy values with unknown selection lineage.
    std::optional<NavigationRepairProvenance> repairProvenance{};
    // Explicit caller rights, distinct from grants needed to derive repair
    // snapshots internally. Absence preserves the configuration's legacy policy.
    std::optional<NavigationOverridePolicy> externalRequestPolicy{};
    // Authorization preflight only; no revisions, validation or capability check.
    [[nodiscard]] bool permitsRequest(NavigationOverridePolicy) const noexcept;
    // Pure preflight of source lineage, presence and freshness of revisions.
    // This is not permission, geometry or movement admission.
    [[nodiscard]] bool validRequestRevisions(SourceRevision,
                                             std::optional<SourceRevision>) const noexcept;
    // Inputs/profile remain unchanged through this synchronous operation.
    // Both snapshots derive from configuration, never from another request.
    // No borrowed input survives return. Work/upstream use caller ownership;
    // distinct calls isolate their state, with appropriate upstream synchronization.
    [[nodiscard]] NavigationProfileBuild request(const NavigationProfileRequest&,
                                                 NavigationResolutionLimits,
                                                 WorkBudget&,
                                                 std::pmr::memory_resource&) const noexcept;
};
struct NavigationProfileBuild {
    ConfigurationStatus status;
    std::optional<NavigationProfile> profile;
    MovementCatalogueStatus movementIssue{MovementCatalogueStatus::ready};
    NavigationProfileMemory memory{};
};
struct NavigationCompositionLimits {
    std::size_t maximumKeyBytes, maximumPasses, maximumBytes;
    // Zero disables new weight capture; inherited following is unchanged.
    std::size_t maximumFollowingWeights{};
};
struct NavigationCompositionStatistics {
    std::uint64_t work{};
    std::size_t keyBytes{}, passes{}, residentBytes{}, peakBytes{}, quotaControlBytes{};
    std::size_t followingWeights{};
};
namespace navigation_detail {
struct ProfileComposition;
}
// Owned assembly over the existing resolver, not a second resolution engine.
// Legacy setters capture resolved snapshots. Composition accepts a captured
// common input and owns new routing/smoothing keys under explicit setup quotas.
// Standard adaptation/publication and inherited blocks remain outside setup
// PMR counters; no aggregate whole-profile memory bound is implied.
// Serialized setup, non-reentrant. Each build uses the caller's explicit grant;
// no registry lookup, world access, authority, IO, retry or automatic renewal.
class NavigationProfileBuilder {
public:
    // Borrowed proxies: their parent builder outlives every use. Keys are copied
    // at each setter, not retained in these proxies. end returns the same owner.
    class Routing {
    public:
        Routing domains(NavigationRoutingDomains) noexcept;
        Routing preference(MovementRouteSelection) noexcept;
        Routing partialRoute(NavigationPartialSettings) noexcept;
        Routing search(std::string_view, SearchLimits) noexcept;
        Routing
            commonRepair(std::string_view, NavigationIncrementalResources, SourceRevision) noexcept;
        Routing repair(std::string_view, NavigationIncrementalResources, SourceRevision) noexcept;
        NavigationProfileBuilder& end() const noexcept;

    private:
        friend class NavigationProfileBuilder;
        explicit Routing(NavigationProfileBuilder& owner) noexcept : owner_(owner) {}
        NavigationProfileBuilder& owner_;
    };
    class Smoothing {
    public:
        Smoothing then(std::string_view) noexcept;
        Smoothing mode(SmoothingMode = SmoothingMode::optimal) noexcept;
        NavigationProfileBuilder& end() const noexcept;

    private:
        friend class NavigationProfileBuilder;
        explicit Smoothing(NavigationProfileBuilder& owner) noexcept : owner_(owner) {}
        NavigationProfileBuilder& owner_;
    };
    class Steering {
    public:
        Steering recipe(const SteeringRecipe&) noexcept;
        Steering program(const SteeringProgram&) noexcept;
        Steering avoidance(AvoidancePhaseSettings) noexcept;
        NavigationProfileBuilder& end() const noexcept;

    private:
        friend class NavigationProfileBuilder;
        explicit Steering(NavigationProfileBuilder& owner) noexcept : owner_(owner) {}
        NavigationProfileBuilder& owner_;
    };
    class Following {
    public:
        Following linear(std::string_view) noexcept;
        Following useSteeringProgram() noexcept;
        Following weights(std::span<const double>) noexcept;
        Following axes(PathSteeringAxes) noexcept;
        Following adaptive(AdaptiveFollowingSettings) noexcept;
        // Existing guide bridge cap only, not a global replan policy.
        Following guideRecovery(std::size_t maximumPhases) noexcept;
        NavigationProfileBuilder& end() const noexcept;

    private:
        friend class NavigationProfileBuilder;
        explicit Following(NavigationProfileBuilder& owner) noexcept : owner_(owner) {}
        NavigationProfileBuilder& owner_;
    };
    class Execution {
    public:
        Execution recovery(NavigationRecoverySettings) noexcept;
        NavigationProfileBuilder& end() const noexcept;

    private:
        friend class NavigationProfileBuilder;
        explicit Execution(NavigationProfileBuilder& owner) noexcept : owner_(owner) {}
        NavigationProfileBuilder& owner_;
    };
    NavigationProfileBuilder() = default;
    // Input contains common and optionally the SAME profile revision (catalogue/
    // selection allowed). Subchains must be disjoint from captured profile
    // sections. Base/request roles remain invalid. Setup work/upstream outlive the
    // first build; only upstream outlives retained setup bytes. This mode seals
    // on its first build attempt. No published profile retains the setup grant.
    NavigationProfileBuilder(NavigationConfigurationInput,
                             SourceRevision profile,
                             SourceRevision effective,
                             NavigationCompositionLimits,
                             WorkBudget&,
                             std::pmr::memory_resource&) noexcept;
    NavigationProfileBuilder(const NavigationProfileBuilder&) = delete;
    NavigationProfileBuilder& operator=(const NavigationProfileBuilder&) = delete;
    // One preset per captured build. Explicit sections must be disjoint.
    NavigationProfileBuilder& preset(NavigationPreset) noexcept;
    NavigationProfileBuilder& configuration(NavigationConfiguration) noexcept;
    NavigationProfileBuilder& externalRequestPolicy(NavigationOverridePolicy) noexcept;
    // Whole declarations: profile overrides common; absence inherits. Both are
    // validated even when one is overridden. These do not grant request rights.
    NavigationProfileBuilder& commonRepair(NavigationRepairSettings) noexcept;
    NavigationProfileBuilder& repair(NavigationRepairSettings) noexcept;
    Routing routing() & noexcept;
    Routing routing() && = delete;
    // Parameters have no strategy/chain; then owns the ordered selection.
    Smoothing smoothing(const SmoothingSettings&) & noexcept;
    Smoothing smoothing(const SmoothingSettings&) && = delete;
    // Copies settings and shares a prebuilt recipe/program choice. No observation
    // view or execution is retained. All inherited upstreams outlive all owners.
    Steering steering(const SteeringSettings&) & noexcept;
    Steering steering(const SteeringSettings&) && = delete;
    // Parameters have an empty strategy. Keys/weights/axes are copied by the
    // subchain; following remains one whole native resolver section.
    Following following(const PathFollowingSettings&, std::size_t maximumPolicyBytes) & noexcept;
    Following following(const PathFollowingSettings&, std::size_t) && = delete;
    // Whole execution section, including its optional recovery policy. Copies
    // values only; never creates an authority, observes a body or replans.
    Execution execution(const MovementExecutionSettings&) & noexcept;
    Execution execution(const MovementExecutionSettings&) && = delete;
    NavigationCompositionStatistics compositionStatistics() const noexcept;
    // Latched setup failure only; ready does not promise a valid final build.
    [[nodiscard]] ConfigurationStatus status() const noexcept {
        return compositionStatus_;
    }
    // Legacy snapshots keep their original resolution contract. Composition
    // resolves input and repair under the same work/table limits. A published
    // profile retains neither work grant.
    [[nodiscard]] NavigationProfileBuild
    build(NavigationResolutionLimits, WorkBudget&, std::pmr::memory_resource&) const noexcept;

private:
    struct CompositionScope;
    struct CompositionPreparation {
        NavigationConfigurationResult resolved;
        std::optional<NavigationRepairSettings> repair, commonRepair;
    };
    bool enterComposition() noexcept;
    void leaveComposition() noexcept;
    bool chargeComposition(std::size_t = 1) noexcept;
    void compositionAllocationFailure() noexcept;
    bool compositionKey(std::pmr::string&, std::string_view, bool allowEmpty = false) noexcept;
    void selectFollowingStrategy(std::string_view) noexcept;
    void selectFollowingProgram() noexcept;
    void selectRecovery(NavigationRecoverySettings) noexcept;
    void selectFollowingWeights(std::span<const double>) noexcept;
    void selectFollowingAxes(PathSteeringAxes) noexcept;
    void selectGuideRecovery(std::size_t) noexcept;
    void selectAdaptiveFollowing(AdaptiveFollowingSettings) noexcept;
    void selectSearch(std::string_view, SearchLimits) noexcept;
    void selectDomains(NavigationRoutingDomains) noexcept;
    void selectRoutePreference(MovementRouteSelection) noexcept;
    void selectPartialRoute(NavigationPartialSettings) noexcept;
    NavigationProfileBuilder& setRepair(NavigationRepairSettings, bool common) noexcept;
    void selectRepair(std::string_view,
                      NavigationIncrementalResources,
                      SourceRevision,
                      bool common = false) noexcept;
    void appendSmoothing(std::string_view) noexcept;
    void selectSteeringChoice(const SteeringChoice&) noexcept;
    void selectSteeringAvoidance(AvoidancePhaseSettings) noexcept;
    CompositionPreparation prepareComposition(NavigationResolutionLimits,
                                              WorkBudget&,
                                              std::pmr::memory_resource&) const noexcept;
    std::optional<NavigationConfiguration> configuration_;
    std::optional<NavigationOverridePolicy> externalRequestPolicy_;
    std::optional<NavigationRepairSettings> repair_, commonRepair_;
    std::optional<NavigationConfigurationInput> input_;
    std::optional<NavigationPreset> preset_;
    SourceRevision profileRevision_{}, effectiveRevision_{};
    NavigationCompositionLimits compositionLimits_{};
    WorkBudget* compositionWork_{};
    std::shared_ptr<QuotaResource> compositionMemory_;
    std::shared_ptr<navigation_detail::ProfileComposition> composition_;
    std::uint64_t compositionWorkUsed_{};
    ConfigurationStatus compositionStatus_{ConfigurationStatus::ready};
    mutable bool compositionSealed_{};
    mutable bool busy_{}, fault_{};
};
} // namespace rgn
