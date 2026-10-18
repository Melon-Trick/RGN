#include "plan_preparation.h"

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/agent/controller_identifier_storage.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <memory>
#include <utility>

namespace rgn_editor::arrival_detail {
rgn::PathStatus admitArrivalIdentifiers(const rgn::NavigationAgentProfile& agent,
                                        PreparedArrivalPlan& work,
                                        const std::shared_ptr<rgn::RetainedMemoryBudget>& budget) {
    const auto bytes = rgn::motion_detail::controllerIdentifierStorage(agent);
    if (!bytes || *bytes > budget->maximum()
        || sizeof(rgn::RetainedMemoryBudget::Reservation) > budget->maximum() - *bytes)
        return rgn::PathStatus::budgetExceeded;
    auto identifiers = budget->tryReserve(*bytes + sizeof(rgn::RetainedMemoryBudget::Reservation));
    if (!identifiers)
        return rgn::PathStatus::budgetExceeded;
    work.identifiers =
        std::make_unique<rgn::RetainedMemoryBudget::Reservation>(std::move(*identifiers));
    return rgn::PathStatus::success;
}
} // namespace rgn_editor::arrival_detail
