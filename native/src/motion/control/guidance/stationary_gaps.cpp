#include <rgn/motion/constraints/stationary_sphere_chord.h>
#include <rgn/motion/control/guidance/stationary_seeds.h>
#include <rgn/motion/control/navigation_stationary_ground.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>

namespace rgn::motion_detail {
namespace {
struct Neck {
    double x, y, normalX, normalY, reach;
};
std::optional<Neck> neck(const NavigationStationaryGroundQuery& query,
                         const NavigationStationaryGroundBody& a,
                         const NavigationStationaryGroundBody& b) {
    const auto first = stationarySphereCenter(a.position, a.centerOffset);
    const auto second = stationarySphereCenter(b.position, b.centerOffset);
    const double ra = static_cast<double>(query.mover.radius) + static_cast<double>(a.radius);
    const double rb = static_cast<double>(query.mover.radius) + static_cast<double>(b.radius);
    const double dx = second[0] - first[0], dy = second[1] - first[1];
    const double d = std::hypot(dx, dy), sum = ra + rb;
    const double envelope = sum + 2. * static_cast<double>(query.seedDeviation);
    // The old square's circumradius is sqrt(2)*R. Intersecting corner envelopes
    // identify nearby disjoint configuration disks whose neck may have no visible
    // corner. This is a geometric bound, not a user distance or collision margin.
    if (!(d > sum) || d * d > 2. * envelope * envelope)
        return std::nullopt;
    const double ux = dx / d, uy = dy / d;
    const double along = (d + ra - rb) / 2.;
    return Neck{first[0] + ux * along,
                first[1] + uy * along,
                -uy,
                ux,
                std::max(ra, rb) + static_cast<double>(query.seedDeviation)};
}
} // namespace
void seedStationaryGapNecks(const NavigationStationaryGroundQuery& query,
                            StationarySeedSink& sink) {
    // B bodies: O(B^2) pair arithmetic/polls, O(1) scratch, at most three proposed
    // points per unordered pair. Sink certification adds up to O(B) body work per
    // point plus terrain/control costs; admitted nodes/arcs and search are separate.
    // The equal-clearance midpoint and two perpendicular exits only propose a
    // medial-axis spine. Numeric reserves can close its midpoint; each exit is
    // therefore submitted independently and ALWAYS recertified by the common sink.
    // No obstacle moves, retry counter, coordinate exception or new setting exists.
    for (std::size_t a = 0; a < query.obstacles.size(); ++a)
        for (std::size_t b = a + 1; b < query.obstacles.size(); ++b) {
            sink.check();
            const auto value = neck(query, query.obstacles[a], query.obstacles[b]);
            if (!value)
                continue;
            for (const int side : {0, -1, 1}) {
                const auto shift = static_cast<double>(side) * value->reach;
                sink.candidate(
                    {static_cast<float>(value->x + shift * value->normalX
                                        - static_cast<double>(query.mover.centerOffset.x)),
                     static_cast<float>(value->y + shift * value->normalY
                                        - static_cast<double>(query.mover.centerOffset.y)),
                     query.mover.position.z});
            }
        }
}
} // namespace rgn::motion_detail
