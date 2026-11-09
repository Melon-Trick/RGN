// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/configuration.h>

namespace rgn {
struct NavigationRepairSettings {
    std::string strategy;
    NavigationIncrementalResources resources;
    SourceRevision revision;
};
// Pure, transferable configuration values. No active body, observation, query,
// registry or execution authority. Each configuration retains its own revision.
// Immutable shared tables require their upstream to outlive every copy.
struct NavigationProfile {
    NavigationConfiguration configuration;
    std::optional<NavigationConfiguration> repair;
};
struct NavigationProfileBuild {
    ConfigurationStatus status;
    std::optional<NavigationProfile> profile;
    MovementCatalogueStatus movementIssue{MovementCatalogueStatus::ready};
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
