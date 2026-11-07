// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>

namespace rgn::studio::navigation_detail {
class CandidateTrace final : public MovementTrajectory {
public:
    CandidateTrace(const MovementModel& model,
                   const MovementCandidate& candidate,
                   WorkContext& context)
        : model_(model), candidate_(candidate), context_(context) {}
    double duration() const noexcept override {
        return candidate_.request().duration;
    }
    MovementSampleResult sample(double elapsed) override {
        return model_.sample(candidate_, elapsed, context_);
    }
    MovementBoundsResult bounds(double begin, double end) override {
        return model_.bounds(candidate_, begin, end, context_);
    }

private:
    const MovementModel& model_;
    const MovementCandidate& candidate_;
    WorkContext& context_;
};
}
