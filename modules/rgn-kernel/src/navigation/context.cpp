// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/support/quota_resource.h>
#include "../support/shared_resource_allocator.h"
#include <vector>

namespace rgn {
namespace navigation_detail {
struct Context {
    explicit Context(std::pmr::memory_resource& memory)
        : variants(&memory), durations(&memory), choices(&memory) {}
    // Prototype is destroyed first; every referenced span remains valid until
    // its retirement has finished. The allocator pins PMR through weak owners.
    std::pmr::vector<VolumeMovementVariant> variants;
    std::pmr::vector<double> durations;
    std::pmr::vector<MovementChoice> choices;
    NavigationBuilder prototype;
};
}
namespace {
struct CaptureFailure {
    NavigationIssue issue;
};
void require(bool value, NavigationIssue issue) {
    if (!value)
        throw CaptureFailure{issue};
}
}
NavigationContextBuild
NavigationBuilder::capture(NavigationContextLimits limits,
                           WorkBudget& work,
                           std::pmr::memory_resource& upstream) const noexcept {
    if (busy_) {
        fault_ = true;
        return {{NavigationIssue::invalidInput}, {}, {}};
    }
    busy_ = true;
    struct Leave {
        bool& busy;
        ~Leave() {
            busy = false;
        }
    } leave{busy_};
    const auto started = work.used();
    NavigationContextStatistics statistics;
    std::shared_ptr<QuotaResource> memory;
    const auto failed = [&](NavigationIssue issue) {
        statistics.work = work.used() - started;
        statistics.peakBytes = memory ? memory->peak() : 0;
        statistics.quotaControlBytes = memory ? sizeof(QuotaResource) : 0;
        return NavigationContextBuild{{issue}, {}, statistics};
    };
    try {
        require(!fault_, NavigationIssue::invalidInput);
        require(search_ || incremental_, NavigationIssue::invalidSettings);
        require((!search_ || searchOwner_.get() == search_)
                    && (!incremental_ || incrementalOwner_.get() == incremental_)
                    && (!world_ || worldOwner_.get() == world_),
                NavigationIssue::unsupported);
        require(ground_ || volume_ || source_, NavigationIssue::invalidSettings);
        require((!ground_
                 || (meshOwner_ && samplerOwner_ && meshOwner_.get() == ground_->mesh
                     && samplerOwner_.get() == ground_->sampler))
                    && (!volume_ || (volumeOwner_ && volumeOwner_.get() == volume_->volume))
                    && (!source_ || (sourceOwner_ && sourceOwner_.get() == source_->source)),
                NavigationIssue::unsupported);
        require(!source_ || !movementsSelected_, NavigationIssue::invalidSettings);
        const auto variants =
            volume_ ? volume_->variants : std::span<const VolumeMovementVariant>{};
        require(choices_.size() <= limits.maximumChoices
                    && variants.size() <= limits.maximumVariants,
                NavigationIssue::memoryLimit);
        require(work.consume(1) && work.consume(choices_.size()) && work.consume(variants.size()),
                NavigationIssue::workLimit);
        statistics.choices = choices_.size();
        statistics.variants = variants.size();
        for (const auto& choice : choices_) {
            require(choice.durations.size() <= limits.maximumDurations - statistics.durations,
                    NavigationIssue::memoryLimit);
            require(work.consume(choice.durations.size()), NavigationIssue::workLimit);
            statistics.durations += choice.durations.size();
        }
        require(limits.maximumBytes != 0, NavigationIssue::memoryLimit);
        memory = std::allocate_shared<QuotaResource>(
            std::pmr::polymorphic_allocator<QuotaResource>(&upstream),
            limits.maximumBytes,
            upstream);
        auto captured = std::allocate_shared<navigation_detail::Context>(
            detail::SharedResourceAllocator<navigation_detail::Context>(memory), *memory);
        captured->prototype = *this;
        auto& prototype = captured->prototype;
        prototype.busy_ = false;
        // M choices, D duration scalars, V variants: O(M+D+V) time/retained
        // payload once at setup, no temporary table or per-agent copy. All
        // reserves use one quota; O(1) owners reference existing geometry,
        // configuration and registries. Their payload/PMR/control metadata,
        // user allocator and final retirement costs are excluded.
        require(variants.size() <= captured->variants.max_size()
                    && choices_.size() <= captured->choices.max_size()
                    && statistics.durations <= captured->durations.max_size(),
                NavigationIssue::memoryLimit);
        captured->variants.assign(variants.begin(), variants.end());
        captured->choices.reserve(choices_.size());
        captured->durations.reserve(statistics.durations);
        for (const auto& choice : choices_) {
            const auto offset = captured->durations.size();
            captured->durations.insert(
                captured->durations.end(), choice.durations.begin(), choice.durations.end());
            const auto durations =
                choice.durations.empty()
                    ? std::span<const double>{}
                    : std::span<const double>(captured->durations.data() + offset,
                                              choice.durations.size());
            captured->choices.push_back({choice.model, choice.maximumDistance, durations});
        }
        prototype.choices_ = captured->choices;
        if (prototype.volume_)
            prototype.volume_->variants = captured->variants;
        require(!fault_, NavigationIssue::invalidInput);
        require(!work.exhausted(), NavigationIssue::workLimit);
        require(!memory->exhausted(), NavigationIssue::memoryLimit);
        require(!memory->allocationFailed(), NavigationIssue::allocationFailure);
        statistics.work = work.used() - started;
        statistics.residentBytes = memory->resident();
        statistics.peakBytes = memory->peak();
        statistics.quotaControlBytes = sizeof(QuotaResource);
        return {{}, NavigationContext(std::move(captured)), statistics};
    } catch (CaptureFailure failure) {
        return failed(failure.issue);
    } catch (const std::bad_alloc&) {
        return failed(memory && memory->exhausted() ? NavigationIssue::memoryLimit
                                                    : NavigationIssue::allocationFailure);
    } catch (...) {
        return failed(NavigationIssue::callbackFailure);
    }
}
AgentPlanRequest NavigationContext::agent(MovementBody body) const noexcept {
    AgentPlanRequest request(body);
    request.context_ = data_;
    return request;
}
NavigationBuild AgentPlanRequest::open(SourceRevision revision,
                                       WorkBudget& work,
                                       std::pmr::memory_resource& memory) const {
    // O(1) pin + fixed stack setup, never a graph/geometry/table/registry copy.
    // Keep the context through every callback even if the caller retires its
    // original handle/request. Native result owners keep their existing inputs.
    const auto context = context_;
    if (!context)
        return {{NavigationIssue::invalidSettings}, {}};
    auto builder = context->prototype;
    return builder.open(*this, revision, work, memory);
}
NavigationSessionBuild AgentPlanRequest::openSession(NavigationSessionRevisions revisions,
                                                     WorkBudget& work,
                                                     std::pmr::memory_resource& memory) const {
    const auto context = context_;
    if (!context)
        return {{NavigationIssue::invalidSettings}, {}};
    auto builder = context->prototype;
    return builder.openSession(*this, revisions, work, memory);
}
}
