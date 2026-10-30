#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/agent/controller_identifier_storage.h>
#include <rgn/motion/control/guidance/preparation_support.h>
#include <rgn/motion/control/guidance/serial_preparation.h>
#include <rgn/motion/control/guidance/stationary_controller.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/control/preparation/entry.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <utility>

namespace rgn::guidance_detail {
namespace {
std::optional<double> nextDeparture(double earliest, double origin, float timeStep) noexcept {
    const auto quantum = static_cast<double>(timeStep);
    auto tick = std::ceil((earliest - origin) / quantum);
    if (!std::isfinite(tick) || tick < 0 || tick + 1 == tick)
        return std::nullopt;
    auto result = std::fma(tick, quantum, origin);
    if (result < earliest) {
        ++tick;
        result = std::fma(tick, quantum, origin);
    }
    // Earliest is the predecessor's complete occupation end, including the
    // caller's dwell; origin/quantum are this cohort's configured physical grid.
    // One ceiling and at most two projections: O(1) time/auxiliary/retained space,
    // no allocation, callbacks or forecast replay. The correction prevents a
    // rounded quotient/product from starting before the promised end. Lost tick
    // granularity/nonfinite clocks refuse; native libm costs remain separate.
    // This schedules an initial wait, never retimes a published route, shortens
    // a requested dwell or resets physical/search/certificate credits. It is a
    // temporal validity rule, not a CPU speedup. Exact-host clock limits remain.
    return std::isfinite(result) && result >= earliest ? std::optional{result} : std::nullopt;
}
// For N members and F total actor/group cancellation signals: O(N+F) polling time,
// O(1) auxiliary/retained storage, no callback or allocation. Recheck after
// every source oracle: a later member/certificate may revoke an earlier one.
PathStatus memberControls(std::span<const StationaryCohortMember> members) noexcept {
    for (const auto& member : members) {
        const auto actor = query_detail::interruptionStatus(member.request.actorControl);
        if (actor != PathStatus::success)
            return actor;
        const auto group = query_detail::interruptionStatus(member.request.groupControl);
        if (group != PathStatus::success)
            return group;
    }
    return PathStatus::success;
}
PathStatus forecastStatus(MovementPreparationStatus status) noexcept {
    switch (status) {
        case MovementPreparationStatus::success:
            return PathStatus::success;
        case MovementPreparationStatus::noPath:
            return PathStatus::noPath;
        case MovementPreparationStatus::budgetExceeded:
            return PathStatus::budgetExceeded;
        case MovementPreparationStatus::staleSource:
            return PathStatus::staleVolume;
        case MovementPreparationStatus::cancelled:
            return PathStatus::cancelled;
        case MovementPreparationStatus::timedOut:
            return PathStatus::timedOut;
        default:
            // Unsupported/unknown refusals do not authorize another order.
            return PathStatus::invalidRequest;
    }
}
// O(1) accounting time/storage on every exit, including foreign exceptions.
// Route/controller/forecast destruction and shared-owner reclamation retain
// their own costs. The spatial and physical allowances are never refunded.
struct WorkDebit {
    StationaryControllerStaging& staging;
    MovementPreparationDiagnostics& forecast;
    std::size_t& checks;
    std::size_t& expansions;
    std::size_t& steps;
    WorkDebit(StationaryControllerStaging& s,
              MovementPreparationDiagnostics& f,
              std::size_t& c,
              std::size_t& e,
              std::size_t& p)
        : staging(s), forecast(f), checks(c), expansions(e), steps(p) {}
    WorkDebit(const WorkDebit&) = delete;
    WorkDebit& operator=(const WorkDebit&) = delete;
    WorkDebit(WorkDebit&&) = delete;
    WorkDebit& operator=(WorkDebit&&) = delete;
    ~WorkDebit() {
        if (staging.support)
            checks += staging.support->preparationChecks();
        expansions += staging.expandedNodes;
        steps += forecast.physicalSteps;
    }
};
} // namespace
StationarySerialPreparation::StationarySerialPreparation(
    std::span<const StationaryCohortMember> members,
    NavigationMotionScheduleSettings settings,
    float trackingMargin,
    StationaryCohortCertificate& certificate,
    std::shared_ptr<RetainedMemoryBudget> budget)
    : members_(members), settings_(settings), trackingMargin_(trackingMargin),
      certificate_(certificate), budget_(std::move(budget)),
      candidates_(
          foundation_detail::SharedBudgetAllocator<PreparedMovementController>(budget_.get())),
      work_(foundation_detail::SharedBudgetAllocator<MemberWork>(budget_.get())) {
    candidates_.resize(members.size());
    work_.resize(members.size());
}
bool StationarySerialPreparation::reusesPreparationPrefix() const noexcept {
    return true;
}
PathStatus StationarySerialPreparation::sourceStatus() const {
    if (poisoned_ || !budget_ || members_.empty() || !settings_.valid() || settings_.braking
        || !std::isfinite(trackingMargin_) || trackingMargin_ < 0)
        return PathStatus::invalidRequest;
    for (const auto& member : members_) {
        const auto& request = member.request;
        if (request.budget != budget_ || !request.bodies || !request.terrain
            || !member.initial.valid() || member.initial.velocity != Vec3{}
            || member.initial.acceleration != Vec3{}
            || member.initial.position != request.mover.position || request.mover.velocity != Vec3{}
            || request.mover.acceleration != Vec3{} || member.modes.empty()
            || request.mover.radius < 0 || !std::isfinite(request.mover.radius + trackingMargin_))
            return PathStatus::invalidRequest;
    }
    const auto controls = memberControls(members_);
    if (controls != PathStatus::success)
        return controls;
    const auto status = certificate_.sourceStatus();
    return status == PathStatus::success ? memberControls(members_) : status;
}
std::shared_ptr<const StationaryBodies>
StationarySerialPreparation::occupations(std::size_t member,
                                         std::span<const std::size_t> prefix) const {
    const auto& fixed = *members_[member].request.bodies;
    auto bodies = std::allocate_shared<StationaryBodies>(
        foundation_detail::SharedBudgetAllocator<StationaryBodies>(budget_.get()),
        foundation_detail::SharedBudgetAllocator<NavigationStationaryGroundBody>(budget_.get()));
    bodies->reserve(fixed.size() + members_.size() - 1);
    bodies->insert(bodies->end(), fixed.begin(), fixed.end());
    for (std::size_t i = 0; i < members_.size(); ++i) {
        if (i == member)
            continue;
        auto body = members_[i].request.mover;
        // Same configured tube radius as reservation admission. Inflate the
        // frozen copy, never the original physical observation or fixed bodies.
        body.radius += trackingMargin_;
        if (std::ranges::find(prefix, i) != prefix.end())
            body.position = candidates_[i].terminal().position;
        bodies->push_back(body);
    }
    // N members, B fixed bodies, L<=N retained predecessors: O(B+N*L)
    // snapshot time, O(B+N) admitted storage per candidate. With N candidates
    // snapshots retain O(N*(B+N)) bodies. Earlier supports stay immutable when
    // later candidates are prepared/discarded. Geometry, graph/search/fitting,
    // callbacks, allocation and reclamation cost separately. This is composition,
    // without an asymptotic or measured speedup over independent preparation.
    return bodies;
}
PathStatus StationarySerialPreparation::prepare(std::size_t member,
                                                std::span<const std::size_t> prefix) {
    try {
        return prepareMember(member, prefix);
    } catch (...) {
        poisoned_ = true;
        throw;
    }
}
PathStatus StationarySerialPreparation::prepareMember(std::size_t member,
                                                      std::span<const std::size_t> prefix) {
    if (poisoned_ || member >= members_.size() || candidates_[member])
        return PathStatus::invalidRequest;
    for (const auto index : prefix)
        if (index >= members_.size() || index == member || !candidates_[index])
            return PathStatus::invalidRequest;
    if (steps_ >= settings_.maximumSteps)
        return PathStatus::budgetExceeded;
    const auto& source = members_[member];
    if (work_[member].checks >= source.request.maximumPairChecks)
        return PathStatus::budgetExceeded;
    if (members_.size() > source.request.maximumBodies
        || source.request.bodies->size() > source.request.maximumBodies - members_.size())
        return PathStatus::budgetExceeded;
    if (work_[member].expandedNodes >= source.request.routing.maximumExpansions)
        return PathStatus::budgetExceeded;
    auto request = source.request;
    // Snapshot allocation has no oracle callback; distinguish its own admission
    // refusal from foreign exceptions in the later spatial/physical preparation.
    try {
        request.bodies = occupations(member, prefix);
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        return PathStatus::budgetExceeded;
    }
    // Planning and certification share the explicit tracking-error allowance;
    // a geometric route for physical radii alone may fail the future tube check.
    request.mover.radius += trackingMargin_;
    request.maximumPairChecks -= work_[member].checks;
    request.routing.maximumExpansions -= work_[member].expandedNodes;
    const auto bytes = motion_detail::controllerIdentifierStorage(source.agent);
    if (!bytes)
        return PathStatus::budgetExceeded;
    auto identifiers = budget_->tryReserve(*bytes);
    if (!identifiers)
        return PathStatus::budgetExceeded;
    StationaryControllerStaging staging;
    MovementPreparationDiagnostics forecast;
    WorkDebit debit(staging, forecast, work_[member].checks, work_[member].expandedNodes, steps_);
    const auto status = prepareStationaryController(std::move(request), source.agent, staging);
    if (status != PathStatus::success)
        return status;
    staging.support->beginExecution();
    auto settings = settings_;
    settings.maximumSteps -= steps_;
    settings.centerOffset = source.request.mover.centerOffset;
    if (!prefix.empty()) {
        const auto& previous = candidates_[prefix.back()];
        const auto start = nextDeparture(previous.point(previous.pointCount() - 1)->seconds,
                                         settings_.startSeconds,
                                         settings_.timeStep);
        if (!start)
            return PathStatus::invalidRequest;
        settings.startSeconds = *start;
    }
    auto candidate = motion_detail::MovementPreparationAccess::prepare(*staging.controller,
                                                                       source.initial,
                                                                       std::as_bytes(source.modes),
                                                                       settings,
                                                                       staging.support->execution(),
                                                                       &forecast);
    const auto result = forecastStatus(candidate.diagnostics().status);
    if (result == PathStatus::success)
        candidates_[member] = std::move(candidate);
    return result;
}
void StationarySerialPreparation::discard(std::size_t member) noexcept {
    if (member < candidates_.size())
        candidates_[member] = {};
}
PathStatus StationarySerialPreparation::certify(std::span<const std::size_t> order) {
    if (poisoned_ || order.size() != candidates_.size()
        || std::ranges::any_of(candidates_, [](const auto& value) { return !value; }))
        return PathStatus::invalidRequest;
    try {
        return certificate_.certify(candidates_, order);
    } catch (...) {
        poisoned_ = true;
        throw;
    }
}
std::span<const PreparedMovementController>
StationarySerialPreparation::candidates() const noexcept {
    return candidates_;
}
std::size_t StationarySerialPreparation::physicalSteps() const noexcept {
    return steps_;
}
std::size_t StationarySerialPreparation::preparationChecks(std::size_t member) const noexcept {
    return member < work_.size() ? work_[member].checks : 0;
}
std::size_t StationarySerialPreparation::expandedNodes(std::size_t member) const noexcept {
    return member < work_.size() ? work_[member].expandedNodes : 0;
}
} // namespace rgn::guidance_detail
