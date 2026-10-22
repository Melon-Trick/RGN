#include <rgn/framework/math/binary64_exact_sum.h>
#include <rgn/framework/memory/owned_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/command_application.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/control/reservation/continuation/entry.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/control/schedule/controller_capture.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <memory_resource>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rgn {
namespace {
using Status = MovementContinuationStatus;
template <class T>
motion_detail::ContinuationReadView<T> view(std::span<const T> values) {
    return {values.data(), values.size(), [](const void* data, std::size_t index) {
                return static_cast<const T*>(data)[index];
            }};
}
Status interruption(const QueryControl& control) {
    switch (query_detail::interruptionStatus(control)) {
        case PathStatus::cancelled:
            return Status::cancelled;
        case PathStatus::timedOut:
            return Status::timedOut;
        default:
            return Status::success;
    }
}
} // namespace
struct ReservedMovementContinuation::Implementation {
    // Structural sentinel: no valid vector index can equal size_t::max().
    static constexpr auto noController = std::numeric_limits<std::size_t>::max();
    struct Member {
        NavigationReservationExecution execution;
        MovementState expected;
        std::uint64_t revision{};
        std::size_t controller{noController};
    };
    struct Controller {
        motion_detail::ControllerCapture value;
        std::optional<TrajectoryConstraintStamp> support;
        std::optional<motion_detail::ControllerTrackingState> checkpoint;
    };
    foundation_detail::OwnedBudgetMemoryResource memory;
    RetainedMemoryBudget::Reservation signalAdmission;
    QueryControl control;
    std::pmr::vector<Member> members;
    std::pmr::vector<Controller> controllers;
    std::pmr::vector<std::pair<std::uint64_t, std::size_t>> identities;
    std::pmr::vector<ReservedMovementObservation> observations;
    std::pmr::vector<unsigned char> seen;
    std::pmr::vector<ReservedMovementStep> staged;
    MovementContinuationInfo state;
    float timeStep;
    double initialSeconds{};
    bool busy{};
    Implementation(std::shared_ptr<RetainedMemoryBudget> budget, float step)
        : memory(std::move(budget)), members(resource()), controllers(resource()),
          identities(resource()), observations(resource()), seen(resource()), staged(resource()),
          timeStep(step) {}
    std::pmr::memory_resource* resource() noexcept {
        return memory.get() ? static_cast<std::pmr::memory_resource*>(memory.get())
                            : std::pmr::get_default_resource();
    }
    MovementContinuationInfo refuse(Status status,
                                    std::uint64_t identity = 0,
                                    NavigationReservationConflict conflict = {},
                                    bool revoke = true) {
        state.status = status;
        state.identity = identity;
        state.reservation = conflict;
        if (revoke)
            state.active = false;
        return state;
    }
    void freezeControl(const QueryControl& source) {
        const auto count = source.runtimeCancellationFlags.size();
        using Signal = decltype(source.cancellationFlag);
        if (count > std::numeric_limits<std::size_t>::max() / sizeof(Signal))
            throw foundation_detail::MemoryBudgetExceeded{};
        if (memory.budget()) {
            auto lease = memory.budget()->tryReserve(count * sizeof(Signal));
            if (!lease)
                throw foundation_detail::MemoryBudgetExceeded{};
            signalAdmission = std::move(*lease);
        }
        control = source;
    }
    Status capture(motion_detail::ContinuationReadView<ReservedMovementMember> input);
    Status freezeMember(const ReservedMovementMember& item, std::size_t index);
    MovementContinuationInfo step(motion_detail::ContinuationReadView<ReservedMovementObservation>);
    Status
    freezeObservations(motion_detail::ContinuationReadView<ReservedMovementObservation> input);
    Status sourceStatus() const;
    MovementContinuationInfo propose();
    MovementContinuationInfo refuseProposal(const NavigationReservedMovement&,
                                            std::uint64_t identity);
    MovementContinuationInfo certify();
    struct Frame {
        Implementation& owner;
        bool committed{};
        explicit Frame(Implementation& value) : owner(value) {
            owner.busy = true;
            for (auto& controller : owner.controllers)
                controller.checkpoint.emplace(*controller.value);
        }
        Frame(const Frame&) = delete;
        Frame& operator=(const Frame&) = delete;
        Frame(Frame&&) = delete;
        Frame& operator=(Frame&&) = delete;
        ~Frame() {
            for (auto& controller : owner.controllers) {
                if (!committed && controller.checkpoint)
                    controller.checkpoint->restore(*controller.value);
                controller.checkpoint.reset();
            }
            owner.busy = false;
        }
    };
};
Status ReservedMovementContinuation::Implementation::capture(
    motion_detail::ContinuationReadView<ReservedMovementMember> input) {
    // M members, I copied identifiers and F cancellation signals: admitted
    // O(M+I+F) retained storage. Freeze values before support callbacks; build one
    // immutable ID index in O(M log M). Capture/sort use no geometric search or
    // forecast; allocation, source stamp callbacks and shared-owner retirement
    // keep their separate costs. No process-RSS or global table-memory claim.
    // Keep only K controlled snapshots/checkpoints for M participants. Fixed
    // occupations need O(M) small records, not M full optional controllers.
    // Count before any foreign callback, reserve K once: O(M+K+I+F) storage;
    // frame checkpoints cost O(K), without allocations or route copies.
    // This is a representation choice; no measured CPU gain is claimed.
    try {
        members.resize(input.size);
        std::size_t controlled{};
        for (std::size_t i = 0; i < input.size; ++i)
            controlled += input[i].controller != nullptr;
        controllers.reserve(controlled);
        identities.reserve(input.size);
        observations.resize(input.size);
        seen.resize(input.size);
        staged.resize(input.size);
    } catch (const std::length_error&) {
        // Only native workspace extent failures are admission refusals. A
        // length_error from a later foreign stamp callback must propagate.
        return Status::budgetExceeded;
    }
    for (std::size_t index = 0; index < input.size; ++index) {
        const auto status = freezeMember(input[index], index);
        if (status != Status::success)
            return status;
    }
    std::sort(identities.begin(), identities.end());
    for (std::size_t index = 1; index < identities.size(); ++index)
        if (identities[index - 1].first == identities[index].first)
            return Status::invalidRequest;
    const auto table = members[0].execution.table->info();
    if (table.revision != members[0].execution.revision)
        return Status::stale;
    initialSeconds = table.seconds;
    state.nextSeconds = initialSeconds;
    state.members = members.size();
    for (const auto& member : members)
        if (member.execution.table
                ->sample(member.execution.revision, member.execution.identity, initialSeconds)
                .status
            != ReservationStatus::success)
            return Status::stale;
    const auto source = sourceStatus();
    if (source != Status::success)
        return source;
    const auto current = members[0].execution.table->info();
    return current.revision == table.revision && current.seconds == table.seconds ? Status::success
                                                                                  : Status::stale;
}
Status
ReservedMovementContinuation::Implementation::freezeMember(const ReservedMovementMember& item,
                                                           std::size_t index) {
    if (!item.execution.valid() || !item.revision || !item.initial.valid())
        return Status::invalidRequest;
    if (index
        && (item.execution.table != members[0].execution.table
            || item.execution.revision != members[0].execution.revision))
        return Status::invalidRequest;
    auto& member = members[index];
    member.execution = item.execution;
    member.expected = item.initial;
    member.revision = item.revision;
    identities.emplace_back(item.execution.identity, index);
    if (item.controller) {
        controllers.emplace_back();
        auto& captured = controllers.back();
        if (!item.controller->valid() || item.execution.radius < item.controller->agent().radius
            || !captured.value.capture(*item.controller, memory.budget().get()))
            return Status::unsupportedCapability;
        const auto* plan = captured.value->motionPlan();
        if (!plan || !plan->constraint())
            return Status::unsupportedCapability;
        captured.support = plan->constraintStamp();
        if (!captured.support)
            return Status::unsupportedCapability;
        member.controller = controllers.size() - 1;
        ++state.controlled;
    } else if (item.initial.velocity != Vec3{} || item.initial.acceleration != Vec3{})
        return Status::unsupportedCapability;
    return Status::success;
}
Status ReservedMovementContinuation::Implementation::sourceStatus() const {
    const auto stopped = interruption(control);
    if (stopped != Status::success)
        return stopped;
    for (const auto& captured : controllers) {
        const auto* support = captured.value->motionPlan()->constraint();
        if (!support || support->stamp() != *captured.support)
            return Status::stale;
    }
    return interruption(control);
}
Status ReservedMovementContinuation::Implementation::freezeObservations(
    motion_detail::ContinuationReadView<ReservedMovementObservation> input) {
    if (!input.read || input.size != members.size())
        return Status::invalidRequest;
    std::fill(seen.begin(), seen.end(), 0);
    // Arbitrary input order: O(M log M) index lookups and O(M) existing scratch,
    // no per-frame allocation, sorting, route copy or identifier capture. Oracle,
    // controller prediction and table certification costs are excluded here.
    for (std::size_t i = 0; i < input.size; ++i) {
        const auto item = input[i];
        const auto found = std::lower_bound(
            identities.begin(),
            identities.end(),
            item.identity,
            [](const auto& entry, auto identity) { return entry.first < identity; });
        if (found == identities.end() || found->first != item.identity || seen[found->second]
            || !item.state.valid())
            return Status::invalidRequest;
        seen[found->second] = 1;
        observations[found->second] = item;
    }
    for (std::size_t i = 0; i < members.size(); ++i)
        if (observations[i].revision != members[i].revision
            || !motion_detail::identicalMovementState(observations[i].state, members[i].expected))
            return Status::stale;
    return Status::success;
}
MovementContinuationInfo ReservedMovementContinuation::Implementation::propose() {
    for (std::size_t i = 0; i < members.size(); ++i) {
        auto& member = members[i];
        auto& output = staged[i];
        output = {};
        output.identity = member.execution.identity;
        output.next = observations[i].state;
        output.controlled = member.controller != noController;
        if (output.controlled) {
            const auto proposal = executeReservedMovement(
                *controllers[member.controller].value, member.execution, output.next, timeStep);
            if (!state.active)
                return state;
            if (!proposal.movement.valid
                || proposal.reservation.status != ReservationStatus::success) {
                return refuseProposal(proposal, output.identity);
            }
            output.movement = proposal.movement;
            output.waiting = proposal.waiting;
            motion_detail::applyCommand(output.next, output.movement, timeStep);
        } else
            output.waiting = true;
        const auto stopped = interruption(control);
        if (stopped != Status::success)
            return refuse(stopped, output.identity);
    }
    return state;
}
MovementContinuationInfo ReservedMovementContinuation::Implementation::refuseProposal(
    const NavigationReservedMovement& proposal, std::uint64_t identity) {
    const auto source = sourceStatus();
    if (!state.active)
        return state;
    const auto failure =
        proposal.reservation.status == ReservationStatus::stale ? Status::stale : Status::rejected;
    return refuse(source != Status::success ? source : failure, identity, proposal.reservation);
}
MovementContinuationInfo ReservedMovementContinuation::Implementation::certify() {
    const auto source = sourceStatus();
    if (!state.active)
        return state;
    if (source != Status::success)
        return refuse(source);
    const auto table = members[0].execution.table->info();
    if (table.revision != members[0].execution.revision || table.seconds != state.nextSeconds)
        return refuse(Status::stale);
    // All foreign support callbacks have returned. Recheck every exact applied
    // interval, including fixed members, before publishing any group result.
    // Serialized table/world mutation is required; no promise can revoke a command
    // after it has returned to an independently acting host.
    for (std::size_t i = 0; i < members.size(); ++i) {
        const auto& binding = members[i].execution;
        const auto status = binding.table->checkStep(
            binding.revision,
            binding.identity,
            binding.radius,
            {observations[i].state.position + binding.centerOffset, state.nextSeconds},
            {staged[i].next.position + binding.centerOffset,
             state.nextSeconds + static_cast<double>(timeStep)});
        if (status.status != ReservationStatus::success)
            return refuse(Status::rejected, binding.identity, status);
    }
    const auto stopped = interruption(control);
    return stopped == Status::success ? state : refuse(stopped);
}
MovementContinuationInfo ReservedMovementContinuation::Implementation::step(
    motion_detail::ContinuationReadView<ReservedMovementObservation> input) {
    if (busy) {
        auto result = state;
        result.status = Status::invalidRequest;
        return result;
    }
    if (!state.active)
        return state;
    const auto observed = freezeObservations(input);
    if (observed != Status::success)
        return refuse(observed, 0, {}, observed != Status::invalidRequest);
    if (state.steps == std::numeric_limits<std::size_t>::max())
        return refuse(Status::budgetExceeded);
    const double next =
        initialSeconds + static_cast<double>(state.steps + 1) * static_cast<double>(timeStep);
    if (!std::isfinite(next) || next <= state.nextSeconds)
        return refuse(Status::unsupportedCapability);
    const auto adjacent =
        framework_detail::exactNonnegativeSum(state.nextSeconds, static_cast<double>(timeStep));
    if (!adjacent || next != *adjacent)
        return refuse(Status::unsupportedCapability);
    Frame frame(*this);
    try {
        const auto source = sourceStatus();
        if (!state.active)
            return state;
        if (source != Status::success)
            return refuse(source);
        const auto clock = members[0].execution.table->info();
        if (clock.revision != members[0].execution.revision || clock.seconds != state.nextSeconds)
            return refuse(Status::stale);
        if (!propose().active || !certify().active)
            return state;
        for (std::size_t i = 0; i < members.size(); ++i)
            members[i].expected = staged[i].next;
        ++state.steps;
        state.nextSeconds = next;
        state.status = Status::success;
        state.identity = 0;
        state.reservation = {};
        frame.committed = true;
        return state;
    } catch (...) {
        static_cast<void>(refuse(Status::revoked));
        throw;
    }
}
ReservedMovementContinuation motion_detail::MovementContinuationAccess::capture(
    ContinuationReadView<ReservedMovementMember> input,
    float timeStep,
    const QueryControl& execution) {
    ReservedMovementContinuation result;
    if (!input.read || !input.size || !std::isfinite(timeStep) || timeStep <= 0)
        return result;
    if (execution.observer) {
        result.failure_.status = Status::unsupportedCapability;
        return result;
    }
    const auto interrupted = interruption(execution);
    if (interrupted != Status::success) {
        result.failure_.status = interrupted;
        return result;
    }
    try {
        const auto budget = execution.memoryBudget;
        auto owner = std::allocate_shared<ReservedMovementContinuation::Implementation>(
            foundation_detail::SharedBudgetAllocator<ReservedMovementContinuation::Implementation>(
                budget.get()),
            budget,
            timeStep);
        owner->freezeControl(execution);
        const auto stopped = interruption(owner->control);
        const auto status = stopped == Status::success ? owner->capture(input) : stopped;
        if (status != Status::success) {
            // A failed capture exposes no partial member/controller prefix. The
            // unpublished owner retires all admitted buffers before returning.
            result.failure_.status = status;
            return result;
        }
        owner->state.status = Status::ready;
        owner->state.reservation = {};
        owner->state.active = true;
        result.implementation_ = std::move(owner);
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        result.failure_.status = Status::budgetExceeded;
    }
    return result;
}
ReservedMovementContinuation ReservedMovementContinuation::capture(
    std::span<const ReservedMovementMember> input, float timeStep, const QueryControl& execution) {
    return motion_detail::MovementContinuationAccess::capture(view(input), timeStep, execution);
}
MovementContinuationInfo ReservedMovementContinuation::info() const noexcept {
    return implementation_ ? implementation_->state : failure_;
}
MovementContinuationInfo motion_detail::MovementContinuationAccess::step(
    ReservedMovementContinuation& continuation,
    ContinuationReadView<ReservedMovementObservation> input) {
    return continuation.implementation_ ? continuation.implementation_->step(input)
                                        : continuation.failure_;
}
std::span<const ReservedMovementStep> motion_detail::MovementContinuationAccess::steps(
    const ReservedMovementContinuation& continuation) noexcept {
    return continuation.implementation_
               ? std::span<const ReservedMovementStep>{continuation.implementation_->staged}
               : std::span<const ReservedMovementStep>{};
}
MovementContinuationInfo
ReservedMovementContinuation::step(std::span<const ReservedMovementObservation> observations,
                                   std::span<ReservedMovementStep> output) {
    if (output.size() < info().members) {
        auto value = info();
        value.status = Status::invalidRequest;
        return value;
    }
    const auto result = motion_detail::MovementContinuationAccess::step(*this, view(observations));
    if (result.status == Status::success)
        std::ranges::copy(motion_detail::MovementContinuationAccess::steps(*this), output.begin());
    return result;
}
std::optional<NavigationProgressSnapshot> motion_detail::MovementContinuationAccess::progress(
    const ReservedMovementContinuation& continuation, std::size_t capturedIndex) noexcept {
    const auto& owner = continuation.implementation_;
    if (!owner || owner->busy || capturedIndex >= owner->members.size())
        return std::nullopt;
    const auto index = owner->members[capturedIndex].controller;
    return index == ReservedMovementContinuation::Implementation::noController
               ? std::nullopt
               : std::optional{owner->controllers[index].value->progress()};
}
void ReservedMovementContinuation::revoke() noexcept {
    if (implementation_)
        static_cast<void>(implementation_->refuse(Status::revoked));
}
const QueryControl* motion_detail::MovementContinuationAccess::control(
    const ReservedMovementContinuation& value) noexcept {
    const auto& owner = value.implementation_;
    return owner && !owner->busy ? &owner->control : nullptr;
}
std::optional<ReservedMovementObservation>
motion_detail::MovementContinuationAccess::expectedObservation(
    const ReservedMovementContinuation& value, std::size_t index) noexcept {
    const auto& owner = value.implementation_;
    if (!owner || owner->busy || index >= owner->members.size())
        return std::nullopt;
    const auto& member = owner->members[index];
    return ReservedMovementObservation{member.execution.identity, member.revision, member.expected};
}
} // namespace rgn
