// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include <algorithm>
#include <cmath>

namespace rgn::smoothing_detail {
MovementStatus catmullRom(SmoothingPass& pass, WorkContext& context) {
    if (!pass.reshapingAllowed())
        return MovementStatus::unsupported;
    const auto phases = pass.phases();
    std::pmr::vector<double> intervals(&context.memory);
    std::pmr::vector<SmoothingKnot> knots(&context.memory);
    // P phases, W maximum eligible span: O(P) geometric work (each run
    // advances even on refusal), O(W) scratch, no retained curve. One
    // credit per chord and interior knot. Preparation, model callbacks,
    // exact prices and body checks are separate from this geometric bound.
    while (pass.position() < phases.size()) {
        const auto first = pass.position();
        const auto window = pass.windowEnd();
        auto end = first + 1;
        if (pass.attemptsRemaining() && window > end) {
            intervals.clear();
            knots.clear();
            const auto& initial = phases[first].candidate.request().initial;
            auto previous = initial.position;
            double parameter = 0;
            for (auto i = first; i < window; ++i) {
                if (!context.work.consume(1))
                    return MovementStatus::workLimit;
                const auto& terminal = phases[i].candidate.request().terminal;
                if (terminal.support != initial.support || terminal.hostState != initial.hostState)
                    break;
                const auto position = terminal.position;
                const auto length = (position - previous).length();
                if (!std::isfinite(length))
                    return MovementStatus::numericRange;
                if (length == 0)
                    break;
                const auto interval = std::sqrt(length);
                intervals.push_back(interval);
                parameter += interval;
                previous = position;
            }
            end = first + std::max<std::size_t>(1, intervals.size());
            if (intervals.size() > 1) {
                const auto startTime = phases[first].begin;
                const auto endTime = phases[end - 1].end;
                const auto rate = parameter / (endTime - startTime);
                if (!std::isfinite(rate) || rate == 0)
                    return MovementStatus::numericRange;
                double prefix = 0;
                for (auto i = first; i + 1 < end; ++i) {
                    if (!context.work.consume(1))
                        return MovementStatus::workLimit;
                    const auto& request = phases[i].candidate.request();
                    const auto position = request.terminal.position;
                    const auto next = phases[i + 1].candidate.request().terminal.position;
                    const auto left = intervals[i - first];
                    const auto right = intervals[i - first + 1];
                    const auto total = left + right;
                    const auto before = (position - request.initial.position) / left;
                    const auto after = (next - position) / right;
                    // Derivative at a nonuniform Catmull–Rom knot. Convert
                    // from curve parameter to physical time with one rate
                    // for the run. Outer states keep their original tangents.
                    const auto velocity =
                        (before * (right / total) + after * (left / total)) * rate;
                    if (!velocity.finite())
                        return MovementStatus::numericRange;
                    prefix += left;
                    knots.push_back(
                        {position, velocity, std::lerp(startTime, endTime, prefix / parameter)});
                }
                const auto result = pass.reshape(knots);
                if (result.status != MovementStatus::ready)
                    return result.status;
                if (result.accepted)
                    continue;
            }
        }
        while (pass.position() < end) {
            const auto status = pass.keep();
            if (status != MovementStatus::ready)
                return status;
        }
    }
    return MovementStatus::ready;
}
} // namespace rgn::smoothing_detail
