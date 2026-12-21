// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/profile.h>
#include <rgn/support/quota_resource.h>
#include <rgn/support/shared_resource_allocator.h>
#include "../motion/smoothing/detail/settings.h"
#include <limits>
#include <array>
#include <type_traits>

namespace rgn {
namespace navigation_detail {
struct FollowingComposition {
    FollowingComposition(const PathFollowingSettings& parameters,
                         std::size_t policyBytes,
                         std::pmr::memory_resource& memory)
        : settings{parameters, {}, policyBytes, {}}, strategy(&memory),
          axes{std::pmr::string(&memory), std::pmr::string(&memory), std::pmr::string(&memory)},
          weights(&memory) {}
    NavigationFollowingSettings settings;
    std::pmr::string strategy;
    std::array<std::pmr::string, 3> axes;
    std::pmr::vector<double> weights;
    bool linearSpecified{}, weightsSpecified{}, axesSpecified{};
};
struct ProfileComposition {
    explicit ProfileComposition(std::pmr::memory_resource& memory)
        : search(&memory), repair(&memory), commonRepair(&memory), passes(&memory) {}
    std::pmr::string search, repair, commonRepair;
    std::optional<SearchLimits> searchLimits;
    std::optional<NavigationRoutingDomains> routingDomains;
    std::optional<MovementRouteSelection> routePreference;
    std::optional<NavigationPartialSettings> partialRoute;
    std::optional<NavigationIncrementalResources> repairLimits, commonRepairLimits;
    SourceRevision repairRevision{}, commonRepairRevision{};
    std::optional<SmoothingSettings> smoothing;
    std::optional<SteeringSettings> steering;
    std::optional<MovementExecutionSettings> execution;
    std::optional<SteeringChoice> steeringChoice;
    std::optional<AvoidancePhaseSettings> steeringAvoidance;
    std::shared_ptr<FollowingComposition> following;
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
            SharedResourceAllocator<navigation_detail::ProfileComposition>(compositionMemory_),
            *compositionMemory_);
    } catch (const std::bad_alloc&) {
        compositionAllocationFailure();
    } catch (...) {
        compositionStatus_ = ConfigurationStatus::callbackFailure;
    }
}
NavigationProfileBuilder& NavigationProfileBuilder::preset(NavigationPreset value) noexcept {
    if (enterComposition()) {
        CompositionScope scope{*this};
        if (preset_)
            compositionStatus_ = ConfigurationStatus::invalidSettings;
        else if (chargeComposition())
            preset_ = value;
    }
    return *this;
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
bool NavigationProfileBuilder::compositionKey(std::pmr::string& key,
                                              std::string_view value,
                                              bool allowEmpty) noexcept {
    if ((!allowEmpty && value.empty()) || (!value.empty() && !value.data())) {
        compositionStatus_ = ConfigurationStatus::invalidSettings;
        return false;
    }
    const auto remaining = composition_->keyBytes - key.size();
    if (value.size() > compositionLimits_.maximumKeyBytes - remaining) {
        compositionStatus_ = ConfigurationStatus::keyLimit;
        return false;
    }
    if (!chargeComposition() || !chargeComposition(value.size()))
        return false;
    try {
        // K new characters: O(K) charged replacement of a fixed key role.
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
void NavigationProfileBuilder::selectDomains(NavigationRoutingDomains domains) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (!validRoutingDomains(domains))
        compositionStatus_ = ConfigurationStatus::invalidSettings;
    else if (chargeComposition())
        composition_->routingDomains = domains;
}
void NavigationProfileBuilder::selectSearch(std::string_view key, SearchLimits limits) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (compositionKey(composition_->search, key))
        composition_->searchLimits = limits;
}
void NavigationProfileBuilder::selectRoutePreference(MovementRouteSelection route) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (!validMovementRouteSelection(route))
        compositionStatus_ = ConfigurationStatus::invalidSettings;
    else if (chargeComposition())
        composition_->routePreference = std::move(route);
}
void NavigationProfileBuilder::selectPartialRoute(NavigationPartialSettings settings) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (chargeComposition())
        composition_->partialRoute = std::move(settings);
}
void NavigationProfileBuilder::selectRepair(std::string_view key,
                                            NavigationIncrementalResources limits,
                                            SourceRevision revision,
                                            bool common) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (compositionKey(common ? composition_->commonRepair : composition_->repair, key)) {
        (common ? composition_->commonRepairLimits : composition_->repairLimits) = limits;
        (common ? composition_->commonRepairRevision : composition_->repairRevision) = revision;
    }
}
NavigationProfileBuilder::Routing NavigationProfileBuilder::routing() & noexcept {
    return Routing(*this);
}
NavigationProfileBuilder::Routing
NavigationProfileBuilder::Routing::domains(NavigationRoutingDomains value) noexcept {
    owner_.selectDomains(value);
    return *this;
}
NavigationProfileBuilder::Routing
NavigationProfileBuilder::Routing::search(std::string_view key, SearchLimits limits) noexcept {
    owner_.selectSearch(key, limits);
    return *this;
}
NavigationProfileBuilder::Routing NavigationProfileBuilder::Routing::commonRepair(
    std::string_view key, NavigationIncrementalResources limits, SourceRevision revision) noexcept {
    owner_.selectRepair(key, limits, revision, true);
    return *this;
}
NavigationProfileBuilder::Routing
NavigationProfileBuilder::Routing::preference(MovementRouteSelection route) noexcept {
    owner_.selectRoutePreference(std::move(route));
    return *this;
}
NavigationProfileBuilder::Routing
NavigationProfileBuilder::Routing::partialRoute(NavigationPartialSettings settings) noexcept {
    owner_.selectPartialRoute(std::move(settings));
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

NavigationProfileBuilder::Execution
NavigationProfileBuilder::execution(const MovementExecutionSettings& settings) & noexcept {
    static_assert(std::is_nothrow_copy_assignable_v<decltype(composition_->execution)>);
    if (enterComposition()) {
        CompositionScope scope{*this};
        if (composition_->execution)
            compositionStatus_ = ConfigurationStatus::invalidSettings;
        else if (chargeComposition())
            composition_->execution = settings;
    }
    return Execution(*this);
}
void NavigationProfileBuilder::selectRecovery(NavigationRecoverySettings settings) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (!composition_->execution)
        compositionStatus_ = ConfigurationStatus::invalidSettings;
    else if (chargeComposition())
        composition_->execution->recovery = settings;
}
NavigationProfileBuilder::Execution
NavigationProfileBuilder::Execution::recovery(NavigationRecoverySettings settings) noexcept {
    owner_.selectRecovery(settings);
    return *this;
}
NavigationProfileBuilder& NavigationProfileBuilder::Execution::end() const noexcept {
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
NavigationProfileBuilder::Smoothing
NavigationProfileBuilder::Smoothing::mode(SmoothingMode value) noexcept {
    switch (value) {
        case SmoothingMode::optimal:
            return then(smoothingAlgorithms::adaptiveOptimal);
        case SmoothingMode::comfortable:
            return then(smoothingAlgorithms::adaptiveComfort);
        case SmoothingMode::balanced:
            return then(smoothingAlgorithms::adaptiveBalanced);
    }
    return then({});
}
NavigationProfileBuilder& NavigationProfileBuilder::Smoothing::end() const noexcept {
    return owner_;
}
NavigationProfileBuilder::Following
NavigationProfileBuilder::following(const PathFollowingSettings& settings,
                                    std::size_t maximumPolicyBytes) & noexcept {
    if (enterComposition()) {
        CompositionScope scope{*this};
        if (composition_->following || !settings.strategy.empty())
            compositionStatus_ = ConfigurationStatus::invalidSettings;
        else if (chargeComposition()) {
            try {
                // One selected family block, not inline key/vector shells in
                // every profile. All new control/payload uses the existing PMR.
                composition_->following =
                    std::allocate_shared<navigation_detail::FollowingComposition>(
                        SharedResourceAllocator<navigation_detail::FollowingComposition>(
                            compositionMemory_),
                        settings,
                        maximumPolicyBytes,
                        *compositionMemory_);
            } catch (const std::bad_alloc&) {
                compositionAllocationFailure();
            } catch (...) {
                compositionStatus_ = ConfigurationStatus::callbackFailure;
            }
        }
    }
    return Following(*this);
}
void NavigationProfileBuilder::selectFollowingStrategy(std::string_view key) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (!composition_->following || composition_->following->linearSpecified
        || composition_->following->settings.useSteeringProgram)
        compositionStatus_ = ConfigurationStatus::invalidSettings;
    else if (compositionKey(composition_->following->strategy, key))
        composition_->following->linearSpecified = true;
}
void NavigationProfileBuilder::selectFollowingProgram() noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (!composition_->following || composition_->following->linearSpecified
        || composition_->following->settings.useSteeringProgram)
        compositionStatus_ = ConfigurationStatus::invalidSettings;
    else if (chargeComposition())
        composition_->following->settings.useSteeringProgram = true;
}
void NavigationProfileBuilder::selectFollowingWeights(std::span<const double> weights) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (!composition_->following || composition_->following->weightsSpecified) {
        compositionStatus_ = ConfigurationStatus::invalidSettings;
        return;
    }
    if (weights.size() > compositionLimits_.maximumFollowingWeights) {
        compositionStatus_ = ConfigurationStatus::collectionLimit;
        return;
    }
    if (!chargeComposition() || !chargeComposition(weights.size()))
        return;
    try {
        auto& selected = *composition_->following;
        // W input weights: O(W) copy/time and retained PMR payload once.
        // Shape/order validation and output-table publication remain in the
        // existing native resolver; allocator/retirement costs are separate.
        selected.weights.assign(weights.begin(), weights.end());
        selected.settings.weights = selected.weights;
        selected.weightsSpecified = true;
    } catch (const std::bad_alloc&) {
        compositionAllocationFailure();
    } catch (...) {
        compositionStatus_ = ConfigurationStatus::callbackFailure;
    }
}
void NavigationProfileBuilder::selectFollowingAxes(PathSteeringAxes axes) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (!composition_->following || composition_->following->axesSpecified) {
        compositionStatus_ = ConfigurationStatus::invalidSettings;
        return;
    }
    auto& selected = *composition_->following;
    const std::array<std::string_view, 3> keys{axes.radial, axes.tangential, axes.facing};
    for (std::size_t index = 0; index < keys.size(); ++index)
        if (!compositionKey(selected.axes[index], keys[index], true))
            return;
    axes.radial = selected.axes[0];
    axes.tangential = selected.axes[1];
    axes.facing = selected.axes[2];
    selected.settings.oriented = axes;
    selected.axesSpecified = true;
}
void NavigationProfileBuilder::selectGuideRecovery(std::size_t maximumPhases) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (!composition_->following)
        compositionStatus_ = ConfigurationStatus::invalidSettings;
    else if (chargeComposition())
        composition_->following->settings.selection.maximumRecoveryPhases = maximumPhases;
}
void NavigationProfileBuilder::selectAdaptiveFollowing(
    AdaptiveFollowingSettings settings) noexcept {
    if (!enterComposition())
        return;
    CompositionScope scope{*this};
    if (!composition_->following || composition_->following->settings.selection.adaptive)
        compositionStatus_ = ConfigurationStatus::invalidSettings;
    else if (chargeComposition())
        composition_->following->settings.selection.adaptive = settings;
}
NavigationProfileBuilder::Following
NavigationProfileBuilder::Following::linear(std::string_view key) noexcept {
    owner_.selectFollowingStrategy(key);
    return *this;
}
NavigationProfileBuilder::Following
NavigationProfileBuilder::Following::useSteeringProgram() noexcept {
    owner_.selectFollowingProgram();
    return *this;
}
NavigationProfileBuilder::Following
NavigationProfileBuilder::Following::weights(std::span<const double> values) noexcept {
    owner_.selectFollowingWeights(values);
    return *this;
}
NavigationProfileBuilder::Following
NavigationProfileBuilder::Following::axes(PathSteeringAxes axes) noexcept {
    owner_.selectFollowingAxes(axes);
    return *this;
}
NavigationProfileBuilder::Following
NavigationProfileBuilder::Following::adaptive(AdaptiveFollowingSettings settings) noexcept {
    owner_.selectAdaptiveFollowing(settings);
    return *this;
}
NavigationProfileBuilder::Following
NavigationProfileBuilder::Following::guideRecovery(std::size_t maximumPhases) noexcept {
    owner_.selectGuideRecovery(maximumPhases);
    return *this;
}
NavigationProfileBuilder& NavigationProfileBuilder::Following::end() const noexcept {
    return owner_;
}

