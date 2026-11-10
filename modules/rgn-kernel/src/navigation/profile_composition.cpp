// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/profile.h>
#include <rgn/support/quota_resource.h>
#include "../support/shared_resource_allocator.h"
#include "../motion/smoothing/detail/settings.h"
#include <limits>
#include <type_traits>

namespace rgn {
namespace navigation_detail {
struct ProfileComposition {
    explicit ProfileComposition(std::pmr::memory_resource& memory)
        : search(&memory), repair(&memory), passes(&memory) {}
    std::pmr::string search, repair;
    std::optional<SearchLimits> searchLimits;
    std::optional<NavigationIncrementalResources> repairLimits;
    SourceRevision repairRevision{};
    std::optional<SmoothingSettings> smoothing;
    std::optional<SteeringSettings> steering;
    std::optional<SteeringChoice> steeringChoice;
    std::optional<AvoidancePhaseSettings> steeringAvoidance;
    std::pmr::vector<std::pmr::string> passes;
    std::size_t keyBytes{};
};
}
struct NavigationProfileBuilder::CompositionScope {
    NavigationProfileBuilder& owner;
    ~CompositionScope() {
        owner.leaveComposition();
    }
};

NavigationProfileBuilder::NavigationProfileBuilder(NavigationConfigurationInput input,
                                                   SourceRevision profile,
                                                   SourceRevision effective,
                                                   NavigationCompositionLimits limits,
                                                   WorkBudget& work,
                                                   std::pmr::memory_resource& upstream) noexcept
    : input_(std::move(input)), profileRevision_(profile), effectiveRevision_(effective),
      compositionLimits_(limits), compositionWork_(&work) {
    busy_ = true;
    CompositionScope scope{*this};
    if (!chargeComposition())
        return;
    if (!limits.maximumBytes) {
        compositionStatus_ = ConfigurationStatus::memoryLimit;
        return;
    }
    try {
        compositionMemory_ = std::allocate_shared<QuotaResource>(
            std::pmr::polymorphic_allocator<QuotaResource>(&upstream),
            limits.maximumBytes,
            upstream);
        composition_ = std::allocate_shared<navigation_detail::ProfileComposition>(
            detail::SharedResourceAllocator<navigation_detail::ProfileComposition>(
                compositionMemory_),
            *compositionMemory_);
    } catch (const std::bad_alloc&) {
        compositionAllocationFailure();
    } catch (...) {
        compositionStatus_ = ConfigurationStatus::callbackFailure;
    }
}
bool NavigationProfileBuilder::enterComposition() noexcept {
    if (busy_) {
        fault_ = true;
        return false;
    }
    if (!input_ || compositionSealed_) {
        compositionStatus_ = ConfigurationStatus::invalidSettings;
        return false;
    }
    if (compositionStatus_ != ConfigurationStatus::ready)
        return false;
    busy_ = true;
    fault_ = false;
    return true;
}
void NavigationProfileBuilder::leaveComposition() noexcept {
    if (compositionStatus_ == ConfigurationStatus::ready) {
        if (fault_)
            compositionStatus_ = ConfigurationStatus::invalidSettings;
        else if (compositionWork_ && compositionWork_->exhausted())
            compositionStatus_ = ConfigurationStatus::workLimit;
        else if (compositionMemory_ && compositionMemory_->exhausted())
            compositionStatus_ = ConfigurationStatus::memoryLimit;
        else if (compositionMemory_ && compositionMemory_->allocationFailed())
            compositionStatus_ = ConfigurationStatus::allocationFailure;
    }
    busy_ = false;
}
bool NavigationProfileBuilder::chargeComposition(std::size_t count) noexcept {
    static_assert(std::numeric_limits<std::size_t>::digits <= 64);
    if (!compositionWork_ || !compositionWork_->consume(count)) {
        compositionStatus_ = ConfigurationStatus::workLimit;
        return false;
    }
    compositionWorkUsed_ += count;
    return true;
}
void NavigationProfileBuilder::compositionAllocationFailure() noexcept {
    compositionStatus_ = compositionMemory_ && compositionMemory_->exhausted()
                             ? ConfigurationStatus::memoryLimit
                             : ConfigurationStatus::allocationFailure;
}
bool NavigationProfileBuilder::routeKey(bool incremental, std::string_view value) noexcept {
    if (value.empty() || !value.data()) {
        compositionStatus_ = ConfigurationStatus::invalidSettings;
        return false;
    }
    auto& key = incremental ? composition_->repair : composition_->search;
    const auto remaining = composition_->keyBytes - key.size();
    if (value.size() > compositionLimits_.maximumKeyBytes - remaining) {
        compositionStatus_ = ConfigurationStatus::keyLimit;
        return false;
    }
    if (!chargeComposition() || !chargeComposition(value.size()))
        return false;
    try {
        // K new characters: O(K) charged replacement, one of two fixed roles.
        // Peak includes old+new capacities; allocator/callback/refcount costs
        // and externally retained input blocks are separate.
        key.assign(value);
        composition_->keyBytes = remaining + value.size();
        return true;
    } catch (const std::bad_alloc&) {
        compositionAllocationFailure();
    } catch (...) {
        compositionStatus_ = ConfigurationStatus::callbackFailure;
    }
    return false;
}
void NavigationProfileBuilder::selectSearch(std::string_view key, SearchLimits limits) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (routeKey(false, key))
        composition_->searchLimits = limits;
}
void NavigationProfileBuilder::selectRepair(std::string_view key,
                                            NavigationIncrementalResources limits,
                                            SourceRevision revision) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (routeKey(true, key)) {
        composition_->repairLimits = limits;
        composition_->repairRevision = revision;
    }
}
NavigationProfileBuilder::Routing NavigationProfileBuilder::routing() & noexcept {
    return Routing(*this);
}
NavigationProfileBuilder::Routing
NavigationProfileBuilder::Routing::search(std::string_view key, SearchLimits limits) noexcept {
    owner_.selectSearch(key, limits);
    return *this;
}
NavigationProfileBuilder::Routing NavigationProfileBuilder::Routing::repair(
    std::string_view key, NavigationIncrementalResources limits, SourceRevision revision) noexcept {
    owner_.selectRepair(key, limits, revision);
    return *this;
}
NavigationProfileBuilder& NavigationProfileBuilder::Routing::end() const noexcept {
    return owner_;
}

