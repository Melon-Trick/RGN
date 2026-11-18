// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <rgn/support/interval_arithmetic.h>

namespace rgn::studio::navigation_detail {
class CandidateTrace final : public MovementTrajectory {
public:
    CandidateTrace(const MovementModel& model,
                   const MovementCandidate& candidate,
                   WorkContext& context)
        : CandidateTrace(model, candidate, context, 0, candidate.request().duration) {}
    CandidateTrace(const MovementModel& model,
                   const MovementCandidate& candidate,
                   WorkContext& context,
                   double begin,
                   double end)
        : model_(model), candidate_(candidate), context_(context), begin_(begin), end_(end) {}
    double duration() const noexcept override {
        return end_ - begin_;
    }
    MovementSampleResult sample(double elapsed) override {
        return model_.sample(candidate_, localTime(elapsed), context_);
    }
    MovementBoundsResult bounds(double begin, double end) override {
        if (begin_ == 0)
            return model_.bounds(candidate_, begin, end, context_);
        // The offset addition can round at a subdivision boundary. Enclose
        // the local time range in O(1), within the certified phase window.
        const auto local = interval_detail::translated({begin, end}, begin_);
        if (!local.valid())
            return {MovementStatus::numericRange, {}};
        return model_.bounds(
            candidate_, std::max(begin_, local.lo), std::min(end_, local.hi), context_);
    }

private:
    double localTime(double elapsed) const noexcept {
        return elapsed == duration() ? end_ : begin_ + elapsed;
    }
    const MovementModel& model_;
    const MovementCandidate& candidate_;
    WorkContext& context_;
    double begin_, end_;
};
}
