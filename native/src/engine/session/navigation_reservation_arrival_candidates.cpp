#include <rgn/engine/session/reservation_route_candidates.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>

namespace rgn::engine_detail {
namespace {
struct ArrivalGrid {
    Vec3 along, across;
    std::size_t count{}, rank{};
    float pitch{};
};
bool supported(const MotionPlan& plan) {
    if (plan.segmentCount() != 1 || plan.departure(0) || !plan.constraint()
        || plan.constraint()->stamp().domain != navigation_domains::ground)
        return false;
    return std::ranges::all_of(plan.path().points,
                               [](const auto& point) { return !point.referenceFrame; });
}
/// Deterministic tangent basis; Cartesian axes choose orientation only, never a distance/setting.
std::optional<ArrivalGrid> grid(const ReservationRouteCandidateContext& context) {
    const auto& self = context.occupants[context.self];
    if (!self.start.finite() || !self.goal.finite() || !self.up.finite())
        return std::nullopt;
    const auto up = self.up.normalized(0);
    if (!up.finite() || up == Vec3{})
        return std::nullopt;
    const auto axis = std::abs(up.x) <= std::abs(up.y) && std::abs(up.x) <= std::abs(up.z)
                          ? Vec3{1, 0, 0}
                      : std::abs(up.y) <= std::abs(up.z) ? Vec3{0, 1, 0}
                                                         : Vec3{0, 0, 1};
    ArrivalGrid result;
    result.along = (axis - up * dot(axis, up)).normalized(0);
    result.across = cross(up, result.along);
    for (const auto& other : context.occupants) {
        if (other.goal != self.goal)
            continue;
        if (!other.start.finite() || !other.goal.finite() || !other.up.finite()
            || other.up.normalized(0) != up || !std::isfinite(other.radius) || other.radius < 0
            || !std::isfinite(other.waypointTolerance) || other.waypointTolerance <= 0
            || !std::isfinite(other.arrivalTolerance) || other.arrivalTolerance <= 0)
            return std::nullopt;
        ++result.count;
        // Every possible stop inside two assigned subsets must retain body + tracking separation.
        result.pitch =
            std::max(result.pitch, 2 * (other.radius + context.margin + other.waypointTolerance));
        const auto delta = other.start - self.start;
        const auto lateral = dot(delta, result.across);
        const auto longitudinal = dot(delta, result.along);
        const auto vertical = dot(delta, up);
        if (!std::isfinite(lateral) || !std::isfinite(longitudinal) || !std::isfinite(vertical))
            return std::nullopt;
        result.rank += static_cast<std::size_t>(
            lateral < 0
            || (lateral == 0 && (longitudinal < 0 || (longitudinal == 0 && vertical < 0))));
    }
    if (!std::isfinite(result.pitch))
        return std::nullopt;
    return result;
}
NavigationReservationDestination subset(const ReservationRouteCandidateContext& context,
                                        const ArrivalGrid& layout,
                                        std::size_t option) {
    const auto columns =
        static_cast<std::size_t>(std::ceil(std::sqrt(static_cast<double>(layout.count))));
    const auto rows =
        layout.count / columns + static_cast<std::size_t>(layout.count % columns != 0);
    const auto x =
        (static_cast<double>(layout.rank % columns) - (static_cast<double>(columns) - 1) / 2)
        * static_cast<double>(layout.pitch);
    const auto row = layout.rank / columns;
    const auto y = (static_cast<double>(row) - (static_cast<double>(rows) - 1) / 2)
                   * static_cast<double>(layout.pitch);
    const auto angle = 2 * std::numbers::pi * static_cast<double>(option - 1)
                       / static_cast<double>(context.settings.maximumRoutes);
    const auto offset =
        layout.along * static_cast<float>(x * std::cos(angle) - y * std::sin(angle))
        + layout.across * static_cast<float>(x * std::sin(angle) + y * std::cos(angle));
    const auto& self = context.occupants[context.self];
    return {self.goal + offset, self.waypointTolerance};
}
} // namespace
ReservationRouteCandidateResult
arrivalReservationRouteCandidate(const ReservationRouteCandidateContext& context) {
    if (!supported(context.plan) || !std::isfinite(context.margin) || context.margin < 0)
        return {};
    const auto layout = grid(context);
    if (!layout)
        return {};
    const auto arrival = subset(context, *layout, context.option);
    if (context.option > 1 && arrival.position == subset(context, *layout, 1).position)
        return {PathStatus::noPath, std::nullopt, std::nullopt};
    const auto& self = context.occupants[context.self];
    // This is a finite proposal, not a packing-completeness or terrain certificate.
    // Refuse rather than expand the user's region or silently tighten an unrelated setting.
    if (!reservationArrivalSubsetFits({self.goal, self.arrivalTolerance}, arrival))
        return {PathStatus::noPath, std::nullopt, std::nullopt};
    return {PathStatus::success, context.original, arrival};
}
} // namespace rgn::engine_detail
