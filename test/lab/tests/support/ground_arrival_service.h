#pragma once

#include <rgn/motion/control/driven_preparation.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <variant>

#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_arrival_source.h"
#include "ground_continuation.h"
#include "ground_terminal_candidate.h"
#include "ground_terminal_driven.h"
#include "ground_terminal_execution.h"
#include "ground_terminal_service.h"
#include "ground_tracking_continuation.h"
#include "ground_tracking_contract.h"

namespace rgn::test_lab::test::ground {
enum class GroundArrivalServiceChoice {
    unavailable,
    horizonRefused,
    candidateRefused,
    executing
};
// Owned candidate/protocol facts, never an Admission or physical receipt. A
// refused search is distinct from failure of an already selected execution.
struct GroundArrivalServiceFacts {
    GroundArrivalServiceChoice choice{GroundArrivalServiceChoice::unavailable};
    GroundTerminalStepResult step;
};
using GroundArrivalExecution =
    GroundTerminalExecution<GroundCapturedArrivalSource::TerminalSequence>;
using GroundArrivalSlot =
    std::optional<GroundArrivalExecution::PreparedStep<physics_detail::PhysicsWorldAttempt>>;

// Private synchronous arrival producer. Source-only family composition and the
// ACTUAL Service controller prepare the existing executor/lease; neither source
// nor this producer has a World/application authority. Composition owns empty
// slot, persistent executor, captured attempt/map and facts through later host
// apply/rejection. Executor and attempt MUST outlive lease disposal.
// Same explicit deadline cap, future-stop reserve, candidate order and full
// suffix replay as the historical journey. No retry, source/credit renewal or
// parking promise. Original fatal backend/observer errors propagate. A caller
// may select its retained stop only for candidateRefused, before admission;
// failure of a selected executor never authorizes an alternative.
// O(1) own bookkeeping plus O(V) candidate/sequence values and existing search/
// replay costs for H commands; source/sequence/backend/support/callback,
// allocation/reclamation costs remain separate. No optimization or CPU claim.
template <GroundStoppingFamily Family>
class GroundArrivalServicePreparation final : public motion_detail::IDrivenMovementPreparation {
public:
    GroundArrivalServicePreparation(GroundTrackingContinuation<Family>& continuation,
                                    const GroundCapturedArrivalSource& source,
                                    std::optional<GroundArrivalExecution>& execution,
                                    GroundArrivalSlot& slot,
                                    GroundArrivalServiceFacts& facts,
                                    physics_detail::PhysicsWorldAttempt& attempt,
                                    const physics_detail::VelocityControlMap& map,
                                    Vec3 goal,
                                    Vec3 acceleration,
                                    std::size_t remaining,
                                    std::size_t neutralSteps)
        : continuation_(continuation), source_(source), execution_(execution), slot_(slot),
          facts_(facts), attempt_(attempt), map_(map), goal_(goal), acceleration_(acceleration),
          remaining_(remaining), neutralSteps_(neutralSteps) {}
    [[nodiscard]] bool valid() const noexcept override {
        return !used_ && !slot_ && map_.valid() && source_.offset.finite() && goal_.finite()
               && acceleration_.finite();
    }
    [[nodiscard]] NavigationDrivenMovement
    prepare(MovementController& controller,
            const NavigationDrivenSettings& settings,
            const NavigationDrivenState& observed,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const override {
        origin.reset();
        NavigationDrivenMovement result;
        if (!valid())
            return result;
        used_ = true;
        // Reused output storage is not a retained choice from a previous frame.
        // An unclaimed/repeated producer leaves its original facts untouched.
        facts_ = {};
        result.status = terminalDrivenRequestStatus(controller, settings, observed, interval);
        if (result.status != NavigationDrivenStatus::advanced)
            return result;
        if (!execution_ && !select(controller, settings)) {
            result.status = NavigationDrivenStatus::commandRejected;
            result.modelSteps = facts_.step.certificate.replay.written;
            return result;
        }
        facts_.choice = GroundArrivalServiceChoice::executing;
        GroundTerminalServicePreparation<GroundCapturedArrivalSource::TerminalSequence,
                                         physics_detail::PhysicsWorldAttempt>
            producer{*execution_,
                     attempt_,
                     slot_,
                     map_,
                     source_.offset,
                     acceleration_,
                     GroundArrivalRule{goal_, source_.arrivalTolerance}};
        result = producer.prepare(controller, settings, observed, interval, origin);
        if (slot_)
            facts_.step = slot_->result();
        return result;
    }

private:
    bool select(const MovementController& controller,
                const NavigationDrivenSettings& settings) const {
        const auto resting =
            groundArrivalRestingSteps(remaining_, source_.terminalApproachSteps, neutralSteps_);
        if (!resting) {
            facts_.choice = GroundArrivalServiceChoice::horizonRefused;
            facts_.step.status = GroundTerminalStepStatus::horizonRejected;
            return false;
        }
        auto source = source_;
        source.sweeps = settings.driver.sweeps;
        const auto prepared = continuation_.prepareArrival(
            source, controller, attempt_, map_, goal_, acceleration_, *resting);
        const auto* candidate =
            std::get_if<GroundTerminalCandidate<GroundCapturedArrivalSource::TerminalSequence>>(
                &prepared);
        if (!candidate || !candidate->certificate.accepted()) {
            facts_.choice = GroundArrivalServiceChoice::candidateRefused;
            facts_.step = groundArrivalFailure(prepared);
            return false;
        }
        execution_.emplace(*candidate, remaining_);
        return true;
    }
    GroundTrackingContinuation<Family>& continuation_;
    GroundCapturedArrivalSource source_;
    std::optional<GroundArrivalExecution>& execution_;
    GroundArrivalSlot& slot_;
    GroundArrivalServiceFacts& facts_;
    physics_detail::PhysicsWorldAttempt& attempt_;
    const physics_detail::VelocityControlMap& map_;
    Vec3 goal_, acceleration_;
    std::size_t remaining_, neutralSteps_;
    mutable bool used_{};
};

// Composition of consumer-sized preparation ports, not another Engine or
// execution authority. Same immutable source/controller/work epoch throughout
// this one candidate callback. All borrowed producers/facts live through it;
// arriving snapshots whether an executor was already selected before the call.
// Only the typed deferred choice may select arrival, only candidateRefused may
// select its retained stop. No alternative after native or host refusal.
// O(1) own dispatch/count/origin storage, no heap; producer/search/replay/oracle,
// callbacks/allocation/reclamation costs remain owned/excluded. No CPU claim.
class GroundJourneyServicePreparation final : public motion_detail::IDrivenMovementPreparation {
public:
    GroundJourneyServicePreparation(const motion_detail::IDrivenMovementPreparation& tracking,
                                    const motion_detail::IDrivenMovementPreparation& arrival,
                                    const motion_detail::IDrivenMovementPreparation& stopping,
                                    const GroundTrackingPreparation& selected,
                                    const GroundArrivalServiceFacts& facts,
                                    bool arriving)
        : tracking_(tracking), arrival_(arrival), stopping_(stopping), selected_(selected),
          facts_(facts), arriving_(arriving) {}
    [[nodiscard]] bool valid() const noexcept override {
        return !used_ && (arriving_ ? arrival_.valid() : tracking_.valid());
    }
    [[nodiscard]] NavigationDrivenMovement
    prepare(MovementController& controller,
            const NavigationDrivenSettings& settings,
            const NavigationDrivenState& observed,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const override {
        origin.reset();
        if (!valid())
            return {};
        used_ = true;
        std::optional<NavigationDrivenStepOrigin> selectedOrigin;
        auto result = (arriving_ ? arrival_ : tracking_)
                          .prepare(controller, settings, observed, interval, selectedOrigin);
        std::size_t spent{};
        if (!arriving_ && selected_.choice == GroundTrackingChoice::deferred) {
            spent = result.modelSteps;
            result = arrival_.prepare(controller, settings, observed, interval, selectedOrigin);
            if (facts_.choice == GroundArrivalServiceChoice::candidateRefused) {
                add(spent, result.modelSteps);
                result =
                    stopping_.prepare(controller, settings, observed, interval, selectedOrigin);
            }
        }
        add(result.modelSteps, spent);
        if (result.movement.valid)
            origin = selectedOrigin;
        return result;
    }

private:
    static void add(std::size_t& total, std::size_t amount) {
        if (amount > std::numeric_limits<std::size_t>::max() - total)
            throw std::overflow_error("composed arrival model-work count extent");
        total += amount;
    }
    const motion_detail::IDrivenMovementPreparation &tracking_, &arrival_, &stopping_;
    const GroundTrackingPreparation& selected_;
    const GroundArrivalServiceFacts& facts_;
    bool arriving_;
    mutable bool used_{};
};
} // namespace rgn::test_lab::test::ground
