// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "simulation/linear_neighbor.h"
#include <rgn/planning/movement_search.h>
#include <algorithm>
#include <cmath>

namespace rgn::studio::navigation_detail {
// Attempt-local planning view. It borrows the same physical world for all
// other candidates. The view outlives execution and drops the filter before
// the plan hands off the route. No graph edits or retained search records.
class RefusedDeparture final : public MovementWorld {
public:
    RefusedDeparture(MovementWorld& world,
                     const simulation::LinearNeighbor& neighbor,
                     MovementObservation observed,
                     SourceRevision bounds,
                     const MovementCandidate& candidate) noexcept
        : world_(world), neighbor_(neighbor), observed_(observed), bounds_(bounds),
          request_(candidate.request()), model_(candidate.modelRevision()) {}
    SourceRevision revision() const noexcept override {
        return world_.revision();
    }
    Vec3 gravity() const noexcept override {
        return world_.gravity();
    }
    const MovementObservation& observed() const noexcept {
        return observed_;
    }
    bool confirmStop(const MovementObservation& stopped) noexcept {
        const auto bounds = neighbor_.boundsRevision();
        if (!observed_.owner || stopped.owner || stopped.version <= observed_.version
            || stopped.body.value != observed_.body.value || stopped.source != observed_.source
            || !std::isfinite(stopped.time) || stopped.time < observed_.time
            || stopped.state.velocity != Vec3{} || !bounds || !bounds->identity || !bounds->revision
            || !neighbor_.observationsAvailable(stopped.time))
            return false;
        if (stopped.time != observed_.time || stopped.state != observed_.state
            || *bounds != bounds_)
            filter_ = Filter::shifted;
        observed_ = stopped;
        bounds_ = *bounds;
        return true;
    }
    bool currentBounds() const noexcept {
        return neighbor_.observationsAvailable(observed_.time)
               && neighbor_.boundsRevision() == bounds_;
    }
    MovementStatus prepareFilter(std::span<const MovementChoice> choices,
                                 std::size_t maximumPhases,
                                 WorkBudget& work) noexcept {
        if (filter_ != Filter::shifted)
            return MovementStatus::ready;
        // D declared durations scanned once, O(D) work and O(1) retained state.
        // The outward upper bound covers all start times of the replacement
        // guide without adding clock states to the spatial search.
        double longest{};
        for (const auto& choice : choices) {
            if (!work.consume(choice.durations.size()))
                return MovementStatus::workLimit;
            for (const auto duration : choice.durations)
                longest = std::max(longest, duration);
        }
        if (!work.consume(1))
            return MovementStatus::workLimit;
        using namespace interval_detail;
        const auto phases = static_cast<double>(maximumPhases);
        const auto span = mul({down(phases), up(phases)}, {longest, longest});
        const auto end = translated(span, observed_.time);
        if (!end.valid() || !maximumPhases || longest <= 0)
            return MovementStatus::numericRange;
        exclusion_ = neighbor_.planningExclusion(observed_.time, end.hi);
        return exclusion_ ? MovementStatus::ready : MovementStatus::unsupported;
    }
    bool filtering() const noexcept {
        return filter_ != Filter::released;
    }
    void releaseFilter() noexcept {
        filter_ = Filter::released;
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& path,
                               WorkContext& context) override {
        const auto& request = candidate.request();
        if (!filtering() || request.body.value != observed_.body.value
            || (filter_ == Filter::recorded && request.initial != observed_.state))
            return world_.validate(candidate, path, context);
        if (!currentBounds())
            return {MovementStatus::stale,
                    MovementRefusal::none,
                    MovementCoverage::wholeMovement,
                    revision()};
        // O(1) state and one comparison for a refusal at an identical
        // boundary. A shifted stop checks every phase against a conservative
        // envelope of possible start times. The ordinary host still admits the
        // actual force trace before applying any replacement command.
        if (filter_ == Filter::recorded && candidate.modelRevision() == model_
            && request.terminal == request_.terminal && request.duration == request_.duration) {
            if (!context.work.consume(1))
                return {MovementStatus::workLimit,
                        MovementRefusal::none,
                        MovementCoverage::wholeMovement,
                        revision()};
            return {MovementStatus::refused,
                    MovementRefusal::coverage,
                    MovementCoverage::wholeMovement,
                    revision()};
        }
        const auto check = world_.validate(candidate, path, context);
        if (filter_ == Filter::recorded || check.status != MovementStatus::ready
            || check.coverage != MovementCoverage::wholeMovement)
            return check;
        if (!exclusion_)
            return {MovementStatus::unsupported,
                    MovementRefusal::capability,
                    MovementCoverage::wholeMovement,
                    revision()};
        if (!context.work.consume(1))
            return {MovementStatus::workLimit,
                    MovementRefusal::none,
                    MovementCoverage::wholeMovement,
                    revision()};
        const auto envelope = path.bounds(0, path.duration());
        if (envelope.status != MovementStatus::ready || !envelope.bounds)
            return {envelope.status == MovementStatus::ready ? MovementStatus::invalidInput
                                                             : envelope.status,
                    MovementRefusal::none,
                    MovementCoverage::wholeMovement,
                    revision()};
        if (envelope.bounds->overlaps(*exclusion_))
            return {MovementStatus::refused,
                    MovementRefusal::coverage,
                    MovementCoverage::wholeMovement,
                    revision()};
        return check;
    }

private:
    enum class Filter {
        recorded,
        shifted,
        released
    };
    MovementWorld& world_;
    const simulation::LinearNeighbor& neighbor_;
    MovementObservation observed_;
    SourceRevision bounds_;
    MovementRequest request_;
    SourceRevision model_;
    std::optional<Aabb> exclusion_;
    Filter filter_{Filter::recorded};
};
} // namespace rgn::studio::navigation_detail
