// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "movement_world.h"
#include "execution_boundary.h"
#include <rgn/navigation/execution_release.h>
#include <rgn/support/quota_resource.h>
#include <thread>
#include <type_traits>
#include <utility>

namespace {
namespace wire = rgn_c::execution;
static_assert(std::is_same_v<int, std::int32_t>);

} // namespace

struct RgnExecutionHandle {
    // Destroy the execution before its budget, memory and host world.
    const std::thread::id owner{std::this_thread::get_id()};
    rgn_c::HostMovementWorld world;
    rgn::WorkBudget work;
    rgn::QuotaResource memory;
    std::optional<rgn::MovementExecution> execution;

    RgnExecutionHandle(rgn_c::HostState state,
                       const RgnExecutionHost& host,
                       std::uint64_t credits,
                       std::size_t bytes)
        : world(std::move(state), host), work(credits),
          memory(bytes, *std::pmr::new_delete_resource()) {}
};

namespace {
template <class Output, class Inspect>
RgnExecutionStatus inspect(RgnExecutionHandle* owner, Output* output, Inspect read) noexcept {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    const auto value = (owner->execution.value().*read)();
    if (!value)
        return rgnExecutionAbsent;
    *output = wire::encode(*value);
    return rgnExecutionOk;
}

RgnExecutionPreparation preparation(rgn::MovementStatus status,
                                    rgn::MovementRefusal refusal = rgn::MovementRefusal::none,
                                    rgn::MovementStatistics statistics = {}) noexcept {
    return {wire::encode(status), wire::encode(refusal), wire::encode(statistics)};
}
} // namespace

std::uint64_t rgnExecutionAbiFingerprint() {
    return rgnExecutionAbiFingerprintValue;
}

std::size_t rgnExecutionHandleBytes() {
    return sizeof(RgnExecutionHandle);
}

RgnExecutionStatus rgnExecutionCreate(const RgnExecutionSetup* setup,
                                      RgnExecutionHost host,
                                      RgnExecutionHandle** slot,
                                      RgnExecutionPreparation* output) {
    if (host.state && !host.retire)
        return rgnExecutionInvalid;
    rgn_c::HostState state(host.state, {host.retire});
    if (rgn_c::CallbackScope::active())
        return rgnExecutionReentrant;
    if (!setup || !slot || *slot || !output || !host.validate)
        return rgnExecutionInvalid;
    return rgn_c::call([&]() -> RgnExecutionStatus {
        const auto description = wire::decodeExecutionMovementDescription(setup->movement);
        const auto request = wire::decodeExecutionMovementRequest(setup->request);
        const auto checks = wire::decodeExecutionMovementChecks(setup->checks);
        const auto settings = wire::decodeExecutionSettings(setup->settings);
        if (!wire::decodeExecutionVec3(host.gravity).finite())
            return rgnExecutionInvalid;
        if (setup->maximumHandleBytes < sizeof(RgnExecutionHandle)) {
            *output = preparation(rgn::MovementStatus::memoryLimit);
            return rgnExecutionOk;
        }
        if (setup->work == 0) {
            *output = preparation(rgn::MovementStatus::workLimit);
            return rgnExecutionOk;
        }
        std::unique_ptr<RgnExecutionHandle> owner;
        try {
            owner = std::make_unique<RgnExecutionHandle>(
                std::move(state), host, setup->work, setup->memoryBytes);
        } catch (const std::bad_alloc&) {
            *output = preparation(rgn::MovementStatus::allocationFailure);
            return rgnExecutionOk;
        }
        // The model never escapes this handle. Alias its quota without creating
        // a second control block. Setup and scratch count actual native PMR bytes.
        // O(1) control space, excluding allocator overhead and work in the host.
        std::shared_ptr<std::pmr::memory_resource> modelMemory(std::shared_ptr<void>{},
                                                               &owner->memory);
        auto model = rgn::MovementBuilder(description)
                         .build(wire::decodeExecutionSourceRevision(setup->model),
                                {},
                                std::move(modelMemory));
        if (!model.model) {
            *output = preparation(model.status);
            return rgnExecutionOk;
        }
        const auto result = rgn::prepareMovement(
            *model.model, request, owner->world, checks, owner->work, owner->memory);
        *output = preparation(result.status, result.refusal, result.statistics);
        if (result.candidate) {
            owner->execution.emplace(std::move(model.model),
                                     *result.candidate,
                                     owner->world,
                                     settings,
                                     wire::decodeExecutionSourceRevision(setup->execution),
                                     owner->work,
                                     owner->memory);
            *slot = owner.release();
        }
        return rgnExecutionOk;
    });
}

