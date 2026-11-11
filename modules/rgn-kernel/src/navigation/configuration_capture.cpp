// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/configuration.h>
#include <rgn/support/quota_resource.h>
#include "../support/shared_resource_allocator.h"
#include "../motion/smoothing/detail/settings.h"
#include <array>
#include <limits>

namespace rgn {
namespace {
struct CaptureFailure {
    ConfigurationStatus status;
};
void require(bool value, ConfigurationStatus status) {
    if (!value)
        throw CaptureFailure{status};
}
struct CaptureWork {
    NavigationCaptureLimits limits;
    WorkBudget& budget;
    NavigationCaptureStatistics statistics;
    void charge(std::size_t count = 1) {
        static_assert(std::numeric_limits<std::size_t>::digits <= 64);
        require(budget.consume(count), ConfigurationStatus::workLimit);
    }
    void take(std::size_t count,
              std::size_t maximum,
              std::size_t& used,
              ConfigurationStatus issue = ConfigurationStatus::collectionLimit) {
        require(count <= maximum - used, issue);
        charge(count);
        used += count;
    }
    void key(std::pmr::string& output, std::string_view input) {
        charge();
        take(input.size(),
             limits.maximumKeyBytes,
             statistics.keyBytes,
             ConfigurationStatus::keyLimit);
        output.assign(input);
    }
};
// Scalar shells never copy an input standard string/vector before admission.
// Variable data is captured with PMR, then adapted to the existing resolver.
NavigationFollowingSettings shell(const NavigationFollowingSettings& value) {
    const auto& s = value.selection;
    return {{"",
             s.lookAheadDistance,
             s.maximumPhaseCost,
             s.maximumLookAheadPhases,
             s.maximumModels,
             s.maximumFixedJunctions,
             s.maximumCandidates,
             s.maximumKeyBytes,
             s.maximumScratchBytes,
             s.avoidance,
             s.maximumRecoveryPhases},
            {},
            value.maximumPolicyBytes,
            value.oriented,
            value.useSteeringProgram};
}
NavigationSettings shell(const NavigationSettings& value) {
    NavigationSettings result{"",
                              value.search,
                              value.checks,
                              value.sequence,
                              value.execution,
                              value.maximumPathBytes,
                              value.incremental,
                              value.steering,
                              {},
                              {},
                              value.steeringAvoidance,
                              value.steeringChoice,
                              value.routingDomains};
    if (value.smoothing)
        result.smoothing = smoothing_detail::copySmoothingParameters(*value.smoothing);
    if (value.following)
        result.following = shell(*value.following);
    return result;
}
NavigationOverrides shell(const NavigationOverrides& value) {
    NavigationOverrides result;
    if (value.strategy)
        result.strategy.emplace();
    result.search = value.search;
    result.checks = value.checks;
    result.sequence = value.sequence;
    result.execution = value.execution;
    result.maximumPathBytes = value.maximumPathBytes;
    result.incremental = value.incremental;
    result.steering = value.steering;
    if (value.smoothing)
        result.smoothing = smoothing_detail::copySmoothingParameters(*value.smoothing);
    if (value.following)
        result.following = shell(*value.following);
    result.steeringAvoidance = value.steeringAvoidance;
    result.steeringChoice = value.steeringChoice;
    result.routingDomains = value.routingDomains;
    return result;
}
std::string_view strategy(const NavigationSettings& value) {
    return value.strategy;
}
std::string_view strategy(const NavigationOverrides& value) {
    return value.strategy ? std::string_view(*value.strategy) : std::string_view{};
}
void completeProfile(NavigationOverrides& captured,
                     NavigationOverrides& composition,
                     WorkBudget& work) {
    // F typed fields: O(F) work, O(1) auxiliary storage. Move only disjoint
    // sections; no key/pass allocation or recursive merge. Capture/adaptation,
    // validation, shared owner retirement and publication costs are separate.
    // On any collision/exhaustion this unpublished local draft is discarded.
    const auto complete = [&](auto member) {
        require(work.consume(1), ConfigurationStatus::workLimit);
        auto& target = captured.*member;
        auto& source = composition.*member;
        require(!target || !source, ConfigurationStatus::invalidSettings);
        if (source)
            target = std::move(source);
    };
    complete(&NavigationOverrides::strategy);
    complete(&NavigationOverrides::search);
    complete(&NavigationOverrides::checks);
    complete(&NavigationOverrides::sequence);
    complete(&NavigationOverrides::execution);
    complete(&NavigationOverrides::maximumPathBytes);
    complete(&NavigationOverrides::incremental);
    complete(&NavigationOverrides::steering);
    complete(&NavigationOverrides::smoothing);
    complete(&NavigationOverrides::following);
    complete(&NavigationOverrides::steeringAvoidance);
    complete(&NavigationOverrides::steeringChoice);
    if (composition.routingDomains)
        complete(&NavigationOverrides::routingDomains);
}
struct Layer {
    explicit Layer(std::pmr::memory_resource& memory)
        : key(&memory), smoothing(&memory), passes(&memory), following(&memory),
          axes{std::pmr::string(&memory), std::pmr::string(&memory), std::pmr::string(&memory)},
          weights(&memory) {}
    std::variant<std::monostate, NavigationSettings, NavigationOverrides> values;
    std::pmr::string key, smoothing;
    std::pmr::vector<std::pmr::string> passes;
    std::pmr::string following;
    std::array<std::pmr::string, 3> axes;
    std::pmr::vector<double> weights;

