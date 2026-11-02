#pragma once
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <utility>

#include "../../../src/physics/context.h"
#include "../../../src/physics/jolt_cohort_branch.h"
#include "../../../src/physics/jolt_cohort_dynamics.h"
#include "../../../src/physics/jolt_context.h"
#include "../jolt_cohort_observation_contract.h"
#include "../world_inputs_contract.h"

// Jolt requires its prelude before narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Core/Reference.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/Collision/CollisionGroup.h>
#include <Jolt/Physics/Collision/GroupFilterTable.h>
#include <Jolt/Physics/PhysicsStepListener.h>
#include <Jolt/Physics/PhysicsSystem.h>

namespace rgn::test_lab::test::shared_scene {
using namespace physics_detail;
constexpr std::size_t bodyCount = 3;
constexpr std::size_t ticks = 64;
constexpr float interval = 1.F / 32;

Vec3 fromJolt(const auto& value) {
    return {static_cast<float>(value.GetX()),
            static_cast<float>(value.GetZ()),
            static_cast<float>(value.GetY())};
}
inline JPH::Vec3 toJolt(Vec3 value) {
    return {value.x, value.z, value.y};
}
// Before-step callback facts only: no body writes, locks, navigation or reentry.
// The owning fixture removes this borrowed listener before destroying it.
struct StepCounter final : JPH::PhysicsStepListener {
    const JPH::PhysicsSystem* expected{};
    std::atomic_size_t calls;
    std::atomic_bool invalid;
    void OnStep(const JPH::PhysicsStepListenerContext& context) override {
        calls.fetch_add(1, std::memory_order_relaxed);
        if (context.mPhysicsSystem != expected || context.mDeltaTime != interval
            || !context.mIsFirstStep || !context.mIsLastStep)
            invalid.store(true, std::memory_order_relaxed);
    }
};
struct Result {
    std::array<Vec3, bodyCount> positions, velocities;
    std::size_t contacts{}, callbacks{}, terrainContacts{};
    float minimumSeparation{std::numeric_limits<float>::max()};
};
using JourneyInputs = JoltCohortInputs<bodyCount>;
// The same immediate physical command path drives source and captured worker.
// This fixture adapter owns no body, permission, navigation or additional Update.
struct SceneJourney {
    JourneyInputs input_;
    JoltPhysicsContext& context_;
    const std::array<JPH::BodyID, bodyCount>& ids_;
    PhysicsStepResult step(float time) {
        const auto before = context_.sourceStamp();
        const auto receipt =
            JoltCohortDynamics<bodyCount>::step(context_, input_, ids_, time, interval);
        const auto after = context_.sourceStamp();
        requireInputs(
            before.identity == after.identity && after.revision == before.revision + 3,
            "same extra/primary/observation invalidations without renewing scene identity");
        return receipt;
    }
    void sample(Result& result) const {
        const auto& physics = JoltPhysicsContextTestAccess::backend(context_);
        const auto& bodies = physics.GetBodyInterface();
        for (std::size_t i = 0; i < bodyCount; ++i) {
            result.positions[i] = fromJolt(bodies.GetPosition(ids_[i]));
            result.velocities[i] = fromJolt(bodies.GetLinearVelocity(ids_[i]));
            requireInputs(result.positions[i].finite() && result.velocities[i].finite(),
                          "all physical observations finite after joined Update");
            for (std::size_t j = 0; j < i; ++j) {
                result.contacts += physics.WereBodiesInContact(ids_[i], ids_[j]) ? 1U : 0U;
                const auto separation = distance(result.positions[i], result.positions[j]);
                if (separation < result.minimumSeparation)
                    result.minimumSeparation = separation;
            }
        }
    }
};
using CapturedFrame = test::cohort_observation::CapturedFrame<bodyCount>;
using test::cohort_observation::capturedFrame;
using test::cohort_observation::sameCapturedFrame;
// Test facade keeps expected replay history only. The native branch owns all
// resources, root/source observations, calculation phases and application gates.
using NativeCohort = JoltCohortBranch<JoltCohortDynamics<bodyCount>>;
class CapturedScene final : private NativeCohort {
public:
    using NativeCohort::applySource;
    [[nodiscard]] NativeCohort& nativeBranch() noexcept {
        return *this;
    }
    using NativeCohort::evaluate;
    using NativeCohort::fittingAvailable;
    using NativeCohort::memoryBudget;
    using NativeCohort::predict;
    using NativeCohort::snapshotBytes;
    static std::unique_ptr<CapturedScene> capture(const JoltPhysicsContext& source,
                                                  const std::array<JPH::BodyID, bodyCount>& agents,
                                                  JourneyInputs input,
                                                  float sourceTime,
                                                  PhysicsBranchWork& work) {
        return NativeCohort::captureOwned<CapturedScene>(
            source, agents, input, sourceTime, {capacity, interval, 0}, work);
    }
    void record(std::size_t index, const JoltPhysicsContext& source) {
        requireInputs(index < expected_.size(), "bounded source comparison frame");
        expected_[index] = frameOf(source);
    }
    void replay() {
        withReplay([&](NativeCohort::Replay& replay) {
            for (std::size_t i = 0; i < expected_.size(); ++i) {
                const auto actual = replay.step(sourceTime() + static_cast<float>(i) * interval);
                requireInputs(sameCapturedFrame(actual, expected_[i]),
                              "detached replay retains all agent observations/contact pairs and "
                              "primary sidecars exactly");
            }
        });
        requireInputs(observedSteps() == expected_.size() && validSteps(),
                      "one real worker Update per detached frame, no hidden retry");
    }

private:
    friend NativeCohort;
    static constexpr std::size_t capacity = 16384;
    CapturedScene(std::shared_ptr<RetainedMemoryBudget> memory,
                  RetainedMemoryBudget::Reservation storage,
                  std::unique_ptr<JoltPhysicsContext> worker,
                  PhysicsBranchWork& work,
                  const JoltCohortBranchSettings& settings)
        : NativeCohort(std::move(memory),
                       std::move(storage),
                       std::move(worker),
                       work,
                       settings.maximumSnapshotBytes,
                       settings.interval) {}
    std::array<CapturedFrame, ticks / 2> expected_;
};
} // namespace rgn::test_lab::test::shared_scene
