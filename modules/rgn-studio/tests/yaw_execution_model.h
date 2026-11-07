// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "simulation/yaw_phase.h"

namespace rgn::studio::tests {
using simulation::YawActuatorSettings;
using simulation::YawPhase;

// Authored host model for the fixture. ForceHost reconstructs the linear
// motion from the actuator forces and uses its own admitted angular phase.
struct YawExecutionModel final : MovementModel {
    explicit YawExecutionModel(YawActuatorSettings settings) : settings(settings) {}

    YawActuatorSettings settings;
    SourceRevision revision() const noexcept override {
        return {310, 1};
    }
    MovementPrediction predict(const MovementRequest& request, Vec3, WorkContext&) const override {
        const auto yaw = YawPhase::build(request, settings);
        return {yaw.status,
                yaw.refusal,
                {{},
                 {},
                 request.duration,
                 0,
                 request.initial.support ? MovementContact::continuousSupport
                                         : MovementContact::endpointSupport}};
    }
    static Vec3 position(const MovementRequest& request, double time) {
        const auto u = time / request.duration;
        return request.initial.position
               + (request.terminal.position - request.initial.position) * (u * u * (3 - 2 * u));
    }
    MovementSampleResult
    sample(const MovementCandidate& candidate, double time, WorkContext&) const override {
        const auto& request = candidate.request();
        const auto yaw = YawPhase::build(request, settings);
        if (!yaw.phase)
            return {yaw.status, {}};
        const auto u = time / request.duration;
        const auto rate = (request.terminal.position - request.initial.position) / request.duration;
        return {MovementStatus::ready,
                {position(request, time),
                 rate * (6 * u * (1 - u)),
                 rate * ((6 - 12 * u) / request.duration),
                 yaw.phase->stateAt(time),
                 MovementSampleContact{request.initial.support}}};
    }
    MovementBoundsResult bounds(const MovementCandidate& candidate,
                                double begin,
                                double end,
                                WorkContext&) const override {
        const auto a = position(candidate.request(), begin), b = position(candidate.request(), end);
        const auto lower = [](double a, double b) {
            return a == b ? a : interval_detail::down(std::min(a, b));
        };
        const auto upper = [](double a, double b) {
            return a == b ? a : interval_detail::up(std::max(a, b));
        };
        return {MovementStatus::ready,
                Aabb::fromCorners({lower(a.x, b.x), lower(a.y, b.y), lower(a.z, b.z)},
                                  {upper(a.x, b.x), upper(a.y, b.y), upper(a.z, b.z)})};
    }
};

} // namespace rgn::studio::tests
