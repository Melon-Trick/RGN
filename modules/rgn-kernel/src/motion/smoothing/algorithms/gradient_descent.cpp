// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include <algorithm>
#include <cmath>

namespace rgn::smoothing_detail {
namespace {
std::optional<double> pathNorm(std::span<const PreparedMovementPhase> phases,
                               std::span<const SmoothingKnot> knots,
                               double fidelityScale,
                               WorkBudget& work) {
    // Compare sqrt(2 * energy). Incremental hypot avoids forming the
    // squares of world lengths, with one credit per phase and O(1) scratch.
    auto previous = phases.front().candidate.request().initial.position;
    double norm = 0;
    for (std::size_t i = 0; i < phases.size(); ++i) {
        if (!work.consume(1))
            return {};
        const auto original = phases[i].candidate.request().terminal.position;
        const auto point = i < knots.size() ? knots[i].position : original;
        norm = std::hypot(norm, (point - previous).length());
        if (i < knots.size() && fidelityScale > 0)
            norm = std::hypot(norm, (point - original).length() * fidelityScale);
        previous = point;
    }
    return std::isfinite(norm) ? std::optional{norm} : std::nullopt;
}

std::optional<Vec3> projectedStep(
    Vec3 current, Vec3 original, Vec3 left, Vec3 right, const SmoothingGradientSettings& settings) {
    const auto drift = current - original;
    // Scale the three gradient terms before adding. The fidelity coefficient
    // step * weight is bounded by the public step limit.
    auto displacement = drift + (left - current) * settings.step + (right - current) * settings.step
                        - drift * (settings.step * settings.fidelityWeight);
    const auto length = displacement.length();
    if (!std::isfinite(length))
        return {};
    if (length > settings.maximumDisplacement)
        displacement = *displacement.unit() * settings.maximumDisplacement;
    const auto candidate = original + displacement;
    if (!candidate.finite())
        return {};
    // Addition at large coordinates can round out of the permitted ball.
    // Preserve the last representable feasible value in that case.
    return (candidate - original).length() <= settings.maximumDisplacement ? candidate : current;
}

MovementStatus optimize(std::span<const PreparedMovementPhase> phases,
                        const SmoothingGradientSettings& settings,
                        std::span<SmoothingKnot> knots,
                        std::span<Vec3> trial,
                        WorkBudget& work,
                        bool& improved) {
    const auto start = phases.front().candidate.request().initial.position;
    const auto end = phases.back().candidate.request().terminal.position;
    // Simultaneous projected updates keep the same energy independent of
    // loop ordering. With fixed endpoints its Hessian has diagonal 2+weight
    // and off-diagonal -1. The bound 1/(4+weight) is sufficient for descent
    // in exact arithmetic. Verify an actual energy decrease before proposing.
    for (std::size_t iteration = 0; iteration < settings.maximumIterations; ++iteration) {
        double maximumStep = 0;
        for (std::size_t i = 0; i < knots.size(); ++i) {
            if (!work.consume(1))
                return MovementStatus::workLimit;
            const auto original = phases[i].candidate.request().terminal.position;
            const auto left = i == 0 ? start : knots[i - 1].position;
            const auto right = i + 1 == knots.size() ? end : knots[i + 1].position;
            const auto next = projectedStep(knots[i].position, original, left, right, settings);
            if (!next)
                return MovementStatus::numericRange;
            const auto movement = (*next - knots[i].position).length();
            if (!std::isfinite(movement))
                return MovementStatus::numericRange;
            maximumStep = std::max(maximumStep, movement);
            trial[i] = *next;
        }
        for (std::size_t i = 0; i < knots.size(); ++i)
            knots[i].position = trial[i];
        if (maximumStep <= settings.convergenceDistance)
            break;
    }
    const auto before = pathNorm(phases, {}, 0, work);
    if (!before)
        return work.exhausted() ? MovementStatus::workLimit : MovementStatus::numericRange;
    const auto after = pathNorm(phases, knots, std::sqrt(settings.fidelityWeight), work);
    if (!after)
        return work.exhausted() ? MovementStatus::workLimit : MovementStatus::numericRange;
    improved = *after < *before;
    return MovementStatus::ready;
}
}

MovementStatus gradientDescent(SmoothingPass& pass, WorkContext& context) {
    if (!pass.reshapingAllowed())
        return MovementStatus::unsupported;
    const auto& settings = *pass.settings().gradient;
    const auto phases = pass.phases();
    std::pmr::vector<SmoothingKnot> knots(&context.memory);
    std::pmr::vector<Vec3> trial(&context.memory);
    // P phases, W maximum window and I iteration cap: O(P*(I+1)) geometric
    // work, O(W) scratch with two reused buffers, no retained path history.
    // Scan each window once, including on refusal. Each node update and
    // energy term is charged; host preparation and physical costs are separate.
    while (pass.position() < phases.size()) {
        const auto first = pass.position();
        const auto window = pass.windowEnd();
        auto end = first + 1;
        if (settings.maximumDisplacement > 0 && pass.attemptsRemaining() && window > end) {
            knots.clear();
            const auto& initial = phases[first].candidate.request().initial;
            for (auto i = first; i < window; ++i) {
                if (!context.work.consume(1))
                    return MovementStatus::workLimit;
                const auto& phase = phases[i];
                const auto& request = phase.candidate.request();
                const auto& terminal = request.terminal;
                if (terminal.support != initial.support || terminal.hostState != initial.hostState
                    || terminal.position == request.initial.position)
                    break;
                knots.push_back({terminal.position, terminal.velocity, phase.end});
            }
            end = first + std::max<std::size_t>(1, knots.size());
            if (knots.size() > 1) {
                knots.pop_back(); // The final state belongs to the fixed end.
                trial.resize(knots.size());
                bool improved = false;
                const auto status = optimize(phases.subspan(first, end - first),
                                             settings,
                                             knots,
                                             trial,
                                             context.work,
                                             improved);
                if (status != MovementStatus::ready)
                    return status;
                if (improved) {
                    const auto result = pass.reshape(knots);
                    if (result.status != MovementStatus::ready)
                        return result.status;
                    if (result.accepted)
                        continue;
                }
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