RgnExecutionStatus rgnExecutionClose(RgnExecutionHandle** slot) {
    if (rgn_c::CallbackScope::active())
        return rgnExecutionReentrant;
    if (!slot)
        return rgnExecutionInvalid;
    if (!*slot)
        return rgnExecutionOk;
    auto& owner = **slot;
    if (const auto status = rgn_c::access(&owner); status != rgnExecutionOk)
        return status;
    if (!rgn::executionReleased(owner.execution->report().authority,
                                owner.execution->pending().has_value()))
        return rgnExecutionUnresolved;
    delete std::exchange(*slot, nullptr);
    return rgnExecutionOk;
}

RgnExecutionStatus rgnExecutionReportState(RgnExecutionHandle* owner, RgnExecutionReport* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    *output = wire::encode(owner->execution->report());
    return rgnExecutionOk;
}

RgnExecutionStatus rgnExecutionPropose(RgnExecutionHandle* owner,
                                       const RgnExecutionMovementObservation* observation,
                                       double step,
                                       RgnExecutionProposal* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!observation || !output)
        return rgnExecutionInvalid;
    return rgn_c::call([&]() -> RgnExecutionStatus {
        const auto proposal =
            owner->execution->propose(wire::decodeExecutionMovementObservation(*observation), step);
        *output = rgn_c::encodeProposal(proposal);
        return rgnExecutionOk;
    });
}

RgnExecutionStatus rgnExecutionPending(RgnExecutionHandle* owner,
                                       RgnExecutionMovementCommand* output) {
    return inspect(owner, output, &rgn::MovementExecution::pending);
}

RgnExecutionStatus rgnExecutionAcknowledge(RgnExecutionHandle* owner,
                                           const RgnExecutionReceipt* receipt,
                                           RgnExecutionUpdate* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!receipt || !output)
        return rgnExecutionInvalid;
    return rgn_c::call([&]() -> RgnExecutionStatus {
        *output =
            wire::encode(owner->execution->acknowledge(wire::decodeExecutionReceipt(*receipt)));
        return rgnExecutionOk;
    });
}

RgnExecutionStatus rgnExecutionInterrupt(RgnExecutionHandle* owner, RgnExecutionUpdate* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    *output = wire::encode(owner->execution->requestInterruption());
    return rgnExecutionOk;
}

RgnExecutionStatus rgnExecutionArrival(RgnExecutionHandle* owner,
                                       RgnExecutionMovementObservation* output) {
    return inspect(owner, output, &rgn::MovementExecution::arrival);
}

RgnExecutionStatus rgnExecutionStopped(RgnExecutionHandle* owner,
                                       RgnExecutionMovementObservation* output) {
    return inspect(owner, output, &rgn::MovementExecution::stopped);
}

RgnExecutionStatus rgnExecutionEngagement(RgnExecutionHandle* owner,
                                          RgnExecutionMovementEngagement* output) {
    return inspect(owner, output, &rgn::MovementExecution::engagement);
}

RgnExecutionStatus rgnExecutionEngagementBoundsFor(RgnExecutionHandle* owner,
                                                   const RgnExecutionMovementEngagement* expected,
                                                   double begin,
                                                   double end,
                                                   std::uint64_t work,
                                                   std::size_t scratchBytes,
                                                   RgnExecutionEngagementBounds* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    return rgn_c::engagementBounds(
        owner->execution->engagement(), expected, begin, end, work, scratchBytes, output);
}

RgnExecutionStatus rgnExecutionUpdateWorld(RgnExecutionHandle* owner,
                                           RgnExecutionSourceRevision revision,
                                           RgnExecutionVec3 gravity) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    return owner->world.update(wire::decodeExecutionSourceRevision(revision),
                               wire::decodeExecutionVec3(gravity))
               ? rgnExecutionOk
               : rgnExecutionInvalid;
}

RgnExecutionStatus rgnExecutionSamplePending(RgnExecutionHandle* owner,
                                             std::uint64_t sequence,
                                             double elapsed,
                                             std::uint64_t credits,
                                             std::size_t bytes,
                                             RgnExecutionMovementSampling* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    const auto& pending = owner->execution->pending();
    return rgn_c::samplePending(
        pending ? &*pending : nullptr, owner->world, sequence, elapsed, credits, bytes, output);
}
