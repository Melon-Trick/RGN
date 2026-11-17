// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "change_handle.h"
#include "execution_boundary.h"
#include "ground_handle.h"
#include "ground_sampler.h"
#include "movement_world.h"
#include "profile_handle.h"
#include "session_codec.h"
#include "session_composition.h"
#include "session_handle.h"
#include "volume_handle.h"
#include <rgn/navigation/execution_release.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace {
namespace exec = rgn_c::execution;
namespace search = rgn_c::search;
namespace wire = rgn_c::session;

template <class Host>
bool transferable(const Host& host) noexcept {
    return !host.state || host.retire;
}

bool usable(const RgnExecutionHost& host) noexcept {
    return host.validate && exec::decodeExecutionVec3(host.gravity).finite();
}

RgnSessionOpening refused(rgn::NavigationIssue issue) noexcept {
    return {wire::encode(rgn::IncrementalCreationStatus::ready),
            wire::encode(rgn::NavigationProblem{issue})};
}

bool valid(const RgnSessionVolumeSetup& setup) noexcept {
    return rgn_c::readable(setup.variants, setup.variantCount);
}

RgnSessionOpening openRequest(RgnSessionHandle& owner,
                              rgn::NavigationBuilder& builder,
                              const RgnSessionRequest& setup,
                              const std::shared_ptr<rgn_c::HostMovementWorld>& snapshot) {
    const rgn::IncrementalSearchRegistry registry;
    builder.search(registry);
    auto request = rgn::AgentPlanRequest{exec::decodeExecutionMovementBody(setup.body)};
    request.usingProfile(setup.profile->value)
        .in(owner.current)
        .planning(snapshot)
        .from(exec::decodeExecutionMovementState(setup.initial))
        .goal(exec::decodeExecutionMovementState(setup.terminal));
    auto built = builder.openSession(
        request, wire::decode(setup.revisions), *owner.planningWork, owner.memory);
    owner.session = std::move(built.session);
    return {wire::encode(built.strategy), wire::encode(built.problem)};
}

RgnSessionOpening openVolume(RgnSessionHandle& owner,
                             const RgnSessionVolumeSetup& setup,
                             const RgnVolumeHandle& volume,
                             const std::shared_ptr<rgn_c::HostMovementWorld>& snapshot) {
    auto& work = *owner.planningWork;
    if (!work.consume(setup.variantCount))
        return refused(rgn::NavigationIssue::workLimit);

    // For V wire variants, O(V) time and V temporary native records in
    // the session PMR. The source charges its own validation and retention.
    std::pmr::vector<rgn::VolumeMovementVariant> variants(&owner.memory);
    variants.reserve(setup.variantCount);
    for (const auto& variant : std::span(setup.variants, setup.variantCount))
        variants.push_back(wire::decode(variant));

    rgn::NavigationBuilder builder;
    builder.volume(volume.value, variants, wire::decode(setup.sourceLimits));
    return openRequest(owner, builder, setup.request, snapshot);
}

template <class Open>
RgnExecutionStatus openSession(const RgnSessionRequest* request,
                               RgnExecutionHost current,
                               RgnExecutionHost planning,
                               RgnSessionHandle** slot,
                               RgnSessionOpening* output,
                               Open open) {
    if (!transferable(current) || !transferable(planning)
        || (current.state && current.state == planning.state))
        return rgnExecutionInvalid;
    rgn_c::HostState liveState(current.state, {current.retire});
    rgn_c::HostState snapshotState(planning.state, {planning.retire});
    if (rgn_c::CallbackScope::active())
        return rgnExecutionReentrant;
    if (!request || !slot || *slot || !output || !usable(current) || !usable(planning))
        return rgnExecutionInvalid;
    if (const auto status = rgn_c::access(request->profile); status != rgnExecutionOk)
        return status;
    if (request->maximumHandleBytes < sizeof(RgnSessionHandle)) {
        *output = refused(rgn::NavigationIssue::memoryLimit);
        return rgnExecutionOk;
    }
    return rgn_c::call([&] {
        auto owner = std::make_unique<RgnSessionHandle>(request->work, request->memoryBytes);
        owner->current = std::make_shared<rgn_c::HostMovementWorld>(std::move(liveState), current);
        const auto snapshot =
            std::make_shared<rgn_c::HostMovementWorld>(std::move(snapshotState), planning);
        try {
            const auto result = open(*owner, snapshot);
            if (owner->session)
                *slot = owner.release();
            *output = result;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            *output = refused(rgn::NavigationIssue::memoryLimit);
        } catch (const std::bad_alloc&) {
            *output = refused(rgn::NavigationIssue::allocationFailure);
        }
        return rgnExecutionOk;
    });
}

