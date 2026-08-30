#include <beyond_the_stars/navigation/foundation/hash_mix.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/search/kinematic_state.h>

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace beyond_the_stars::pathfinding_detail {
namespace {

[[nodiscard]] Vec3 normalizedDirection(Int3 direction) noexcept {
    return Vec3{static_cast<float>(direction.x),
                static_cast<float>(direction.y),
                static_cast<float>(direction.z)}
        .normalized();
}

} // namespace

std::size_t KinematicStateHash::operator()(const KinematicState& state) const noexcept {
    const std::size_t coordinateHash = Int3Hash{}(state.coordinate);
    return foundation_detail::combineHash(coordinateHash, static_cast<std::size_t>(state.heading));
}

const std::array<Int3, 26>& kinematicDirections() noexcept {
    static const std::array<Int3, 26> directions = [] {
        std::array<Int3, 26> result{};
        std::size_t index{};
        for (std::int32_t z = -1; z <= 1; ++z) {
            for (std::int32_t y = -1; y <= 1; ++y) {
                for (std::int32_t x = -1; x <= 1; ++x) {
                    if (x != 0 || y != 0 || z != 0)
                        result[index++] = {x, y, z};
                }
            }
        }
        return result;
    }();
    return directions;
}

Vec3 directionForHeading(KinematicHeading heading) noexcept {
    assert(static_cast<std::size_t>(heading) < kinematicDirections().size());
    return normalizedDirection(kinematicDirections()[static_cast<std::size_t>(heading)]);
}

KinematicHeading closestKinematicHeading(Vec3 direction) noexcept {
    direction = direction.normalized();
    KinematicHeading bestHeading{};
    float bestAlignment = -std::numeric_limits<float>::infinity();
    for (std::size_t index = 0; index < kinematicDirections().size(); ++index) {
        const float alignment = dot(direction, normalizedDirection(kinematicDirections()[index]));
        if (alignment > bestAlignment) {
            bestAlignment = alignment;
            bestHeading = static_cast<KinematicHeading>(index);
        }
    }
    return bestHeading;
}

std::optional<KinematicHeading> kinematicHeadingForOffset(Int3 offset) noexcept {
    if (offset.x < -1 || offset.x > 1 || offset.y < -1 || offset.y > 1 || offset.z < -1
        || offset.z > 1 || (offset.x == 0 && offset.y == 0 && offset.z == 0))
        return std::nullopt;

    const std::size_t flattened = static_cast<std::size_t>(offset.z + 1) * 9U
                                  + static_cast<std::size_t>(offset.y + 1) * 3U
                                  + static_cast<std::size_t>(offset.x + 1);
    constexpr std::size_t omittedCenterIndex = 13U;
    const std::size_t heading = flattened < omittedCenterIndex ? flattened : flattened - 1U;
    return static_cast<KinematicHeading>(heading);
}

} // namespace beyond_the_stars::pathfinding_detail
