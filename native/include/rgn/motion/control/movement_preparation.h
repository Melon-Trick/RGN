#pragma once

#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <span>

namespace rgn {
namespace motion_detail {
struct MovementPreparationAccess;
}
/// Atomic preparation result, not a proof of completeness or host physics.
enum class MovementPreparationStatus {
    success,
    noPath,
    invalidRequest,
    budgetExceeded,
    staleSource,
    cancelled,
    timedOut,
    unsupportedPlan,
    unclassifiedRefusal
};
/// All trials share the physical step allowance, ledger and absolute deadline.
struct MovementPreparationDiagnostics {
    MovementPreparationStatus status{MovementPreparationStatus::invalidRequest};
    std::size_t attempts{};
    std::size_t physicalSteps{};
    std::size_t segmentQueries{};
    std::optional<MovementPredictionMode> selected;
    std::optional<TrajectorySegmentStatus> refusal;
};
/// Retains the initial, unadvanced controller with its explicitly selected mode
/// and the matching finite forecast. Copies share the owner, never duplicate buffers.
/// The controller and point accessors borrow until this owner is destroyed/reset.
/// A caller copying the controller admits that new identifier payload separately.
/// The result owns its ledger/resource until the last point/controller deallocation;
/// it does not newly charge preexisting shared geometry, support or host allocations.
class PreparedMovementController {
public:
    PreparedMovementController() = default;
    [[nodiscard]] const MovementPreparationDiagnostics& diagnostics() const noexcept {
        return diagnostics_;
    }
    [[nodiscard]] explicit operator bool() const noexcept;
    [[nodiscard]] const MovementController* controller() const noexcept;
    [[nodiscard]] std::size_t pointCount() const noexcept;
    [[nodiscard]] std::optional<NavigationTimedPoint> point(std::size_t index) const noexcept;
    [[nodiscard]] MovementState terminal() const noexcept;
    [[nodiscard]] std::size_t forecastSteps() const noexcept;

private:
    struct Implementation;
    std::shared_ptr<Implementation> implementation_;
    MovementPreparationDiagnostics diagnostics_;
    friend struct motion_detail::MovementPreparationAccess;
};
/// Freeze the ordered caller-authorized modes before any oracle callback. Empty or
/// invalid modes/inputs are refused. Requires one retained, action-free supported
/// MotionPlan. No search, fitting, smoothing change or default policy is introduced.
/// maximumSteps is TOTAL across trials, including invalid/throwing command attempts.
/// Try the next authorized mode only after an ordinary noPath without an unknown or
/// execution/resource refusal. Never retry budget/cancel/deadline/stale/invalid cases.
/// Legacy false probes may remain conservative within the SAME ordinary controller;
/// if that trial fails, their unknown provenance forbids another mode. Exceptions
/// other than typed execution/admission failures propagate without publishing output.
/// QueryControl observers are unsupported. An omitted ledger preserves standalone
/// allocation semantics; an explicit ledger admits owned modes, controls, metadata,
/// identifiers and forecast buffers, including growth overlap, before allocation.
/// Geometry/oracle scratch and allocator bookkeeping retain their own contracts.
[[nodiscard]] PreparedMovementController
prepareMovementController(const MovementController&,
                          const MovementState&,
                          std::span<const MovementPredictionMode>,
                          const NavigationMotionScheduleSettings& = {},
                          const QueryControl& = {});
} // namespace rgn
