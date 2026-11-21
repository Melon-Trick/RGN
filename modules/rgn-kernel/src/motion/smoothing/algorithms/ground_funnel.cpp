// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/ground_corridor.h"
#include "../detail/keep.h"
#include <algorithm>
#include <cmath>

namespace rgn::smoothing_detail {
namespace {
bool sameXZ(Vec3 a, Vec3 b) noexcept {
    return a.x == b.x && a.z == b.z;
}

MovementStatus pull(Vec3 start,
                    Vec3 goal,
                    std::span<const GroundPortal> portals,
                    std::pmr::vector<Vec3>& points,
                    WorkBudget& work) {
    points.clear();
    points.push_back(start);
    auto apex = start;
    auto left = start, right = start;
    std::size_t leftPortal = 0, rightPortal = 0;
    // K internal portals and J emitted turns. Tighten each boundary until it
    // crosses the other. Restart after the emitted corner's portal. Worst-case
    // O(K*(J+1)) charged visits, O(J) reused output, O(1) other scratch.
    for (std::size_t index = 0; index <= portals.size(); ++index) {
        if (!work.consume(1))
            return MovementStatus::workLimit;
        const auto portal = index == portals.size() ? GroundPortal{goal, goal} : portals[index];
        const auto rightSide = turnXZ(apex, right, portal.right);
        const auto acrossLeft = turnXZ(apex, left, portal.right);
        if (!std::isfinite(rightSide) || !std::isfinite(acrossLeft))
            return MovementStatus::numericRange;
        if (rightSide >= 0) {
            if (sameXZ(apex, right) || acrossLeft <= 0) {
                right = portal.right;
                rightPortal = index;
            } else {
                points.push_back(left);
                apex = left;
                right = apex;
                index = leftPortal;
                rightPortal = index;
                continue;
            }
        }
        const auto leftSide = turnXZ(apex, left, portal.left);
        const auto acrossRight = turnXZ(apex, right, portal.left);
        if (!std::isfinite(leftSide) || !std::isfinite(acrossRight))
            return MovementStatus::numericRange;
        if (leftSide <= 0) {
            if (sameXZ(apex, left) || acrossRight >= 0) {
                left = portal.left;
                leftPortal = index;
            } else {
                points.push_back(right);
                apex = right;
                left = apex;
                index = rightPortal;
                leftPortal = index;
            }
        }
    }
    if (!sameXZ(points.back(), goal))
        points.push_back(goal);
    return MovementStatus::ready;
}

MovementStatus buildKnots(const GroundFrame& frame,
                          std::span<const PreparedMovementPhase> phases,
                          std::span<Vec3> points,
                          std::pmr::vector<SmoothingKnot>& knots,
                          WorkBudget& work) {
    knots.clear();
    if (points.size() < 2 || points.size() - 1 > phases.size())
        return MovementStatus::refused;
    const double height = points.front().y;
    const auto& initial = phases.front().candidate.request().initial;
    points.front() = initial.position;
    points.back() = phases.back().candidate.request().terminal.position;
    double oldLength = 0, newLength = 0;
    for (const auto& phase : phases) {
        if (!work.consume(1))
            return MovementStatus::workLimit;
        const auto& request = phase.candidate.request();
        oldLength += (request.terminal.position - request.initial.position).length();
    }
    for (std::size_t index = 1; index < points.size(); ++index) {
        if (!work.consume(1))
            return MovementStatus::workLimit;
        if (index + 1 < points.size()) {
            auto local = points[index];
            local.y = height;
            const auto world = frame.toWorld(local);
            if (!world)
                return MovementStatus::numericRange;
            points[index] = *world;
        }
        const auto length = (points[index] - points[index - 1]).length();
        if (length == 0)
            return MovementStatus::refused;
        newLength += length;
    }
    if (!std::isfinite(oldLength) || !std::isfinite(newLength))
        return MovementStatus::numericRange;
    if (newLength > oldLength || (newLength == oldLength && points.size() - 1 == phases.size()))
        return MovementStatus::refused;
    double distance = 0;
    for (std::size_t index = 1; index + 1 < points.size(); ++index) {
        if (!work.consume(1))
            return MovementStatus::workLimit;
        distance += (points[index] - points[index - 1]).length();
        // Stops at the turns preserve both incident straight references.
        // Duration and dynamics remain subject to the host's physical checks.
        knots.push_back({points[index],
                         {},
                         std::lerp(phases.front().begin, phases.back().end, distance / newLength)});
    }
    return MovementStatus::ready;
}
}

MovementStatus groundFunnel(SmoothingPass& pass, WorkContext& context) {
    const auto surface = pass.groundSurface();
    if (!surface || !surface->mesh || !pass.reshapingAllowed())
        return MovementStatus::unsupported;
    const auto frame = surface->mesh->frame();
    GroundCorridor corridor(*surface->mesh, context);
    std::pmr::vector<Vec3> points(&context.memory);
    std::pmr::vector<SmoothingKnot> knots(&context.memory);
    while (pass.position() < pass.phases().size()) {
        if (!pass.attemptsRemaining())
            return keepUntil(pass, pass.phases().size());
        const auto first = pass.position();
        const auto& initial = pass.phases()[first].candidate.request().initial;
        auto end = first;
        if (initial.support) {
            while (end < pass.windowEnd()) {
                if (!context.work.consume(1))
                    return MovementStatus::workLimit;
                const auto& state = pass.phases()[end].candidate.request().terminal;
                if (state.support != initial.support || state.hostState != initial.hostState)
                    break;
                ++end;
            }
        }
        if (end > first + 1) {
            const auto phases = pass.phases().subspan(first, end - first);
            auto status = corridor.trace(phases, surface->maximumProjectionDistance);
            if (status == MovementStatus::ready) {
                const auto start = frame.toLocal(initial.position);
                const auto goal =
                    frame.toLocal(phases.back().candidate.request().terminal.position);
                if (!start || !goal)
                    return MovementStatus::numericRange;
                status = pull(*start, *goal, corridor.portals(), points, context.work);
            }
            if (status == MovementStatus::ready)
                status = buildKnots(frame, phases, points, knots, context.work);
            if (status == MovementStatus::ready) {
                const auto trial = pass.reshapeStraight(end, knots);
                if (trial.status != MovementStatus::ready)
                    return trial.status;
                if (trial.accepted)
                    continue;
            } else if (status != MovementStatus::refused) {
                return status;
            }
        }
        const auto status = keepUntil(pass, std::max(first + 1, end));
        if (status != MovementStatus::ready)
            return status;
    }
    return MovementStatus::ready;
}
}
