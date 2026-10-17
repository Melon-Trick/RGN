#include <rgn/planning/coordination/arrival/arrival_layout.h>
#include <rgn/planning/coordination/arrival/arrival_placement.h>
#include <rgn/planning/core/navigation_pathing_types.h>
namespace rgn::planning_detail {
PathStatus prepareGridArrivalPlacement(const ArrivalPlacementContext& context) {
    return prepareArrivalPlacementGeometry(context, &gridArrivalLayout);
}
} // namespace rgn::planning_detail