template <class Open>
RgnExecutionStatus openWithSampler(const RgnSessionRequest* request,
                                   RgnSessionGroundSampler sampler,
                                   RgnExecutionHost current,
                                   RgnExecutionHost planning,
                                   RgnSessionHandle** slot,
                                   RgnSessionOpening* output,
                                   Open open) {
    if (!transferable(sampler) || !transferable(current) || !transferable(planning)
        || (current.state && current.state == planning.state)
        || (sampler.state && (sampler.state == current.state || sampler.state == planning.state)))
        return rgnExecutionInvalid;
    rgn_c::HostState samplerState(sampler.state, {sampler.retire});
    return openSession(sampler.sample && sampler.revision ? request : nullptr,
                       current,
                       planning,
                       slot,
                       output,
                       [&](auto& owner, const auto& snapshot) {
                           auto host = std::make_shared<rgn_c::GroundSampler>(
                               std::move(samplerState), sampler);
                           return open(owner, snapshot, std::move(host));
                       });
}

template <class Apply>
RgnExecutionStatus mutatePlanning(RgnSessionHandle& owner,
                                  std::uint64_t work,
                                  RgnSessionUpdate& output,
                                  Apply apply) noexcept {
    return rgn_c::call([&] {
        // O(1) bridge storage: two grants coexist only during the call. A
        // committed episode borrows the new grant until the next adoption.
        auto nextWork = std::make_unique<rgn::WorkBudget>(work);
        const auto result = apply(*nextWork);
        if (result.committed)
            owner.planningWork = std::move(nextWork);
        output = wire::encode(result);
        return rgnExecutionOk;
    });
}

RgnExecutionStatus stalePlanningUpdate(RgnSessionUpdate& output) noexcept {
    output = wire::encode(rgn::NavigationSessionUpdate{
        {rgn::IncrementalUpdateStatus::invalidUpdate, rgn::SearchStatus::stale, 0},
        false,
        {rgn::NavigationIssue::stale}});
    return rgnExecutionOk;
}

RgnExecutionStatus updateWorld(RgnSessionHandle* owner,
                               RgnExecutionHost planning,
                               const RgnChangeHandle* changes,
                               std::optional<rgn::SearchState> initial,
                               rgn::SourceRevision request,
                               std::uint64_t work,
                               RgnSessionUpdate* output) {
    if (!transferable(planning))
        return rgnExecutionInvalid;
    rgn_c::HostState state(planning.state, {planning.retire});
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!changes || !output || !usable(planning))
        return rgnExecutionInvalid;
    if (changes->value.from() != owner->session->report().search.graph)
        return stalePlanningUpdate(*output);
    return mutatePlanning(*owner, work, *output, [&](rgn::WorkBudget& grant) {
        auto snapshot = std::make_shared<rgn_c::HostMovementWorld>(std::move(state), planning);
        return initial
                   ? owner->session->update(
                         std::move(snapshot), changes->value, *initial, request, grant)
                   : owner->session->update(std::move(snapshot), changes->value, request, grant);
    });
}

template <class Apply>
RgnExecutionStatus reanchor(RgnSessionHandle* owner,
                            const RgnSessionDeparture* departure,
                            RgnSessionUpdate* output,
                            Apply apply) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!departure || !output || !departure->request.identity || !departure->request.revision)
        return rgnExecutionInvalid;
    const auto expected = wire::decode(departure->expected);
    const auto current = owner->session->report();
    if (expected.source != current.source || expected.graph != current.search.graph
        || expected.request != current.search.search.revision)
        return stalePlanningUpdate(*output);
    const auto request = search::decode(departure->request);
    return mutatePlanning(*owner, departure->work, *output, [&](rgn::WorkBudget& grant) {
        return apply(*owner->session, request, grant);
    });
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
    const auto* request = setup && volume && valid(*setup) ? &setup->request : nullptr;
    return openSession(
        request, current, planning, slot, output, [&](auto& owner, const auto& snapshot) {
            return openVolume(owner, *setup, *volume, snapshot);
        });
}

