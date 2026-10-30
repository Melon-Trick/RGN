#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/arrival/arrival_group.h>
#include <rgn/planning/coordination/arrival/arrival_layout.h>

#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>

namespace rgn::planning_detail {
namespace {
using ArrivalGrid = ArrivalGroupGeometry;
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
    const auto layout = inspectArrivalGroup(context, *self);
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
