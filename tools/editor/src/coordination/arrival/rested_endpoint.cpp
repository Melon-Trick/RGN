#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/arrival/controller.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/planning/coordination/arrival/arrival_layout.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/coordination/navigation_rested_arrivals.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <utility>

#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/coordination/arrival/placement.h>
#include <rgn_editor/scene/document.h>

#include "plan_preparation.h"
#include "recovery_policy.h"

namespace rgn_editor::arrival_detail {
using namespace rgn;
namespace {
class RestedEndpointPolicy final : public IArrivalRecoveryPolicy {
public:
    Permission permission() const noexcept override {
        return &ArrivalPlacementPolicy::allowRestedRetarget;
    }
    bool ready(const Document& document, std::span<const ActorState> actors) const override {
        bool requested{};
        for (std::size_t i = 0; i < actors.size(); ++i) {
            const auto& actor = actors[i];
            if (!document.actors[i].enabled || actor.targets.empty())
                continue;
            if (!actor.arrivalSubset || actor.targets.size() != 1)
                return false;
            const NavigationArrivalSubset region{
                actor.targets.front(), document.actors[i].controller.effectiveArrivalTolerance()};
            const bool pending = !actor.arrived && !actor.parked;
            const bool fits =
                pending ? planning_detail::arrivalSubsetFits(
                              region, {actor.position, actor.arrivalSubset->tolerance})
                        : planning_detail::arrivalEnvelopeFits(region, {actor.position, 0});
            if (!fits)
                return false;
            requested = requested || pending;
        }
        return requested;
    }
    bool acceptsBrake(const RecoverySource& source, Vec3 position) const noexcept override {
        return planning_detail::arrivalSubsetFits({source.originalGoal, source.originalTolerance},
                                                  {position, source.subset.tolerance});
    }
    PathStatus preflight(const Document&,
                         std::span<const ActorState>,
                         const std::shared_ptr<RetainedMemoryBudget>&) const override {
        return PathStatus::success;
    }
    RecoveryProposal propose(const Document& document,
                             std::span<const ActorState>,
                             std::span<const RecoverySource> sources,
                             std::span<NavigationArrivalSubset> output,
                             const std::shared_ptr<RetainedMemoryBudget>& budget) const override {
        const auto read =
            [](const void* data,
               std::size_t index) noexcept -> std::optional<NavigationRestedArrivalParticipant> {
            const auto& source =
                (*static_cast<const std::span<const RecoverySource>*>(data))[index];
            return NavigationRestedArrivalParticipant{
                source.restState.position,
                source.restState.velocity,
                source.restState.acceleration,
                {source.originalGoal, source.originalTolerance},
                source.subset.tolerance,
                source.restPending,
                true};
        };
        const auto result =
            proposeNavigationRestedArrivals({&sources, sources.size(), read},
                                            output,
                                            document.arrivalPlacement.maximumAgents,
                                            *budget,
                                            document.avoidanceIntents.settings.execution);
        using Status = NavigationRestedArrivalStatus;
        PathStatus status{PathStatus::invalidRequest};
        switch (result.status) {
            case Status::success:
            case Status::notRequested:
                status = PathStatus::success;
                break;
            case Status::budgetExceeded:
                status = PathStatus::budgetExceeded;
                break;
            case Status::cancelled:
                status = PathStatus::cancelled;
                break;
            case Status::timedOut:
                status = PathStatus::timedOut;
                break;
            case Status::unavailable:
                status = PathStatus::noPath;
                break;
            default:
                break;
        }
        return {status, result.status, result.peakBytes};
    }
    bool endpointReplacement() const noexcept override {
        return true;
    }
    bool retriesRefusals() const noexcept override {
        return true;
    }
};
class RestedEndpointPreparation final : public IArrivalPlanPreparation {
public:
    bool configurationCurrent(const ArrivalPlacementPolicy&) const noexcept override {
        return true; // Stateless endpoint preparation has no additional mode grant.
    }
    [[nodiscard]] PathStatus prepare(const ActorState& actor,
                                     MovementControllerSettings configured,
                                     const ArrivalPlanInput& source,
                                     NavigationArrivalSubset subset,
                                     PreparedArrivalPlan& work,
                                     const std::shared_ptr<RetainedMemoryBudget>& budget,
                                     std::size_t& peakPreparationBytes) const override;
};
PathStatus RestedEndpointPreparation::prepare(const ActorState& actor,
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
    if (const auto status = admitArrivalIdentifiers(actor.controller.agent(), work, budget);
        status != PathStatus::success)
        return status;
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
    const auto replacement =
        MotionPlan::buildConstrained(std::move(path), support, 0, settings, budget);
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
const IArrivalRecoveryPolicy& restedEndpointPolicy() noexcept {
    static const RestedEndpointPolicy policy;
    return policy;
}
const IArrivalPlanPreparation& restedEndpointPreparation() noexcept {
    static const RestedEndpointPreparation strategy;
    return strategy;
}
} // namespace rgn_editor::arrival_detail
