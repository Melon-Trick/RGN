#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>

#include <rgn_editor/actors/actions/settings.h>
#include <rgn_editor/actors/capabilities.h>

#include "assertions.h"

namespace editor_tests {
inline void actionCapabilityDefaults() {
    const rgn_editor::AgentCapabilities caps;
    require(caps.valid() && caps.slopeDegrees == 45 && caps.stepHeight == .5F && caps.jumpRise == 2
                && caps.jumpDistance == 4 && caps.fallDistance == 4 && caps.jumpSpeed == 6
                && caps.climbHeight == 4 && caps.climbSpeed == 1.5F && caps.ladderSpeed == 2,
            "nine capability defaults preserve their prior values");
    std::cout << "action_capability_defaults=9\n";
}
inline std::size_t projectionAxisBounds(const rgn_editor::ActorActionSettings& settings,
                                        float cellSize,
                                        float cellHeight) {
    using rgn::Vec3;
    const float radius = std::max(cellSize, cellHeight) * settings.accessProjectionCells;
    const std::array<float Vec3::*, 3> axes{&Vec3::x, &Vec3::y, &Vec3::z};
    std::size_t cases{};
    for (auto axis : axes) {
        for (float sign : {-1.F, 1.F}) {
            Vec3 point;
            point.*axis = sign * radius;
            require(settings.permitsAccessProjection({}, point, cellSize, cellHeight),
                    "inclusive radius admits its exact boundary in each axis/direction");
            point.*axis =
                std::nextafter(sign * radius, sign * std::numeric_limits<float>::infinity());
            require(!settings.permitsAccessProjection({}, point, cellSize, cellHeight),
                    "one float outside the radius refuses, including a subnormal outside zero");
            point.*axis = std::nextafter(sign * radius, 0.F);
            require(settings.permitsAccessProjection({}, point, cellSize, cellHeight),
                    "one float inside remains admitted");
            ++cases;
        }
    }
    return cases;
}
inline void actionProjectionContracts() {
    rgn_editor::ActorActionSettings settings;
    require(settings.accessProjectionCells == 2,
            "legacy allowance remains two largest cell dimensions");
    std::size_t boundaries{};
    for (float scale : {.25F, 1.F, 4.F})
        for (float heightScale : {.5F, 4.F})
            for (float allowance : {0.F, .5F, 2.F}) {
                settings.accessProjectionCells = allowance;
                boundaries +=
                    projectionAxisBounds(settings, .2F * scale, .1F * scale * heightScale);
            }
    settings.accessProjectionCells = 2;
    for (float scale : {1.e-30F, 1.F, 1.e20F}) {
        const rgn::Vec3 origin{8 * scale, -4 * scale, 2 * scale};
        const auto inside = origin + rgn::Vec3{scale, scale, 0};
        const auto outside = origin + rgn::Vec3{4 * scale, scale, 0};
        require(
            settings.permitsAccessProjection(origin, inside, scale, scale)
                && settings.permitsAccessProjection(inside, origin, scale, scale)
                && !settings.permitsAccessProjection(origin, outside, scale, scale),
            "translated and symmetric Euclidean admission avoids squared float overflow/underflow");
    }
    std::size_t invalidCases{};
    for (float invalid :
         {-1.F, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()}) {
        settings.accessProjectionCells = invalid;
        require(!settings.valid() && !settings.permitsAccessProjection({}, {}, 1, 1),
                "invalid permission never admits even coincident points");
        ++invalidCases;
    }
    settings.accessProjectionCells = 2;
    for (float invalid : {0.F,
                          -1.F,
                          std::numeric_limits<float>::infinity(),
                          std::numeric_limits<float>::quiet_NaN()}) {
        require(!settings.permitsAccessProjection({}, {}, invalid, 1)
                    && !settings.permitsAccessProjection({}, {}, 1, invalid),
                "invalid cell dimensions refuse without choosing another resolution");
        invalidCases += 2;
    }
    for (float invalid : {std::numeric_limits<float>::infinity(),
                          -std::numeric_limits<float>::infinity(),
                          std::numeric_limits<float>::quiet_NaN()}) {
        require(!settings.permitsAccessProjection({invalid, 0, 0}, {}, 1, 1)
                    && !settings.permitsAccessProjection({}, {0, invalid, 0}, 1, 1),
                "nonfinite source/proposal cannot bypass the distance comparison");
        invalidCases += 2;
    }
    const auto maximum = std::numeric_limits<float>::max();
    settings.accessProjectionCells = maximum;
    require(settings.permitsAccessProjection({maximum, 0, 0}, {-maximum, 0, 0}, maximum, maximum),
            "finite user permission is compared without float product/subtraction overflow");
    std::cout << "action_projection_boundaries=" << boundaries
              << " numeric_scales=3 invalid_cases=" << invalidCases << " maximum_range=1\n";
}
} // namespace editor_tests
