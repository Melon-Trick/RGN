#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <utility>

#include "../../src/physics/command_sequence.h"
#include "../../src/physics/context.h"
#include "../../src/physics/world_attempt.h"
#include "ground_continuation.h"
#include "ground_terminal_candidate.h"
#include "ground_terminal_execution.h"
#include "ground_terminal_sequence.h"
#include "ground_world_fixture.h"

namespace rgn::test_lab::test::ground {
enum class SequenceFixtureFault {
    none,
    invalid,
    construction,
    request
};
struct SequenceFixtureFailure {};
struct SequenceFixtureProbe {
    std::size_t requests{};
};

// Test-only opaque implementation: its commands/settings are owned values;
// shared diagnostic metadata outlives the producer too. It delegates the actual
// command calculation, so the regression does not duplicate a navigation mode.
// Only fixture setup allocates the probe. Copies add shared-pointer bookkeeping;
// those costs are NOT backend work credits or a production performance claim.
class OpaqueTerminalSequence final {
public:
    OpaqueTerminalSequence(PhysicsVelocitySequence value,
                           std::shared_ptr<SequenceFixtureProbe> probe,
                           SequenceFixtureFault fault)
        : value_(value), probe_(std::move(probe)), fault_(fault) {}
    [[nodiscard]] bool valid() const noexcept {
        return fault_ != SequenceFixtureFault::invalid && value_.valid();
    }
    [[nodiscard]] NavigationMotionControl control() const noexcept {
        return value_.control();
    }
    [[nodiscard]] OpaqueTerminalSequence withControl(NavigationMotionControl control) const {
        if (fault_ == SequenceFixtureFault::construction)
            throw SequenceFixtureFailure{};
        return OpaqueTerminalSequence{value_.withControl(control), probe_, fault_};
    }
    [[nodiscard]] std::size_t size() const noexcept {
        return value_.size();
    }
    [[nodiscard]] float interval() const noexcept {
        return value_.interval();
    }
    [[nodiscard]] Vec3 at(std::size_t index) const {
        ++probe_->requests;
        if (fault_ == SequenceFixtureFault::request)
            throw SequenceFixtureFailure{};
        return value_.at(index);
    }

private:
    PhysicsVelocitySequence value_;
    std::shared_ptr<SequenceFixtureProbe> probe_;
    SequenceFixtureFault fault_;
};

// Execution deliberately receives no preparation interface. Its owned command
// value still survives the producing prototype/attempt; no external buffer view.
class ReadOnlyTerminalSequence final {
public:
    explicit ReadOnlyTerminalSequence(OpaqueTerminalSequence value) : value_(std::move(value)) {}
    [[nodiscard]] std::size_t size() const noexcept {
        return value_.size();
    }
    [[nodiscard]] float interval() const noexcept {
        return value_.interval();
    }
    [[nodiscard]] Vec3 at(std::size_t index) const {
        return value_.at(index);
    }

private:
    OpaqueTerminalSequence value_;
};
static_assert(physics_detail::PhysicsControlSequence<OpaqueTerminalSequence>);
static_assert(physics_detail::PhysicsCommandSequence<ReadOnlyTerminalSequence>);
static_assert(!physics_detail::PhysicsControlSequence<ReadOnlyTerminalSequence>);
template <physics_detail::PhysicsCommandSequence Sequence>
inline void applyTerminalSequence(PhysicsWorld& world,
                                  const Scenario& scenario,
                                  const MovementController& cursor,
                                  Vec3 offset,
                                  Vec3 endpoint,
                                  float tolerance,
                                  std::size_t elapsed,
                                  const GroundTerminalCandidate<Sequence>& candidate,
                                  const IPhysicsWorkerAdmission& workers,
                                  const RetainedMemoryBudget& memory,
                                  physics_detail::PhysicsBranchWork& work) {
    Vec3 acceleration{};
    const auto& sequence = candidate.sequence;
    GroundTerminalExecution execution{candidate, scenario.maximumSteps};
    require(sequence.size() <= scenario.maximumSteps, "explicit physical journey horizon");
    const auto origin = world.state().position - offset;
    const auto precision = std::cout.precision();
    std::cout << std::setprecision(std::numeric_limits<float>::max_digits10)
              << "ground_terminal_apply_source x=" << origin.x << " y=" << origin.y
              << " z=" << origin.z << " ex=" << endpoint.x << " ey=" << endpoint.y
              << " ez=" << endpoint.z << " tolerance=" << tolerance
              << " interval=" << sequence.interval() << " count=" << sequence.size()
              << " maximum_speed=" << cursor.agent().maximumSpeed << '\n';
    for (std::size_t i = 0; i < sequence.size(); ++i) {
        const auto source = world.state();
        const float time = float(elapsed + i) * scenario.timeStep;
        physics_detail::PhysicsWorldAttempt attempt{world, workers, memory, work, 16384, 0, time};
        GroundContinuationPolicy policy{cursor.agent(),
                                        *cursor.motionPlan()->constraint(),
                                        cursor.motionPlan()->clearanceRadius(),
                                        offset,
                                        endpoint,
                                        tolerance};
        const auto result = execution.step(attempt,
                                           world,
                                           policy,
                                           acceleration,
                                           physics_detail::PhysicsApplicationPermission::permitted);
        const auto* actual = result.physics();
        require(result.succeeded() && actual && actual->succeeded(),
                "one actual acknowledged application equals its first closed prediction");
        acceleration = (actual->observation.velocity - source.velocity) / sequence.interval();
        const auto anchor = actual->observation.position - offset;
        const auto velocity = actual->observation.velocity;
        std::cout << "ground_terminal_applied index=" << i << " x=" << anchor.x << " y=" << anchor.y
                  << " z=" << anchor.z << " vx=" << velocity.x << " vy=" << velocity.y
                  << " vz=" << velocity.z << " work=" << work.used() << '\n';
        if (execution.phase() == GroundTerminalPhase::completed) {
            const auto used = work.used();
            const auto repeated =
                execution.step(attempt,
                               world,
                               policy,
                               acceleration,
                               physics_detail::PhysicsApplicationPermission::permitted);
            require(!repeated.succeeded() && !repeated.application && work.used() == used,
                    "completed sequence cannot apply another frame");
        }
    }
    require(world.state().velocity == Vec3{} && acceleration == Vec3{}
                && distance(world.state().position - offset, endpoint) <= tolerance,
            "real final body rests inside the unchanged resolved arrival region");
    require(execution.phase() == GroundTerminalPhase::completed
                && execution.consumed() == sequence.size(),
            "all actual steps acknowledged before completion");
    std::cout.precision(precision);
}

// Admission faults are separate from command selection. Neither a successful
// certificate nor its stored first receipt supplies permission/source renewal.
} // namespace rgn::test_lab::test::ground
