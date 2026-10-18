#include "plan_preparation.h"

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/controller_identifier_storage.h>
#include <rgn/motion/control/arrival/controller.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>

#include <rgn_editor/actors/runtime/actor_state.h>

namespace rgn_editor::arrival_detail {
using namespace rgn;
namespace {
class RestedEndpointPreparation final : public IArrivalPlanPreparation {
public:
    [[nodiscard]] PathStatus prepare(
        const ActorState& actor,
        MovementControllerSettings configured,
        const ArrivalPlanInput& source,
        NavigationArrivalSubset subset,
        PreparedArrivalPlan& work,
        const std::shared_ptr<RetainedMemoryBudget>& budget,
        std::size_t& peakPreparationBytes) const override;
};
PathStatus RestedEndpointPreparation::prepare(
    const ActorState& actor,
    MovementControllerSettings configured,
    const ArrivalPlanInput& source,
    NavigationArrivalSubset subset,
    PreparedArrivalPlan& work,
    const std::shared_ptr<RetainedMemoryBudget>& budget,
    std::size_t& peakPreparationBytes) const {
    // currentSource was checked immediately before this call. Capture the immutable
    // support before any terrain callback can mutate the live actor/read-set.
    const auto* plan = actor.controller.motionPlan();
    const auto support = plan ? motion_detail::MotionPlanSupportAccess::retain(*plan) : nullptr;
    if (!support || support.get() != source.constraint)
        return PathStatus::staleVolume;
    const auto* constraint = support.get();
    const auto position = source.position;
    work.index = source.index;
    work.subset = subset;
    const auto bytes = motion_detail::controllerIdentifierStorage(actor.controller.agent());
    if (!bytes || *bytes > budget->maximum()
        || sizeof(RetainedMemoryBudget::Reservation) > budget->maximum() - *bytes)
        return PathStatus::budgetExceeded;
    auto identifiers = budget->tryReserve(*bytes + sizeof(RetainedMemoryBudget::Reservation));
    if (!identifiers)
        return PathStatus::budgetExceeded;
    work.identifiers = std::make_unique<RetainedMemoryBudget::Reservation>(std::move(*identifiers));
    auto agent = actor.controller.agent();
    const auto controllerSettings = std::move(configured);
    if (!constraint->permitsSegment(position, position, source.clearance))
        return PathStatus::noPath;
    // Guard the caller-created singleton input before allocation. The native
    // constructor also admits its adopted source, so this small overlap is
    // conservatively charged twice until return; no quota is raised for it.
    auto input = budget->tryReserve(sizeof(PathPoint));
    if (!input)
        return PathStatus::budgetExceeded;
    Path path;
    path.points.push_back({position});
    auto settings = controllerSettings.motionPlan;
    // Preserve the already certified total clearance; zero is the additive identity,
    // not a new physical radius. Ground support already owns the baked body inset.
    settings.fitting.agentRadius = source.clearance;
    const auto replacement = MotionPlan::buildConstrained(
        std::move(path),
        support,
        0,
        settings,
        budget);
    peakPreparationBytes = std::max(peakPreparationBytes, budget->used());
    if (replacement.status() == MotionPlanStatus::budgetExceeded)
        return PathStatus::budgetExceeded;
    work.controller = motion_detail::makeArrivalRegionController(
        replacement, std::move(agent), controllerSettings, work.subset.tolerance);
    if (!work.controller)
        return PathStatus::invalidRequest;
    return PathStatus::success;
}
} // namespace
const IArrivalPlanPreparation& restedEndpointPreparation() noexcept {
    static const RestedEndpointPreparation strategy;
    return strategy;
}
} // namespace rgn_editor::arrival_detail