NavigationCompositionStatistics NavigationProfileBuilder::compositionStatistics() const noexcept {
    return {compositionWorkUsed_,
            composition_ ? composition_->keyBytes : 0,
            composition_ ? composition_->passes.size() : 0,
            compositionMemory_ ? compositionMemory_->resident() : 0,
            compositionMemory_ ? compositionMemory_->peak() : 0,
            compositionMemory_ ? sizeof(QuotaResource) : 0,
            composition_ && composition_->following ? composition_->following->weights.size() : 0};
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
        // Following weight/axis views and fixed steering/recipe handles add
        // O(1) binding; following's linear key uses the charged key adapter. No current
        // observation or physical authority is retained by these setup blocks.
        charge();
        NavigationOverrides changes;
        changes.routingDomains = composition_->routingDomains;
        changes.routePreference = composition_->routePreference;
        changes.partialRoute = composition_->partialRoute;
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
        if (composition_->execution) {
            charge();
            changes.execution = composition_->execution;
        }
        if (composition_->steeringChoice) {
            charge();
            changes.steeringChoice = composition_->steeringChoice;
        }
        if (composition_->steeringAvoidance) {
            charge();
            changes.steeringAvoidance = composition_->steeringAvoidance;
        }
        if (composition_->following) {
            charge();
            const auto& following = *composition_->following;
            changes.following = following.settings;
            if (following.linearSpecified)
                changes.following->selection.strategy = copied(following.strategy);
            // Axis/weight views borrow this pinned setup block only through
            // synchronous resolveLayers. Its native resolver copies/validates
            // their payload under the same terminal grant and output limits.
        }
        std::optional<NavigationRepairSettings> repair;
        if (composition_->repairLimits)
            repair = NavigationRepairSettings{copied(composition_->repair),
                                              *composition_->repairLimits,
                                              composition_->repairRevision};
        std::optional<NavigationRepairSettings> commonRepair;
        if (composition_->commonRepairLimits)
            commonRepair = NavigationRepairSettings{copied(composition_->commonRepair),
                                                    *composition_->commonRepairLimits,
                                                    composition_->commonRepairRevision};
        auto result = input_->resolveLayers(&changes,
                                            preset_ ? &*preset_ : nullptr,
                                            profileRevision_,
                                            effectiveRevision_,
                                            limits,
                                            work,
                                            memory);
        return {std::move(result), std::move(repair), std::move(commonRepair)};
    } catch (ConfigurationStatus status) {
        return failed(status);
    } catch (const std::bad_alloc&) {
        return failed(ConfigurationStatus::allocationFailure);
    } catch (...) {
        return failed(ConfigurationStatus::callbackFailure);
    }
}
} // namespace rgn
