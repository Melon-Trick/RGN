// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/profile.h>
#include <algorithm>
#include <new>
#include <type_traits>

namespace rgn {
namespace {
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};
bool valid(SourceRevision value) noexcept {
    return value.identity && value.revision;
}
// For two sequential resolutions with first payload r1 still live, the
// maximum new-table residency is r1+r2 and the peak is max(p1,r1+p2).
// O(1) time/stack. Check subtraction/addition before computing, not after
// unsigned wrap. Existing shared blocks/control metadata are excluded.
bool combine(std::size_t firstResident,
             std::size_t firstPeak,
             std::size_t secondResident,
             std::size_t secondPeak,
             std::size_t limit,
             std::size_t& resident,
             std::size_t& peak) noexcept {
    if (firstResident > limit || firstPeak > limit || secondResident > limit - firstResident
        || secondPeak > limit - firstResident)
        return false;
    resident = firstResident + secondResident;
    peak = std::max(firstPeak, firstResident + secondPeak);
    return true;
}
} // namespace
bool NavigationProfile::permitsRequest(NavigationOverridePolicy requested) const noexcept {
    return externalRequestPolicy.value_or(configuration.requestPolicy()).permits(requested);
}
bool NavigationProfile::validRequestRevisions(
    SourceRevision revision, std::optional<SourceRevision> repairRevision) const noexcept {
    const auto fresh = [&](SourceRevision value) {
        return valid(value) && value != configuration.provenance().effective
               && (!repair || value != repair->provenance().effective);
    };
    return valid(configuration.provenance().effective) && !configuration.provenance().request
           && (!configuration.movementProvenance() || !configuration.movementProvenance()->request)
           && fresh(revision) && bool(repairRevision) == bool(repair)
           && (!repairRevision || (fresh(*repairRevision) && *repairRevision != revision))
           && (!repair || (valid(repair->provenance().effective) && repair->values().incremental));
}
NavigationProfileBuild
NavigationProfile::request(const NavigationProfileRequest& input,
                           NavigationResolutionLimits limits,
                           WorkBudget& work,
                           std::pmr::memory_resource& memory) const noexcept {
    if (!validRequestRevisions(input.revision,
                               input.repair ? std::optional{input.repair->revision} : std::nullopt)
        || input.configuration.incremental)
        return {ConfigurationStatus::invalidSettings, {}};
    // Check external rights before any settings copy, allocation or model callback.
    // Internal strategy/incremental grants remain available only to derive repair.
    if (externalRequestPolicy
        && (!externalRequestPolicy->permits(input.configuration)
            || (input.repair && input.repair->settings && !externalRequestPolicy->incremental)))
        return {ConfigurationStatus::forbiddenOverride, {}};
    if (!work.consume(1))
        return {ConfigurationStatus::workLimit, {}};
    try {
        auto changes = input.configuration;
        const auto resolve = [&](SourceRevision revision, NavigationResolutionLimits resources) {
            auto builder =
                NavigationConfigurationBuilder().base(configuration).request(changes, revision);
            if (input.movements)
                builder.movementRequest(*input.movements, revision);
            return builder.resolve(revision, resources, work, memory);
        };
        // M inherited movements, F following key/weight units, S owned settings:
        // O(M+F+S) for each unchanged-table resolution. Changed movement tables
        // add the existing resolver's indexed lookup/sort/copy costs twice.
        // Outputs retain at most the two bounded new table payloads plus O(S)
        // standard copies and O(1) handles. No ancestor request, shared scratch
        // upstream, implicit grant, query or execution authority is retained.
        auto ordinary = resolve(input.revision, limits);
        if (!ordinary.configuration)
            return {ordinary.status, {}, ordinary.movementIssue};
        const auto firstMovement = ordinary.configuration->movementStatistics();
        const auto firstFollowing = ordinary.configuration->followingStatistics();
        NavigationProfileMemory totals{firstMovement.residentBytes,
                                       firstMovement.peakBytes,
                                       firstFollowing.residentBytes,
                                       firstFollowing.peakBytes};
        std::optional<NavigationConfiguration> incremental;
        if (input.repair) {
            const auto choice = input.repair->settings.value_or(
                NavigationRepairOverride{repair->values().strategy, *repair->values().incremental});
            if (choice.strategy.size() > limits.maximumStrategyKeyLength)
                return {ConfigurationStatus::keyLimit, {}};
            changes.strategy = std::string(choice.strategy);
            changes.incremental = choice.resources;
            auto remaining = limits;
            if (firstMovement.residentBytes > limits.movements.maximumBytes)
                return {ConfigurationStatus::movement, {}, MovementCatalogueStatus::memoryLimit};
            if (firstFollowing.residentBytes > limits.maximumFollowingBytes)
                return {ConfigurationStatus::memoryLimit, {}};
            remaining.movements.maximumBytes -= firstMovement.residentBytes;
            remaining.maximumFollowingBytes -= firstFollowing.residentBytes;
            auto next = resolve(input.repair->revision, remaining);
            if (!next.configuration)
                return {next.status, {}, next.movementIssue};
            const auto secondMovement = next.configuration->movementStatistics();
            const auto secondFollowing = next.configuration->followingStatistics();
            if (!combine(firstMovement.residentBytes,
                         firstMovement.peakBytes,
                         secondMovement.residentBytes,
                         secondMovement.peakBytes,
                         limits.movements.maximumBytes,
                         totals.movementResidentBytes,
                         totals.movementPeakBytes))
                return {ConfigurationStatus::movement, {}, MovementCatalogueStatus::memoryLimit};
            if (!combine(firstFollowing.residentBytes,
                         firstFollowing.peakBytes,
                         secondFollowing.residentBytes,
                         secondFollowing.peakBytes,
                         limits.maximumFollowingBytes,
                         totals.followingResidentBytes,
                         totals.followingPeakBytes))
                return {ConfigurationStatus::memoryLimit, {}};
            incremental = std::move(next.configuration);
        }
        auto provenance = repairProvenance;
        if (input.repair && input.repair->settings)
            provenance =
                NavigationRepairProvenance{ConfigurationOrigin::request, input.repair->revision};
        return {ConfigurationStatus::ready,
                NavigationProfile{std::move(*ordinary.configuration),
                                  std::move(incremental),
                                  provenance,
                                  externalRequestPolicy},
                MovementCatalogueStatus::ready,
                totals};
    } catch (const std::bad_alloc&) {
        return {ConfigurationStatus::allocationFailure, {}};
    } catch (...) {
        return {ConfigurationStatus::callbackFailure, {}};
    }
}
NavigationProfileBuilder&
NavigationProfileBuilder::configuration(NavigationConfiguration value) noexcept {
    static_assert(std::is_nothrow_move_assignable_v<decltype(configuration_)>);
    if (busy_) {
        fault_ = true;
        return *this;
    }
    if (input_) {
        compositionStatus_ = ConfigurationStatus::invalidSettings;
        return *this;
    }
    busy_ = true;
    Leave leave{busy_};
    configuration_ = std::move(value);
    return *this;
}
NavigationProfileBuilder&
NavigationProfileBuilder::externalRequestPolicy(NavigationOverridePolicy value) noexcept {
    if (busy_) {
        fault_ = true;
        return *this;
    }
    if (compositionSealed_) {
        compositionStatus_ = ConfigurationStatus::invalidSettings;
        return *this;
    }
    externalRequestPolicy_ = value;
    return *this;
}
NavigationProfileBuilder&
NavigationProfileBuilder::repair(NavigationRepairSettings value) noexcept {
    return setRepair(std::move(value), false);
}
NavigationProfileBuilder&
NavigationProfileBuilder::commonRepair(NavigationRepairSettings value) noexcept {
    return setRepair(std::move(value), true);
}
NavigationProfileBuilder& NavigationProfileBuilder::setRepair(NavigationRepairSettings value,
                                                              bool common) noexcept {
    static_assert(std::is_nothrow_move_assignable_v<decltype(repair_)>);
    if (busy_) {
        fault_ = true;
        return *this;
    }
    if (input_) {
        compositionStatus_ = ConfigurationStatus::invalidSettings;
        return *this;
    }
    (common ? commonRepair_ : repair_) = std::move(value);
    return *this;
}
NavigationProfileBuild
NavigationProfileBuilder::build(NavigationResolutionLimits limits,
                                WorkBudget& work,
                                std::pmr::memory_resource& memory) const noexcept {
    if (busy_) {
        fault_ = true;
        return {ConfigurationStatus::invalidSettings, {}};
    }
    busy_ = true;
    Leave leave{busy_};
    fault_ = false;
    const auto* configuration = configuration_ ? &*configuration_ : nullptr;
    const auto* repair = repair_ ? &*repair_ : nullptr;
    const auto* commonRepair = commonRepair_ ? &*commonRepair_ : nullptr;
    std::optional<CompositionPreparation> preparation;
    if (input_) {
        if (compositionSealed_)
            return {ConfigurationStatus::invalidSettings, {}};
        compositionSealed_ = true;
    }
    if (compositionStatus_ != ConfigurationStatus::ready)
        return {compositionStatus_, {}};
    if (input_) {
        if (configuration_ || repair_ || commonRepair_)
            return {ConfigurationStatus::invalidSettings, {}};
        if (!compositionWork_ || compositionWork_->exhausted())
            return {ConfigurationStatus::workLimit, {}};
        preparation = prepareComposition(limits, work, memory);
        if (fault_)
            return {ConfigurationStatus::invalidSettings, {}};
        if (!preparation->resolved.configuration)
            return {preparation->resolved.status, {}, preparation->resolved.movementIssue};
        configuration = &*preparation->resolved.configuration;
        repair = preparation->repair ? &*preparation->repair : nullptr;
        commonRepair = preparation->commonRepair ? &*preparation->commonRepair : nullptr;
    }
    if (!configuration || !valid(configuration->provenance().effective)
        || configuration->provenance().request
        || (configuration->movementProvenance() && configuration->movementProvenance()->request)
        || (repair
            && (!valid(repair->revision)
                || repair->revision == configuration->provenance().effective)))
        return {ConfigurationStatus::invalidSettings, {}};
    if (!work.consume(1))
        return {ConfigurationStatus::workLimit, {}};
    // Two fixed repair roles. The common declaration is checked even when a
    // profile replaces it: O(Kc) charged examination, O(1) temporary memory.
    // Existing composition capture/selected snapshot copying and allocations
    // retain their own costs; no registry lookup or physical validation here.
    if (commonRepair) {
        if (commonRepair->strategy.size() > limits.maximumStrategyKeyLength)
            return {ConfigurationStatus::keyLimit, {}};
        if (!work.consume(commonRepair->strategy.size()))
            return {ConfigurationStatus::workLimit, {}};
        if (commonRepair->strategy.empty() || !valid(commonRepair->revision)
            || commonRepair->revision == configuration->provenance().effective)
            return {ConfigurationStatus::invalidSettings, {}};
    }
    const auto origin = repair ? ConfigurationOrigin::profile : ConfigurationOrigin::common;
    if (!repair)
        repair = commonRepair;
    try {
        // M inherited movements, F following units, S standard settings:
        // O(M+F+S) repair and O(S) new standard values, O(1) shared handles.
        // A composed root first resolves its input (costs documented there).
        // Its new table residency reduces the second allowance, with the SAME
        // combine calculation as requests. Legacy roots are already retained
        // inputs, excluded from new bytes. Metadata/callback costs are separate.
        NavigationProfileMemory totals{};
        if (preparation) {
            const auto movement = configuration->movementStatistics();
            const auto following = configuration->followingStatistics();
            totals = {movement.residentBytes,
                      movement.peakBytes,
                      following.residentBytes,
                      following.peakBytes};
        }
        std::optional<NavigationConfiguration> incremental;
        if (repair) {
            auto remaining = limits;
            if (totals.movementResidentBytes > limits.movements.maximumBytes)
                return {ConfigurationStatus::movement, {}, MovementCatalogueStatus::memoryLimit};
            if (totals.followingResidentBytes > limits.maximumFollowingBytes)
                return {ConfigurationStatus::memoryLimit, {}};
            remaining.movements.maximumBytes -= totals.movementResidentBytes;
            remaining.maximumFollowingBytes -= totals.followingResidentBytes;
            NavigationOverrides changes;
            changes.strategy = repair->strategy;
            changes.incremental = repair->resources;
            auto resolved = NavigationConfigurationBuilder()
                                .base(*configuration)
                                .request(changes, repair->revision)
                                .resolve(repair->revision, remaining, work, memory);
            if (fault_)
                return {ConfigurationStatus::invalidSettings, {}};
            if (!resolved.configuration)
                return {resolved.status, {}, resolved.movementIssue};
            const auto movement = resolved.configuration->movementStatistics();
            const auto following = resolved.configuration->followingStatistics();
            if (!combine(totals.movementResidentBytes,
                         totals.movementPeakBytes,
                         movement.residentBytes,
                         movement.peakBytes,
                         limits.movements.maximumBytes,
                         totals.movementResidentBytes,
                         totals.movementPeakBytes))
                return {ConfigurationStatus::movement, {}, MovementCatalogueStatus::memoryLimit};
            if (!combine(totals.followingResidentBytes,
                         totals.followingPeakBytes,
                         following.residentBytes,
                         following.peakBytes,
                         limits.maximumFollowingBytes,
                         totals.followingResidentBytes,
                         totals.followingPeakBytes))
                return {ConfigurationStatus::memoryLimit, {}};
            incremental = std::move(resolved.configuration);
        }
        if (fault_)
            return {ConfigurationStatus::invalidSettings, {}};
        return {ConfigurationStatus::ready,
                NavigationProfile{
                    *configuration,
                    std::move(incremental),
                    repair ? std::optional{NavigationRepairProvenance{origin, repair->revision}}
                           : std::nullopt,
                    externalRequestPolicy_},
                MovementCatalogueStatus::ready,
                totals};
    } catch (const std::bad_alloc&) {
        return {ConfigurationStatus::allocationFailure, {}};
    } catch (...) {
        return {ConfigurationStatus::callbackFailure, {}};
    }
}

} // namespace rgn