    template <class T>
    void capture(const T& source, CaptureWork& work) {
        work.charge();
        values = shell(source);
        auto& owned = std::get<T>(values);
        work.key(key, strategy(source));
        if (source.smoothing) {
            const auto& input = *source.smoothing;
            work.take(input.chain.size(), work.limits.maximumPasses, work.statistics.passes);
            if (!input.strategy.empty())
                work.take(1, work.limits.maximumPasses, work.statistics.passes);
            work.key(smoothing, input.strategy);
            passes.reserve(input.chain.size());
            for (const auto& pass : input.chain) {
                passes.emplace_back();
                work.key(passes.back(), pass);
            }
        }
        if (source.following) {
            auto& target = *owned.following;
            work.key(following, source.following->selection.strategy);
            const auto input = source.following->weights;
            work.take(input.size(), work.limits.maximumWeights, work.statistics.weights);
            weights.assign(input.begin(), input.end());
            target.weights = weights;
            if (source.following->oriented) {
                const auto& inputAxes = *source.following->oriented;
                const std::array<std::string_view, 3> keys{
                    inputAxes.radial, inputAxes.tangential, inputAxes.facing};
                auto& targetAxes = *target.oriented;
                const std::array<std::string_view*, 3> targets{
                    &targetAxes.radial, &targetAxes.tangential, &targetAxes.facing};
                for (std::size_t i = 0; i < axes.size(); ++i) {
                    work.key(axes[i], keys[i]);
                    *targets[i] = axes[i];
                }
            }
        }
    }
    template <class T>
    T materialize(WorkBudget& work) const {
        const auto charge = [&](std::size_t count = 1) {
            require(work.consume(count), ConfigurationStatus::workLimit);
        };
        const auto assign = [&](std::string& target, const std::pmr::string& source) {
            charge();
            charge(source.size());
            target.assign(source);
        };
        charge();
        auto output = std::get<T>(values); // Only fixed values/empty standard containers.
        if constexpr (std::is_same_v<T, NavigationSettings>)
            assign(output.strategy, key);
        else if (output.strategy)
            assign(*output.strategy, key);
        if (output.smoothing) {
            assign(output.smoothing->strategy, smoothing);
            charge(passes.size());
            output.smoothing->chain.reserve(passes.size());
            for (const auto& pass : passes) {
                output.smoothing->chain.emplace_back();
                assign(output.smoothing->chain.back(), pass);
            }
        }
        if (output.following)
            assign(output.following->selection.strategy, following);
        return output;
    }
};
struct Movements {
    explicit Movements(std::pmr::memory_resource& memory)
        : keys(&memory), selection(&memory), overrides(&memory), durations(&memory) {}
    std::pmr::vector<std::pmr::string> keys;
    std::pmr::vector<std::string_view> selection;
    std::pmr::vector<MovementOverride> overrides;
    std::pmr::vector<std::pmr::vector<double>> durations;
    void capture(std::span<const std::string_view> selected,
                 std::span<const MovementOverride> patches,
                 CaptureWork& work) {
        work.take(selected.size(), work.limits.maximumMovementItems, work.statistics.movementItems);
        work.take(patches.size(), work.limits.maximumMovementItems, work.statistics.movementItems);
        // Both additions were checked against one remaining quota; the sum fits.
        // Reserve before publishing views, including SSO keys, so no later vector
        // relocation invalidates them. O(M+K+D) capture, no key lookup or model call.
        keys.reserve(selected.size() + patches.size());
        selection.reserve(selected.size());
        overrides.reserve(patches.size());
        durations.reserve(patches.size());
        for (auto key : selected) {
            keys.emplace_back();
            work.key(keys.back(), key);
            selection.emplace_back(keys.back());
        }
        for (const auto& patch : patches) {
            keys.emplace_back();
            work.key(keys.back(), patch.key);
            durations.emplace_back();
            overrides.push_back({keys.back(), patch.definition, patch.objective, {}});
            if (patch.generation) {
                const auto input = patch.generation->durations;
                work.take(input.size(), work.limits.maximumDurations, work.statistics.durations);
                durations.back().assign(input.begin(), input.end());
                overrides.back().generation =
                    MovementGeneration{patch.generation->maximumDistance, durations.back()};
            }
        }
    }
};
} // namespace
namespace navigation_detail {
struct ConfigurationInput {
    explicit ConfigurationInput(std::pmr::memory_resource& memory)
        : common(memory), profile(memory), request(memory), movements(memory),
          movementRequest(memory) {}
    NavigationConfigurationBuilder prototype;
    Layer common, profile, request;
    std::optional<MovementCatalogue> catalogue;
    Movements movements, movementRequest;
    bool hasMovementRequest{}, hasRequestSelection{};
};
} // namespace navigation_detail

NavigationConfigurationCapture
NavigationConfigurationBuilder::capture(NavigationCaptureLimits limits,
                                        WorkBudget& work,
                                        std::pmr::memory_resource& upstream) const noexcept {
    if (busy_) {
        fault_ = true;
        return {ConfigurationStatus::invalidSettings, {}, {}};
    }
    busy_ = true;
    fault_ = false;
    struct Leave {
        bool& busy;
        ~Leave() {
            busy = false;
        }
    } leave{busy_};
    const auto started = work.used();
    CaptureWork capture{limits, work, {}};
    std::shared_ptr<QuotaResource> memory;
    const auto failed = [&](ConfigurationStatus status) {
        capture.statistics.work = work.used() - started;
        capture.statistics.peakBytes = memory ? memory->peak() : 0;
        capture.statistics.quotaControlBytes = memory ? sizeof(QuotaResource) : 0;
        return NavigationConfigurationCapture{status, {}, capture.statistics};
    };
    try {
        capture.charge();
        require(limits.maximumBytes != 0, ConfigurationStatus::memoryLimit);
        memory = std::allocate_shared<QuotaResource>(
            std::pmr::polymorphic_allocator<QuotaResource>(&upstream),
            limits.maximumBytes,
            upstream);
        auto input = std::allocate_shared<navigation_detail::ConfigurationInput>(
            detail::SharedResourceAllocator<navigation_detail::ConfigurationInput>(memory),
            *memory);
        // O(1) fixed sections and shared owners; no raw source views remain in
        // the prototype. O(K+P+W+M+D) data below uses one bounded allocation owner.
        // External blocks, allocator callbacks/control and final reclamation
        // costs are separate. No standard string/vector payload is copied here.
        input->prototype = *this;
        auto& prototype = input->prototype;
        prototype.common_ = nullptr;
        prototype.profile_ = prototype.request_ = nullptr;
        prototype.catalogue_ = nullptr;
        prototype.selection_ = {};
        prototype.movementOverrides_ = {};
        prototype.movementRequest_ = nullptr;
        prototype.busy_ = prototype.fault_ = false;
        if (common_)
            input->common.capture(*common_, capture);
        if (profile_)
            input->profile.capture(*profile_, capture);
        if (request_)
            input->request.capture(*request_, capture);
        if (catalogue_)
            input->catalogue = *catalogue_;
        input->movements.capture(selection_, movementOverrides_, capture);
        if (movementRequest_) {
            input->hasMovementRequest = true;
            input->hasRequestSelection = movementRequest_->selection.has_value();
            input->movementRequest.capture(
                movementRequest_->selection.value_or(std::span<const std::string_view>{}),
                movementRequest_->overrides,
                capture);
        }
        require(!fault_, ConfigurationStatus::invalidSettings);
        require(!work.exhausted(), ConfigurationStatus::workLimit);
        require(!memory->exhausted(), ConfigurationStatus::memoryLimit);
        require(!memory->allocationFailed(), ConfigurationStatus::allocationFailure);
        capture.statistics.work = work.used() - started;
        capture.statistics.residentBytes = memory->resident();
        capture.statistics.peakBytes = memory->peak();
        capture.statistics.quotaControlBytes = sizeof(QuotaResource);
        return {ConfigurationStatus::ready,
                NavigationConfigurationInput(std::move(input)),
                capture.statistics};
    } catch (CaptureFailure failure) {
        return failed(failure.status);
    } catch (const std::bad_alloc&) {
        return failed(memory && memory->exhausted() ? ConfigurationStatus::memoryLimit
                                                    : ConfigurationStatus::allocationFailure);
    } catch (...) {
        return failed(ConfigurationStatus::callbackFailure);
    }
}

NavigationConfigurationResult
NavigationConfigurationInput::resolve(SourceRevision revision,
                                      NavigationResolutionLimits limits,
                                      WorkBudget& work,
                                      std::pmr::memory_resource& memory) const noexcept {
    return resolveLayers(nullptr, {}, revision, limits, work, memory);
}
NavigationConfigurationResult
NavigationConfigurationInput::resolveProfile(NavigationOverrides profile,
                                             SourceRevision profileRevision,
                                             SourceRevision effective,
                                             NavigationResolutionLimits limits,
                                             WorkBudget& work,
                                             std::pmr::memory_resource& memory) const noexcept {
    return resolveLayers(&profile, profileRevision, effective, limits, work, memory);
}
NavigationConfigurationResult
NavigationConfigurationInput::resolveLayers(NavigationOverrides* composition,
                                            SourceRevision profileRevision,
                                            SourceRevision revision,
                                            NavigationResolutionLimits limits,
                                            WorkBudget& work,
                                            std::pmr::memory_resource& memory) const noexcept {
    if (!data_)
        return {ConfigurationStatus::invalidSettings, {}};
    if (composition
        && (data_->prototype.base_ || std::holds_alternative<std::monostate>(data_->common.values)
            || (!std::holds_alternative<std::monostate>(data_->profile.values)
                && data_->prototype.profileRevision_ != profileRevision)
            || !std::holds_alternative<std::monostate>(data_->request.values)
            || data_->hasMovementRequest))
        return {ConfigurationStatus::invalidSettings, {}};
    try {
        // Adapt only captured strings/passes to the existing public records:
        // O(K+P) charged work/logical temporary payload; standard capacities and
        // metadata are NOT capture-PMR bytes. The canonical resolver's validation,
        // publication, allocator/model costs and inherited blocks are separate.
        auto builder = data_->prototype;
        std::optional<NavigationSettings> common;
        std::optional<NavigationOverrides> profile, request;
        if (!std::holds_alternative<std::monostate>(data_->common.values)) {
            common = data_->common.materialize<NavigationSettings>(work);
            builder.common(*common, builder.commonRevision_);
        }
        if (!std::holds_alternative<std::monostate>(data_->profile.values)) {
            profile = data_->profile.materialize<NavigationOverrides>(work);
        }
        if (composition) {
            if (profile)
                completeProfile(*profile, *composition, work);
            else
                profile = std::move(*composition);
        }
        if (profile)
            builder.profile(*profile, composition ? profileRevision : *builder.profileRevision_);
        if (!std::holds_alternative<std::monostate>(data_->request.values)) {
            request = data_->request.materialize<NavigationOverrides>(work);
            builder.request(*request, *builder.requestRevision_);
        }
        if (data_->catalogue)
            builder.movements(*data_->catalogue,
                              data_->movements.selection,
                              builder.movementProfileRevision_,
                              data_->movements.overrides);
        MovementRequestOverrides movements{std::nullopt, data_->movementRequest.overrides};
        if (data_->hasRequestSelection)
            movements.selection = data_->movementRequest.selection;
        if (data_->hasMovementRequest)
            builder.movementRequest(movements, *builder.movementRequestRevision_);
        return builder.resolve(revision, limits, work, memory);
    } catch (CaptureFailure failure) {
        return {failure.status, {}};
    } catch (const std::bad_alloc&) {
        return {ConfigurationStatus::allocationFailure, {}};
    } catch (...) {
        return {ConfigurationStatus::callbackFailure, {}};
    }
}
} // namespace rgn
