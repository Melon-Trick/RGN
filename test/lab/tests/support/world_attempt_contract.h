#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <cstddef>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>

#include "../../src/physics/context.h"
#include "../../src/physics/world_attempt.h"
#include "update_witness.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::world_attempt {
using namespace physics_detail;
using namespace support;
constexpr std::size_t capacity = 16384;
inline bool receiptMatches(const PhysicsStepResult& a, const PhysicsStepResult& b) {
    return a.phase == b.phase && a.failure == b.failure && a.elapsedSeconds == b.elapsedSeconds
           && a.backendErrorBits == b.backendErrorBits
           && sameInputState(a.observation, b.observation);
}
template <class Test>
void withWorld(float scale, float halfHeight, float dt, std::size_t credits, Test&& test) {
    auto scenario = inputFixture(scale);
    scenario.agent.halfHeight = halfHeight;
    scenario.agent.gravityFactor = 0;
    const Terrain terrain{scenario};
    PhysicsWorld world;
    requireInputs(world.initialize(terrain, scenario, {0, 0, 3 * scale}),
                  "attempt source World initialized");
    const auto demand = PhysicsWorldAttempt::requirements(world, capacity, 0);
    auto memory = std::make_shared<RetainedMemoryBudget>(demand.totalBytes);
    PhysicsWorkerBudget budget{memory, 1, 0};
    PhysicsBranchWork work{credits};
    updateWitness() = {};
    {
        PhysicsWorldAttempt attempt{world, budget, *memory, work, capacity, 0, 0};
        requireInputs(
            work.used() == 3 && memory->used() == demand.totalBytes,
            "setup/worker/capture charged and all declared bytes admitted without duplication");
        std::forward<Test>(test)(world, attempt, work, scenario, terrain, dt);
    }
    requireInputs(memory->used() == 0 && budget.usage().instances == 0,
                  "attempt releases real storage and worker slots");
    updateWitness() = {};
}
inline void success(PhysicsWorld& world,
                    PhysicsWorldAttempt& attempt,
                    PhysicsBranchWork& work,
                    const Scenario&,
                    const Terrain&,
                    float dt) {
    const auto before = world.state();
    requireInputs(attempt.preview().restart() == PhysicsBranchFailure::none,
                  "closed preview restored");
    const auto predicted = attempt.preview().step({1, 0, 0}, dt);
    requireInputs(predicted.physics && predicted.physics->succeeded()
                      && sameInputState(world.state(), before),
                  "real closed prediction never changes World");
    updateWitness() = {};
    const auto applied =
        attempt.apply(world, {1, 0, 0}, 0, dt, PhysicsApplicationPermission::permitted);
    const auto* actual = std::get_if<PhysicsStepResult>(&applied);
    requireInputs(actual && receiptMatches(*actual, *predicted.physics)
                      && updateWitness().calls == 1
                      && sameInputState(actual->observation, world.state()),
                  "one World execution acknowledges exact preview");
    const auto duplicate =
        attempt.apply(world, {1, 0, 0}, 0, dt, PhysicsApplicationPermission::permitted);
    requireInputs(
        std::get<PhysicsApplicationRefusal>(duplicate)
                == PhysicsApplicationRefusal::alreadyAttempted
            && attempt.applicationConsumed() && updateWitness().calls == 1 && work.used() == 8,
        "terminal application cannot repeat physical effects or refund operation credits");
}
enum class Refusal {
    permission,
    stale,
    interval,
    quota,
    clock
};
inline void refuse(PhysicsWorld& world, PhysicsWorldAttempt& attempt, Refusal mode, float dt) {
    if (mode == Refusal::stale)
        requireInputs(world.stepWithReceipt({1, 0, 0}, 0, dt).succeeded(), "external World update");
    const auto before = world.state();
    updateWitness() = {};
    const auto time = mode == Refusal::clock ? std::numeric_limits<float>::quiet_NaN() : 0.F;
    const auto applied =
        attempt.apply(world,
                      {1, 0, 0},
                      time,
                      mode == Refusal::interval ? 0.F : dt,
                      mode == Refusal::permission ? PhysicsApplicationPermission::denied
                                                  : PhysicsApplicationPermission::permitted);
    if (mode == Refusal::interval) {
        const auto& receipt = std::get<PhysicsStepResult>(applied);
        requireInputs(receipt.phase == PhysicsStepPhase::rejected
                          && receipt.failure == PhysicsStepFailure::invalidRequest
                          && receipt.elapsedSeconds == 0,
                      "pre-update refusal is the actual original World receipt");
    } else if (mode == Refusal::permission)
        requireInputs(std::get<PhysicsApplicationRefusal>(applied)
                          == PhysicsApplicationRefusal::permissionDenied,
                      "permission cause preserved");
    else {
        const auto expected = mode == Refusal::quota   ? PhysicsBranchFailure::workLimit
                              : mode == Refusal::clock ? PhysicsBranchFailure::invalidClock
                                                       : PhysicsBranchFailure::staleSource;
        requireInputs(std::get<PhysicsBranchFailure>(applied) == expected,
                      "source/work/clock cause preserved");
    }
    requireInputs(attempt.applicationConsumed() && updateWitness().calls == 0
                      && sameInputState(world.state(), before),
                  "refusal consumes this application without mutation,interval or implicit retry");
}
inline void lifecycle(PhysicsWorld& world,
                      PhysicsWorldAttempt& attempt,
                      const Scenario& scenario,
                      const Terrain& terrain,
                      float dt) {
    const auto before = world.state();
    // The facade object remains alive while its backend transfers. Keep its
    // const observation address before the move;the typed read-set guard is
    // allowed to inspect that empty facade,without using its moved payload.
    const auto* originalFacade = std::addressof(world);
    PhysicsWorld moved{std::move(world)};
    requireInputs(sameInputState(moved.state(), before)
                      && attempt.validateSource(moved, 0) == PhysicsBranchFailure::staleSource
                      && attempt.validateSource(*originalFacade, 0)
                             == PhysicsBranchFailure::invalidSource,
                  "authority move preserves bodies but invalidates pending source,including "
                  "moved-from facade");
    world = std::move(moved);
    requireInputs(attempt.validateSource(world, 0) == PhysicsBranchFailure::staleSource,
                  "move back cannot restore prior source grant");
    requireInputs(world.initialize(terrain, scenario, {0, 0, 3}),
                  "explicit source replacement succeeds");
    updateWitness() = {};
    requireInputs(std::get<PhysicsBranchFailure>(
                      attempt.apply(world, {}, 0, dt, PhysicsApplicationPermission::permitted))
                          == PhysicsBranchFailure::staleSource
                      && updateWitness().calls == 0,
                  "replacement cannot execute an old private candidate");
}
inline void
acknowledgement(PhysicsWorld& world, PhysicsWorldAttempt& attempt, bool throwing, float dt) {
    const auto before = world.state();
    updateWitness() = {};
    updateWitness().throwAfterUpdate = throwing;
    updateWitness().injected =
        throwing ? UpdateError::None
                 : combinedFlags(UpdateError::BodyPairCacheFull, UpdateError::ManifoldCacheFull);
    std::optional<PhysicsWorldApplication> application;
    bool caught{};
    try {
        application =
            attempt.apply(world, {1, 0, 0}, 0, dt, PhysicsApplicationPermission::permitted);
    } catch (const UpdateWitnessError&) {
        caught = true;
    }
    requireInputs(updateWitness().calls == 1 && updateWitness().backend == UpdateError::None
                      && updateWitness().actual.position != before.position
                      && attempt.applicationConsumed(),
                  "a real joined backend update occurs once before delivered error/exception");
    if (throwing)
        requireInputs(
            caught && !application,
            "original exception propagates without an invented zero-effect acknowledgement");
    else {
        const auto& receipt = std::get<PhysicsStepResult>(*application);
        requireInputs(
            receipt.completed() && !receipt.succeeded()
                && receipt.failure == PhysicsStepFailure::backendUpdate
                && receipt.elapsedSeconds == static_cast<double>(dt)
                && receipt.backendErrorBits == static_cast<unsigned>(updateWitness().injected)
                && sameInputState(receipt.observation, world.state()),
            "completed failure preserves actual observation,interval and all delivered bits");
    }
    updateWitness().throwAfterUpdate = false;
    requireInputs(std::get<PhysicsApplicationRefusal>(
                      attempt.apply(world, {}, 0, dt, PhysicsApplicationPermission::permitted))
                          == PhysicsApplicationRefusal::alreadyAttempted
                      && updateWitness().calls == 1,
                  "late error/exception never authorizes a second application");
}
class ObservingAdmission final : public IPhysicsWorkerAdmission {
public:
    ObservingAdmission(PhysicsWorkerBudget& budget, const RetainedMemoryBudget& memory)
        : budget_(budget), memory_(memory) {}
    PhysicsWorkerLease reserve(std::size_t bytes, std::size_t threads) const override {
        ++calls;
        held = memory_.used();
        return budget_.reserve(bytes, threads);
    }
    mutable std::size_t calls{}, held{};

private:
    PhysicsWorkerBudget& budget_;
    const RetainedMemoryBudget& memory_;
};
inline void resources(float scale) {
    auto scenario = inputFixture(scale);
    const Terrain terrain{scenario};
    PhysicsWorld world;
    requireInputs(world.initialize(terrain, scenario, {0, 0, 3 * scale}),
                  "resource source initialized");
    const auto demand = PhysicsWorldAttempt::requirements(world, capacity, 0);
    auto memory = std::make_shared<RetainedMemoryBudget>(demand.totalBytes - 1);
    PhysicsWorkerBudget budget{memory, 1, 0};
    ObservingAdmission admission{budget, *memory};
    PhysicsBranchWork work{16};
    bool refused{};
    try {
        PhysicsWorldAttempt attempt{world, admission, *memory, work, capacity, 0, 0};
    } catch (const PhysicsWorkerResourceError& error) {
        refused = error.cause == PhysicsWorkerResourceFailure::memoryLimit;
    }
    requireInputs(refused && work.used() == 2 && admission.calls == 1
                      && admission.held == demand.captureBytes && memory->used() == 0
                      && budget.usage().instances == 0,
                  "capture/owner bytes reserved before worker admission;one byte short refuses "
                  "before backend");
    PhysicsBranchWork zero{0};
    refused = false;
    try {
        PhysicsWorldAttempt attempt{world, admission, *memory, zero, capacity, 0, 0};
    } catch (const PhysicsRolloutError& error) {
        refused = error.cause == PhysicsBranchFailure::workLimit;
    }
    requireInputs(refused && admission.calls == 1 && memory->used() == 0,
                  "zero work refuses before resources");
    refused = false;
    try {
        (void)PhysicsWorldAttempt::requirements(world, std::numeric_limits<std::size_t>::max(), 0);
    } catch (const std::invalid_argument&) {
        refused = true;
    }
    requireInputs(refused, "capture extent overflow never wraps into a grant");
}
inline void detached(float scale) {
    auto scenario = inputFixture(scale);
    const Terrain terrain{scenario};
    PhysicsBranchWork work{32};
    std::shared_ptr<RetainedMemoryBudget> memory;
    std::unique_ptr<PhysicsWorldAttempt> attempt;
    std::size_t total{};
    {
        PhysicsWorld source;
        requireInputs(source.initialize(terrain, scenario, {0, 0, 3 * scale}),
                      "detached source initialized");
        const auto demand = PhysicsWorldAttempt::requirements(source, capacity, 0);
        total = demand.totalBytes;
        memory = std::make_shared<RetainedMemoryBudget>(total);
        PhysicsWorkerBudget budget{memory, 1, 0};
        attempt =
            std::make_unique<PhysicsWorldAttempt>(source, budget, *memory, work, capacity, 0, 0);
    }
    requireInputs(memory->used() == total
                      && attempt->preview().restart() == PhysicsBranchFailure::none,
                  "closed preview and resource owners survive original World and admission facade");
    const auto spent = work.used();
    attempt.reset();
    requireInputs(memory->used() == 0 && work.used() == spent,
                  "detached teardown refunds storage,never work");
}
inline void run() {
    std::size_t cases{}, refusals{}, late{};
    for (float scale : {.5F, 1.F, 2.F})
        for (float half : {0.F, .5F})
            for (float dt : {1.F / 128, 1.F / 64}) {
                withWorld(scale, half * scale, dt, 64, success);
                withWorld(
                    scale,
                    half * scale,
                    dt,
                    64,
                    [](auto& world,
                       auto& attempt,
                       auto&,
                       const auto& scenario,
                       const auto& terrain,
                       float interval) { lifecycle(world, attempt, scenario, terrain, interval); });
                for (auto mode : {Refusal::permission,
                                  Refusal::stale,
                                  Refusal::interval,
                                  Refusal::quota,
                                  Refusal::clock}) {
                    withWorld(scale,
                              half * scale,
                              dt,
                              mode == Refusal::quota ? 3U : 64U,
                              [&](auto& world,
                                  auto& attempt,
                                  auto&,
                                  const auto&,
                                  const auto&,
                                  float interval) { refuse(world, attempt, mode, interval); });
                    ++refusals;
                }
                for (bool throwing : {false, true}) {
                    withWorld(scale,
                              half * scale,
                              dt,
                              64,
                              [&](auto& world,
                                  auto& attempt,
                                  auto&,
                                  const auto&,
                                  const auto&,
                                  float interval) {
                                  acknowledgement(world, attempt, throwing, interval);
                              });
                    ++late;
                }
                ++cases;
            }
    for (float scale : {.5F, 1.F, 2.F}) {
        resources(scale);
        detached(scale);
    }
    requireInputs(cases == 12 && refusals == 60 && late == 24,
                  "five World-attempt categories completed");
    std::cout << "world_attempt_resources cases=3 detached=3\n"
              << "world_attempt_application cases=" << cases << '\n'
              << "world_attempt_refusal cases=" << refusals << '\n'
              << "world_attempt_lifecycle cases=" << cases << '\n'
              << "world_attempt_ack cases=" << late
              << " completed_errors=12 post_update_exceptions=12\n";
    updateWitness() = {};
}
} // namespace rgn::test_lab::test::world_attempt
