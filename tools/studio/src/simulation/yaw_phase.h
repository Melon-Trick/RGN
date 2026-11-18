// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "yaw_boxes.h"
#include <rgn/movement/movement.h>

namespace rgn::studio::simulation {
struct YawActuatorSettings {
    YawChart chart;
    double maximumSpeed, maximumAcceleration; // Radians per second and per second squared.
};

struct YawPhaseBuild;

// Studio actuator law. The host state's binary64 token is a Cayley parameter
// in the world revision's chart. The cubic starts and ends at angular rest.
class YawPhase final : public YawSweep {
public:
    [[nodiscard]] static YawPhaseBuild build(const MovementRequest&,
                                             const YawActuatorSettings&) noexcept;
    [[nodiscard]] std::uint64_t stateAt(double time) const noexcept;
    std::optional<YawRange> yawRange(double begin, double end) const noexcept override;

private:
    YawPhase(double initial, double terminal, double duration, YawChart chart) noexcept
        : initial_(initial), terminal_(terminal), duration_(duration), chart_(chart) {}
    double parameter(double time) const noexcept;
    double initial_, terminal_, duration_;
    YawChart chart_;
};

struct YawPhaseBuild {
    MovementStatus status;
    MovementRefusal refusal{MovementRefusal::none};
    std::optional<YawPhase> phase{};
};
}