NavigationProfileBuilder::Steering
NavigationProfileBuilder::steering(const SteeringSettings& settings) & noexcept {
    static_assert(std::is_nothrow_copy_assignable_v<decltype(composition_->steering)>);
    if (enterComposition()) {
        CompositionScope scope{*this};
        if (composition_->steering)
            compositionStatus_ = ConfigurationStatus::invalidSettings;
        else if (chargeComposition())
            composition_->steering = settings;
    }
    return Steering(*this);
}
void NavigationProfileBuilder::selectSteeringChoice(const SteeringChoice& choice) noexcept {
    // variant's copy traits need not be noexcept even when both alternatives
    // only copy shared owners. Its copy can throw only from an alternative.
    static_assert(std::is_nothrow_copy_constructible_v<SteeringRecipe>
                  && std::is_nothrow_copy_assignable_v<SteeringRecipe>
                  && std::is_nothrow_copy_constructible_v<SteeringProgram>
                  && std::is_nothrow_copy_assignable_v<SteeringProgram>);
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (!composition_->steering)
        compositionStatus_ = ConfigurationStatus::invalidSettings;
    else if (chargeComposition()) {
        // Fixed settings/one shared handle: O(1) mutation and new retained space.
        // The PMR composition block includes the optional handle; K externally
        // owned recipe key bytes are shared, not recopied or charged as new keys.
        // Refcount, upstream allocation/retirement and callbacks are excluded
        // from this structural credit; reentry remains latched by CompositionScope.
        composition_->steeringChoice = choice;
    }
}
void NavigationProfileBuilder::selectSteeringAvoidance(AvoidancePhaseSettings settings) noexcept {
    static_assert(std::is_nothrow_copy_assignable_v<decltype(composition_->steeringAvoidance)>);
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (!composition_->steering)
        compositionStatus_ = ConfigurationStatus::invalidSettings;
    else if (chargeComposition())
        composition_->steeringAvoidance = settings;
}
NavigationProfileBuilder::Steering
NavigationProfileBuilder::Steering::recipe(const SteeringRecipe& recipe) noexcept {
    owner_.selectSteeringChoice(recipe);
    return *this;
}
NavigationProfileBuilder::Steering
NavigationProfileBuilder::Steering::program(const SteeringProgram& program) noexcept {
    owner_.selectSteeringChoice(program);
    return *this;
}
NavigationProfileBuilder::Steering
NavigationProfileBuilder::Steering::avoidance(AvoidancePhaseSettings settings) noexcept {
    owner_.selectSteeringAvoidance(settings);
    return *this;
}
NavigationProfileBuilder& NavigationProfileBuilder::Steering::end() const noexcept {
    return owner_;
}

