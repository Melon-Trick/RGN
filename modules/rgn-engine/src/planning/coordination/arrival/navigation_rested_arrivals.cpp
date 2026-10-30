#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/framework/memory/peak_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/planning/coordination/arrival/arrival_layout.h>
#include <rgn/planning/coordination/navigation_arrival_placement.h>
#include <rgn/planning/coordination/navigation_rested_arrivals.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>

#include <cmath>
#include <cstddef>
#include <memory_resource>
#include <new>
#include <optional>
#include <span>
#include <vector>

namespace rgn {
namespace {
using Status = NavigationRestedArrivalStatus;
using Participant = NavigationRestedArrivalParticipant;
Status interruption(const QueryControl& execution) noexcept {
    switch (query_detail::interruptionStatus(execution)) {
        case PathStatus::cancelled:
            return Status::cancelled;
        case PathStatus::timedOut:
            return Status::timedOut;
        default:
            return Status::success;
    }
}
bool valid(const Participant& value) noexcept {
    return value.position.finite() && value.velocity.finite() && value.acceleration.finite()
           && value.requestedRegion.position.finite()
           && std::isfinite(value.requestedRegion.tolerance) && value.requestedRegion.tolerance > 0
           && std::isfinite(value.executionTolerance) && value.executionTolerance > 0;
}
bool eligible(const Participant& value) noexcept {
    return value.velocity == Vec3{} && value.acceleration == Vec3{}
           && planning_detail::arrivalEnvelopeFits(value.requestedRegion, {value.position, 0})
           && (!value.pending
               || planning_detail::arrivalSubsetFits(value.requestedRegion,
                                                     {value.position, value.executionTolerance}));
}
Status capture(NavigationRestedArrivalParticipants participants,
               std::pmr::vector<Participant>& records,
               const QueryControl& execution) {
    if (participants.size() > records.max_size())
        return Status::budgetExceeded;
    records.reserve(participants.size());
    for (std::size_t i = 0; i < participants.size(); ++i) {
        if (const auto stopped = interruption(execution); stopped != Status::success)
            return stopped;
        const auto value = participants.at(i);
        if (!value || !valid(*value))
            return Status::invalidInput;
        records.push_back(*value);
    }
    return Status::success;
}
NavigationRestedArrivalResult qualify(std::span<const Participant> records,
                                      const QueryControl& execution) noexcept {
    bool available = true, permitted = true;
    std::size_t pending{};
    for (const auto& value : records) {
        if (const auto stopped = interruption(execution); stopped != Status::success)
            return {stopped};
        available = eligible(value) && available;
        permitted = (!value.pending || value.allowRetarget) && permitted;
        pending += static_cast<std::size_t>(value.pending);
    }
    if (!pending)
        return {Status::notRequested};
    if (!permitted)
        return {Status::denied};
    if (!available)
        return {Status::unavailable};
    return {Status::success, pending};
}
NavigationRestedArrivalResult prepare(NavigationRestedArrivalParticipants participants,
                                      NavigationArrivalPlacementOutput output,
                                      std::pmr::memory_resource& memory,
                                      const QueryControl& execution) {
    // Capture once instead of validating then rereading a host port while writing:
    // n input reads + n validations + n eligibility checks + at most n writes, all
    // O(n), with O(n) admitted record storage. A span-only owner could use O(1)
    // scratch, but this borrowed-reader contract intentionally trades storage for
    // all-or-none output: no source callback occurs after the first write.
    // reserve(n) avoids geometric growth/overlapping capacities and performs one
    // allocation for n>0. Allocation and reader/writer callback costs are excluded
    // from these bounds. Record destruction is O(n) in general (these value records
    // are trivial); releasing the one buffer/ledger may have allocator-specific
    // costs. Immutable input, nonthrowing output and the final cooperative check
    // are invariants. This is a bounded linear preparation, not a CPU-win claim.
    std::pmr::vector<Participant> records(&memory);
    if (const auto status = capture(participants, records, execution); status != Status::success)
        return {status};
    const auto result = qualify(records, execution);
    if (result.status != Status::success)
        return result;
    if (const auto stopped = interruption(execution); stopped != Status::success)
        return {stopped};
    for (std::size_t i = 0; i < records.size(); ++i)
        if (records[i].pending)
            output.write(i, {records[i].position, records[i].executionTolerance});
    return result;
}
} // namespace
NavigationRestedArrivalResult
proposeNavigationRestedArrivals(NavigationRestedArrivalParticipants participants,
                                NavigationArrivalPlacementOutput output,
                                std::size_t maximumParticipants,
                                RetainedMemoryBudget& budget,
                                const QueryControl& execution) {
    NavigationRestedArrivalResult result{Status::invalidInput, 0, budget.used()};
    if (!participants.size() || !output.valid() || output.size() != participants.size())
        return result;
    if (participants.size() > maximumParticipants
        || participants.size() > budget.maximum() / sizeof(Participant)) {
        result.status = Status::budgetExceeded;
        return result;
    }
    if (const auto stopped = interruption(execution); stopped != Status::success) {
        result.status = stopped;
        return result;
    }
    try {
        foundation_detail::BudgetMemoryResource local(budget);
        std::optional<foundation_detail::BudgetMemoryResource> shared;
        if (execution.memoryBudget && execution.memoryBudget.get() != &budget)
            shared.emplace(*execution.memoryBudget,
                           foundation_detail::BudgetMemoryResource::Reclamation::forbidden,
                           &local);
        std::size_t peak = budget.used();
        foundation_detail::PeakBudgetMemoryResource memory(shared ? *shared : local, budget, peak);
        result = prepare(participants, output, memory, execution);
        result.peakBytes = peak;
    } catch (const std::bad_alloc&) {
        result.status = Status::budgetExceeded;
        result.peakBytes = budget.used();
    }
    return result;
}
} // namespace rgn
