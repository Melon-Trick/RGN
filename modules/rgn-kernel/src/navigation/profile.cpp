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
        std::shared_ptr<const NavigationConfiguration> incremental;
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
            incremental =
                std::make_shared<const NavigationConfiguration>(std::move(*next.configuration));
        }
        return {ConfigurationStatus::ready,
                NavigationProfile{std::move(*ordinary.configuration), std::move(incremental)},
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
    configuration_ = std::move(value);
    return *this;
}
NavigationProfileBuilder&
NavigationProfileBuilder::repair(NavigationRepairSettings value) noexcept {
    static_assert(std::is_nothrow_move_assignable_v<decltype(repair_)>);
    if (busy_) {
        fault_ = true;
        return *this;
    }
    repair_ = std::move(value);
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
    if (!configuration_ || !valid(configuration_->provenance().effective)
        || configuration_->provenance().request
        || (configuration_->movementProvenance() && configuration_->movementProvenance()->request)
        || (repair_
            && (!valid(repair_->revision)
                || repair_->revision == configuration_->provenance().effective)))
        return {ConfigurationStatus::invalidSettings, {}};
    if (!work.consume(1))
        return {ConfigurationStatus::workLimit, {}};
    try {
        // For M inherited movements, F following key/weight units and S standard
        // navigation key bytes/entries: O(M + F + S) time for repair, O(S) new
        // standard value storage and O(1) shared table handles. Static-only
        // assembly copies O(S) values and O(1) handles. Existing resolver checks,
        // model revision callbacks and allocator/control overhead are separate;
        // no table payload is cloned. Standard copies are not PMR byte counters.
        std::shared_ptr<const NavigationConfiguration> incremental;
        if (repair_) {
            NavigationOverrides changes;
            changes.strategy = repair_->strategy;
            changes.incremental = repair_->resources;
            auto resolved = NavigationConfigurationBuilder()
                                .base(*configuration_)
                                .request(changes, repair_->revision)
                                .resolve(repair_->revision, limits, work, memory);
            if (fault_)
                return {ConfigurationStatus::invalidSettings, {}};
            if (!resolved.configuration)
                return {resolved.status, {}, resolved.movementIssue};
            incremental =
                std::make_shared<const NavigationConfiguration>(std::move(*resolved.configuration));
        }
        if (fault_)
            return {ConfigurationStatus::invalidSettings, {}};
        return {ConfigurationStatus::ready,
                NavigationProfile{*configuration_, std::move(incremental)}};
    } catch (const std::bad_alloc&) {
        return {ConfigurationStatus::allocationFailure, {}};
    } catch (...) {
        return {ConfigurationStatus::callbackFailure, {}};
    }
}
} // namespace rgn
