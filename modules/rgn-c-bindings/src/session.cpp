// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "change_handle.h"
#include "execution_boundary.h"
#include "movement_world.h"
#include "session_codec.h"
#include "volume_handle.h"
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/execution_release.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <array>
#include <limits>
#include <thread>
#include <utility>
#include <vector>

struct RgnSessionHandle {
    const std::thread::id owner{std::this_thread::get_id()};
    std::shared_ptr<rgn_c::HostMovementWorld> current;
    std::unique_ptr<rgn::WorkBudget> planningWork, admissionWork;
    rgn::QuotaResource memory;
    // The session borrows both grants and memory; tear it down first.
    std::unique_ptr<rgn::NavigationSession> session;

    RgnSessionHandle(std::uint64_t work, std::size_t memoryBytes)
        : planningWork(std::make_unique<rgn::WorkBudget>(work)),
          memory(memoryBytes, *std::pmr::new_delete_resource()) {}
};

namespace {
namespace exec = rgn_c::execution;
namespace search = rgn_c::search;
namespace wire = rgn_c::session;

bool transferable(const RgnExecutionHost& host) noexcept {
    return !host.state || host.retire;
}

bool usable(const RgnExecutionHost& host) noexcept {
    return host.validate && exec::decodeExecutionVec3(host.gravity).finite();
}

RgnSessionOpening refused(rgn::NavigationIssue issue) noexcept {
    return {wire::encode(rgn::ConfigurationStatus::ready),
            wire::encode(rgn::IncrementalCreationStatus::ready),
            wire::encode(rgn::NavigationProblem{issue})};
}

bool valid(const RgnSessionVolumeSetup& setup) noexcept {
    return setup.strategy && setup.strategyLength && setup.strategyLength <= setup.maximumKeyBytes
           && setup.strategyLength <= std::string{}.max_size() && setup.durations
           && setup.durationCount
           && setup.durationCount <= std::numeric_limits<std::ptrdiff_t>::max() / sizeof(double);
}

RgnExecutionStatus openVolume(RgnSessionHandle& owner,
                              const RgnSessionVolumeSetup& setup,
                              const RgnVolumeHandle& volume,
                              const std::shared_ptr<rgn_c::HostMovementWorld>& snapshot,
                              RgnSessionOpening& output) {
    auto& work = *owner.planningWork;
    if (!work.consume(setup.strategyLength)) {
        output = refused(rgn::NavigationIssue::workLimit);
        return rgnExecutionOk;
    }
    // Bounds the only variable-width configuration value at the bridge.
    // Copy of K key bytes costs O(K) time and bytes, excluding allocator metadata.
    const rgn::NavigationSettings settings{
        std::string(setup.strategy, setup.strategyLength),
        search::decode(setup.search),
        exec::decodeExecutionMovementChecks(setup.checks),
        wire::decode(setup.sequence),
        exec::decodeExecutionSettings(setup.execution),
        setup.maximumPathBytes,
        wire::decode(setup.incremental),
    };
    const auto config =
        rgn::NavigationConfigurationBuilder{}
            .common(settings, search::decode(setup.configurationRevision))
            .requestPolicy({})
            .resolve(search::decode(setup.configurationRevision), setup.maximumKeyBytes);
    output = {wire::encode(config.status), wire::encode(rgn::IncrementalCreationStatus::ready), {}};
    if (!config.configuration) {
        output.problem =
            wire::encode(rgn::NavigationProblem{rgn::NavigationIssue::invalidSettings});
        return rgnExecutionOk;
    }
    // Choices share the native model. Its allocator belongs to this handle,
    // which destroys the session and its model before the PMR resource.
    auto modelMemory =
        std::shared_ptr<std::pmr::memory_resource>(std::shared_ptr<void>{}, &owner.memory);
    const auto model =
        rgn::MovementBuilder(exec::decodeExecutionMovementDescription(setup.movement))
            .build(exec::decodeExecutionSourceRevision(setup.model), {}, modelMemory);
    if (!model.model) {
        output.problem = wire::encode(
            rgn::NavigationProblem{rgn::NavigationIssue::movement, {}, {}, model.status});
        return rgnExecutionOk;
    }
    const std::array choices{rgn::MovementChoice{
        model.model, setup.maximumDistance, {setup.durations, setup.durationCount}}};
    const std::array variants{rgn::VolumeMovementVariant{
        exec::decodeExecutionVec3(setup.volumeVelocity), setup.volumeHostState}};
    const rgn::IncrementalSearchRegistry registry;
    rgn::NavigationBuilder builder;
    builder.configuration(*config.configuration)
        .search(registry)
        .movements(choices)
        .volume(volume.value, variants, wire::decode(setup.sourceLimits));
    auto request = rgn::AgentPlanRequest{exec::decodeExecutionMovementBody(setup.body)};
    request.in(owner.current)
        .planning(snapshot)
        .from(exec::decodeExecutionMovementState(setup.initial))
        .goal(exec::decodeExecutionMovementState(setup.terminal));
    auto built = builder.openSession(request, wire::decode(setup.revisions), work, owner.memory);
    output.problem = wire::encode(built.problem);
    output.strategy = wire::encode(built.strategy);
    owner.session = std::move(built.session);
    return rgnExecutionOk;
}
} // namespace

