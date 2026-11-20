// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/keep.h"
#include <algorithm>
#include <cmath>

namespace rgn::smoothing_detail {
namespace {
MovementStatus buildKnots(std::span<const PreparedMovementPhase> phases,
                          std::pmr::vector<SmoothingKnot>& knots,
                          WorkBudget& work) {
    const auto start = phases.front().begin;
    const auto end = phases.back().end;
    const auto intervals = static_cast<double>(phases.size());
    const auto period = (end - start) / intervals;
    if (!std::isfinite(period) || period <= 0)
        return MovementStatus::numericRange;

    knots.clear();
    for (std::size_t index = 0; index + 1 < phases.size(); ++index) {
        if (!work.consume(1))
            return MovementStatus::workLimit;
        const auto& request = phases[index].candidate.request();
        const auto center = request.terminal.position;
        const auto left = request.initial.position - center;
        const auto right = phases[index + 1].candidate.request().terminal.position - center;
        // Cubic uniform B-spline knot basis (1,4,1)/6 and derivative (-1,0,1)/2.
        // Use displacements to avoid averaging large absolute coordinates.
        const auto position = center + (left / 6 + right / 6);
        const auto velocity = (right * .5 - left * .5) / period;
        if (!position.finite() || !velocity.finite())
            return MovementStatus::numericRange;
        const auto ratio = static_cast<double>(index + 1) / intervals;
        knots.push_back({position, velocity, std::lerp(start, end, ratio)});
    }
    return MovementStatus::ready;
}
}

MovementStatus cubicBSpline(SmoothingPass& pass, WorkContext& context) {
    if (!pass.reshapingAllowed())
        return MovementStatus::unsupported;
    const auto phases = pass.phases();
    std::pmr::vector<SmoothingKnot> knots(&context.memory);
    // P phases, W maximum eligible window: O(P) basis and eligibility work
    // with O(W) temporary knots and no retained solver state. Model realization,
    // collision sweeps, exact cost checks and final storage belong to the pass.
    // Only inner knots use the spline basis. The model realizes the two end
    // joins with their protected states and times.
    while (pass.position() < phases.size()) {
        const auto first = pass.position();
        auto end = first + 1;
        if (pass.attemptsRemaining() && pass.windowEnd() > end) {
            const auto& initial = phases[first].candidate.request().initial;
            end = first;
            while (end < pass.windowEnd()) {
                if (!context.work.consume(1))
                    return MovementStatus::workLimit;
                const auto& request = phases[end].candidate.request();
                if (request.terminal.support != initial.support
                    || request.terminal.hostState != initial.hostState
                    || request.terminal.position == request.initial.position)
                    break;
                ++end;
            }
            end = std::max(end, first + 1);
            if (end > first + 1) {
                const auto status =
                    buildKnots(phases.subspan(first, end - first), knots, context.work);
                if (status != MovementStatus::ready)
                    return status;
                const auto trial = pass.reshape(knots);
                if (trial.status != MovementStatus::ready)
                    return trial.status;
                if (trial.accepted)
                    continue;
            }
        }
        const auto status = keepUntil(pass, end);
        if (status != MovementStatus::ready)
            return status;
    }
    return MovementStatus::ready;
}
} // namespace rgn::smoothing_detail
