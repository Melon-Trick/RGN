#include <rgn/planning/coordination/arrival/arrival_group.h>
#include <rgn/planning/coordination/arrival/arrival_layout.h>
#include <rgn/planning/coordination/arrival/arrival_placement.h>

#include <cmath>
#include <numbers>
#include <optional>

namespace rgn::planning_detail {
ArrivalLayoutResult perimeterArrivalLayout(const ArrivalLayoutContext& context) noexcept {
    if (context.self >= context.occupants.size() || !context.option
        || context.option >= context.maximumOptions || !std::isfinite(context.margin)
        || context.margin < 0)
        return {};
    const auto self = context.occupants.at(context.self);
    if (!self)
        return {};
    const auto group = inspectArrivalGroup(context, *self);
    if (!group || !group->count)
        return {};
    // Adjacent chord = the shared body/tracking pitch; a singleton needs no ring.
    const double count = static_cast<double>(group->count);
    const double radius = group->count == 1 ? 0
                                            : static_cast<double>(group->pitch)
                                                  / (2 * std::sin(std::numbers::pi / count));
    const double angle =
        2 * std::numbers::pi
        * (static_cast<double>(group->rank) / count
           + static_cast<double>(context.option - 1) / static_cast<double>(context.maximumOptions));
    const ArrivalSubset subset{self->goal
                                   + group->along * static_cast<float>(radius * std::cos(angle))
                                   + group->across * static_cast<float>(radius * std::sin(angle)),
                               self->waypointTolerance};
    if (!arrivalSubsetFits({self->goal, self->arrivalTolerance}, subset))
        return {ArrivalLayoutStatus::unavailable, std::nullopt};
    return {ArrivalLayoutStatus::success, subset};
}
} // namespace rgn::planning_detail
