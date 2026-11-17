// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "callback_scope.h"
#include "execution_codec.h"
#include <rgn/navigation/execution_release.h>
#include <rgn/support/quota_resource.h>
#include <cmath>
#include <thread>
#include <type_traits>
#include <utility>

namespace {
namespace wire = rgn_c::execution;
static_assert(std::is_same_v<int, std::int32_t>);

struct WorldCallback {
    rgn::WorkBudget& work;
    rgn::MovementTrajectory* trajectory{};
};

class HostWorld final : public rgn::MovementWorld {
public:
    explicit HostWorld(RgnExecutionHost host)
        : host_(host), revision_(wire::decodeExecutionSourceRevision(host.revision)),
          gravity_(wire::decodeExecutionVec3(host.gravity)) {}

    rgn::SourceRevision revision() const noexcept override {
        return revision_;
    }
    rgn::Vec3 gravity() const noexcept override {
        return gravity_;
    }
    bool update(rgn::SourceRevision revision, rgn::Vec3 gravity) noexcept {
        if (!gravity.finite() || (revision == revision_ && gravity != gravity_))
            return false;
        revision_ = revision;
        gravity_ = gravity;
        return true;
    }
    bool samplesPose() const noexcept override {
        return host_.samplePose != nullptr;
    }
    rgn::MovementPoseSample samplePose(rgn::SourceRevision model,
                                       const rgn::MovementRequest& request,
                                       double elapsed,
                                       rgn::WorkContext& context) override {
        if (!host_.samplePose)
            return {rgn::MovementStatus::unsupported, {}};
        WorldCallback operation{context.work};
        const rgn_c::CallbackScope scope(operation);
        const auto input = wire::encode(request);
        RgnExecutionMovementPoseSample result{rgnExecutionMovementStatusCallbackFailure, {}};
        if (!scope.token()
            || !host_.samplePose(
                host_.state, scope.token(), wire::encode(model), &input, elapsed, &result))
            return {rgn::MovementStatus::callbackFailure, {}};
        return wire::decodeExecutionMovementPoseSample(result);
    }
    rgn::MovementBodyCheck validate(const rgn::MovementCandidate& candidate,
                                    rgn::MovementTrajectory& trajectory,
                                    rgn::WorkContext& context) override {
        WorldCallback operation{context.work, &trajectory};
        const rgn_c::CallbackScope scope(operation);
        const auto input = wire::encode(candidate);
        RgnExecutionMovementBodyCheck result{rgnExecutionMovementStatusCallbackFailure,
                                             rgnExecutionMovementRefusalNone,
                                             rgnExecutionMovementCoverageEndpoints,
                                             wire::encode(revision_)};
        if (!scope.token() || !host_.validate(host_.state, scope.token(), &input, &result))
            return {rgn::MovementStatus::callbackFailure,
                    rgn::MovementRefusal::none,
                    rgn::MovementCoverage::endpoints,
                    revision_};
        return wire::decodeExecutionMovementBodyCheck(result);
    }

private:
    const RgnExecutionHost host_;
    rgn::SourceRevision revision_;
    rgn::Vec3 gravity_;
};
} // namespace

struct RgnExecutionHandle {
    // The native owner and its model die before the world, quota and host.
    const rgn_c::HostState state;
    const std::thread::id owner{std::this_thread::get_id()};
    HostWorld world;
    rgn::WorkBudget work;
    rgn::QuotaResource memory;
    std::optional<rgn::MovementExecution> execution;

    RgnExecutionHandle(rgn_c::HostState state,
                       RgnExecutionHost host,
                       std::uint64_t credits,
                       std::size_t bytes)
        : state(std::move(state)), world(host), work(credits),
          memory(bytes, *std::pmr::new_delete_resource()) {}
};

