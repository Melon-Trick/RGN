// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include <rgn/planning/search.h>
#include <string>

namespace rgn {
struct NavigationSettings {
    std::string strategy;
    SearchLimits search;
    MovementChecks checks;
    MovementSequenceLimits sequence;
    MovementExecutionSettings execution;
    std::size_t maximumPathBytes;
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
};
struct NavigationOverridePolicy {bool strategy,search,checks,sequence,execution,path;};
enum class ConfigurationOrigin { common,profile,request };
struct NavigationOrigins {ConfigurationOrigin strategy,search,checks,sequence,execution,path;};
struct NavigationProvenance {
    SourceRevision effective,common;
    std::optional<SourceRevision> profile,request;
};
class NavigationConfigurationBuilder;
class NavigationConfiguration {
public:
    const NavigationSettings& values()const noexcept{return values_;}
    const NavigationOrigins& origins()const noexcept{return origins_;}
    const NavigationProvenance& provenance()const noexcept{return provenance_;}
private:
    friend class NavigationConfigurationBuilder;
    NavigationConfiguration(NavigationSettings values,NavigationOrigins origins,NavigationProvenance provenance)
        :values_(std::move(values)),origins_(origins),provenance_(provenance){}
    NavigationSettings values_;NavigationOrigins origins_;NavigationProvenance provenance_;
};
enum class ConfigurationStatus { ready,invalidSettings,forbiddenOverride,keyLimit,allocationFailure };
struct NavigationConfigurationResult {ConfigurationStatus status;std::optional<NavigationConfiguration> configuration;};
// Setup only: inputs borrowed through resolve, result owns all values/keys.
// Every supplied layer is validated, including values later overridden. Policy
// is required explicitly. No registry lookup, capability mutation, IO or live
// update; publish a new resolved revision for NEW attempts instead.
// For key length K, O(K) time/storage plus O(1) typed sections. Key length cap
// bounds admitted characters, not allocator metadata/capacity or fixed control.
class NavigationConfigurationBuilder {
public:
    NavigationConfigurationBuilder& common(const NavigationSettings&,SourceRevision)noexcept;
    NavigationConfigurationBuilder& profile(const NavigationOverrides&,SourceRevision)noexcept;
    NavigationConfigurationBuilder& request(const NavigationOverrides&,SourceRevision)noexcept;
    NavigationConfigurationBuilder& requestPolicy(NavigationOverridePolicy)noexcept;
    NavigationConfigurationResult resolve(SourceRevision,std::size_t maximumStrategyKeyLength)const noexcept;
private:
    const NavigationSettings* common_{};const NavigationOverrides* profile_{};const NavigationOverrides* request_{};
    SourceRevision commonRevision_{};std::optional<SourceRevision> profileRevision_,requestRevision_;
    std::optional<NavigationOverridePolicy> policy_;
};
} // namespace rgn
