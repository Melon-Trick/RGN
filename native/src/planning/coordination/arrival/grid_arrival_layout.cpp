#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/arrival/arrival_layout.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>

namespace rgn::planning_detail {
namespace {
struct ArrivalGrid {
    Vec3 along, across;
    std::size_t count{}, rank{};
    float pitch{};
};
/// Deterministic tangent basis; Cartesian axes choose orientation only, never a distance/setting.
std::optional<ArrivalGrid> grid(const ArrivalLayoutContext& context,
                                const ArrivalLayoutOccupant& self) {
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
    for (std::size_t index = 0; index < context.occupants.size(); ++index) {
        const auto observation = context.occupants.at(index);
        if (!observation)
            return std::nullopt;
        const auto& other = *observation;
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
ArrivalSubset subset(const ArrivalLayoutContext& context,
                     const ArrivalGrid& layout,
                     std::size_t option,
                     const ArrivalLayoutOccupant& self) {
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
                       / static_cast<double>(context.maximumOptions);
    const auto offset =
        layout.along * static_cast<float>(x * std::cos(angle) - y * std::sin(angle))
        + layout.across * static_cast<float>(x * std::sin(angle) + y * std::cos(angle));
    return {self.goal + offset, self.waypointTolerance};
}
} // namespace
ArrivalLayoutResult gridArrivalLayout(const ArrivalLayoutContext& context) noexcept {
    if (context.self >= context.occupants.size() || !context.option
        || context.option >= context.maximumOptions || !std::isfinite(context.margin)
        || context.margin < 0)
        return {};
    const auto self = context.occupants.at(context.self);
    if (!self)
        return {};
    const auto layout = grid(context, *self);
    if (!layout)
        return {};
    const auto arrival = subset(context, *layout, context.option, *self);
    if (context.option > 1 && arrival.position == subset(context, *layout, 1, *self).position)
        return {ArrivalLayoutStatus::unavailable, std::nullopt};
    // This is a finite proposal, not a packing-completeness or terrain certificate.
    // Refuse rather than expand the user's region or silently tighten an unrelated setting.
    if (!arrivalSubsetFits({self->goal, self->arrivalTolerance}, arrival))
        return {ArrivalLayoutStatus::unavailable, std::nullopt};
    return {ArrivalLayoutStatus::success, arrival};
}
} // namespace rgn::planning_detail
