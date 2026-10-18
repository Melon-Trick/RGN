#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/controller_identifier_storage.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/schedule/motion_rollout.h>
#include <rgn/planning/core/query_options.h>

#include <cstddef>
#include <optional>

namespace rgn::motion_detail {
struct TerminalMotionPreview {
    PathStatus status{PathStatus::invalidRequest};
    MovementState terminal{};
    std::size_t steps{}, peakBytes{};
};
namespace terminal_preview_detail {
/// Sink contract used by rolloutMotion/appendScheduleHold; never a complete schedule.
struct LastPoint {
    NavigationTimedPoint value;
    void push_back(NavigationTimedPoint point) noexcept {
        value = point;
    }
    [[nodiscard]] const NavigationTimedPoint& back() const noexcept {
        return value;
    }
};
} // namespace terminal_preview_detail
/// Same native integrator, dynamics, support and cooperative execution as a full schedule,
/// but only the terminal physical state is requested. The source remains untouched.
/// Both source and budget are borrowed for this synchronous call; the caller serializes
/// source access and owns snapshot/world validation. Allocation exceptions may propagate.
[[nodiscard]] inline TerminalMotionPreview
previewTerminalMotion(const MovementController& source,
                      const MovementState& initial,
                      const NavigationMotionScheduleSettings& settings,
                      RetainedMemoryBudget& budget,
                      const QueryControl& execution,
                      const QueryControl* outerExecution = nullptr) {
    const auto bytes = controllerIdentifierStorage(source.agent());
    if (!bytes)
        return {PathStatus::budgetExceeded};
    auto charge = budget.tryReserve(*bytes);
    if (!charge)
        return {PathStatus::budgetExceeded};
    std::optional<RetainedMemoryBudget::Reservation> shared;
    if (execution.memoryBudget && execution.memoryBudget.get() != &budget) {
        shared = execution.memoryBudget->tryReserve(*bytes);
        if (!shared)
            return {PathStatus::budgetExceeded};
    }
    std::optional<RetainedMemoryBudget::Reservation> outer;
    if (outerExecution && outerExecution->memoryBudget
        && outerExecution->memoryBudget.get() != &budget
        && outerExecution->memoryBudget != execution.memoryBudget) {
        outer = outerExecution->memoryBudget->tryReserve(*bytes);
        if (!outer)
            return {PathStatus::budgetExceeded};
    }
    const auto peak = budget.used();
    auto controller = snapshotMotionController(source);
    if (!controller || !initial.valid() || !settings.valid())
        return {PathStatus::invalidRequest, {}, 0, peak};
    // S rollout steps and I copied identifiers: O(S * C + I) time, where C includes
    // each native command/oracle's own cost. A materialized schedule retains O(S+I)
    // payload and grows point buffers; this sink retains one point, O(1+I) storage,
    // with no per-step allocation. The controller snapshot still copies I values and
    // is admitted before capture. Shared paths/support are pinned, not copied/rescanned.
    // Stack/allocator metadata, callback allocation and destruction costs are excluded.
    // It proves the same terminal state; it supplies no trace or pairwise certificate.
    terminal_preview_detail::LastPoint points;
    // Borrow the outer cohort control: no O(F) copy/merge of cancellation signal arrays
    // (F retained flags), no extra signal storage, and O(1) deadline reads per step.
    // Polling each control still costs O(F); distinct ledgers admit the same snapshot
    // independently. Default callers pass null, preserving the single-control kernel.
    const auto result = rolloutMotion(*controller,
                                      initial,
                                      settings,
                                      points,
                                      execution,
                                      IgnoreMotionObservation{},
                                      outerExecution);
    return {result.status, result.terminal, result.steps, peak};
}
} // namespace rgn::motion_detail