namespace {
RgnExecutionStatus access(const RgnExecutionHandle* owner) noexcept {
    if (rgn_c::CallbackScope::active())
        return rgnExecutionReentrant;
    if (!owner)
        return rgnExecutionInvalid;
    return owner->owner == std::this_thread::get_id() ? rgnExecutionOk : rgnExecutionWrongThread;
}

template <class Action>
RgnExecutionStatus call(Action action) noexcept {
    try {
        return action();
    } catch (const std::invalid_argument&) {
        return rgnExecutionInvalid;
    } catch (...) {
        return rgnExecutionFailed;
    }
}

template <class Output, class Inspect>
RgnExecutionStatus inspect(RgnExecutionHandle* owner, Output* output, Inspect read) noexcept {
    if (const auto status = access(owner); status != rgnExecutionOk)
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
    return call([&]() -> RgnExecutionStatus {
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
    if (const auto status = access(&owner); status != rgnExecutionOk)
        return status;
    if (!rgn::executionReleased(owner.execution->report().authority,
                                owner.execution->pending().has_value()))
        return rgnExecutionUnresolved;
    delete std::exchange(*slot, nullptr);
    return rgnExecutionOk;
}

RgnExecutionStatus rgnExecutionReportState(RgnExecutionHandle* owner, RgnExecutionReport* output) {
    if (const auto status = access(owner); status != rgnExecutionOk)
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
    if (const auto status = access(owner); status != rgnExecutionOk)
        return status;
    if (!observation || !output)
        return rgnExecutionInvalid;
    return call([&]() -> RgnExecutionStatus {
        const auto proposal =
            owner->execution->propose(wire::decodeExecutionMovementObservation(*observation), step);
        *output = {wire::encode(proposal.update),
                   proposal.command.has_value(),
                   proposal.command ? wire::encode(*proposal.command)
                                    : RgnExecutionMovementCommand{}};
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
    if (const auto status = access(owner); status != rgnExecutionOk)
        return status;
    if (!receipt || !output)
        return rgnExecutionInvalid;
    return call([&]() -> RgnExecutionStatus {
        *output =
            wire::encode(owner->execution->acknowledge(wire::decodeExecutionReceipt(*receipt)));
        return rgnExecutionOk;
    });
}

RgnExecutionStatus rgnExecutionInterrupt(RgnExecutionHandle* owner, RgnExecutionUpdate* output) {
    if (const auto status = access(owner); status != rgnExecutionOk)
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

RgnExecutionStatus rgnExecutionUpdateWorld(RgnExecutionHandle* owner,
                                           RgnExecutionSourceRevision revision,
                                           RgnExecutionVec3 gravity) {
    if (const auto status = access(owner); status != rgnExecutionOk)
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
    if (const auto status = access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    const auto& pending = owner->execution->pending();
    if (!pending || pending->sequence() != sequence
        || pending->kind() != rgn::MovementCommandKind::advance)
        return rgnExecutionAbsent;
    if (!std::isfinite(elapsed) || elapsed < pending->begin() || elapsed > pending->end())
        return rgnExecutionInvalid;
    return call([&]() -> RgnExecutionStatus {
        rgn::WorkBudget work(credits);
        rgn::QuotaResource memory(bytes, *std::pmr::new_delete_resource());
        *output = wire::encode(rgn::sampleMovement(
            *pending->model(), pending->candidate(), elapsed, owner->world, bytes, work, memory));
        return rgnExecutionOk;
    });
}

bool rgnExecutionConsume(RgnExecutionScope token, std::uint64_t work) {
    const auto* context = rgn_c::CallbackScope::find<WorldCallback>(token);
    return context && context->work.consume(work);
}

bool rgnExecutionSample(RgnExecutionScope token,
                        double elapsed,
                        RgnExecutionMovementSampleResult* output) {
    const auto* context = rgn_c::CallbackScope::find<WorldCallback>(token);
    if (!context || !context->trajectory || !output)
        return false;
    *output = wire::encode(context->trajectory->sample(elapsed));
    return true;
}

bool rgnExecutionBoundsFor(RgnExecutionScope token,
                           double begin,
                           double end,
                           RgnExecutionBounds* output) {
    const auto* context = rgn_c::CallbackScope::find<WorldCallback>(token);
    if (!context || !context->trajectory || !output)
        return false;
    const auto result = context->trajectory->bounds(begin, end);
    *output = {wire::encode(result.status),
               result.bounds.has_value(),
               result.bounds ? wire::encode(*result.bounds) : RgnExecutionAabb{}};
    return true;
}
