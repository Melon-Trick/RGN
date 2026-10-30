#include <rgn/motion/constraints/stationary_sphere_chord.h>
#include <rgn/motion/control/guidance/stationary_seed_geometry.h>
#include <rgn/motion/control/guidance/stationary_seeds.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>

namespace rgn::motion_detail {
namespace {
void seedEndpoint(const NavigationStationaryGroundQuery& query,
                  const NavigationStationaryGroundBody& body,
                  Vec3 endpoint,
                  StationarySeedSink& sink) {
    sink.check();
    const auto center = stationarySphereCenter(body.position, body.centerOffset);
    const auto point = stationarySphereCenter(endpoint, query.mover.centerOffset);
    const double sum = static_cast<double>(query.mover.radius) + static_cast<double>(body.radius);
    const double reach = sum + static_cast<double>(query.seedDeviation);
    const auto magnitude =
        std::max(stationarySphereMagnitude(center), stationarySphereMagnitude(point));
    const double radius = sum + stationarySeedReserve(reach, magnitude);
    const double dx = point[0] - center[0], dy = point[1] - center[1];
    const double square = dx * dx + dy * dy;
    const double envelope = reach + radius - sum;
    // Only nearby endpoints inside the old square's circumscribed envelope need
    // these proposals. sqrt(2) is geometric, not a new distance/clearance setting.
    // An endpoint inside the reserved circle has no real tangent in this plane.
    if (!(square > radius * radius) || square > 2. * envelope * envelope)
        return;
    const double tangentLength = std::sqrt(square - radius * radius);
    const double along = radius * radius / square;
    const double side = radius * tangentLength / square;
    for (const int sign : {-1, 1}) {
        const double x = center[0] + along * dx - static_cast<double>(sign) * side * dy;
        const double y = center[1] + along * dy + static_cast<double>(sign) * side * dx;
        // Propose the contact and its outward tangent-ray exit independently:
        // a neighbouring disk may block the exit while leaving the contact free.
        // Extension length uses the existing body envelope and seedDeviation.
        // Rounded anchors are proposals; the common sink certifies whole chords
        // with actual float-added centres, both reserves and the terrain oracle.
        for (const double extension : {0., reach}) {
            sink.candidate({static_cast<float>(x + (x - point[0]) * extension / tangentLength
                                               - static_cast<double>(query.mover.centerOffset.x)),
                            static_cast<float>(y + (y - point[1]) * extension / tangentLength
                                               - static_cast<double>(query.mover.centerOffset.y)),
                            query.mover.position.z});
        }
    }
}
} // namespace
void seedStationaryEndpointTangents(const NavigationStationaryGroundQuery& query,
                                    StationarySeedSink& sink) {
    // B fixed observations, two endpoints, two tangent sides and two points per
    // side: O(B) proposal arithmetic/polls, at most 8B seeds, O(1) local storage.
    // These finite tangent rays repair missing endpoint coverage, not all disk
    // arrangements. The caller invokes this family only for an isolated endpoint.
    // Sink validation adds up to O(B) body visits per point plus terrain/control
    // callbacks; admitted nodes/arcs, allocation, search and retirement are separate.
    // No obstacle moves, new tolerance, budget renewal or movement authority.
    for (const auto& body : query.obstacles)
        for (const auto endpoint : {query.mover.position, query.target})
            seedEndpoint(query, body, endpoint, sink);
}
} // namespace rgn::motion_detail
