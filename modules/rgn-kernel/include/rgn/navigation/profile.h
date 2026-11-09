// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/configuration.h>

namespace rgn {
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
struct NavigationProfileBuild;
// Pure, transferable configuration values. No active body, observation, query,
// registry or execution authority. Each configuration retains its own revision.
// Immutable shared tables require their upstream to outlive every copy.
struct NavigationProfile {
    NavigationConfiguration configuration;
    // Only an enabled repair allocates its immutable snapshot. Copies share it.
    // Standard snapshot/control allocations are outside PMR table counters.
    std::shared_ptr<const NavigationConfiguration> repair;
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
// Owned assembly over the existing resolver, not a second resolution engine.
// Setters capture resolved values, including temporaries; no input spans remain
// without their configuration/table owner. Standard value/string copies are
// outside the existing movement/following PMR counters. This does not yet capture
// unresolved common/profile/request inputs under an aggregate byte quota.
// Serialized setup, non-reentrant. Each build uses the caller's explicit grant;
// no registry lookup, world access, authority, IO, retry or automatic renewal.
class NavigationProfileBuilder {
public:
    NavigationProfileBuilder() = default;
    NavigationProfileBuilder(const NavigationProfileBuilder&) = delete;
    NavigationProfileBuilder& operator=(const NavigationProfileBuilder&) = delete;
    NavigationProfileBuilder& configuration(NavigationConfiguration) noexcept;
    NavigationProfileBuilder& repair(NavigationRepairSettings) noexcept;
    // Limits apply to repair derivation; the captured static snapshot retains
    // its original resolution contract. No grant/limit is retained after build.
    [[nodiscard]] NavigationProfileBuild
    build(NavigationResolutionLimits, WorkBudget&, std::pmr::memory_resource&) const noexcept;

private:
    std::optional<NavigationConfiguration> configuration_;
    std::optional<NavigationRepairSettings> repair_;
    mutable bool busy_{}, fault_{};
};
} // namespace rgn
