// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include <algorithm>
#include <cmath>

namespace rgn::smoothing_detail {
namespace {
struct Node {
    Vec3 position{}, second{};
    double interval{}, diagonal{}, factor{};
    double adjointLeft{}, adjointRight{}, left{}, right{};
};
bool debit(WorkContext& context, std::size_t count = 1) {
    return context.work.consume(count);
}
bool positive(double value) {
    return std::isfinite(value) && value > 0;
}
MovementStatus factor(std::span<Node> nodes, WorkContext& context) {
    // The internal natural-spline matrix is symmetric and strictly diagonally
    // dominant for finite positive intervals. Its Thomas/LDL elimination has
    // O(N) time and storage, no pivot search or dense matrix. Numerical range
    // failures are explicit; these assumptions do not hold for arbitrary systems.
    for (std::size_t i = 1; i + 1 < nodes.size(); ++i) {
        if (!debit(context))
            return MovementStatus::workLimit;
        auto& node = nodes[i];
        const auto before = nodes[i - 1].interval;
        node.diagonal = 2 * (before + node.interval);
        if (i > 1) {
            node.factor = before / nodes[i - 1].diagonal;
            node.diagonal -= node.factor * before;
        }
        if (!positive(node.diagonal) || !std::isfinite(node.factor))
            return MovementStatus::numericRange;
    }
    return MovementStatus::ready;
}
MovementStatus seconds(std::span<Node> nodes, WorkContext& context) {
    const auto count = nodes.size();
    for (std::size_t i = 1; i + 1 < count; ++i) {
        if (!debit(context))
            return MovementStatus::workLimit;
        auto& node = nodes[i];
        const auto before = (node.position - nodes[i - 1].position) / nodes[i - 1].interval;
        const auto after = (nodes[i + 1].position - node.position) / node.interval;
        node.second = (after - before) * 6;
        if (i > 1)
            node.second = node.second - nodes[i - 1].second * node.factor;
        if (!node.second.finite())
            return MovementStatus::numericRange;
    }
    for (auto i = count - 2; i > 0; --i) {
        if (!debit(context))
            return MovementStatus::workLimit;
        auto& node = nodes[i];
        node.second = (node.second - nodes[i + 1].second * node.interval) / node.diagonal;
        if (!node.second.finite())
            return MovementStatus::numericRange;
    }
    return MovementStatus::ready;
}
MovementStatus sensitivities(std::span<Node> nodes, WorkContext& context) {
    const auto count = nodes.size();
    nodes[1].adjointLeft = -nodes[0].interval / 6;
    nodes[count - 2].adjointRight = nodes[count - 2].interval / 6;
    // Two adjoint RHS, using the same symmetric factorization. Their transpose
    // action gives both endpoint-velocity gradients without N spline solves.
    // O(N) charged work and storage; no finite-difference probes.
    for (std::size_t i = 1; i + 1 < count; ++i) {
        if (!debit(context))
            return MovementStatus::workLimit;
        auto& node = nodes[i];
        if (i > 1) {
            node.adjointLeft -= nodes[i - 1].adjointLeft * node.factor;
            node.adjointRight -= nodes[i - 1].adjointRight * node.factor;
        }
    }
    for (auto i = count - 2; i > 0; --i) {
        if (!debit(context))
            return MovementStatus::workLimit;
        auto& node = nodes[i];
        node.adjointLeft =
            (node.adjointLeft - nodes[i + 1].adjointLeft * node.interval) / node.diagonal;
        node.adjointRight =
            (node.adjointRight - nodes[i + 1].adjointRight * node.interval) / node.diagonal;
        if (!std::isfinite(node.adjointLeft) || !std::isfinite(node.adjointRight))
            return MovementStatus::numericRange;
    }
    nodes[1].left = 1 / nodes[0].interval;
    nodes[count - 2].right = -1 / nodes[count - 2].interval;
    for (std::size_t i = 1; i + 1 < count; ++i) {
        if (!debit(context))
            return MovementStatus::workLimit;
        const auto before = 6 / nodes[i - 1].interval;
        const auto after = 6 / nodes[i].interval;
        const std::array weights{before, -(before + after), after};
        for (std::size_t local = 0; local < weights.size(); ++local) {
            const auto j = i + local - 1;
            if (j && j + 1 < count) {
                nodes[j].left += weights[local] * nodes[i].adjointLeft;
                nodes[j].right += weights[local] * nodes[i].adjointRight;
            }
        }
    }
    return MovementStatus::ready;
}
MovementStatus
fit(std::span<Node> nodes, Vec3 initialVelocity, Vec3 terminalVelocity, WorkContext& context) {
    const auto count = nodes.size();
    const auto initial = (nodes[1].position - nodes[0].position) / nodes[0].interval
                         - nodes[1].second * (nodes[0].interval / 6);
    const auto terminal =
        (nodes.back().position - nodes[count - 2].position) / nodes[count - 2].interval
        + nodes[count - 2].second * (nodes[count - 2].interval / 6);
    const auto residualLeft = initialVelocity - initial;
    const auto residualRight = terminalVelocity - terminal;
    double leftNorm{};
    for (std::size_t i = 1; i + 1 < count; ++i) {
        if (!debit(context))
            return MovementStatus::workLimit;
        const auto& node = nodes[i];
        leftNorm = std::hypot(leftNorm, node.left);
        if (!std::isfinite(node.right))
            return MovementStatus::numericRange;
    }
    if (!positive(leftNorm) || !residualLeft.finite() || !residualRight.finite())
        return MovementStatus::numericRange;
    for (std::size_t i = 1; i + 1 < count; ++i) {
        if (!debit(context))
            return MovementStatus::workLimit;
        nodes[i].left /= leftNorm;
    }
    // Orthogonalize the two constraint rows, with one fixed second pass.
    // This QR projection minimizes sum |delta(position_i)|^2 subject to the
    // two boundary velocities, without normal equations or a hidden weight.
    // O(N) time/scratch, independent of spatial dimension (three fixed RHS).
    double crossTerm{};
    for (unsigned pass = 0; pass < 2; ++pass) {
        double correction{};
        for (std::size_t i = 1; i + 1 < count; ++i) {
            if (!debit(context))
                return MovementStatus::workLimit;
            correction = std::fma(nodes[i].left, nodes[i].right, correction);
        }
        crossTerm += correction;
        for (std::size_t i = 1; i + 1 < count; ++i) {
            if (!debit(context))
                return MovementStatus::workLimit;
            nodes[i].right = std::fma(-nodes[i].left, correction, nodes[i].right);
        }
    }
    double rightNorm{};
    for (std::size_t i = 1; i + 1 < count; ++i) {
        if (!debit(context))
            return MovementStatus::workLimit;
        rightNorm = std::hypot(rightNorm, nodes[i].right);
    }
    if (!std::isfinite(crossTerm) || !std::isfinite(rightNorm))
        return MovementStatus::numericRange;
    const auto first = residualLeft / leftNorm;
    Vec3 second{};
    if (count > 3) {
        if (!positive(rightNorm) || !std::isfinite(crossTerm))
            return MovementStatus::numericRange;
        second = (residualRight - first * crossTerm) / rightNorm;
    }
    // With one free knot there is only one independent scalar constraint per
    // component. Satisfy the first; the realized-curve check rejects an
    // incompatible other endpoint. No least-squares relaxation of a hard edge.
    if (!first.finite() || !second.finite())
        return MovementStatus::numericRange;
    for (std::size_t i = 1; i + 1 < count; ++i) {
        if (!debit(context))
            return MovementStatus::workLimit;
        auto& node = nodes[i];
        const auto right = count > 3 ? node.right / rightNorm : 0.;
        node.position = node.position + first * node.left + second * right;
        if (!node.position.finite())
            return MovementStatus::numericRange;
    }
    return MovementStatus::ready;
}
MovementStatus buildKnots(std::span<const PreparedMovementPhase> phases,
                          std::size_t first,
                          std::size_t end,
                          const SmoothingNaturalSettings& settings,
                          std::pmr::vector<Node>& nodes,
                          std::pmr::vector<SmoothingKnot>& knots,
                          WorkContext& context) {
    const auto count = end - first + 1;
    if (!debit(context, count))
        return MovementStatus::workLimit;
    nodes.assign(count, {});
    const auto& initial = phases[first].candidate.request().initial;
    const auto& terminal = phases[end - 1].candidate.request().terminal;
    for (std::size_t i = 0; i + 1 < count; ++i) {
        if (!debit(context))
            return MovementStatus::workLimit;
        const auto& phase = phases[first + i];
        nodes[i].interval = phase.end - phase.begin;
        nodes[i + 1].position = phase.candidate.request().terminal.position - initial.position;
        if (!positive(nodes[i].interval) || !nodes[i + 1].position.finite())
            return MovementStatus::numericRange;
    }
    for (auto operation : {factor, seconds, sensitivities}) {
        const auto status = operation(nodes, context);
        if (status != MovementStatus::ready)
            return status;
    }
    auto status = fit(nodes, initial.velocity, terminal.velocity, context);
    if (status != MovementStatus::ready)
        return status;
    status = seconds(nodes, context);
    if (status != MovementStatus::ready)
        return status;
    knots.resize(count - 2);
    for (std::size_t i = 1; i + 1 < count; ++i) {
        if (!debit(context))
            return MovementStatus::workLimit;
        const auto& node = nodes[i];
        const auto position = initial.position + node.position;
        const auto velocity = (nodes[i + 1].position - node.position) / node.interval
                              - (node.second * 2 + nodes[i + 1].second) * (node.interval / 6);
        if (!position.finite() || !velocity.finite())
            return MovementStatus::numericRange;
        const auto& previous = phases[first + i - 1];
        const auto distance = (position - previous.candidate.request().terminal.position).length();
        if (!std::isfinite(distance))
            return MovementStatus::numericRange;
        if (distance > settings.maximumDisplacement)
            return MovementStatus::refused;
        knots[i - 1] = {position, velocity, previous.end};
    }
    return MovementStatus::ready;
}
}
MovementStatus naturalCubic(SmoothingPass& pass, WorkContext& context) {
    if (!pass.reshapingAllowed())
        return MovementStatus::unsupported;
    if (!pass.settings().natural)
        return MovementStatus::invalidSettings;
    const auto& settings = *pass.settings().natural;
    const auto phases = pass.phases();
    std::pmr::vector<Node> nodes(&context.memory);
    std::pmr::vector<SmoothingKnot> knots(&context.memory);
    // P phases and W maximum eligible span: O(P) geometric work, O(W) scratch,
    // zero retained solver storage. Each run advances on acceptance OR refusal;
    // no overlapping length-W retry at every node. All factor/adjoint/QR passes
    // are fixed linear sweeps. Model, exact price, body and allocation costs
    // are additional and remain in the existing shared preparation protocol.
    while (pass.position() < phases.size()) {
        const auto first = pass.position();
        auto end = first;
        const auto& initial = phases[first].candidate.request().initial;
        while (end < pass.windowEnd()) {
            if (!debit(context))
                return MovementStatus::workLimit;
            const auto& phase = phases[end];
            const auto& program = phase.candidate.program();
            const auto& terminal = phase.candidate.request().terminal;
            if (terminal.support != initial.support || terminal.hostState != initial.hostState
                || program.initialVelocityChange != Vec3{}
                || program.terminalVelocityChange != Vec3{}
                || !phase.model->cubicReference(phase.candidate))
                break;
            ++end;
        }
        end = std::max(end, first + 1);
        if (pass.attemptsRemaining() && end > first + 1) {
            const auto status = buildKnots(phases, first, end, settings, nodes, knots, context);
            if (status != MovementStatus::ready && status != MovementStatus::refused)
                return status;
            if (status == MovementStatus::ready) {
                const auto trial = pass.reshape(knots, {settings.maximumAccelerationError, true});
                if (trial.status != MovementStatus::ready)
                    return trial.status;
                if (trial.accepted)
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