uint64_t rgnSessionAbiFingerprint() {
    return rgnSessionAbiFingerprintValue;
}

size_t rgnSessionHandleBytes() {
    return sizeof(RgnSessionHandle);
}

RgnExecutionStatus rgnSessionOpenVolume(const RgnSessionVolumeSetup* setup,
                                        const RgnVolumeHandle* volume,
                                        RgnExecutionHost current,
                                        RgnExecutionHost planning,
                                        RgnSessionHandle** slot,
                                        RgnSessionOpening* output) {
    if (!transferable(current) || !transferable(planning)
        || (current.state && current.state == planning.state))
        return rgnExecutionInvalid;
    rgn_c::HostState liveState(current.state, {current.retire});
    rgn_c::HostState snapshotState(planning.state, {planning.retire});
    if (rgn_c::CallbackScope::active())
        return rgnExecutionReentrant;
    if (!setup || !volume || !slot || *slot || !output || !usable(current) || !usable(planning)
        || !valid(*setup))
        return rgnExecutionInvalid;
    if (setup->maximumHandleBytes < sizeof(RgnSessionHandle)) {
        *output = refused(rgn::NavigationIssue::memoryLimit);
        return rgnExecutionOk;
    }
    return rgn_c::call([&] {
        auto owner = std::make_unique<RgnSessionHandle>(setup->work, setup->memoryBytes);
        owner->current = std::make_shared<rgn_c::HostMovementWorld>(std::move(liveState), current);
        const auto snapshot =
            std::make_shared<rgn_c::HostMovementWorld>(std::move(snapshotState), planning);
        RgnSessionOpening result{};
        const auto status = openVolume(*owner, *setup, *volume, snapshot, result);
        if (owner->session)
            *slot = owner.release();
        *output = result;
        return status;
    });
}

RgnExecutionStatus rgnSessionReport(RgnSessionHandle* owner, RgnSessionReport* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    *output = wire::encode(owner->session->report());
    return rgnExecutionOk;
}

RgnExecutionStatus
rgnSessionAdvance(RgnSessionHandle* owner, uint64_t maximumSteps, RgnSessionReport* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    return rgn_c::call([&] {
        *output = wire::encode(owner->session->advance(maximumSteps));
        return rgnExecutionOk;
    });
}

RgnExecutionStatus rgnSessionUpdate(RgnSessionHandle* owner,
                                    RgnExecutionHost planning,
                                    const RgnChangeHandle* changes,
                                    RgnSearchRevision request,
                                    uint64_t work,
                                    RgnSessionUpdate* output) {
    if (!transferable(planning))
        return rgnExecutionInvalid;
    rgn_c::HostState state(planning.state, {planning.retire});
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!changes || !output || !usable(planning))
        return rgnExecutionInvalid;
    return rgn_c::call([&] {
        auto nextWork = std::make_unique<rgn::WorkBudget>(work);
        auto snapshot = std::make_shared<rgn_c::HostMovementWorld>(std::move(state), planning);
        const auto changed = owner->session->update(
            std::move(snapshot), changes->value, search::decode(request), *nextWork);
        if (changed.committed)
            owner->planningWork = std::move(nextWork);
        *output = wire::encode(changed);
        return rgnExecutionOk;
    });
}

RgnExecutionStatus rgnSessionCopyPath(RgnSessionHandle* owner,
                                      RgnSearchStep* output,
                                      size_t capacity,
                                      RgnSearchCopyStatus* disposition) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!disposition || (!output && capacity)
        || capacity > std::numeric_limits<std::ptrdiff_t>::max() / sizeof(RgnSearchStep))
        return rgnExecutionInvalid;
    return rgn_c::call([&] {
        const auto report = owner->session->report();
        const auto count = report.search.search.pathSize;
        if (report.phase != rgn::NavigationSessionPhase::ready || capacity < count) {
            *disposition = search::encode(owner->session->copyPath({}));
            return rgnExecutionOk;
        }
        // O(K) time and K temporary native steps, charged to the owner PMR.
        // Copy uses the retained planning grant. Caller storage and allocator
        // metadata are separate. A refusal leaves the wire buffer untouched.
        std::pmr::vector<rgn::SearchPathStep> staging(count, &owner->memory);
        const auto copied = owner->session->copyPath(staging);
        if (copied == rgn::SearchCopyStatus::copied)
            std::transform(staging.begin(), staging.end(), output, [](const auto& step) {
                return search::encode(step);
            });
        *disposition = search::encode(copied);
        return rgnExecutionOk;
    });
}

