// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "execution_probe.h"
#include "simulation/movement_descriptions.h"
#include "simulation/scene_world.h"
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/execution_release.h>
#include <rgn/support/quota_resource.h>
#include <stdexcept>

namespace rgn_probe {
namespace simulation = rgn::studio::simulation;
namespace demo = simulation::demonstration;
namespace {
rgn::MovementState initial(bool ground) {
    return {{1, ground ? 0. : 2., 0},
            {},
            ground ? std::optional(rgn::MovementSupport{1}) : std::nullopt,
            0};
}
}
struct ExecutionAssembly::Impl {
    explicit Impl(const ExecutionSetup& setup)
        : memory(setup.memoryBytes, *std::pmr::new_delete_resource()),
          navigation(setup.navigationWork), physics(setup.physicsWork), context{physics, memory},
          world({{1},
                 {7, 1},
                 setup.ground ? rgn::Vec3{0, -10, 0} : rgn::Vec3{},
                 {.2, .5, .2},
                 setup.ground,
                 0,
                 20},
                setup.ground ? std::vector<simulation::Platform>{{0, 4, -2, 2}}
                             : std::vector<simulation::Platform>{}),
          host(world,
               world,
               {1},
               initial(setup.ground),
               {2,
                1000,
                20,
                20,
                1e-7,
                1e-7,
                1e-7,
                1 << 16,
                setup.ground ? simulation::ForceConstraint::support
                             : simulation::ForceConstraint::freeSpace,
                1e-7}) {
        // Host fixture declarations/physics only, no new defaults in the kernel.
        auto model =
            rgn::MovementBuilder(setup.ground ? demo::walking({8, 40, 2, 5}, {.5, 0, 0})
                                              : demo::flying({8, 40, 2, 5}, {.5, 0, 0}, 100))
                .build({10, 1})
                .model;
        if (!model)
            throw std::runtime_error("Native host model refused");
        auto terminal = initial(setup.ground);
        terminal.position.x = 3;
        auto prepared = rgn::prepareMovement(*model,
                                             {initial(setup.ground), terminal, {1}, 1},
                                             world,
                                             setup.checks,
                                             navigation,
                                             memory);
        if (!prepared.candidate)
            throw std::runtime_error("Native physical preparation refused");
        execution.emplace(std::move(model),
                          *prepared.candidate,
                          world,
                          setup.execution,
                          rgn::SourceRevision{80, 1},
                          navigation,
                          memory);
    }
    rgn::QuotaResource memory;
    rgn::WorkBudget navigation, physics;
    rgn::WorkContext context;
    simulation::SceneWorld world;
    simulation::ForceHost host;
    // Destroy authority before its retained world, grants and upstream.
    std::optional<rgn::MovementExecution> execution;
};
ExecutionAssembly::ExecutionAssembly(const ExecutionSetup& setup)
    : data_(std::make_unique<Impl>(setup)) {}
ExecutionAssembly::~ExecutionAssembly() = default;
rgn::ExecutionReport ExecutionAssembly::report() const noexcept {
    return data_->execution->report();
}
rgn::MovementObservation ExecutionAssembly::observation() const {
    return data_->host.snapshot();
}
bool ExecutionAssembly::hasPending() const noexcept {
    return data_->execution->pending().has_value();
}
bool ExecutionAssembly::stopping() const noexcept {
    return data_->host.stopping();
}
std::uint64_t ExecutionAssembly::pendingSequence() const {
    if (!hasPending())
        throw std::logic_error("No pending command");
    return data_->execution->pending()->sequence();
}
std::uint64_t ExecutionAssembly::appliedCommands() const noexcept {
    return data_->host.appliedCommands;
}
std::uint64_t ExecutionAssembly::physicsSteps() const noexcept {
    return data_->host.physicsSteps;
}
std::uint64_t ExecutionAssembly::navigationUsed() const noexcept {
    return data_->navigation.used();
}
std::uint64_t ExecutionAssembly::physicsUsed() const noexcept {
    return data_->physics.used();
}
rgn::ExecutionUpdate ExecutionAssembly::propose(double step) {
    return data_->execution->propose(data_->host.observe({1}, data_->context), step).update;
}
rgn::ExecutionUpdate ExecutionAssembly::apply(ReceiptDelivery delivery) {
    if (!hasPending())
        throw std::logic_error("No pending command");
    auto receipt = data_->host.submit(*data_->execution->pending(), data_->context);
    if (delivery == ReceiptDelivery::exceptionAfterEffect)
        throw std::runtime_error("Host transport failed after submit; reconcile its ledger");
    if (delivery == ReceiptDelivery::lost) {
        receipt.status = rgn::ExecutionReceiptStatus::unknown;
        receipt.observation.reset();
    }
    return data_->execution->acknowledge(receipt);
}
rgn::ExecutionUpdate ExecutionAssembly::reconcile() {
    if (!hasPending())
        throw std::logic_error("No pending command");
    const auto& command = *data_->execution->pending();
    return data_->execution->acknowledge(
        data_->host.reconcile(command.execution(), command.sequence(), data_->context));
}
rgn::ExecutionUpdate ExecutionAssembly::requestInterruption() noexcept {
    return data_->execution->requestInterruption();
}
void ExecutionAssembly::safetyTick(double step) {
    data_->host.safetyTick(step, data_->context);
}
bool ExecutionAccess::released(const ExecutionAssembly& owner) noexcept {
    return rgn::executionReleased(owner.report().authority, owner.hasPending());
}
void ExecutionAccess::requireReleased(const ExecutionAssembly& owner) {
    if (!released(owner))
        throw std::logic_error("Resolve physical authority before closing navigation");
}
}
