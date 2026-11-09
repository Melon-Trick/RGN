// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/profile.h>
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
} // namespace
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
        std::optional<NavigationConfiguration> incremental;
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
            incremental = std::move(resolved.configuration);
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
