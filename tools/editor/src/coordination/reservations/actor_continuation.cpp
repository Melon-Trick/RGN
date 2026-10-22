#include <rgn/framework/memory/owned_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/reservation/continuation/entry.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <memory_resource>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>

namespace rgn_editor {
namespace {
using namespace rgn;
using Status = MovementContinuationStatus;
bool supported(const ActorState& actor, const ActorDefinition& definition) {
    return !actor.actions && !actor.model && !definition.traffic.enabled
           && (definition.behavior.kind == BehaviorKind::once
               || definition.behavior.kind == BehaviorKind::idle)
           && definition.behavior.points.empty() && (actor.targets.empty() || actor.runnable)
           && actor.reservation && actor.reservation->valid() && actor.reservedPoints.size() >= 2
           && actor.routeRevision != std::numeric_limits<std::uint64_t>::max();
}
class NativeReservedActorContinuation final : public IReservedActorContinuation {
    foundation_detail::OwnedBudgetMemoryResource memory_;
    std::shared_ptr<NavigationReservations> table_;
    std::pmr::vector<std::size_t> indices_;
    std::pmr::vector<NavigationReservationExecution> bindings_;
    std::pmr::vector<std::array<NavigationTimedPoint, 2>> holds_;
    std::pmr::vector<NavigationReservationRequest> requests_;
    std::pmr::vector<float> holdMargins_;
    std::pmr::vector<std::uint8_t> stopping_;
    std::optional<CohortPreparationWork> handoff_;
    ReservedMovementContinuation execution_;
    MovementContinuationInfo last_;
    NavigationReservationInfo tableEpoch_;
    std::size_t actorCount_{}, appliedFrames_{};
    float timeStep_, trackingMargin_;
    double holdSeconds_;
    bool pending_{}, busy_{};
    std::pmr::memory_resource* resource() noexcept {
        return memory_.get() ? static_cast<std::pmr::memory_resource*>(memory_.get())
                             : std::pmr::get_default_resource();
    }
    struct ReadContext {
        const NativeReservedActorContinuation& owner;
        std::span<const ActorState> actors;
    };
    static ReservedMovementMember member(const void* raw, std::size_t slot) {
        const auto& context = *static_cast<const ReadContext*>(raw);
        const auto& actor = context.actors[context.owner.indices_[slot]];
        return {actor.runnable && !actor.arrived && !actor.targets.empty() ? &actor.controller
                                                                           : nullptr,
                context.owner.bindings_[slot],
                actor.observedMovement(),
                actor.routeRevision + 1}; // Zero is the native invalid-intention sentinel.
    }
    static ReservedMovementMember preparedMember(const void* raw, std::size_t slot) {
        return (*static_cast<const std::span<const PreparedActorContinuationMember>*>(raw))[slot]
            .movement;
    }
    static ReservedMovementObservation observation(const void* raw, std::size_t slot) {
        const auto& context = *static_cast<const ReadContext*>(raw);
        const auto& actor = context.actors[context.owner.indices_[slot]];
        return {context.owner.bindings_[slot].identity,
                actor.routeRevision + 1,
                actor.observedMovement()};
    }
    bool stable(std::span<const ActorState> actors) const {
        if (actors.size() != actorCount_)
            return false;
        for (std::size_t slot = 0; slot < indices_.size(); ++slot) {
            const auto& actor = actors[indices_[slot]];
            const auto& expected = bindings_[slot];
            if (!actor.reservation || actor.model || actor.actions
                || actor.routeRevision == std::numeric_limits<std::uint64_t>::max())
                return false;
            const auto& actual = *actor.reservation;
            if (actual.table != expected.table || actual.revision != expected.revision
                || actual.identity != expected.identity || actual.radius != expected.radius
                || actual.centerOffset != expected.centerOffset)
                return false;
        }
        return true;
    }
    bool stage(std::span<ActorState> actors) const {
        const auto frames = motion_detail::MovementContinuationAccess::steps(execution_);
        for (const auto& frame : frames)
            if (!frame.next.valid()
                || (frame.controlled
                    && (!frame.movement.valid
                        || (frame.movement.reachedPathEnd
                            && (frame.next.velocity != Vec3{}
                                || frame.next.acceleration != Vec3{})))))
                return false;
        for (auto& actor : actors) {
            actor.actionPosition.reset();
            actor.proposedMotion.reset();
            actor.proposedDynamics.reset();
            actor.landed = false;
        }
        for (std::size_t slot = 0; slot < frames.size(); ++slot) {
            auto& actor = actors[indices_[slot]];
            // Fixed members preserve a complete observation too, without a
            // fictitious movement command or a second controller update.
            actor.proposedMotion = frames[slot].next;
            if (frames[slot].controlled) {
                actor.movement = frames[slot].movement;
                actor.preferred = frames[slot].next.velocity;
            }
        }
        return true;
    }
    template <class IsStopping>
    void captureStopping(std::size_t count, IsStopping stopping) {
        bool any{};
        for (std::size_t i = 0; i < count; ++i)
            any = any || stopping(i);
        if (!any)
            return;
        // M members: O(M) immutable flag capture, one admitted byte per member
        // only when a captured controller is explicitly braking. Ordinary route
        // owners allocate no flag payload. Per-frame eligibility is O(1), with no
        // callback/allocation; native/table work and reclamation cost separately.
        stopping_.reserve(count);
        for (std::size_t i = 0; i < count; ++i)
            stopping_.push_back(stopping(i) ? 1U : 0U);
    }
    bool holding(const ActorState& actor, std::size_t slot) const noexcept {
        return actor.arrived || actor.targets.empty()
               || (!stopping_.empty() && stopping_[slot] && actor.velocity == Vec3{}
                   && actor.acceleration == Vec3{});
    }
    NavigationReservationConflict renewHolds(std::span<ActorState> actors, double seconds) {
        const auto end = seconds + holdSeconds_;
        if (!std::isfinite(end) || end <= seconds)
            return {};
        std::size_t count{};
        for (std::size_t slot = 0; slot < indices_.size(); ++slot) {
            const auto& actor = actors[indices_[slot]];
            if (!holding(actor, slot))
                continue;
            if (actor.velocity != Vec3{} || actor.acceleration != Vec3{}
                || actor.reservedPoints.capacity() < 2)
                return {};
            const auto& binding = bindings_[slot];
            const auto position = actor.position + binding.centerOffset;
            holds_[slot] = {NavigationTimedPoint{position, seconds},
                            NavigationTimedPoint{position, end}};
            const auto margin = holdMargins_.empty() ? trackingMargin_ : holdMargins_[slot];
            requests_[count++] = {binding.identity, binding.radius + margin, holds_[slot]};
        }
        const auto& binding = bindings_.front();
        const auto result = table_->reserveAll(binding.revision, std::span(requests_).first(count));
        if (result.status != ReservationStatus::success)
            return result;
        // M captured actors: O(M) host renewal/transport work and O(M) retained
        // request/point slots, reused on every frame. No per-frame host scratch
        // allocation or schedule copy: each existing actor buffer has >=2 slots.
        // Native table transaction/collision checks and allocation/reclamation
        // have their own costs and accounting; this is not a global/RSS bound.
        for (std::size_t slot = 0; slot < indices_.size(); ++slot) {
            auto& actor = actors[indices_[slot]];
            if (holding(actor, slot)) {
                actor.reservedPoints.resize(2);
                std::ranges::copy(holds_[slot], actor.reservedPoints.begin());
            }
        }
        return result;
    }

public:
    NativeReservedActorContinuation(std::shared_ptr<RetainedMemoryBudget> budget,
                                    std::shared_ptr<NavigationReservations> table,
                                    float timeStep,
                                    double holdSeconds,
                                    float trackingMargin)
        : memory_(std::move(budget)), table_(std::move(table)), indices_(resource()),
          bindings_(resource()), holds_(resource()), requests_(resource()),
          holdMargins_(resource()), stopping_(resource()), timeStep_(timeStep),
          trackingMargin_(trackingMargin), holdSeconds_(holdSeconds) {}
    Status capture(std::span<const ActorState> actors,
                   std::span<const ActorDefinition> definitions,
                   const QueryControl& control) {
        actorCount_ = actors.size();
        std::size_t count{};
        for (std::size_t i = 0; i < actors.size(); ++i) {
            if (!definitions[i].enabled)
                continue;
            if (!supported(actors[i], definitions[i]))
                return Status::unsupportedCapability;
            if (actors[i].reservation->table != table_)
                return Status::invalidRequest;
            ++count;
        }
        if (!count)
            return Status::invalidRequest;
        indices_.reserve(count);
        bindings_.reserve(count);
        holds_.resize(count);
        requests_.resize(count);
        for (std::size_t i = 0; i < actors.size(); ++i)
            if (definitions[i].enabled) {
                indices_.push_back(i);
                bindings_.push_back(*actors[i].reservation);
            }
        captureStopping(indices_.size(), [&](std::size_t slot) {
            const auto& actor = actors[indices_[slot]];
            return actor.runnable && !actor.arrived && !actor.targets.empty()
                   && actor.controller.isBraking();
        });
        const ReadContext context{*this, actors};
        execution_ = motion_detail::MovementContinuationAccess::capture(
            {&context, indices_.size(), member}, timeStep_, control);
        last_ = execution_.info();
        if (handoff_)
            tableEpoch_ = table_->info();
        return last_.status;
    }
    Status capture(std::span<const PreparedActorContinuationMember> members,
                   std::size_t actorCount,
                   const QueryControl& control,
                   std::optional<CohortPreparationWork> handoff) {
        handoff_ = handoff;
        if (handoff)
            for (const auto& entry : members)
                if (entry.movement.controller && !entry.movement.controller->isBraking())
                    return Status::unsupportedCapability;
        actorCount_ = actorCount;
        // M staged members, A host slots: O(M) index/binding validation and O(M)
        // admitted metadata, independent of A and without a shadow ActorState
        // array. Strictly increasing indices prove uniqueness in one scan with
        // O(1) auxiliary scalars, preserving the public member/output order.
        // Native controller/control capture, geometry callbacks, allocations and
        // reclamation retain their own costs. No speedup is claimed. In
        // particular, no live actor swap is needed before a callback can fail.
        bool hasFixedMargin{};
        for (std::size_t slot = 0; slot < members.size(); ++slot) {
            const auto& entry = members[slot];
            if (entry.actorIndex >= actorCount
                || (slot && members[slot - 1].actorIndex >= entry.actorIndex)
                || entry.movement.execution.table != table_)
                return Status::invalidRequest;
            if (entry.fixedHoldMargin) {
                const auto margin = *entry.fixedHoldMargin;
                if (entry.movement.controller || !std::isfinite(margin) || margin < 0
                    || !std::isfinite(entry.movement.execution.radius + margin))
                    return Status::invalidRequest;
                hasFixedMargin = true;
            }
        }
        indices_.reserve(members.size());
        bindings_.reserve(members.size());
        holds_.resize(members.size());
        requests_.resize(members.size());
        // M records: explicit fixed-member padding costs admitted O(M) storage
        // and time once. Without overrides the original scalar is reused, with
        // no array allocation. Per-frame reads are O(1); table/native checks,
        // callbacks, allocation and reclamation retain their separate costs.
        if (hasFixedMargin) {
            holdMargins_.reserve(members.size());
            for (const auto& entry : members)
                holdMargins_.push_back(entry.fixedHoldMargin.value_or(trackingMargin_));
        }
        for (const auto& entry : members) {
            indices_.push_back(entry.actorIndex);
            bindings_.push_back(entry.movement.execution);
        }
        captureStopping(members.size(), [&](std::size_t slot) {
            const auto* controller = members[slot].movement.controller;
            return controller && controller->isBraking();
        });
        execution_ = motion_detail::MovementContinuationAccess::capture(
            {&members, members.size(), preparedMember}, timeStep_, control);
        last_ = execution_.info();
        if (handoff_)
            tableEpoch_ = table_->info();
        return last_.status;
    }
    RestedActorContinuation restedHandoff(std::span<const ActorState> actors,
                                          double seconds) const noexcept override {
        if (!handoff_)
            return {};
        if (busy_ || pending_ || !last_.active || seconds != last_.nextSeconds || !stable(actors))
            return {Status::stale};
        const auto table = table_->info();
        if (table.revision != tableEpoch_.revision || table.seconds != tableEpoch_.seconds
            || table.agents != tableEpoch_.agents || table.points != tableEpoch_.points
            || table.revision != bindings_.front().revision || table.agents != indices_.size())
            return {Status::stale};
        const auto* control = motion_detail::MovementContinuationAccess::control(execution_);
        if (!control || !control->memoryBudget)
            return {};
        switch (query_detail::interruptionStatus(*control)) {
            case PathStatus::cancelled:
                return {Status::cancelled};
            case PathStatus::timedOut:
                return {Status::timedOut};
            default:
                break;
        }
        // M captured members: O(M) read-only comparisons, O(1) local space.
        // Native readbacks are O(1); no snapshot, oracle, allocation or reclamation.
        // Exact full-state identity prevents a host-authored zero velocity from
        // masquerading as completed braking. This does not validate world stamps:
        // the new preparation validates sources before the final publication gate.
        for (std::size_t slot = 0; slot < indices_.size(); ++slot) {
            const auto& actor = actors[indices_[slot]];
            const auto expected =
                motion_detail::MovementContinuationAccess::expectedObservation(execution_, slot);
            if (!expected || expected->revision != actor.routeRevision + 1
                || expected->identity != bindings_[slot].identity || actor.velocity != Vec3{}
                || actor.acceleration != Vec3{}
                || !motion_detail::identicalMovementState(expected->state,
                                                          actor.physicalMovementObservation()))
                return {Status::stale};
        }
        return {Status::ready, control, *handoff_};
    }
    bool debitHandoff(CohortPreparationWork work) noexcept override {
        if (!handoff_ || busy_ || pending_)
            return false;
        auto& old = *handoff_;
        const auto maximum = std::numeric_limits<std::size_t>::max();
        if (work.physicalSteps > maximum - old.physicalSteps || work.orders > maximum - old.orders
            || work.certificateChecks > maximum - old.certificateChecks) {
            handoff_.reset();
            return false;
        }
        old.physicalSteps += work.physicalSteps;
        old.orders += work.orders;
        old.certificateChecks += work.certificateChecks;
        return true;
    }
    ActorContinuationAudit audit() const noexcept override {
        const auto& budget = memory_.budget();
        return {last_,
                appliedFrames_,
                budget ? budget->used() : 0,
                budget ? budget->maximum() : 0,
                true,
                budget != nullptr};
    }
    MovementContinuationInfo advanceOneFrame(std::span<ActorState> actors, double seconds) {
        auto state = last_;
        if (!state.active)
            return last_ = state;
        if (pending_ || !stable(actors) || seconds != state.nextSeconds) {
            revoke();
            state.status = Status::stale;
            state.active = false;
            return last_ = state;
        }
        const auto& binding = bindings_.front();
        const auto clock = table_->advance(binding.revision, seconds);
        const auto renewal = clock == ReservationStatus::success
                                 ? renewHolds(actors, seconds)
                                 : NavigationReservationConflict{clock};
        if (renewal.status != ReservationStatus::success) {
            revoke();
            state.status = Status::rejected;
            state.reservation = renewal;
            state.active = false;
            return last_ = state;
        }
        const ReadContext context{*this, actors};
        // O(1) metadata refresh only for an explicit handoff capability. Ordinary
        // owners avoid the extra table mutex/read entirely. Retained space stays
        // O(1); no callback/allocation/reclamation occurs here. Native lock
        // contention and step/certification costs are separate; no measured
        // speedup or asymptotic change is claimed.
        if (handoff_)
            tableEpoch_ = table_->info();
        state = motion_detail::MovementContinuationAccess::step(
            execution_, {&context, indices_.size(), observation});
        pending_ = state.status == Status::success;
        if (pending_ && !stage(actors)) {
            revoke();
            state.status = Status::unsupportedCapability;
            state.active = false;
        }
        return last_ = state;
    }
    MovementContinuationInfo advance(std::span<ActorState> actors, double seconds) override {
        if (busy_) {
            auto result = last_;
            result.status = Status::invalidRequest;
            return result;
        }
        busy_ = true;
        try {
            const auto result = advanceOneFrame(actors, seconds);
            busy_ = false;
            return result;
        } catch (...) {
            revoke();
            busy_ = false;
            throw;
        }
    }
    std::span<const std::size_t> actorIndices() const noexcept override {
        return indices_;
    }
    std::span<const ReservedMovementStep> frames() const noexcept override {
        return pending_ ? motion_detail::MovementContinuationAccess::steps(execution_)
                        : std::span<const ReservedMovementStep>{};
    }
    void applied(std::span<ActorState> actors) noexcept override {
        assert(pending_ && actors.size() == actorCount_);
        // M members, O(M) fixed-size observation copies, O(1) local space. No
        // controller transfer, route copy, callback, allocation or reclamation.
        // Native tracking stays authoritative; only committed diagnostics are
        // mirrored into actors for reports. Authorization is not a host ack.
        for (std::size_t slot = 0; slot < indices_.size(); ++slot)
            actors[indices_[slot]].executionProgress =
                motion_detail::MovementContinuationAccess::progress(execution_, slot);
        ++appliedFrames_;
        pending_ = false;
    }
    void revoke() noexcept override {
        execution_.revoke();
        if (last_.active)
            last_ = execution_.info();
        if (handoff_)
            tableEpoch_ = table_->info();
        pending_ = false;
    }
};
template <class Capture>
ActorContinuationCapture captureOwner(std::shared_ptr<NavigationReservations> table,
                                      float timeStep,
                                      double goalHoldSeconds,
                                      float trackingMargin,
                                      const QueryControl& control,
                                      Capture capture) {
    if (!table || !std::isfinite(timeStep) || timeStep <= 0 || !std::isfinite(goalHoldSeconds)
        || goalHoldSeconds < timeStep || !std::isfinite(trackingMargin) || trackingMargin < 0)
        return {};
    try {
        auto value = std::allocate_shared<NativeReservedActorContinuation>(
            foundation_detail::SharedBudgetAllocator<NativeReservedActorContinuation>(
                control.memoryBudget.get()),
            control.memoryBudget,
            std::move(table),
            timeStep,
            goalHoldSeconds,
            trackingMargin);
        const auto status = capture(*value);
        return status == Status::ready ? ActorContinuationCapture{status, std::move(value)}
                                       : ActorContinuationCapture{status, {}};
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        return {Status::budgetExceeded, {}};
    }
}
} // namespace
ActorContinuationCapture
capturePreparedReservedActorContinuation(std::span<const PreparedActorContinuationMember> members,
                                         std::size_t actorCount,
                                         std::shared_ptr<rgn::NavigationReservations> table,
                                         float timeStep,
                                         double goalHoldSeconds,
                                         float trackingMargin,
                                         const rgn::QueryControl& control,
                                         std::optional<CohortPreparationWork> handoff) {
    if (handoff && !control.memoryBudget)
        return {Status::unsupportedCapability, {}};
    if (members.empty() || members.size() > actorCount)
        return {};
    return captureOwner(std::move(table),
                        timeStep,
                        goalHoldSeconds,
                        trackingMargin,
                        control,
                        [&](NativeReservedActorContinuation& owner) {
                            return owner.capture(members, actorCount, control, handoff);
                        });
}
ActorContinuationCapture
captureReservedActorContinuation(std::span<const ActorState> actors,
                                 std::span<const ActorDefinition> definitions,
                                 std::shared_ptr<rgn::NavigationReservations> table,
                                 float timeStep,
                                 double goalHoldSeconds,
                                 float trackingMargin,
                                 const rgn::QueryControl& control) {
    if (actors.empty() || actors.size() != definitions.size())
        return {};
    return captureOwner(std::move(table),
                        timeStep,
                        goalHoldSeconds,
                        trackingMargin,
                        control,
                        [&](NativeReservedActorContinuation& owner) {
                            return owner.capture(actors, definitions, control);
                        });
}
} // namespace rgn_editor
