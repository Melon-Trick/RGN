// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>

namespace rgn::studio::navigation_detail {
// Attempt-local planning view. It borrows the same physical world for all
// other candidates. The view outlives execution and drops the filter before
// the plan hands off the route. No graph edits or retained search records.
class RefusedDeparture final : public MovementWorld {
public:
    RefusedDeparture(MovementWorld& world,
                     MovementObservation observed,
                     SourceRevision bounds,
                     const MovementCandidate& candidate) noexcept
        : world_(world), observed_(observed), bounds_(bounds), request_(candidate.request()),
          model_(candidate.modelRevision()) {}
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
        if (!observed_.owner || stopped.owner || stopped.version <= observed_.version
            || stopped.body.value != observed_.body.value || stopped.source != observed_.source
            || stopped.time != observed_.time || stopped.state != observed_.state
            || stopped.state.velocity != Vec3{})
            return false;
        observed_ = stopped;
        return true;
    }
    SourceRevision bounds() const noexcept {
        return bounds_;
    }
    bool filtering() const noexcept {
        return filtering_;
    }
    void releaseFilter() noexcept {
        filtering_ = false;
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& path,
                               WorkContext& context) override {
        const auto& request = candidate.request();
        // O(1) work and storage for the exact settled departure. A different
        // pose, model, duration or destination keeps its usual validation.
        if (filtering_ && candidate.modelRevision() == model_
            && request.body.value == request_.body.value && request.initial == request_.initial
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
        return world_.validate(candidate, path, context);
    }

private:
    MovementWorld& world_;
    MovementObservation observed_;
    SourceRevision bounds_;
    MovementRequest request_;
    SourceRevision model_;
    bool filtering_{true};
};
} // namespace rgn::studio::navigation_detail
