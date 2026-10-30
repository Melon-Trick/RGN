#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <span>

namespace rgn {
struct QueryOptions;
}

namespace rgn_editor {
struct ActorState;
struct ActorDefinition;
struct ArrivalPlacementPolicy;
struct MotionPreview;
class IRestedArrivalRetarget;
namespace arrival_detail {
/// Pure capability guard shared by stationary Ground preparation consumers.
[[nodiscard]] bool supportsSourceQuery(const rgn::QueryOptions&) noexcept;
class IArrivalRecoveryPolicy;
/// One synchronous cohort allowance, seeded with previously spent braking forecasts.
/// All controller trials debit this same allowance. Last diagnostic is optional because
/// legacy preparations perform no physical forecast; it never substitutes for source guards.
struct ArrivalForecastWork {
    ArrivalForecastWork(float step, std::size_t limit, std::size_t used)
        : timeStep(step), maximumSteps(limit), steps(used) {}
    float timeStep;
    std::size_t maximumSteps, steps;
    std::size_t attempts{};
    std::optional<rgn::MovementPreparationDiagnostics> last;
};
/// Borrowed input from the coordinator's guarded, exactly rested source read-set.
/// The complete cohort, revisions, permissions and final publication remain its responsibility.
struct ArrivalPlanInput {
    std::size_t index;
    rgn::Vec3 position;
    const rgn::TrajectoryConstraint* constraint;
    float clearance;
    const ActorDefinition* definition{};
    const rgn::QueryControl* execution{};
    ArrivalForecastWork* forecasts{};
};
struct PreparedArrivalPlan {
    std::size_t index{};
    rgn::NavigationArrivalSubset subset;
    // The copied identifier lease must outlive destruction of its controller.
    std::unique_ptr<rgn::RetainedMemoryBudget::Reservation> identifiers;
    std::optional<rgn::MovementController> controller;
    std::shared_ptr<const MotionPreview> preview;
};
[[nodiscard]] rgn::PathStatus
admitArrivalIdentifiers(const rgn::NavigationAgentProfile&,
                        PreparedArrivalPlan&,
                        const std::shared_ptr<rgn::RetainedMemoryBudget>&);
/// Compose the native preparation, then admit/copy/swap its INITIAL controller into
/// private staging. No actor mutation. Refusal preserves the staged controller and
/// still records spent work; geometry and the native physical executor are shared.
[[nodiscard]] rgn::PathStatus
prepareArrivalMovement(PreparedArrivalPlan&,
                       const rgn::MovementState&,
                       rgn::Vec3 centerOffset,
                       std::span<const rgn::MovementPredictionMode>,
                       ArrivalForecastWork&,
                       const rgn::QueryControl&,
                       const std::shared_ptr<rgn::RetainedMemoryBudget>&);
/// Synchronous plan preparation, never a live actor mutation or publication port.
/// The owner serializes calls, guards the input beforehand and rechecks the entire
/// read-set after all callbacks, before any swap. Actor/input are borrowed until return;
/// configuration is copied by value before any callback. Implementations retain independent
/// terrain support, not a source plan.
/// A success must stage a controller with matching index/subset and admitted identifier
/// ownership. On refusal/exception, partial staging remains RAII-owned and is never installed.
/// The caller's maximum observed checkpoint usage is updated during preparation;
/// transient child peaks may fall between these observations. All payload admission
/// still applies independently of instrumentation; the counter is not a full peak/RSS.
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
    /// Pure, nonallocating final read-set gate, after ALL source callbacks and before
    /// any publication swap. Must never call host code. Stateless preparations return
    /// true; stateful ones compare their independently owned grant/configuration.
    [[nodiscard]] virtual bool
    configurationCurrent(const ArrivalPlacementPolicy&) const noexcept = 0;
    [[nodiscard]] virtual rgn::PathStatus prepare(const ActorState&,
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
/// The recovery policy owns permission/eligibility/target selection; the coordinator
/// retains shared braking, source guards and atomic group publication.
[[nodiscard]] std::shared_ptr<IRestedArrivalRetarget> makeRestedArrivalRetarget(
    const ArrivalPlacementPolicy&, const IArrivalPlanPreparation&, const IArrivalRecoveryPolicy&);
} // namespace arrival_detail
} // namespace rgn_editor