NavigationProfileBuilder::Smoothing
NavigationProfileBuilder::smoothing(const SmoothingSettings& settings) & noexcept {
    if (enterComposition()) {
        CompositionScope scope{*this};
        if (composition_->smoothing || !settings.strategy.empty() || !settings.chain.empty())
            compositionStatus_ = ConfigurationStatus::invalidSettings;
        else if (chargeComposition())
            composition_->smoothing = smoothing_detail::copySmoothingParameters(settings);
    }
    return Smoothing(*this);
}
void NavigationProfileBuilder::appendSmoothing(std::string_view key) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (!composition_->smoothing || key.empty() || !key.data()) {
        compositionStatus_ = ConfigurationStatus::invalidSettings;
        return;
    }
    auto& passes = composition_->passes;
    if (passes.size() >= compositionLimits_.maximumPasses
        || passes.size() >= composition_->smoothing->maximumPasses) {
        compositionStatus_ = ConfigurationStatus::collectionLimit;
        return;
    }
    if (key.size() > compositionLimits_.maximumKeyBytes - composition_->keyBytes) {
        compositionStatus_ = ConfigurationStatus::keyLimit;
        return;
    }
    if (!chargeComposition() || !chargeComposition(key.size()))
        return;
    if (passes.size() == passes.capacity() && !chargeComposition(passes.size()))
        return;
    try {
        // K appended characters, P passes: amortized O(K+P) setup; growth charges
        // existing element moves before relocation. PMR accounts transient
        // capacities/keys/control. No factory, physics, IO or implicit retry.
        passes.emplace_back(key);
        composition_->keyBytes += key.size();
    } catch (const std::bad_alloc&) {
        compositionAllocationFailure();
    } catch (...) {
        compositionStatus_ = ConfigurationStatus::callbackFailure;
    }
}
NavigationProfileBuilder::Smoothing
NavigationProfileBuilder::Smoothing::then(std::string_view key) noexcept {
    owner_.appendSmoothing(key);
    return *this;
}
NavigationProfileBuilder& NavigationProfileBuilder::Smoothing::end() const noexcept {
    return owner_;
}
NavigationCompositionStatistics NavigationProfileBuilder::compositionStatistics() const noexcept {
    return {compositionWorkUsed_,
            composition_ ? composition_->keyBytes : 0,
            composition_ ? composition_->passes.size() : 0,
            compositionMemory_ ? compositionMemory_->resident() : 0,
            compositionMemory_ ? compositionMemory_->peak() : 0,
            compositionMemory_ ? sizeof(QuotaResource) : 0};
}

NavigationProfileBuilder::CompositionPreparation
NavigationProfileBuilder::prepareComposition(NavigationResolutionLimits limits,
                                             WorkBudget& work,
                                             std::pmr::memory_resource& memory) const noexcept {
    const auto failed = [](ConfigurationStatus status) {
        return CompositionPreparation{{status, {}}, {}};
    };
    if (!profileRevision_.identity || !profileRevision_.revision || !effectiveRevision_.identity
        || !effectiveRevision_.revision)
        return failed(ConfigurationStatus::invalidSettings);
    try {
        const auto charge = [&](std::size_t count = 1) {
            if (!work.consume(count))
                throw ConfigurationStatus::workLimit;
        };
        const auto copied = [&](const std::pmr::string& source) {
            charge();
            charge(source.size());
            return std::string(source);
        };
        // K key characters, P passes: O(K+P+1) charged standard adaptation, then
        // the SAME native layer resolver. Standard capacities/publication and
        // callback/model costs are not composition-PMR bytes or a RSS claim.
        // Fixed steering values/one recipe handle add O(1) copies; no current
        // observation or physical authority is retained by these setup blocks.
        charge();
        NavigationOverrides changes;
        if (composition_->searchLimits) {
            changes.strategy = copied(composition_->search);
            changes.search = *composition_->searchLimits;
        }
        if (composition_->smoothing) {
            changes.smoothing = smoothing_detail::copySmoothingParameters(*composition_->smoothing);
            charge(composition_->passes.size());
            changes.smoothing->chain.reserve(composition_->passes.size());
            for (const auto& key : composition_->passes)
                changes.smoothing->chain.push_back(copied(key));
        }
        if (composition_->steering) {
            charge();
            changes.steering = composition_->steering;
        }
        if (composition_->steeringChoice) {
            charge();
            changes.steeringChoice = composition_->steeringChoice;
        }
        if (composition_->steeringAvoidance) {
            charge();
            changes.steeringAvoidance = composition_->steeringAvoidance;
        }
        std::optional<NavigationRepairSettings> repair;
        if (composition_->repairLimits)
            repair = NavigationRepairSettings{copied(composition_->repair),
                                              *composition_->repairLimits,
                                              composition_->repairRevision};
        auto result = input_->resolveProfile(
            std::move(changes), profileRevision_, effectiveRevision_, limits, work, memory);
        return {std::move(result), std::move(repair)};
    } catch (ConfigurationStatus status) {
        return failed(status);
    } catch (const std::bad_alloc&) {
        return failed(ConfigurationStatus::allocationFailure);
    } catch (...) {
        return failed(ConfigurationStatus::callbackFailure);
    }
}
} // namespace rgn
