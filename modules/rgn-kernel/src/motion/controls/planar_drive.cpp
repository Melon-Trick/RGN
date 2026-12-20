// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../../world/planar_basis.h"
#include <rgn/motion/planar_drive.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace rgn {
namespace {
using Status = PlanarDriveStatus;
bool validAmount(double value) noexcept {
    return std::isfinite(value) && value >= 0;
}
bool validRevision(SourceRevision value) noexcept {
    return value.identity && value.revision;
}
bool validInput(const PlanarDriveInput& in) noexcept {
    const auto& observed = in.observed;
    const auto& goal = in.target;
    return observed.body.value && validRevision(observed.source) && observed.version
           && std::isfinite(observed.time) && observed.state.position.finite()
           && observed.state.velocity.finite() && std::isfinite(in.turnRate)
           && std::isfinite(in.step) && in.step > 0 && goal.position.finite()
           && goal.velocity.finite() && goal.facing.finite() && goal.exitVelocity.finite()
           && validAmount(goal.maximumPositionError) && validAmount(goal.minimumExitSpeed)
           && (!goal.alignmentTolerance
               || (validAmount(*goal.alignmentTolerance)
                   && *goal.alignmentTolerance <= std::numbers::pi));
}
bool validAxes(PlanarDriveAxes axes, const PlanarDriveSettings& settings) noexcept {
    const auto [a, b] = axes;
    if (settings.actuation == PlanarActuation::analog) {
        const auto valid = [&](double v) {
            return v == 0 || std::abs(v) >= settings.response.deadZone;
        };
        return std::hypot(a, b) <= 1 && valid(a) && valid(b);
    }
    const auto key = [](double v) { return v == 0 || std::abs(v) == 1; };
    return key(a) && key(b) && (settings.layout.diagonal || a == 0 || b == 0);
}
const AppliedPlanarControl* confirmed(const PlanarDriveSettings& settings,
                                      const PlanarDriveInput& in) noexcept {
    if (!in.applied || in.gate != PlanarControlGate::active)
        return nullptr;
    const auto& previous = *in.applied;
    const auto& observed = in.observed;
    const auto elapsed = observed.time - previous.heldSince;
    return previous.body.value == observed.body.value && previous.source == observed.source
                   && previous.owner == observed.owner && previous.version == observed.version
                   && elapsed >= 0 && elapsed + in.step <= settings.weights.maximumHoldTime
                   && validAxes(previous.axes, settings)
               ? &previous
               : nullptr;
}
double square(Vec3 v) noexcept {
    return dot(v, v);
}
bool within(Vec3 value, double radius) noexcept {
    // O(1) squared comparison avoids a norm per rejected candidate. Preserve
    // scaled hypot for radii whose square would overflow or underflow.
    const auto limit = radius * radius;
    return std::isnormal(limit) ? square(value) <= limit : value.length() <= radius;
}
PlanarDriveAxes
analogAxes(Vec3 normalized, const PlanarControlFrame& frame, double deadZone) noexcept {
    const auto a = dot(normalized, frame.forward), b = dot(normalized, frame.right);
    const auto norm = std::max(1.0, std::hypot(a, b));
    const auto axis = [deadZone](double value) { return std::abs(value) < deadZone ? 0.0 : value; };
    return {axis(a / norm), axis(b / norm)};
}
}

bool PlanarDriveSettings::valid() const noexcept {
    return layout.valid()
           && (actuation == PlanarActuation::discrete || actuation == PlanarActuation::analog)
           && validAmount(response.speed) && response.speed > 0
           && validAmount(response.acceleration) && validAmount(response.turnRate)
           && validAmount(response.turnAcceleration) && validAmount(response.deadZone)
           && response.deadZone < 1 && validAmount(weights.position)
           && validAmount(weights.velocity) && weights.velocity > 0 && validAmount(weights.exit)
           && validAmount(weights.effort) && validAmount(weights.switchCost)
           && validAmount(weights.reversalCost) && validAmount(weights.maximumHoldTime);
}

