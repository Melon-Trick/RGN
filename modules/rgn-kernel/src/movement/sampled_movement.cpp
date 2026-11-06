// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/sampled_movement.h>
#include "../support/quota_resource.h"
#include "../support/shared_resource_allocator.h"
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace rgn {
namespace {
bool finite(const MovementState& state) noexcept {
    return state.position.finite() && state.velocity.finite();
}

bool known(MovementContact contact) noexcept {
    return contact == MovementContact::endpointSupport
           || contact == MovementContact::continuousSupport
           || contact == MovementContact::takeoffAndLanding;
}

class SampledModel final : public MovementModel {
public:
    SampledModel(const SampledMovementInput& input, Aabb sweep, std::pmr::memory_resource& memory)
        : source_(input.source), model_(input.model), body_(input.body), initial_(input.initial),
          steps_(input.steps.begin(), input.steps.end(), &memory), sweep_(sweep),
          program_{{}, {}, input.cost, input.priority, input.contact} {}

    SourceRevision revision() const noexcept override {
        return model_;
    }

    bool supportsAdvance(double begin, double end) const noexcept override {
        return begin >= 0 && end > begin && end <= duration() && begin == std::floor(begin)
               && end == std::floor(end);
    }

    MovementPrediction
    predict(const MovementRequest& request, Vec3, WorkContext& context) const override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}, {}};
        if (request.body.value != body_.value)
            return {MovementStatus::refused, MovementRefusal::capability, {}};
        if (request.duration != duration())
            return {MovementStatus::refused, MovementRefusal::duration, {}};
        if (request.initial != initial_ || request.terminal != steps_.back().terminal)
            return {MovementStatus::refused, MovementRefusal::endpoint, {}};
        return {MovementStatus::ready, {}, program_};
    }

    MovementSampleResult sample(const MovementCandidate& candidate,
                                double elapsed,
                                WorkContext& context) const override {
        if (candidate.sourceRevision() != source_)
            return {MovementStatus::stale, {}};
        if (!(elapsed >= 0 && elapsed <= duration()) || elapsed != std::floor(elapsed))
            return {MovementStatus::unsupported, {}};
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}};
        const auto& state = at(static_cast<std::size_t>(elapsed));
        return {MovementStatus::ready,
                {state.position,
                 state.velocity,
                 {},
                 state.hostState,
                 MovementSampleContact{state.support}}};
    }

    MovementBoundsResult bounds(const MovementCandidate& candidate,
                                double begin,
                                double end,
                                WorkContext& context) const override {
        if (candidate.sourceRevision() != source_)
            return {MovementStatus::stale, {}};
        if (!(begin >= 0 && end >= begin && end <= duration()))
            return {MovementStatus::invalidInput, {}};
        const auto first = static_cast<std::size_t>(std::floor(begin));
        const auto pastLast = static_cast<std::size_t>(std::ceil(end));
        const bool full = first == 0 && pastLast == steps_.size();
        // K covered ticks: O(K) time and credits for a partial interval, O(1)
        // for a knot or the cached full enclosure. No scratch or host queries.
        if (!context.work.consume(full || first == pastLast ? 1 : pastLast - first))
            return {MovementStatus::workLimit, {}};
        if (full)
            return {MovementStatus::ready, sweep_};
        if (first == pastLast) {
            const auto position = at(first).position;
            return {MovementStatus::ready, Aabb::fromCorners(position, position)};
        }
        auto sweep = steps_[first].sweep;
        for (auto index = first + 1; index < pastLast; ++index)
            sweep = sweep.merged(steps_[index].sweep);
        return {MovementStatus::ready, sweep};
    }

private:
    double duration() const noexcept {
        return static_cast<double>(steps_.size());
    }

    const MovementState& at(std::size_t tick) const noexcept {
        return tick ? steps_[tick - 1].terminal : initial_;
    }

    const SourceRevision source_, model_;
    const MovementBody body_;
    const MovementState initial_;
    const std::pmr::vector<SampledMovementStep> steps_;
    const Aabb sweep_;
    const MovementProgram program_;
};
} // namespace

MovementCreation makeSampledMovement(const SampledMovementInput& input,
                                     std::size_t maximumBytes,
                                     WorkBudget& work,
                                     std::pmr::memory_resource& upstream) noexcept {
    using enum MovementStatus;
    constexpr auto maximumExactTick = std::uint64_t{1} << std::numeric_limits<double>::digits;
    if (input.steps.empty() || input.steps.size() > maximumExactTick || !input.source.identity
        || !input.source.revision || !input.model.identity || !input.model.revision
        || !input.body.value || !finite(input.initial) || !known(input.contact)
        || !std::isfinite(input.cost) || input.cost < 0)
        return {invalidInput, {}};
    if (input.steps.size() > maximumBytes / sizeof(SampledMovementStep))
        return {memoryLimit, {}};
    if (!work.consume(input.steps.size()))
        return {workLimit, {}};
    if (input.contact != MovementContact::endpointSupport
        && (!input.initial.support || !input.steps.back().terminal.support))
        return {invalidInput, {}};
    auto sweep = input.steps.front().sweep;
    auto previous = input.initial.position;
    // N input ticks: O(N) validation and one bounded O(N) retained trace copy.
    // O(1) extra state; cap counts model/control and array bytes, excluding the
    // quota owner, allocator bookkeeping, borrowed input and host validation.
    for (const auto& step : input.steps) {
        if (!finite(step.terminal) || step.sweep.classify(previous) != PointRelation::inside
            || step.sweep.classify(step.terminal.position) != PointRelation::inside
            || (input.contact == MovementContact::continuousSupport && !step.terminal.support))
            return {invalidInput, {}};
        sweep = sweep.merged(step.sweep);
        previous = step.terminal.position;
    }
    std::shared_ptr<detail::QuotaResource> memory;
    try {
        memory = std::allocate_shared<detail::QuotaResource>(
            std::pmr::polymorphic_allocator<detail::QuotaResource>(&upstream),
            maximumBytes,
            upstream);
        auto model = std::allocate_shared<SampledModel>(
            detail::SharedResourceAllocator<SampledModel>(memory), input, sweep, *memory);
        return {ready, std::move(model)};
    } catch (const std::length_error&) {
        return {memoryLimit, {}};
    } catch (const std::bad_alloc&) {
        return {memory && memory->exhausted() ? memoryLimit : allocationFailure, {}};
    }
}
} // namespace rgn
