// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>

namespace rgn {
// Host-defined reference trace with exact endpoint samples only. Interior shape
// comes exclusively from enclose; no interpolation or physical feasibility is
// invented. The caller validates states and positive finite duration first.
// Initial state/context are borrowed and outlive this call-local view.
class EndpointTrajectory : public MovementTrajectory {
public:
    EndpointTrajectory(const MovementState& initial,
                       MovementState terminal,
                       double duration,
                       WorkContext&) noexcept;
    double duration() const noexcept final;
    MovementSampleResult sample(double elapsed) final;
    MovementBoundsResult bounds(double begin, double end) final;

protected:
    // Same grant/resource as the caller. Charge actual host query work here;
    // the base already charges one dispatch credit and verifies endpoint enclosure.
    virtual MovementBoundsResult enclose(double begin, double end, WorkContext&) = 0;

private:
    const MovementState& initial_;
    const MovementState terminal_;
    const double duration_;
    WorkContext& context_;
};
}