PlanarDriveResult selectPlanarDrive(const PlanarDriveSettings& settings,
                                    const PlanarDriveInput& in) noexcept {
    switch (in.gate) {
        case PlanarControlGate::manual:
            return {Status::manual, {}};
        case PlanarControlGate::danger:
            return {Status::danger, {}};
        case PlanarControlGate::stale:
            return {Status::stale, {}};
        case PlanarControlGate::active:
        case PlanarControlGate::discontinuity:
        case PlanarControlGate::protectedPhase:
            break;
        default:
            return {Status::invalidInput, {}};
    }
    if (!settings.valid())
        return {Status::invalidSettings, {}};
    if (!validInput(in))
        return {Status::invalidInput, {}};
    const auto& observed = in.observed;
    if (!observed.owner || !validRevision(*observed.owner))
        return {Status::manual, {}};
    const auto& response = settings.response;
    const auto& weights = settings.weights;
    const auto& goal = in.target;
    const auto& state = observed.state;
    const auto up = *settings.layout.up.unit();
    const auto view =
        planar_detail::planarUnit(in.viewForward, up, settings.layout.minimumPlanarFraction);
    // O(1) value reuse for a fixed camera. Identical headings need one
    // projection and normalization, with no cross-tick cache to invalidate.
    const auto facing =
        goal.facing == in.viewForward
            ? view
            : planar_detail::planarUnit(goal.facing, up, settings.layout.minimumPlanarFraction);
    if (!view || !facing)
        return {Status::invalidView, {}};
    const PlanarControlFrame frame{*view, cross(*view, up)};
    // Facing is independent of translation. Solve it once for all candidates.
    // The current view determines this step's axes, never the predicted view.
    const double angle = std::atan2(dot(*facing, frame.right), dot(*facing, frame.forward));
    const auto turnDelta = response.turnAcceleration * in.step;
    const double low = std::max(-response.turnRate, in.turnRate - turnDelta);
    const double high = std::min(response.turnRate, in.turnRate + turnDelta);
    if (low > high)
        return {Status::unreachable, {}};
    const auto turn = std::clamp(angle / in.step, low, high);
    const bool align =
        goal.alignmentTolerance
        && std::max(std::abs(angle), std::abs(angle - turn * in.step)) > *goal.alignmentTolerance;
    const auto planar = [&](Vec3 v) { return v - up * dot(v, up); };
    const auto current = planar(state.velocity);
    const auto desired = planar(goal.velocity);
    const auto exit = planar(goal.exitVelocity);
    const auto displacement = planar(goal.position - state.position);
    const auto distance = response.speed * in.step;
    const auto change = response.acceleration * in.step;
    if (!(distance > 0) || !std::isfinite(distance) || !std::isfinite(change)
        || !std::isfinite(turnDelta) || !current.finite() || !desired.finite() || !exit.finite()
        || !displacement.finite())
        return {Status::invalidInput, {}};
    const auto exitDirection = goal.minimumExitSpeed > 0 ? exit.unit() : std::nullopt;
    if (goal.minimumExitSpeed > 0 && !exitDirection)
        return {Status::invalidInput, {}};
    const auto* previous = align || desired == Vec3{} ? nullptr : confirmed(settings, in);
    if (previous) {
        const auto applied =
            frame.forward * previous->axes.longitudinal + frame.right * previous->axes.lateral;
        // A genuine turn away from the held input must not pay a reversal
        // penalty just for starting to brake or turning on this observation.
        if (dot(applied, desired) <= 0)
            previous = nullptr;
    }
    PlanarDriveResult result{Status::unreachable, {}};
    double best = std::numeric_limits<double>::infinity();

    // At most eight keys plus neutral, or bounded analog alternatives.
    // O(1) time and space. Reuse the measured frame and the acceleration
    // envelope across alternatives. No heap storage or host callback.
    const auto consider = [&](PlanarDriveAxes axes, Vec3 commanded) {
        const auto delta = commanded - current;
        if (!delta.finite())
            return;
        // The input disk is bounded in the local frame. Clamp reconstruction
        // roundoff instead of dropping full-speed inputs at arbitrary headings.
        auto next = commanded;
        if (!within(delta, change)) {
            next = current + delta * (change / delta.length());
            if (!within(next, response.speed) && current.length() > response.speed)
                return;
        }
        if (!next.finite() || (align && next != Vec3{}))
            return;
        if (!within(next, response.speed))
            next = next * (response.speed / next.length());
        if (goal.minimumExitSpeed > 0 && dot(next, *exitDirection) < goal.minimumExitSpeed)
            return;
        const auto error = next * in.step - displacement;
        if (!within(error, goal.maximumPositionError))
            return;
        const auto velocity = next + (state.velocity - current);
        const auto position = state.position + velocity * in.step;
        if (!position.finite() || !velocity.finite())
            return;
        double cost = weights.position * square(error / distance)
                      + weights.velocity * square((next - desired) / response.speed)
                      + weights.exit * square((next - exit) / response.speed)
                      + weights.effort * square((next - current) / response.speed);
        const bool retained = previous && axes == previous->axes;
        if (previous && !retained) {
            const auto prior = previous->axes;
            const auto reversals =
                (axes.longitudinal * prior.longitudinal < 0) + (axes.lateral * prior.lateral < 0);
            cost += weights.switchCost + weights.reversalCost * reversals;
        }
        if (!std::isfinite(cost) || (result.command && cost >= best - settings.layout.tieTolerance))
            return;
        best = cost;
        result = {Status::ready, PlanarDriveCommand{axes, turn, position, velocity, retained}};
    };
    if (align || desired == Vec3{}) {
        consider({}, {});
        return result;
    }
    if (settings.actuation == PlanarActuation::discrete) {
        for (const auto keys : planar_detail::directionsFor(settings.layout)) {
            const auto direction = frame.direction(keys);
            if (dot(direction, desired) <= 0)
                continue;
            consider({static_cast<double>(keys.longitudinal), static_cast<double>(keys.lateral)},
                     direction * response.speed);
        }
    } else {
        const auto analog = [&](PlanarDriveAxes axes) {
            const auto input = frame.forward * axes.longitudinal + frame.right * axes.lateral;
            if (dot(input, desired) > 0)
                consider(axes, input * response.speed);
        };
        analog(analogAxes(desired / response.speed, frame, response.deadZone));
        if (exitDirection)
            analog(analogAxes(*exitDirection, frame, response.deadZone));
        // The unconstrained least-squares velocity is another candidate.
        // Clipping does not prove global optimality after actuation limits.
        const auto sum = weights.velocity + weights.position + weights.exit + weights.effort;
        const auto fitted =
            (desired * weights.velocity + (displacement / in.step) * weights.position
             + exit * weights.exit + current * weights.effort)
            / sum;
        if (fitted.finite())
            analog(analogAxes(fitted / response.speed, frame, response.deadZone));
        if (previous)
            analog(previous->axes);
    }
    consider({}, {});
    return result;
}
} // namespace rgn
