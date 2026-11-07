// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include <array>
#include <vector>

using namespace rgn;
using namespace rgn_java;

RgnPlan::RgnPlan(RgnVolumeHost host, const RgnVolumeInput& input)
    : world({nullptr, host.validate, host.user}, input.world, input.gravity), work(input.work),
      executionSettings(input.positionError,
                        input.velocityError,
                        input.timeError,
                        input.maximumStep,
                        input.samplingBytes),
      checks(input.checkBytes, input.positionError, input.velocityError) {}

namespace {
constexpr std::array regions{VolumeRegion::free,
                             VolumeRegion::blocked,
                             VolumeRegion::mixed,
                             VolumeRegion::unknown,
                             VolumeRegion::mixedUnknown};

VolumeStatus classifyStatus(RgnStatus status) noexcept {
    switch (status) {
        case rgnReady:
            return VolumeStatus::ready;
        case rgnStale:
            return VolumeStatus::stale;
        case rgnMissingData:
            return VolumeStatus::missingData;
        case rgnUnsupported:
            return VolumeStatus::unsupported;
        case rgnWorkLimit:
            return VolumeStatus::workLimit;
        default:
            return VolumeStatus::callbackFailure;
    }
}

RgnStatus buildStatus(VolumeStatus status) noexcept {
    using enum VolumeStatus;
    switch (status) {
        case ready:
            return rgnReady;
        case invalidInput:
        case invalidSettings:
        case outside:
            return rgnInvalid;
        case numericRange:
            return rgnNumericRange;
        case workLimit:
            return rgnWorkLimit;
        case cellLimit:
        case temporaryMemoryLimit:
        case retainedMemoryLimit:
            return rgnMemoryLimit;
        case allocationFailure:
            return rgnAllocationFailure;
        case callbackFailure:
            return rgnCallbackFailure;
        case stale:
            return rgnStale;
        case missingData:
            return rgnMissingData;
        case unsupported:
            return rgnUnsupported;
        case resourceFailure:
        case stopped:
            return rgnNativeFailure;
    }
    return rgnNativeFailure;
}

class HostVolumeGeometry final : public VolumeGeometry {
public:
    HostVolumeGeometry(RgnVolumeClassify classify, void* user, SourceRevision revision) noexcept
        : classify_(classify), user_(user), revision_(revision) {}

    SourceRevision revision() const noexcept override {
        return revision_;
    }

    VolumeCheck classify(const Aabb& box, WorkContext& context) override {
        const RgnBounds bounds{wire(box.minimum()), wire(box.maximum())};
        uint32_t region = static_cast<uint32_t>(regions.size());
        uint64_t work{};
        const auto available = context.work.limit() - context.work.used();
        const auto status = classifyStatus(classify_(user_, &bounds, &region, available, &work));
        if (!context.work.consume(work))
            return {VolumeStatus::workLimit, VolumeRegion::unknown};
        if (status != VolumeStatus::ready)
            return {status, VolumeRegion::unknown};
        if (region >= regions.size())
            return {VolumeStatus::callbackFailure, VolumeRegion::unknown};
        return {status, regions[region]};
    }

private:
    RgnVolumeClassify classify_;
    void* user_;
    SourceRevision revision_;
};

RgnStatus build(RgnPlan& plan,
                const RgnVolumeInput& input,
                const RgnVolumeHost& host,
                std::span<const RgnVolumeVariant> variants,
                std::span<const RgnVolumeMove> moves) {
    const auto bounds =
        Aabb::fromCorners(vector(input.localBounds.minimum), vector(input.localBounds.maximum));
    const auto strategy = strategyKey(input.strategy);
    if (!bounds || strategy.empty() || !valid(input.initial) || !valid(input.terminal)
        || input.initial.hasSupport || input.terminal.hasSupport || !plan.world.gravity().finite())
        return rgnInvalid;

    // O(V + M) time and temporary conversion payload for V variants and M
    // choices. Preflight bounds both arrays and charges each item once.
    // Model allocations are separately bounded by the choice count. Source
    // copies, tree allocations and host work have independent accounting.
    std::vector<VolumeMovementVariant> nativeVariants;
    nativeVariants.reserve(variants.size());
    for (const auto& variant : variants)
        nativeVariants.push_back({vector(variant.velocity), variant.hostState});

    std::vector<MovementChoice> choices;
    choices.reserve(moves.size());
    for (const auto& item : moves) {
        const auto& move = item.movement;
        const auto model = makeModel(move, item.maximumControlAcceleration);
        if (!model.model)
            return wire(model.status);
        choices.push_back({model.model, move.generationDistance, {&move.duration, 1}});
    }

    const auto source = revision(input.world);
    HostVolumeGeometry geometry(host.classify, host.user, source);
    auto volume = SparseVolumeBuilder().build(
        geometry,
        {*bounds, vector(input.origin), source},
        VolumeSettings(input.maximumDepth),
        {input.volumeTemporaryBytes, input.volumeRetainedBytes, input.volumeCells},
        plan.work,
        *std::pmr::new_delete_resource());
    if (!volume.volume)
        return buildStatus(volume.status);
    plan.volume = std::move(volume.volume);

    const NavigationSettings settings{
        std::string(strategy),
        {input.searchStates, input.queueEntries, input.searchBytes},
        plan.checks,
        {input.sequencePhases, input.sequenceScratchBytes, input.sequenceBytes},
        plan.executionSettings,
        input.pathBytes};
    NavigationBuilder builder;
    builder.body({input.body}, plan.world)
        .movements(choices)
        .volume(*plan.volume,
                nativeVariants,
                {input.sourceBytes, input.sourceScratchBytes, input.proposalsPerState});
    return finishPlanning(plan, builder, settings, input.request, input.initial, input.terminal);
}
} // namespace

RgnStatus rgnVolumePlan(const RgnVolumeInput* input,
                        const RgnVolumeVariant* variants,
                        uint64_t variantCount,
                        const RgnVolumeMove* moves,
                        uint64_t moveCount,
                        const RgnVolumeHost* host,
                        RgnPlan** handle,
                        RgnPlanReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    if (!input || !variants || !variantCount || !moves || !moveCount || !host || !host->classify
        || !host->validate)
        return output->status = rgnInvalid;

    constexpr auto variantBytes = sizeof(VolumeMovementVariant);
    if (moveCount > input->movementChoices || variantCount > input->inputBytes / variantBytes
        || moveCount > (input->inputBytes - variantCount * variantBytes) / sizeof(MovementChoice))
        return output->status = rgnMemoryLimit;

    const CallGuard call;
    try {
        auto plan = std::make_unique<RgnPlan>(*host, *input);
        if (!plan->work.consume(variantCount) || !plan->work.consume(moveCount))
            return planReport(*output, *plan, rgnWorkLimit);
        const auto status =
            build(*plan, *input, *host, {variants, variantCount}, {moves, moveCount});
        planReport(*output, *plan, status);
        if (status == rgnReady || status == rgnPlanning)
            *handle = plan.release();
        return status;
    } catch (const std::bad_alloc&) {
        return output->status = rgnAllocationFailure;
    } catch (...) {
        return output->status = rgnNativeFailure;
    }
}