RgnExecutionStatus rgnSessionOpenGround(const RgnSessionGroundSetup* setup,
                                        const RgnGroundHandle* ground,
                                        RgnSessionGroundSampler sampler,
                                        RgnExecutionHost current,
                                        RgnExecutionHost planning,
                                        RgnSessionHandle** slot,
                                        RgnSessionOpening* output) {
    return openWithSampler(setup && ground ? &setup->request : nullptr,
                           sampler,
                           current,
                           planning,
                           slot,
                           output,
                           [&](auto& owner, const auto& snapshot, auto host) {
                               rgn::NavigationBuilder builder;
                               builder.ground(ground->value,
                                              std::move(host),
                                              wire::decode(setup->sampling),
                                              wire::decode(setup->sourceLimits));
                               return openRequest(owner, builder, setup->request, snapshot);
                           });
}

RgnExecutionStatus rgnSessionOpenComposition(const RgnSessionCompositionSetup* setup,
                                             RgnSessionGroundSampler sampler,
                                             RgnExecutionHost current,
                                             RgnExecutionHost planning,
                                             RgnSessionHandle** slot,
                                             RgnSessionOpening* output) {
    const auto* request =
        setup && rgn_c::CompositionInput::readable(*setup) ? &setup->request : nullptr;
    return openWithSampler(request,
                           sampler,
                           current,
                           planning,
                           slot,
                           output,
                           [&](auto& owner, const auto& snapshot, auto host) {
                               if (!rgn_c::CompositionInput::charge(*setup, *owner.planningWork))
                                   return refused(rgn::NavigationIssue::workLimit);
                               const rgn_c::CompositionInput input(
                                   *setup, std::move(host), owner.memory);
                               rgn::NavigationBuilder builder;
                               builder.composition(input.view());
                               return openRequest(owner, builder, setup->request, snapshot);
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

RgnExecutionStatus rgnSessionCompositionStatistics(RgnSessionHandle* owner,
                                                   RgnSessionSourceCompositionStatistics* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    const auto result = owner->session->report().sourceComposition;
    if (!result)
        return rgnExecutionAbsent;
    *output = wire::encode(*result);
    return rgnExecutionOk;
}

RgnExecutionStatus rgnSessionCopySourcePorts(RgnSessionHandle* owner,
                                             RgnSearchState* ports,
                                             std::size_t capacity,
                                             RgnSessionPortCopy* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output || !rgn_c::readable(ports, capacity))
        return rgnExecutionInvalid;
    const auto report = owner->session->report();
    if (!report.sourceComposition)
        return rgnExecutionAbsent;
    const auto ids = owner->session->sourcePorts();
    *output = {search::encode(report.source), ids.size(), rgnSearchCopyBufferTooSmall};
    if (capacity < ids.size())
        return rgnExecutionOk;
    // O(P) writes for P active IDs, no staging, work grant or callback.
    std::ranges::transform(ids, ports, [](auto id) { return search::encode(id); });
    output->status = rgnSearchCopyCopied;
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

RgnExecutionStatus rgnSessionCancel(RgnSessionHandle* owner, RgnSessionReport* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    owner->session->cancel();
    *output = wire::encode(owner->session->report());
    return rgnExecutionOk;
}

RgnExecutionStatus rgnSessionUpdate(RgnSessionHandle* owner,
                                    RgnExecutionHost planning,
                                    const RgnChangeHandle* changes,
                                    RgnSearchRevision request,
                                    uint64_t work,
                                    RgnSessionUpdate* output) {
    return updateWorld(
        owner, planning, changes, std::nullopt, search::decode(request), work, output);
}

RgnExecutionStatus rgnSessionUpdateFrom(RgnSessionHandle* owner,
                                        RgnExecutionHost planning,
                                        const RgnChangeHandle* changes,
                                        RgnSearchState initial,
                                        RgnSearchRevision request,
                                        uint64_t work,
                                        RgnSessionUpdate* output) {
    return updateWorld(
        owner, planning, changes, search::decode(initial), search::decode(request), work, output);
}

RgnExecutionStatus rgnSessionReanchor(RgnSessionHandle* owner,
                                      const RgnSessionDeparture* departure,
                                      RgnSearchState initial,
                                      RgnSessionUpdate* output) {
    return reanchor(owner, departure, output, [&](auto& session, auto request, auto& grant) {
        return session.reanchor(search::decode(initial), request, grant);
    });
}

RgnExecutionStatus rgnSessionReanchorFromStop(RgnSessionHandle* owner,
                                              const RgnSessionDeparture* departure,
                                              const RgnSessionStoppedDeparture* stopped,
                                              RgnSessionUpdate* output) {
    return reanchor(owner,
                    stopped ? departure : nullptr,
                    output,
                    [&](auto& session, auto request, auto& grant) {
                        return session.reanchorFromStop(wire::decode(*stopped), request, grant);
                    });
}

RgnExecutionStatus rgnSessionCopyPath(RgnSessionHandle* owner,
                                      RgnSearchStep* steps,
                                      size_t capacity,
                                      size_t maximumTemporaryBytes,
                                      RgnSessionPathCopy* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output || !rgn_c::readable(steps, capacity))
        return rgnExecutionInvalid;
    const auto report = owner->session->report();
    *output = {wire::encode(rgn::NavigationSessionRevisions{
                   report.source, report.search.graph, report.search.search.revision}),
               0,
               0,
               rgnSearchCopyNotReady};
    if (report.phase != rgn::NavigationSessionPhase::ready)
        return rgnExecutionOk;
    const auto count = report.search.search.pathSize;
    output->count = count;
    output->status = rgnSearchCopyBufferTooSmall;
    if (count > std::numeric_limits<std::ptrdiff_t>::max() / sizeof(rgn::SearchPathStep)) {
        output->requiredTemporaryBytes = std::numeric_limits<std::size_t>::max();
        return rgnExecutionOk;
    }
    const auto bytes = count * sizeof(rgn::SearchPathStep);
    output->requiredTemporaryBytes = bytes;
    if (capacity < count || maximumTemporaryBytes < bytes
        || owner->maximumMemoryBytes - owner->memory.resident() < bytes)
        return rgnExecutionOk;
    return rgn_c::call([&] {
        // O(K) time and K temporary native steps, charged to the owner PMR.
        // Copy uses the retained planning grant. Caller storage and allocator
        // metadata are separate. A refusal leaves the wire buffer untouched.
        rgn::QuotaResource temporary(bytes, owner->memory);
        std::pmr::vector<rgn::SearchPathStep> staging(&temporary);
        try {
            staging.resize(count);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return rgnExecutionOk;
        }
        const auto copied = owner->session->copyPath(staging);
        if (copied == rgn::SearchCopyStatus::copied)
            std::transform(staging.begin(), staging.end(), steps, [](const auto& step) {
                return search::encode(step);
            });
        output->status = search::encode(copied);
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
        owner->retainAdmission(result.committed, std::move(grant));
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

RgnExecutionStatus rgnSessionArrival(RgnSessionHandle* owner,
                                     RgnExecutionMovementObservation* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    const auto result = owner->session->arrival();
    if (!result)
        return rgnExecutionAbsent;
    *output = exec::encode(*result);
    return rgnExecutionOk;
}

RgnExecutionStatus rgnSessionStopped(RgnSessionHandle* owner, RgnSessionStop* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    const auto result = owner->session->stopped();
    if (!result)
        return rgnExecutionAbsent;
    *output = wire::encode(*result);
    return rgnExecutionOk;
}

RgnExecutionStatus rgnSessionEngagement(RgnSessionHandle* owner,
                                        RgnExecutionMovementEngagement* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    const auto result = owner->session->engagement();
    if (!result)
        return rgnExecutionAbsent;
    *output = exec::encode(*result);
    return rgnExecutionOk;
}

RgnExecutionStatus rgnSessionEngagementBoundsFor(RgnSessionHandle* owner,
                                                 const RgnExecutionMovementEngagement* expected,
                                                 double begin,
                                                 double end,
                                                 std::uint64_t work,
                                                 std::size_t scratchBytes,
                                                 RgnExecutionEngagementBounds* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    return rgn_c::engagementBounds(
        owner->session->engagement(), expected, begin, end, work, scratchBytes, output);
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