RgnExecutionStatus rgnSessionPublishWorld(RgnSessionHandle* owner,
                                          RgnExecutionSourceRevision revision,
                                          RgnExecutionVec3 gravity) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    const auto before = owner->current->revision();
    const auto next = exec::decodeExecutionSourceRevision(revision);
    if (before.identity != next.identity || next.revision <= before.revision)
        return rgnExecutionInvalid;
    return owner->current->update(next, exec::decodeExecutionVec3(gravity)) ? rgnExecutionOk
                                                                            : rgnExecutionInvalid;
}

RgnExecutionStatus rgnSessionAdmit(RgnSessionHandle* owner,
                                   RgnSearchRevision execution,
                                   uint64_t work,
                                   RgnSessionAdmission* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    return rgn_c::call([&] {
        auto grant = std::make_unique<rgn::WorkBudget>(work);
        const auto result = owner->session->admit(search::decode(execution), *grant);
        if (result.committed)
            owner->admissionWork = std::move(grant);
        *output = wire::encode(result);
        return rgnExecutionOk;
    });
}

RgnExecutionStatus rgnSessionExecution(RgnSessionHandle* owner, RgnExecutionReport* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    const auto result = owner->session->execution();
    if (!result)
        return rgnExecutionAbsent;
    *output = exec::encode(*result);
    return rgnExecutionOk;
}

RgnExecutionStatus rgnSessionPropose(RgnSessionHandle* owner,
                                     const RgnExecutionMovementObservation* observation,
                                     double step,
                                     RgnExecutionProposal* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!observation || !output)
        return rgnExecutionInvalid;
    return rgn_c::call([&] {
        const auto proposal =
            owner->session->propose(exec::decodeExecutionMovementObservation(*observation), step);
        if (!proposal)
            return rgnExecutionAbsent;
        *output = rgn_c::encodeProposal(*proposal);
        return rgnExecutionOk;
    });
}

RgnExecutionStatus rgnSessionPending(RgnSessionHandle* owner, RgnExecutionMovementCommand* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    const auto* command = owner->session->pending();
    if (!command)
        return rgnExecutionAbsent;
    *output = exec::encode(*command);
    return rgnExecutionOk;
}

RgnExecutionStatus rgnSessionSamplePending(RgnSessionHandle* owner,
                                           uint64_t sequence,
                                           double elapsed,
                                           uint64_t work,
                                           size_t memoryBytes,
                                           RgnExecutionMovementSampling* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    return rgn_c::samplePending(
        owner->session->pending(), *owner->current, sequence, elapsed, work, memoryBytes, output);
}

RgnExecutionStatus rgnSessionAcknowledge(RgnSessionHandle* owner,
                                         const RgnExecutionReceipt* receipt,
                                         RgnExecutionUpdate* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!receipt || !output)
        return rgnExecutionInvalid;
    return rgn_c::call([&] {
        const auto result = owner->session->acknowledge(exec::decodeExecutionReceipt(*receipt));
        if (!result)
            return rgnExecutionAbsent;
        *output = exec::encode(*result);
        return rgnExecutionOk;
    });
}

RgnExecutionStatus rgnSessionInterrupt(RgnSessionHandle* owner, RgnExecutionUpdate* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    const auto result = owner->session->requestInterruption();
    if (!result)
        return rgnExecutionAbsent;
    *output = exec::encode(*result);
    return rgnExecutionOk;
}

RgnExecutionStatus rgnSessionClose(RgnSessionHandle** slot) {
    if (rgn_c::CallbackScope::active())
        return rgnExecutionReentrant;
    if (!slot)
        return rgnExecutionInvalid;
    if (!*slot)
        return rgnExecutionOk;
    if (const auto status = rgn_c::access(*slot); status != rgnExecutionOk)
        return status;
    auto& owner = **slot;
    const auto execution = owner.session->execution();
    if (execution && !rgn::executionReleased(execution->authority, owner.session->pending()))
        return rgnExecutionUnresolved;
    delete std::exchange(*slot, nullptr);
    return rgnExecutionOk;
}
