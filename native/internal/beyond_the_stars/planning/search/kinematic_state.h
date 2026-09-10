#pragma once

#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace beyond_the_stars::pathfinding_detail {

using KinematicHeading = std::uint8_t;

struct KinematicState {
    Int3 coordinate{};
    KinematicHeading heading{};

    constexpr bool operator==(const KinematicState&) const noexcept = default;
};

struct KinematicStateHash {
    [[nodiscard]] std::size_t operator()(const KinematicState& state) const noexcept;
};

[[nodiscard]] Vec3 normalizedDirection(Int3 direction) noexcept;
[[nodiscard]] const std::array<Int3, 26>& kinematicDirections() noexcept;
[[nodiscard]] Vec3 directionForHeading(KinematicHeading heading) noexcept;
[[nodiscard]] KinematicHeading closestKinematicHeading(Vec3 direction) noexcept;
[[nodiscard]] std::optional<KinematicHeading> kinematicHeadingForOffset(Int3 offset) noexcept;

} // namespace beyond_the_stars::pathfinding_detail
