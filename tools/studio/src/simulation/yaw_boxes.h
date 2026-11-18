// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/support/interval_arithmetic.h>
#include <rgn/world/geometry.h>

namespace rgn::studio::simulation {
enum class YawChart {
    direct,
    opposite
};
struct YawHeading {
    double cosine, sine;
    [[nodiscard]] Vec3 rotate(Vec3 local) const noexcept {
        return {cosine * local.x + sine * local.z, local.y, -sine * local.x + cosine * local.z};
    }
};

// The parameter is tan(yaw / 2) in [-1, 1] around the chart's reference
// heading. The two charts cover yaw without an unbounded tangent. Positive
// rotation maps +X toward -Z. The reference position does not rotate.
class YawRange {
public:
    [[nodiscard]] static std::optional<YawRange>
    fromCayley(double minimum, double maximum, YawChart chart) noexcept;
    // Presentation of one observed pose, never a collision bound.
    [[nodiscard]] static std::optional<YawHeading> displayHeading(double parameter,
                                                                  YawChart chart) noexcept;
    [[nodiscard]] std::optional<Aabb> outer(const Aabb& reference, const Aabb& part) const noexcept;
    [[nodiscard]] std::optional<Aabb> inner(const Aabb& reference, const Aabb& part) const noexcept;

private:
    YawRange(interval_detail::Interval cosine, interval_detail::Interval sine) noexcept
        : cosine_(cosine), sine_(sine) {}
    std::optional<Aabb> rotated(const Aabb& part) const noexcept;
    interval_detail::Interval cosine_, sine_;
};

// Host-owned read-only bound for the same trajectory and local time domain
// as the reference path. Each call is O(1) and allocation-free. An empty
// result means that the requested orientation interval is uncovered.
class YawSweep {
public:
    virtual ~YawSweep() = default;
    virtual std::optional<YawRange> yawRange(double begin, double end) const noexcept = 0;
};
}
