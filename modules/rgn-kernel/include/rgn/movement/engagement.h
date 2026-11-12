// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>

namespace rgn {
class MovementExecution;

// Receipt-backed view of one currently applied phase. Retains its model and
// program value. Model-owned program data keep their usual host lifetime.
// Bounds describe the model, and depend on the host to enforce timing and
// tracking. Keeping a copy does not extend authority or promise future effects.
class MovementEngagement {
public:
    const MovementObservation& observation() const noexcept {
        return observation_;
    }
    std::uint64_t receiptSequence() const noexcept {
        return receiptSequence_;
    }
    // Borrowed from this snapshot. Does not transfer authority or ownership of
    // host-owned program data; the snapshot retains the model itself.
    const MovementModel& model() const noexcept {
        return *model_;
    }
    double remaining() const noexcept;
    // Relative to the applied observation. Covers the whole closed interval.
    MovementBoundsResult bounds(double begin, double end, WorkContext&) const;

private:
    friend class MovementExecution;
    MovementEngagement(MovementObservation observation,
                       std::uint64_t sequence,
                       double elapsed,
                       MovementCandidate candidate,
                       std::shared_ptr<const MovementModel> model)
        : observation_(observation), receiptSequence_(sequence), elapsed_(elapsed),
          candidate_(candidate), model_(std::move(model)) {}
    MovementObservation observation_;
    std::uint64_t receiptSequence_;
    double elapsed_;
    MovementCandidate candidate_;
    std::shared_ptr<const MovementModel> model_;
};
} // namespace rgn
