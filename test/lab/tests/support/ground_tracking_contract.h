#pragma once

#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics_world.h>

#include <concepts>
#include <cstddef>
#include <limits>
#include <optional>
#include <type_traits>

#include "../../src/physics/command_sequence.h"
#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_step_admission.h"
#include "ground_terminal_candidate.h"
#include "ground_terminal_execution.h"
#include "ground_terminal_sequence.h"

namespace rgn::test_lab::test::ground {
// Owned composition of an immutable first request and a selectable stopping
// value. No World, source borrow or authority; changing control changes ONLY the
// tail. Same explicit interval, one extra structural prefix sample. O(V) copies
// and O(1) indexing/storage overhead; family's/backend costs remain separate.
template <physics_detail::PhysicsControlSequence Sequence>
struct GroundTrackingSequence {
    Vec3 first;
    Sequence tail;
    [[nodiscard]] bool valid() const {
        return first.finite() && tail.valid()
               && tail.size() < std::numeric_limits<std::size_t>::max();
    }
    [[nodiscard]] NavigationMotionControl control() const {
        return tail.control();
    }
    [[nodiscard]] GroundTrackingSequence withControl(NavigationMotionControl value) const {
        return {first, tail.withControl(value)};
    }
    [[nodiscard]] std::size_t size() const {
        return tail.size() + 1;
    }
    [[nodiscard]] float interval() const {
        return tail.interval();
    }
    [[nodiscard]] Vec3 at(std::size_t i) const {
        return i == 0 ? first : tail.at(i - 1);
    }
};

enum class GroundTrackingChoice {
    tracking,
    deferred,
    stopping,
    refused
};
struct GroundTrackingPreparation {
    GroundTrackingChoice choice{GroundTrackingChoice::refused};
    motion_detail::DrivenStepPreparation step;
    physics_detail::PhysicsBranchFailure refusal{physics_detail::PhysicsBranchFailure::none};
    std::optional<physics_detail::PhysicsContinuationCertificate> continuation;
};
enum class GroundTrackingAdvance {
    continued,
    arrived,
    deferred,
    refused
};
struct GroundTrackingAdvanceResult {
    GroundTrackingAdvance status;
    bool reached;
};
// Owned stateless/value family factory. The host chooses its implementation;
// prototypes/configuration and captured v/a are explicit, and all resulting
// commands retain the common sequence/physical-certificate contracts.
template <class Family>
concept GroundStoppingFamily =
    std::copy_constructible<Family>
    && requires(
        const Family& family, PhysicsVelocitySequence prototype, Vec3 velocity, Vec3 acceleration) {
           requires(!std::is_reference_v<decltype(family(prototype, velocity, acceleration))>);
           requires physics_detail::PhysicsControlSequence<decltype(family(
               prototype, velocity, acceleration))>;
       };

// Refused publication did not apply physics; it is distinct from an applied
// frame that has not arrived. The caller must not acknowledge a refused frame.
enum class GroundTrackingApplication {
    refused,
    continued,
    arrived
};

// Candidate-only consumer port. A source may implement tracking without
// terminal search, host application, a World accessor or fake capabilities.
// All inputs remain serialized/borrowed for the call, under the same ledger.
template <class Source>
concept GroundTrackingPreparationSource = requires(Source& source,
                                                   MovementController& cursor,
                                                   physics_detail::PhysicsWorldAttempt& attempt,
                                                   const physics_detail::VelocityControlMap& map,
                                                   const PhysicsState& observed,
                                                   Vec3 goal,
                                                   std::size_t index) {
    {
        source.prepareTracking(cursor, attempt, map, observed, goal, index, index)
    } -> std::same_as<motion_detail::DrivenStepPreparation>;
    { source.dynamics() } -> std::same_as<NavigationDrivenSettings>;
    { source.work } -> std::same_as<physics_detail::PhysicsBranchWork&>;
    { source.previousVelocity } -> std::same_as<Vec3&>;
    { source.scenario.timeStep } -> std::convertible_to<float>;
    { source.offset } -> std::convertible_to<Vec3>;
    { source.terminalApproachSteps } -> std::convertible_to<std::size_t>;
    { source.neutralPreviewSteps } -> std::convertible_to<std::size_t>;
};
// Arrival preparation is a separate optional capability, never an empty stub
// required of tracking-only producers. Certificates still own no permission.
template <class Source>
concept GroundArrivalPreparationSource = requires(Source& source,
                                                  const MovementController& cursor,
                                                  physics_detail::PhysicsWorldAttempt& attempt,
                                                  const physics_detail::VelocityControlMap& map,
                                                  Vec3 goal,
                                                  Vec3 acceleration,
                                                  std::size_t index) {
    {
        source.terminalCandidate(cursor, attempt, map, goal, acceleration, index)
    } -> std::same_as<GroundTerminalCandidate<typename Source::TerminalSequence>>;
    { source.work } -> std::same_as<physics_detail::PhysicsBranchWork&>;
    { source.terminalApproachSteps } -> std::convertible_to<std::size_t>;
};
// Only this host port owns a live World and acknowledgement/accounting fields.
// It need not implement candidate selection, dynamics or arrival search.
template <class Host>
concept GroundContinuationApplication = requires(Host& host) {
    { host.world } -> std::same_as<PhysicsWorld&>;
    { host.work } -> std::same_as<physics_detail::PhysicsBranchWork&>;
    { host.previousVelocity } -> std::same_as<Vec3&>;
    { host.control } -> std::same_as<NavigationMotionControl&>;
    { host.elapsed } -> std::same_as<std::size_t&>;
    { host.offset } -> std::convertible_to<Vec3>;
    { host.stepAdmission } -> std::convertible_to<const IGroundStepAdmission*>;
};
// Existing complete journey composition remains compatible. Its preparers and
// host implementation retain their separate source/effect/resource contracts.
template <class Journey>
concept GroundContinuationJourney =
    GroundTrackingPreparationSource<Journey> && GroundArrivalPreparationSource<Journey>
    && GroundContinuationApplication<Journey>
    && requires(Journey& journey,
                physics_detail::PhysicsWorldAttempt& attempt,
                const physics_detail::VelocityControlMap& map,
                const NavigationDrivenMovement& movement,
                const PhysicsState& source,
                float time,
                Vec3 goal) {
           {
               journey.applyTracking(attempt, map, movement, source, time, goal)
           } -> std::same_as<GroundTrackingApplication>;
           { journey.executeTerminal } -> std::convertible_to<bool>;
       };

enum class GroundArrivalStage {
    prepared,
    continued,
    refused
};

// Owned preparation facts, not an application receipt or permission. Count the
// actual replayed receipts, including the existing independent initial check.
struct GroundTrackingStopPreparation {
    GroundTerminalStepResult step;
    std::size_t replayedSteps{};
    [[nodiscard]] bool prepared() const noexcept {
        return step.status == GroundTerminalStepStatus::prepared;
    }
};
} // namespace rgn::test_lab::test::ground
