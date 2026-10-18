#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <memory>
#include <optional>

namespace rgn_editor {
struct ActorState;
struct ArrivalPlacementPolicy;
struct MotionPreview;
class IRestedArrivalRetarget;
namespace arrival_detail {
/// Borrowed input from the coordinator's guarded, exactly rested source read-set.
/// The complete cohort, revisions, permissions and final publication remain its responsibility.
struct ArrivalPlanInput {
    std::size_t index;
    rgn::Vec3 position;
    const rgn::TrajectoryConstraint* constraint;
    float clearance;
};
struct PreparedArrivalPlan {
    std::size_t index{};
    rgn::NavigationArrivalSubset subset;
    // The copied identifier lease must outlive destruction of its controller.
    std::unique_ptr<rgn::RetainedMemoryBudget::Reservation> identifiers;
    std::optional<rgn::MovementController> controller;
    std::shared_ptr<const MotionPreview> preview;
};
/// Synchronous plan preparation, never a live actor mutation or publication port.
/// The owner serializes calls, guards the input beforehand and rechecks the entire
/// read-set after all callbacks, before any swap. Actor/input are borrowed until return;
/// configuration is copied by value before any callback. Implementations retain independent
/// terrain support, not a source plan.
/// A success must stage a controller with matching index/subset and admitted identifier
/// ownership. On refusal/exception, partial staging remains RAII-owned and is never installed.
/// The caller's cumulative peak counter is updated while temporary preparation is alive.
/// The nonnull ledger admits identifiers, input and owned plan payload; allocator metadata,
/// preexisting support and facade ownership are outside its process-RSS scope.
/// Dispatch adds O(1) time/storage per call. Copying I identifiers, preparing P path points,
/// fitting, native allocation/retirement and support callbacks retain their own costs;
/// this interface does not turn preparation into an O(1) operation.
class IArrivalPlanPreparation {
public:
    IArrivalPlanPreparation() = default;
    IArrivalPlanPreparation(const IArrivalPlanPreparation&) = delete;
    IArrivalPlanPreparation& operator=(const IArrivalPlanPreparation&) = delete;
    IArrivalPlanPreparation(IArrivalPlanPreparation&&) = delete;
    IArrivalPlanPreparation& operator=(IArrivalPlanPreparation&&) = delete;
    virtual ~IArrivalPlanPreparation() = default;
    [[nodiscard]] virtual rgn::PathStatus prepare(
        const ActorState&,
        rgn::MovementControllerSettings,
        const ArrivalPlanInput&,
        rgn::NavigationArrivalSubset,
        PreparedArrivalPlan&,
        const std::shared_ptr<rgn::RetainedMemoryBudget>&,
        std::size_t& peakPreparationBytes) const = 0;
};
/// Stateless built-in strategy, explicitly selected by the composition root.
[[nodiscard]] const IArrivalPlanPreparation& restedEndpointPreparation() noexcept;
/// Private composition seam. The selected strategy must outlive the returned owner.
/// Permissions, region eligibility, braking, source guards and group commit are unchanged.
[[nodiscard]] std::shared_ptr<IRestedArrivalRetarget>
makeRestedArrivalRetarget(const ArrivalPlacementPolicy&, const IArrivalPlanPreparation&);
} // namespace arrival_detail
} // namespace rgn_editor
