#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <latch>
#include <limits>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>

#include "../../src/physics/context.h"
#include "../../src/physics/jolt_branch.h"
#include "../../src/physics/jolt_context.h"
#include "jolt_context_access.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::worker_admission {
using namespace physics_detail;

class RefusingAdmission final : public IPhysicsWorkerAdmission {
public:
    PhysicsWorkerLease reserve(std::size_t, std::size_t) const override {
        throw PhysicsWorkerResourceError{PhysicsWorkerResourceFailure::threadLimit};
    }
};
class UnderfundedAdmission final : public IPhysicsWorkerAdmission {
public:
    explicit UnderfundedAdmission(PhysicsWorkerBudget& owner) : owner_(owner) {}
    PhysicsWorkerLease reserve(std::size_t, std::size_t) const override {
        return owner_.reserve(0, 0);
    }

private:
    PhysicsWorkerBudget& owner_;
};
inline void limits(const JoltPhysicsContext& source) {
    const auto demand = joltWorkerRequirements(source, 1);
    PhysicsBranchWork work{16};
    for (auto cause : {PhysicsWorkerResourceFailure::memoryLimit,
                       PhysicsWorkerResourceFailure::instanceLimit,
                       PhysicsWorkerResourceFailure::threadLimit}) {
        auto memory = std::make_shared<RetainedMemoryBudget>(
            demand.bytes - (cause == PhysicsWorkerResourceFailure::memoryLimit ? 1U : 0U));
        PhysicsWorkerBudget budget{memory,
                                   cause == PhysicsWorkerResourceFailure::instanceLimit ? 0U : 1U,
                                   cause == PhysicsWorkerResourceFailure::threadLimit ? 0U : 1U};
        bool refused{};
        try {
            (void)prepareJoltWorker(source, budget, work, 1);
        } catch (const PhysicsWorkerResourceError& error) {
            refused = error.cause == cause;
        }
        requireInputs(
            refused && budget.usage().instances == 0 && budget.usage().threads == 0
                && budget.usage().bytes == 0 && memory->used() == 0,
            "all resource dimensions refuse before backend allocation and leave no lease");
    }
    requireInputs(work.used() == 3, "each refused construction keeps its work debit");
    auto memory = std::make_shared<RetainedMemoryBudget>(demand.bytes);
    PhysicsWorkerBudget budget{memory, 1, 1};
    PhysicsBranchWork empty{0};
    bool refused{};
    try {
        (void)prepareJoltWorker(source, budget, empty, 0);
    } catch (const PhysicsWorkerPreparationError& error) {
        refused = error.cause == PhysicsWorkerPreparationFailure::workLimit;
    }
    requireInputs(refused && empty.used() == 0 && memory->used() == 0,
                  "work refusal precedes allocation/admission");
    RefusingAdmission deny;
    refused = false;
    try {
        (void)prepareJoltWorker(source, deny, work, 0);
    } catch (const PhysicsWorkerResourceError& error) {
        refused = error.cause == PhysicsWorkerResourceFailure::threadLimit;
    }
    requireInputs(refused && work.used() == 4,
                  "substituted admission preserves original typed cause and work");
    UnderfundedAdmission invalid{budget};
    refused = false;
    try {
        (void)prepareJoltWorker(source, invalid, work, 0);
    } catch (const PhysicsWorkerPreparationError& error) {
        refused = error.cause == PhysicsWorkerPreparationFailure::invalidAdmission;
    }
    requireInputs(refused && work.used() == 5 && budget.usage().instances == 0
                      && memory->used() == 0,
                  "an admission implementation cannot grant an underfunded physical backend");
    refused = false;
    try {
        (void)prepareJoltWorker(source, budget, work, std::numeric_limits<std::size_t>::max());
    } catch (const PhysicsWorkerPreparationError& error) {
        refused = error.cause == PhysicsWorkerPreparationFailure::unsupportedParallelism;
    }
    requireInputs(refused && work.used() == 6 && memory->used() == 0,
                  "unsupported concurrency never clamps or allocates");
    std::cout << "worker_limits resource_refusals=3 work_refusals=1 substituted_refusals=1 "
                 "invalid_grants=1 unsupported_threads=1\n";
}
inline void lifetime(const JoltPhysicsContext& source) {
    const auto demand = joltWorkerRequirements(source, 1);
    auto memory = std::make_shared<RetainedMemoryBudget>(demand.bytes);
    PhysicsBranchWork work{8};
    std::unique_ptr<JoltPhysicsContext> retained;
    {
        PhysicsWorkerBudget budget{memory, 1, 1};
        retained = prepareJoltWorker(source, budget, work, 1);
        requireInputs(budget.usage().instances == 1 && budget.usage().threads == 1
                          && budget.usage().bytes == demand.bytes && memory->used() == demand.bytes,
                      "arena/fixed object bytes and spawned thread stay reserved together");
        bool refused{};
        try {
            (void)prepareJoltWorker(source, budget, work, 1);
        } catch (const PhysicsWorkerResourceError& error) {
            refused = error.cause == PhysicsWorkerResourceFailure::instanceLimit;
        }
        requireInputs(refused && work.used() == 2,
                      "live worker denies a second construction without refund");
        retained.reset();
        requireInputs(memory->used() == 0 && budget.usage().instances == 0
                          && budget.usage().threads == 0,
                      "joined worker destruction releases resource leases only");
        retained = prepareJoltWorker(source, budget, work, 1);
    }
    requireInputs(memory->used() == demand.bytes && work.used() == 3,
                  "lease pins its ledger after admission facade dies");
    retained.reset();
    requireInputs(memory->used() == 0 && work.used() == 3,
                  "last worker destruction never renews consumed work");
    std::cout << "worker_lifetime instance_refusals=1 explicit_reuse=1 detached_owner=1\n";
}
inline void concurrentAdmission() {
    auto memory = std::make_shared<RetainedMemoryBudget>(128);
    PhysicsWorkerBudget budget{memory, 1, 1};
    std::latch acquired{1}, released{1};
    std::exception_ptr failure;
    std::thread keeper([&] {
        try {
            auto lease = budget.reserve(128, 1);
            acquired.count_down();
            released.wait();
        } catch (...) {
            failure = std::current_exception();
            acquired.count_down();
        }
    });
    acquired.wait();
    const auto held = budget.usage();
    bool refused{};
    try {
        auto another = budget.reserve(128, 1);
    } catch (const PhysicsWorkerResourceError& error) {
        refused = error.cause == PhysicsWorkerResourceFailure::instanceLimit;
    }
    released.count_down();
    keeper.join();
    requireInputs(!failure && refused && held.instances == 1 && held.threads == 1
                      && held.bytes == 128 && memory->used() == 0 && budget.usage().instances == 0,
                  "concurrent caller cannot oversubscribe held resource dimensions");
    std::cout << "worker_concurrency competing_refusals=1 released=1\n";
}
inline void profiles(JoltPhysicsContext& source) {
    const auto demand = joltWorkerRequirements(source, 1);
    auto memory =
        std::make_shared<RetainedMemoryBudget>(demand.bytes + sizeof(JoltPhysicsBranch) + 16384);
    PhysicsWorkerBudget budget{memory, 1, 1};
    PhysicsBranchWork work{16};
    std::array<PhysicsStepResult, 2> predictions;
    for (std::size_t threads : {0U, 1U}) {
        auto backend = prepareJoltWorker(source, budget, work, threads);
        const auto sourceInputs =
            JoltPhysicsContextTestAccess::inputs(*backend).terrain.samples().data();
        requireInputs(!backend->prepare(JoltPhysicsContextTestAccess::inputs(source).terrain,
                                        inputFixture(1),
                                        {0, 0, 3})
                          && JoltPhysicsContextTestAccess::inputs(*backend).terrain.samples().data()
                                 == sourceInputs
                          && JoltPhysicsContextTestAccess::concurrency(*backend)
                                 == static_cast<int>(threads + 1),
                      "legacy initialization cannot replace an admitted backend or its quotas");
        requireInputs(
            JoltPhysicsContextTestAccess::backend(*backend).GetNumBodies() == 0
                && backend->admittedWorker()
                && JoltPhysicsContextTestAccess::inputs(*backend).terrain.samples().data()
                       == JoltPhysicsContextTestAccess::inputs(source).terrain.samples().data(),
            "admitted backend has zero bodies and no copied terrain samples");
        JoltPhysicsBranch branch{std::move(backend), 16384, *memory, work};
        requireInputs(branch.capture(source, 0) == PhysicsBranchFailure::none
                          && branch.restart() == PhysicsBranchFailure::none,
                      "source bodies bind once after closed capture");
        const auto predicted = branch.step({1, 0, 0}, 1.F / 64);
        requireInputs(predicted.physics && predicted.physics->succeeded(),
                      "selected concurrency gives real forecast");
        predictions[threads] = *predicted.physics;
        requireInputs(memory->used() == demand.bytes + sizeof(JoltPhysicsBranch) + 16384
                          && budget.usage().threads == threads,
                      "worker and capture share one byte ledger");
    }
    const auto actual = stepPhysicsContext(source, {1, 0, 0}, 0, 1.F / 64);
    for (const auto& prediction : predictions)
        requireInputs(actual.succeeded()
                          && sameInputState(prediction.observation, actual.observation)
                          && prediction.elapsedSeconds == actual.elapsedSeconds
                          && prediction.backendErrorBits == actual.backendErrorBits,
                      "zero/one spawned threads preserve actual physical response");
    requireInputs(work.used() == 8 && memory->used() == 0 && budget.usage().instances == 0,
                  "two complete constructions/replays consume work and release real storage");
    std::cout << "worker_profile legacy_bodies=3 prepared_bodies=0 concurrency_variants=2 "
                 "legacy_reinitialization_refusals=2 bytes="
              << demand.bytes << " arena=" << JoltPhysicsContextTestAccess::arena(source) << '\n';
}
inline void unadmitted(const Terrain& terrain, const Scenario& scenario) {
    auto legacy = std::make_unique<JoltPhysicsContext>();
    requireInputs(legacy->prepare(terrain, scenario, {0, 0, 3})
                      && JoltPhysicsContextTestAccess::backend(*legacy).GetNumBodies() == 3,
                  "legacy host prepare remains distinct from empty worker creation");
    legacy->clearBodies();
    RetainedMemoryBudget memory{16384 + sizeof(JoltPhysicsBranch)};
    PhysicsBranchWork work{8};
    bool refused{};
    try {
        JoltPhysicsBranch branch{std::move(legacy), 16384, memory, work};
    } catch (const std::invalid_argument&) {
        refused = true;
    }
    requireInputs(refused && memory.used() == 0 && work.used() == 0,
                  "empty but unadmitted backend cannot bypass resource owner");
    std::cout << "worker_unadmitted empty_refusals=1\n";
}
inline void run() {
    auto scenario = inputFixture(1);
    scenario.agent.gravityFactor = 0;
    const Terrain terrain{scenario};
    JoltPhysicsContext source;
    requireInputs(source.prepare(terrain, scenario, {0, 0, 3}), "source for resource admission");
    limits(source);
    lifetime(source);
    concurrentAdmission();
    profiles(source);
    unadmitted(terrain, scenario);
}
} // namespace rgn::test_lab::test::worker_admission
