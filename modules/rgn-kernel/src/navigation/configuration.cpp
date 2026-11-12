// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/configuration.h>
#include "detail/oriented_following.h"
#include "detail/phase_avoidance.h"
#include <cmath>
#include <rgn/support/quota_resource.h>
#include <rgn/support/shared_resource_allocator.h>
#include <vector>

namespace rgn {
bool NavigationOverridePolicy::permits(NavigationOverridePolicy requested) const noexcept {
    return (!requested.strategy || strategy) && (!requested.search || search)
           && (!requested.checks || checks) && (!requested.sequence || sequence)
           && (!requested.execution || execution) && (!requested.path || path)
           && (!requested.incremental || incremental) && (!requested.steering || steering)
           && (!requested.smoothing || smoothing) && (!requested.following || following)
           && (!requested.steeringAvoidance || steeringAvoidance)
           && (!requested.steeringChoice || steeringChoice);
}
bool NavigationOverridePolicy::permits(const NavigationOverrides& requested) const noexcept {
    return !requested.routingDomains
           && permits(NavigationOverridePolicy{bool(requested.strategy),
                                               bool(requested.search),
                                               bool(requested.checks),
                                               bool(requested.sequence),
                                               bool(requested.execution),
                                               bool(requested.maximumPathBytes),
                                               bool(requested.incremental),
                                               bool(requested.steering),
                                               bool(requested.smoothing),
                                               bool(requested.following),
                                               bool(requested.steeringAvoidance),
                                               bool(requested.steeringChoice)});
}
namespace navigation_detail {
struct FollowingConfiguration {
    explicit FollowingConfiguration(std::pmr::memory_resource& memory)
        : weights(&memory), keys(&memory) {}
    std::pmr::vector<double> weights;
    std::pmr::string keys;
};
}
namespace {
struct FollowingFailure {
    ConfigurationStatus status;
};
void requireFollowing(bool value, ConfigurationStatus status) {
    if (!value)
        throw FollowingFailure{status};
}
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};

bool nonnegative(double value) {
    return std::isfinite(value) && value >= 0;
}
bool valid(const MovementChecks& checks) {
    return nonnegative(checks.positionTolerance) && nonnegative(checks.velocityTolerance);
}
bool valid(const MovementExecutionSettings& settings) {
    return nonnegative(settings.positionTolerance) && nonnegative(settings.velocityTolerance)
           && nonnegative(settings.timeTolerance) && std::isfinite(settings.maximumStep)
           && settings.maximumStep > 0 && (!settings.recovery || settings.recovery->valid());
}
// Six fixed axes: O(1) size/shape checks and stack storage; no key copy or
// registry lookup. Recipe construction owns/charges its immutable payload.
// shared_ptr control operations and other sections' work/storage are separate.
bool valid(const SteeringRecipe& recipe) {
    const auto axes = recipe.axes();
    return axes.radial || axes.tangential || axes.linear || axes.normal || axes.facing || axes.drive
           || axes.normalVelocity;
}
bool steeringKeysFit(const SteeringRecipe& recipe, std::size_t maximum) {
    const auto axes = recipe.axes();
    for (const auto key :
         {axes.radial, axes.tangential, axes.linear, axes.normal, axes.facing, axes.drive}) {
        if (key && key->size() > maximum)
            return false;
    }
    return true;
}
bool valid(const SteeringChoice& choice) {
    if (const auto* recipe = std::get_if<SteeringRecipe>(&choice))
        return valid(*recipe);
    const auto* program = std::get_if<SteeringProgram>(&choice);
    return program && program->statistics().choices != 0;
}
bool steeringKeysFit(const SteeringChoice& choice, std::size_t maximum) {
    if (const auto* recipe = std::get_if<SteeringRecipe>(&choice))
        return steeringKeysFit(*recipe, maximum);
    const auto* program = std::get_if<SteeringProgram>(&choice);
    // Immutable aggregate established on acquisition: O(1) preflight, no walk
    // of C inherited recipes before a grant. Their own publication is charged.
    return program && program->statistics().maximumKeyBytes <= maximum;
}
bool valid(const NavigationOverrides& values, std::size_t maximum) {
    return (!values.strategy || (!values.strategy->empty() && values.strategy->size() <= maximum))
           && (!values.routingDomains || validRoutingDomains(*values.routingDomains))
           && (!values.checks || valid(*values.checks))
           && (!values.execution || valid(*values.execution))
           && (!values.steering || validSteeringSettings(*values.steering))
           && (!values.steeringChoice || valid(*values.steeringChoice))
           && (!values.steeringAvoidance
               || navigation_detail::validPhaseAvoidance(*values.steeringAvoidance))
           && (!values.smoothing
               || (validSmoothingSettings(*values.smoothing)
                   && smoothingKeysFit(*values.smoothing, maximum)));
}
bool keyLimit(const NavigationOverrides* layer, std::size_t maximum) {
    return layer
           && ((layer->strategy && layer->strategy->size() > maximum)
               || (layer->smoothing && !smoothingKeysFit(*layer->smoothing, maximum))
               || (layer->steeringChoice && !steeringKeysFit(*layer->steeringChoice, maximum)));
}
void apply(NavigationSettings& values,
           NavigationOrigins& origins,
           const NavigationOverrides& patch,
           ConfigurationOrigin origin) {
    if (patch.strategy) {
        values.strategy = *patch.strategy;
        origins.strategy = origin;
    }
    if (patch.search) {
        values.search = *patch.search;
        origins.search = origin;
    }
    if (patch.checks) {
        values.checks = *patch.checks;
        origins.checks = origin;
    }
    if (patch.sequence) {
        values.sequence = *patch.sequence;
        origins.sequence = origin;
    }
    if (patch.execution) {
        values.execution = *patch.execution;
        origins.execution = origin;
    }
    if (patch.maximumPathBytes) {
        values.maximumPathBytes = *patch.maximumPathBytes;
        origins.path = origin;
    }
    if (patch.incremental) {
        values.incremental = *patch.incremental;
        origins.incremental = origin;
    }
    if (patch.steering) {
        values.steering = *patch.steering;
        origins.steering = origin;
    }
    if (patch.smoothing) {
        values.smoothing = *patch.smoothing;
        origins.smoothing = origin;
    }
    if (patch.following) {
        values.following = *patch.following;
        origins.following = origin;
    }
    if (patch.steeringAvoidance) {
        values.steeringAvoidance = *patch.steeringAvoidance;
        origins.steeringAvoidance = origin;
    }
    if (patch.steeringChoice) {
        values.steeringChoice = *patch.steeringChoice;
        origins.steeringChoice = origin;
    }
    if (patch.routingDomains) {
        values.routingDomains = *patch.routingDomains;
        origins.routingDomains = origin;
    }
}
}
NavigationConfigurationBuilder& NavigationConfigurationBuilder::common(const NavigationSettings& v,
                                                                       SourceRevision r) noexcept {
    if (busy_) {
        fault_ = true;
        return *this;
    }
    common_ = &v;
    commonRevision_ = r;
    return *this;
}
NavigationConfigurationBuilder&
NavigationConfigurationBuilder::profile(const NavigationOverrides& v, SourceRevision r) noexcept {
    if (busy_) {
        fault_ = true;
        return *this;
    }
    profile_ = &v;
    profileRevision_ = r;
    return *this;
}
NavigationConfigurationBuilder&
NavigationConfigurationBuilder::request(const NavigationOverrides& v, SourceRevision r) noexcept {
    if (busy_) {
        fault_ = true;
        return *this;
    }
    request_ = &v;
    requestRevision_ = r;
    return *this;
}
NavigationConfigurationBuilder&
NavigationConfigurationBuilder::requestPolicy(NavigationOverridePolicy v) noexcept {
    if (busy_) {
        fault_ = true;
        return *this;
    }
    policy_ = v;
    return *this;
}
NavigationConfigurationBuilder&
NavigationConfigurationBuilder::base(const NavigationConfiguration& value) noexcept {
    if (busy_) {
        fault_ = true;
        return *this;
    }
    busy_ = true;
    Leave leave{busy_};
    base_ = value;
    return *this;
}
NavigationConfigurationBuilder&
NavigationConfigurationBuilder::movements(const MovementCatalogue& catalogue,
                                          std::span<const std::string_view> selection,
                                          SourceRevision revision,
                                          std::span<const MovementOverride> overrides) noexcept {
    if (busy_) {
        fault_ = true;
        return *this;
    }
    catalogue_ = &catalogue;
    selection_ = selection;
    movementProfileRevision_ = revision;
    movementOverrides_ = overrides;
    return *this;
}
NavigationConfigurationBuilder&
NavigationConfigurationBuilder::movementRequest(const MovementRequestOverrides& value,
                                                SourceRevision revision) noexcept {
    if (busy_) {
        fault_ = true;
        return *this;
    }
    movementRequest_ = &value;
    movementRequestRevision_ = revision;
    return *this;
}
NavigationConfigurationBuilder&
NavigationConfigurationBuilder::movementRequestPolicy(MovementRequestPolicy value) noexcept {
    if (busy_) {
        fault_ = true;
        return *this;
    }
    movementPolicy_ = value;
    return *this;
}
NavigationConfigurationBuilder::Draft NavigationConfigurationBuilder::resolveNavigation(
    SourceRevision revision,
    std::size_t maximum,
    const NavigationResolutionLimits* limits,
    WorkBudget* work,
    std::pmr::memory_resource* upstream) const noexcept {
    std::shared_ptr<QuotaResource> memory;
    const auto started = work ? work->used() : 0;
    try {
        if (base_
            && (common_ || profile_ || base_->data_->provenance.request
                || (base_->data_->movementProvenance && base_->data_->movementProvenance->request)
                || (base_->hasMovements() && catalogue_)))
            return {ConfigurationStatus::invalidSettings, {}};
        const auto* common = base_ ? &base_->data_->values : common_;
        const auto policy =
            policy_ ? policy_ : (base_ ? std::optional{base_->data_->requestPolicy} : std::nullopt);
        if (!common || !policy)
            return {ConfigurationStatus::invalidSettings, {}};
        if (base_) {
            if (!base_->data_->requestPolicy.permits(*policy))
                return {ConfigurationStatus::forbiddenOverride, {}};
        }
        if (common->strategy.size() > maximum
            || (common->smoothing && !smoothingKeysFit(*common->smoothing, maximum))
            || (common->steeringChoice && !steeringKeysFit(*common->steeringChoice, maximum))
            || keyLimit(profile_, maximum) || keyLimit(request_, maximum))
            return {ConfigurationStatus::keyLimit, {}};
        if (common->strategy.empty() || !valid(common->checks) || !valid(common->execution)
            || !validRoutingDomains(common->routingDomains)
            || (common->steering && !validSteeringSettings(*common->steering))
            || (common->steeringChoice && !valid(*common->steeringChoice))
            || (common->steeringAvoidance
                && !navigation_detail::validPhaseAvoidance(*common->steeringAvoidance))
            || (common->smoothing && !validSmoothingSettings(*common->smoothing))
            || (profile_ && !valid(*profile_, maximum)) || (request_ && !valid(*request_, maximum)))
            return {ConfigurationStatus::invalidSettings, {}};
        if (profile_ && profile_->routingDomains
            && !allowsRoutingDomains(common->routingDomains, *profile_->routingDomains))
            return {ConfigurationStatus::forbiddenOverride, {}};
        if (request_ && !policy->permits(*request_))
            return {ConfigurationStatus::forbiddenOverride, {}};
        const auto charge = [&](std::uint64_t n = 1) {
            requireFollowing(work && work->consume(n), ConfigurationStatus::workLimit);
        };
        const auto validate = [&](const std::optional<NavigationFollowingSettings>& value) {
            if (!value)
                return;
            requireFollowing(limits && work && upstream, ConfigurationStatus::resourcesRequired);
            const auto& s = value->selection;
            if (value->oriented) {
                const auto& axes = *value->oriented;
                requireFollowing(navigation_detail::validOrientedFollowing(
                                     s, value->weights, axes, value->useSteeringProgram),
                                 ConfigurationStatus::invalidSettings);
                requireFollowing(limits->maximumFollowingCandidates && s.maximumCandidates,
                                 ConfigurationStatus::collectionLimit);
                for (const auto key : {axes.radial, axes.tangential, axes.facing}) {
                    requireFollowing(key.size() <= maximum && key.size() <= s.maximumKeyBytes,
                                     ConfigurationStatus::keyLimit);
                    charge(key.size());
                }
                if (s.strategy.empty() && !value->useSteeringProgram)
                    return;
            }
            requireFollowing(s.strategy.size() <= maximum && s.strategy.size() <= s.maximumKeyBytes,
                             ConfigurationStatus::keyLimit);
            requireFollowing(validPathFollowingSettings(s, value->useSteeringProgram),
                             ConfigurationStatus::invalidSettings);
            requireFollowing(value->weights.size() <= limits->maximumFollowingCandidates
                                 && value->weights.size() <= s.maximumCandidates,
                             ConfigurationStatus::collectionLimit);
            charge(s.strategy.size());
            const auto status = validatePathFollowingWeights(value->weights, *work);
            requireFollowing(status == MovementStatus::ready,
                             status == MovementStatus::workLimit
                                 ? ConfigurationStatus::workLimit
                                 : ConfigurationStatus::invalidSettings);
        };
        validate(common->following);
        if (profile_)
            validate(profile_->following);
        if (request_)
            validate(request_->following);
        auto values = *common;
        constexpr auto fromCommon = ConfigurationOrigin::common;
        NavigationOrigins origins =
            base_ ? base_->data_->origins
                  : NavigationOrigins{
                        fromCommon,
                        fromCommon,
                        fromCommon,
                        fromCommon,
                        fromCommon,
                        fromCommon,
                        common->incremental ? std::optional{fromCommon} : std::nullopt,
                        common->steering ? std::optional{fromCommon} : std::nullopt,
                        common->smoothing ? std::optional{fromCommon} : std::nullopt,
                        common->following ? std::optional{fromCommon} : std::nullopt,
                        common->steeringAvoidance ? std::optional{fromCommon} : std::nullopt,
                        common->steeringChoice ? std::optional{fromCommon} : std::nullopt};
        if (profile_)
            apply(values, origins, *profile_, ConfigurationOrigin::profile);
        if (request_)
            apply(values, origins, *request_, ConfigurationOrigin::request);
        if ((values.following || values.steeringAvoidance || values.steeringChoice)
            && !values.steering)
            return {ConfigurationStatus::invalidSettings, {}};
        if (values.following && values.following->oriented && !values.steering->facing)
            return {ConfigurationStatus::invalidSettings, {}};
        if (values.following && values.following->useSteeringProgram
            && (!values.steeringChoice
                || !std::holds_alternative<SteeringProgram>(*values.steeringChoice)))
            return {ConfigurationStatus::invalidSettings, {}};
        auto& durable = upstream ? *upstream : *std::pmr::new_delete_resource();
        auto state = std::allocate_shared<NavigationConfiguration::State>(
            std::pmr::polymorphic_allocator<NavigationConfiguration::State>(&durable),
            std::move(values),
            origins,
            NavigationProvenance{revision,
                                 base_ ? base_->data_->provenance.common : commonRevision_,
                                 base_ ? base_->data_->provenance.profile : profileRevision_,
                                 requestRevision_},
            durable);
        auto& result = *state;
        result.requestPolicy = *policy;
        if (result.values.following) {
            auto& statistics = result.followingStatistics;
            auto& following = *result.values.following;
            statistics.candidates =
                following.selection.strategy.empty() && !following.useSteeringProgram
                    ? 1
                    : following.weights.size();
            if (base_ && base_->data_->following && (!profile_ || !profile_->following)
                && (!request_ || !request_->following)) {
                // Validating K inherited weights/key bytes remains O(K); adoption is one
                // O(1) shared handle with no new payload/ancestor chain. Existing
                // block residency and refcount/allocator costs are not zero memory.
                result.following = base_->data_->following;
                statistics.sharedTable = true;
            } else {
                // K selected weights/key bytes: O(K) charged copy and retained bytes,
                // one immutable block shared by all configuration/plan copies.
                // Every supplied layer is separately validated above. Key/value
                // string copies, external config/model/allocator storage excluded.
                memory = std::allocate_shared<QuotaResource>(
                    std::pmr::polymorphic_allocator<QuotaResource>(upstream),
                    limits->maximumFollowingBytes,
                    *upstream);
                auto data = std::allocate_shared<navigation_detail::FollowingConfiguration>(
                    SharedResourceAllocator<navigation_detail::FollowingConfiguration>(memory),
                    *memory);
                if (following.oriented) {
                    const auto& axes = *following.oriented;
                    for (const auto key : {axes.radial, axes.tangential, axes.facing}) {
                        charge(key.size());
                        data->keys.append(key);
                    }
                }
                data->weights.reserve(following.weights.size());
                for (const auto weight : following.weights) {
                    charge();
                    data->weights.push_back(weight);
                }
                result.following = std::move(data);
                statistics.residentBytes = memory->resident();
                statistics.peakBytes = memory->peak();
                statistics.quotaControlBytes = sizeof(QuotaResource);
            }
            if (following.oriented) {
                auto& axes = *following.oriented;
                auto remaining = std::string_view(result.following->keys);
                for (auto* key : {&axes.radial, &axes.tangential, &axes.facing}) {
                    const auto size = key->size();
                    *key = remaining.substr(0, size);
                    remaining.remove_prefix(size);
                }
            }
            following.weights = result.following->weights;
            statistics.work = work->used() - started;
        }
        requireFollowing(!fault_, ConfigurationStatus::invalidSettings);
        requireFollowing(!work || !work->exhausted(), ConfigurationStatus::workLimit);
        if (memory) {
            requireFollowing(!memory->exhausted(), ConfigurationStatus::memoryLimit);
            requireFollowing(!memory->allocationFailed(), ConfigurationStatus::allocationFailure);
        }
        return {ConfigurationStatus::ready, std::move(state)};
    } catch (FollowingFailure failure) {
        return {failure.status, {}};
    } catch (const std::bad_alloc&) {
        return {memory && memory->exhausted() ? ConfigurationStatus::memoryLimit
                                              : ConfigurationStatus::allocationFailure,
                {}};
    } catch (...) {
        return {ConfigurationStatus::callbackFailure, {}};
    }
}
NavigationConfigurationResult NavigationConfigurationBuilder::publish(Draft draft) noexcept {
    if (!draft.data)
        return {draft.status, {}, draft.movementIssue};
    return {draft.status, NavigationConfiguration(std::move(draft.data)), draft.movementIssue};
}
NavigationConfigurationResult
NavigationConfigurationBuilder::resolve(SourceRevision revision,
                                        std::size_t maximum) const noexcept {
    if (busy_) {
        fault_ = true;
        return {ConfigurationStatus::invalidSettings, {}};
    }
    busy_ = true;
    fault_ = false;
    Leave leave{busy_};
    if (catalogue_ || movementRequest_ || movementPolicy_ || (base_ && base_->hasMovements()))
        return {ConfigurationStatus::resourcesRequired, {}};
    return publish(resolveNavigation(revision, maximum));
}
} // namespace rgn
