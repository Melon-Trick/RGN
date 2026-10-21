#include <rgn/framework/memory/owned_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/preparation/entry.h>
#include <rgn/motion/control/preparation/query_guard.h>
#include <rgn/motion/control/reservation/forecast.h>
#include <rgn/motion/control/schedule/controller_capture.h>
#include <rgn/motion/control/schedule/controller_preparation_access.h>
#include <rgn/motion/control/schedule/motion_rollout.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <memory_resource>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace rgn {
struct PreparedMovementController::Implementation {
    foundation_detail::OwnedBudgetMemoryResource memory;
    motion_detail::ControllerCapture controller;
    motion_detail::MotionForecast forecast;
    explicit Implementation(std::shared_ptr<RetainedMemoryBudget> budget)
        : memory(std::move(budget)),
          forecast(memory.get() ? static_cast<std::pmr::memory_resource*>(memory.get())
                                : std::pmr::get_default_resource()) {}
};
PreparedMovementController::operator bool() const noexcept {
    return implementation_ && diagnostics_.status == MovementPreparationStatus::success;
}
const MovementController* PreparedMovementController::controller() const noexcept {
    return implementation_ ? implementation_->controller.get() : nullptr;
}
std::size_t PreparedMovementController::pointCount() const noexcept {
    return implementation_ ? implementation_->forecast.points().size() : 0;
}
std::optional<NavigationTimedPoint>
PreparedMovementController::point(std::size_t index) const noexcept {
    if (index >= pointCount())
        return std::nullopt;
    return implementation_->forecast.points()[index];
}
MovementState PreparedMovementController::terminal() const noexcept {
    return implementation_ ? implementation_->forecast.metadata.terminal : MovementState{};
}
std::size_t PreparedMovementController::forecastSteps() const noexcept {
    return implementation_ ? implementation_->forecast.metadata.steps : 0;
}
namespace {
MovementPredictionMode readMode(std::span<const std::byte> bytes, std::size_t index) noexcept {
    std::int32_t value{};
    std::memcpy(&value, bytes.data() + index * sizeof(value), sizeof(value));
    return static_cast<MovementPredictionMode>(value);
}
MovementPreparationStatus preparationStatus(PathStatus status) noexcept {
    switch (status) {
        case PathStatus::success:
            return MovementPreparationStatus::success;
        case PathStatus::noPath:
            return MovementPreparationStatus::noPath;
        case PathStatus::budgetExceeded:
            return MovementPreparationStatus::budgetExceeded;
        case PathStatus::staleVolume:
            return MovementPreparationStatus::staleSource;
        case PathStatus::cancelled:
            return MovementPreparationStatus::cancelled;
        case PathStatus::timedOut:
            return MovementPreparationStatus::timedOut;
        case PathStatus::partial:
        case PathStatus::invalidRequest:
            return MovementPreparationStatus::invalidRequest;
    }
    return MovementPreparationStatus::invalidRequest;
}
MovementPreparationStatus preparationStatus(TrajectorySegmentStatus status) noexcept {
    switch (status) {
        case TrajectorySegmentStatus::permitted:
            return MovementPreparationStatus::success;
        case TrajectorySegmentStatus::rejected:
            return MovementPreparationStatus::noPath;
        case TrajectorySegmentStatus::invalidRequest:
            return MovementPreparationStatus::invalidRequest;
        case TrajectorySegmentStatus::budgetExceeded:
            return MovementPreparationStatus::budgetExceeded;
        case TrajectorySegmentStatus::staleSource:
            return MovementPreparationStatus::staleSource;
        case TrajectorySegmentStatus::cancelled:
            return MovementPreparationStatus::cancelled;
        case TrajectorySegmentStatus::timedOut:
            return MovementPreparationStatus::timedOut;
        case TrajectorySegmentStatus::unclassifiedRefusal:
            return MovementPreparationStatus::unclassifiedRefusal;
    }
    return MovementPreparationStatus::invalidRequest;
}
} // namespace
PreparedMovementController
motion_detail::MovementPreparationAccess::prepare(const MovementController& source,
                                                  const MovementState& initial,
                                                  std::span<const std::byte> authorizedModes,
                                                  const NavigationMotionScheduleSettings& settings,
                                                  const QueryControl& execution) {
    return prepare(source, initial, authorizedModes, settings, execution, nullptr);
}
PreparedMovementController
motion_detail::MovementPreparationAccess::prepare(const MovementController& source,
                                                  const MovementState& initial,
                                                  std::span<const std::byte> authorizedModes,
                                                  const NavigationMotionScheduleSettings& settings,
                                                  const QueryControl& execution,
                                                  MovementPreparationDiagnostics* diagnostics) {
    PreparedMovementController result;
    // Borrowed private sink: preserve spent work when a foreign oracle exception
    // prevents returning an owner. O(1) time/storage on exit; no callback,
    // allocation, result publication or quota reimbursement.
    struct Observe {
        const MovementPreparationDiagnostics& source;
        MovementPreparationDiagnostics* destination;
        Observe(const MovementPreparationDiagnostics& value, MovementPreparationDiagnostics* sink)
            : source(value), destination(sink) {}
        Observe(const Observe&) = delete;
        Observe& operator=(const Observe&) = delete;
        Observe(Observe&&) = delete;
        Observe& operator=(Observe&&) = delete;
        ~Observe() {
            if (destination)
                *destination = source;
        }
    } observe{result.diagnostics_, diagnostics};
    if (!source.valid() || !initial.valid() || !settings.valid() || authorizedModes.empty()
        || execution.observer || authorizedModes.size() % sizeof(std::int32_t))
        return result;
    const auto count = authorizedModes.size() / sizeof(std::int32_t);
    const auto interrupted = query_detail::interruptionStatus(execution);
    if (interrupted != PathStatus::success) {
        result.diagnostics_.status = preparationStatus(interrupted);
        return result;
    }
    for (std::size_t index = 0; index < count; ++index) {
        const auto poll = query_detail::interruptionStatus(execution);
        if (poll != PathStatus::success) {
            result.diagnostics_.status = preparationStatus(poll);
            return result;
        }
        if (!validMovementPredictionMode(readMode(authorizedModes, index)))
            return result;
    }
    const auto* plan = source.motionPlan();
    if (!plan || plan->segmentCount() != 1 || plan->departure(0) || !plan->constraint()) {
        result.diagnostics_.status = MovementPreparationStatus::unsupportedPlan;
        return result;
    }
    // Pin controls and their ledger before any oracle callback can mutate caller
    // handles. For M modes, F signals, I identifiers, R shared route/curve values
    // and P forecast points: validation/freezing is O(M*(1+F)) time, captures
    // add O((1+attempts)*I) time, and added admitted storage is O(M+F+I+P).
    // Initial/trial identifier copies coexist and are both charged. R is shared,
    // never copied/refitted. Trial storage retires
    // before the next mode; total attempted commands <= settings.maximumSteps.
    // Controller/oracle work, allocations, reclamation and shared-owner contention
    // retain their own costs. No gain in their asymptotic complexity is claimed.
    const auto budget = execution.memoryBudget;
    try {
        auto owner = std::allocate_shared<PreparedMovementController::Implementation>(
            foundation_detail::SharedBudgetAllocator<PreparedMovementController::Implementation>(
                budget.get()),
            budget);
        auto* memory = owner->memory.get()
                           ? static_cast<std::pmr::memory_resource*>(owner->memory.get())
                           : std::pmr::get_default_resource();
        RetainedMemoryBudget::Reservation controlAdmission;
        using Signal = decltype(execution.cancellationFlag);
        if (execution.runtimeCancellationFlags.size()
            > std::numeric_limits<std::size_t>::max() / sizeof(Signal))
            throw foundation_detail::MemoryBudgetExceeded{};
        if (budget) {
            auto admission =
                budget->tryReserve(execution.runtimeCancellationFlags.size() * sizeof(Signal));
            if (!admission)
                throw foundation_detail::MemoryBudgetExceeded{};
            controlAdmission = std::move(*admission);
        }
        // Own deadline/signals: callbacks may replace the caller's control fields.
        // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
        const QueryControl control = execution;
        std::pmr::vector<MovementPredictionMode> modes(memory);
        modes.reserve(count);
        for (std::size_t index = 0; index < count; ++index) {
            const auto poll = query_detail::interruptionStatus(control);
            if (poll != PathStatus::success) {
                result.diagnostics_.status = preparationStatus(poll);
                return result;
            }
            modes.push_back(readMode(authorizedModes, index));
        }
        if (!owner->controller.capture(source, budget.get())) {
            result.diagnostics_.status = MovementPreparationStatus::unsupportedPlan;
            return result;
        }
        owner->controller->braking(settings.braking);
        const auto* captured = owner->controller->motionPlan();
        const auto support = motion_detail::MotionPlanSupportAccess::retain(*captured);
        const auto expected = captured->constraintStamp();
        if (!support || !expected) {
            result.diagnostics_.status = MovementPreparationStatus::unsupportedPlan;
            return result;
        }
        auto guard = std::allocate_shared<preparation_detail::QueryGuard>(
            foundation_detail::SharedBudgetAllocator<preparation_detail::QueryGuard>(budget.get()),
            support,
            *expected,
            control,
            result.diagnostics_);
        guard->check();
        auto observed =
            motion_detail::MotionPlanSupportAccess::observe(*captured, guard, budget.get());
        for (const auto mode : modes) {
            guard->check();
            const auto remaining = settings.maximumSteps - result.diagnostics_.physicalSteps;
            if (!remaining) {
                result.diagnostics_.status = MovementPreparationStatus::budgetExceeded;
                return result;
            }
            ++result.diagnostics_.attempts;
            // Reset only the private forecast payload, never logical work, signals,
            // the absolute deadline, source policy or an oracle's own lifetime quota.
            owner->forecast.packed = motion_detail::ForecastPointStorage(memory);
            motion_detail::ControllerCapture trial;
            if (!trial.capture(*owner->controller, budget.get())) {
                result.diagnostics_.status = MovementPreparationStatus::unsupportedPlan;
                return result;
            }
            motion_detail::ControllerPreparationAccess::mode(*trial, mode);
            motion_detail::ControllerPreparationAccess::observe(*trial, observed);
            auto trialSettings = settings;
            trialSettings.maximumSteps = remaining;
            owner->forecast.metadata =
                motion_detail::rolloutMotion(*trial,
                                             initial,
                                             trialSettings,
                                             owner->forecast.packed,
                                             control,
                                             motion_detail::IgnoreMotionObservation{},
                                             nullptr,
                                             [&] { ++result.diagnostics_.physicalSteps; });
            guard->check();
            const auto status = owner->forecast.metadata.status;
            if (status == PathStatus::success) {
                motion_detail::ControllerPreparationAccess::mode(*owner->controller, mode);
                result.diagnostics_.status = MovementPreparationStatus::success;
                result.diagnostics_.selected = mode;
                result.implementation_ = std::move(owner);
                return result;
            }
            if (status != PathStatus::noPath) {
                result.diagnostics_.status = preparationStatus(status);
                return result;
            }
            if (guard->unknownRefusal()) {
                result.diagnostics_.status = MovementPreparationStatus::unclassifiedRefusal;
                result.diagnostics_.refusal = TrajectorySegmentStatus::unclassifiedRefusal;
                return result;
            }
        }
        result.diagnostics_.status = MovementPreparationStatus::noPath;
    } catch (const preparation_detail::QueryRefusal& refusal) {
        result.diagnostics_.status = preparationStatus(refusal.reason);
        result.diagnostics_.refusal = refusal.reason;
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        result.diagnostics_.status = MovementPreparationStatus::budgetExceeded;
    }
    return result;
}
PreparedMovementController
prepareMovementController(const MovementController& source,
                          const MovementState& initial,
                          std::span<const MovementPredictionMode> modes,
                          const NavigationMotionScheduleSettings& settings,
                          const QueryControl& control) {
    static_assert(sizeof(MovementPredictionMode) == sizeof(std::int32_t));
    return motion_detail::MovementPreparationAccess::prepare(
        source, initial, std::as_bytes(modes), settings, control);
}
} // namespace rgn
