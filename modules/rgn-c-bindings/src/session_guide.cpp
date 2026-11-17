// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "session_handle.h"
#include "execution_boundary.h"
#include "session_codec.h"
#include <rgn/navigation/detail/smoothing_permissions.h>
#include <vector>

namespace {
namespace exec = rgn_c::execution;
namespace search = rgn_c::search;
namespace wire = rgn_c::session;
using Issue = rgn::NavigationIssue;
using Status = rgn::MovementStatus;

struct GuidePermissions {
    std::pmr::vector<std::shared_ptr<const rgn::MovementModel>> models;
    std::pmr::vector<std::size_t> fixed;

    explicit GuidePermissions(std::pmr::memory_resource& memory)
        : models(&memory), fixed(&memory) {}
};

template <class Setup>
Status readPermissions(const rgn::NavigationSession& session,
                       const rgn::MovementSequence& sequence,
                       const Setup& setup,
                       std::size_t maximumModels,
                       std::size_t maximumFixed,
                       rgn::WorkBudget& work,
                       GuidePermissions& permissions) {
    if (setup.modelCount > maximumModels || setup.fixedCount > maximumFixed)
        return Status::memoryLimit;
    if (!work.consume(setup.modelCount) || !work.consume(setup.fixedCount))
        return Status::workLimit;
    // M model ordinals and F explicit fences cost O(M+F) staging time
    // and temporary records. No sequence/model copy. The shared transfer
    // checks charge the same work separately and can add bounded fences.
    permissions.models.reserve(setup.modelCount);
    permissions.fixed.reserve(setup.fixedCount);
    const auto phases = sequence.phases();
    const auto transfers = session.smoothingTransfers();
    for (const auto index : std::span(setup.modelPhases, setup.modelCount)) {
        if (index >= phases.size())
            return Status::invalidInput;
        const auto& model = phases[index].model;
        const auto status =
            rgn::navigation_detail::transferSmoothingModel(model.get(), transfers, work);
        if (status != Status::ready)
            return status;
        permissions.models.push_back(model);
    }
    return rgn::navigation_detail::mergeSmoothingJunctions(
        phases,
        transfers,
        setup.fixedCount,
        [&](std::size_t index) { return setup.fixedJunctions[index]; },
        maximumFixed,
        work,
        permissions.fixed);
}

Issue permissionIssue(Status status) noexcept {
    switch (status) {
        case Status::workLimit:
            return Issue::workLimit;
        case Status::memoryLimit:
            return Issue::memoryLimit;
        case Status::refused:
            return Issue::movement;
        default:
            return Issue::invalidInput;
    }
}

rgn::NavigationSmoothing
smoothingFailure(Issue issue, Status status, std::uint64_t work = 0) noexcept {
    rgn::NavigationSmoothing result;
    result.problem.issue = issue;
    result.problem.movement = status;
    result.report.status = status;
    result.work = work;
    return result;
}

rgn::NavigationSmoothing smooth(RgnSessionHandle& owner, const RgnSessionSmoothingInput& setup) {
    auto& session = *owner.session;
    const auto& settings = session.configuration().values().smoothing;
    if (!settings)
        return smoothingFailure(Issue::unsupported, Status::unsupported);
    const auto* sequence = session.prepared();
    if (!sequence || session.report().phase != rgn::NavigationSessionPhase::ready)
        return smoothingFailure(Issue::invalidInput, Status::invalidInput);
    const auto input = search::decode(setup.input);
    const auto output = search::decode(setup.output);
    const auto permission = search::decode(setup.permissions);
    if (input != sequence->revision())
        return smoothingFailure(Issue::stale, Status::stale);
    if (!permission.identity || !permission.revision || output.identity != input.identity
        || output.revision <= input.revision)
        return smoothingFailure(Issue::invalidInput, Status::invalidInput);
    rgn::WorkBudget work(setup.work);
    const auto failed = [&](Issue issue, Status status) {
        return smoothingFailure(issue, status, work.used());
    };
    try {
        rgn::QuotaResource adapter(setup.maximumInputBytes, owner.memory);
        GuidePermissions granted(adapter);
        const auto status = readPermissions(session,
                                            *sequence,
                                            setup,
                                            settings->maximumModels,
                                            settings->maximumFixedJunctions,
                                            work,
                                            granted);
        if (status != Status::ready)
            return failed(permissionIssue(status), status);
        const rgn::SmoothingRegistry registry;
        auto result =
            session.smooth(registry,
                           {permission, granted.models, granted.fixed, input, setup.allowReshape},
                           output,
                           work);
        result.work = work.used();
        return result;
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return failed(Issue::memoryLimit, Status::memoryLimit);
    } catch (const std::bad_alloc&) {
        return failed(Issue::allocationFailure, Status::allocationFailure);
    }
}

rgn::NavigationAdmission followingFailure(Issue issue, Status status) noexcept {
    return {rgn::NavigationAdmissionStatus::refused,
            {issue, rgn::SearchSourceStatus::ready, rgn::SearchCreationStatus::ready, status}};
}

rgn::NavigationAdmission follow(RgnSessionHandle& owner,
                                rgn::SourceRevision execution,
                                const RgnSessionFollowingInput& setup,
                                rgn::WorkBudget& work,
                                rgn::QuotaResource& adapter) {
    auto& session = *owner.session;
    const auto* sequence = session.prepared();
    const auto report = session.report();
    // Let native admission decide authority/not-ready when there is no guide.
    if (!sequence || report.phase != rgn::NavigationSessionPhase::ready)
        return session.follow(execution, {}, work);
    const auto input = search::decode(setup.input);
    if (input != sequence->revision() || setup.episode != report.search.episode)
        return followingFailure(Issue::stale, Status::stale);
    const auto permissions = search::decode(setup.permissions);
    const auto policy = search::decode(setup.policy);
    if (!permissions.identity || !permissions.revision || !policy.identity || !policy.revision)
        return followingFailure(Issue::invalidInput, Status::invalidInput);
    const auto& settings = session.configuration().values();
    if (!settings.following || !settings.steering)
        return followingFailure(Issue::unsupported, Status::unsupported);
    const auto& limits = settings.following->selection;
    GuidePermissions granted(adapter);
    const auto status = readPermissions(session,
                                        *sequence,
                                        setup,
                                        limits.maximumModels,
                                        limits.maximumFixedJunctions,
                                        work,
                                        granted);
    if (status != Status::ready)
        return followingFailure(permissionIssue(status), status);
    // A fixed catalog of R builtins takes O(R log R) map work and O(R+key
    // bytes) storage, independent of the guide. The shared control is charged
    // to the session PMR; the registry's standard allocator payload is separate.
    const auto registry = std::allocate_shared<rgn::SteeringRegistry>(
        std::pmr::polymorphic_allocator<rgn::SteeringRegistry>{&owner.memory});
    return session.follow(
        execution, {registry, {permissions, input, granted.models, granted.fixed}, policy}, work);
}
} // namespace

RgnExecutionStatus rgnSessionPreparedRevision(RgnSessionHandle* owner, RgnSearchRevision* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    const auto* sequence = owner->session->prepared();
    if (!sequence || owner->session->report().phase != rgn::NavigationSessionPhase::ready)
        return rgnExecutionAbsent;
    *output = search::encode(sequence->revision());
    return rgnExecutionOk;
}

RgnExecutionStatus rgnSessionCopyPreparedPhase(RgnSessionHandle* owner,
                                               RgnSearchRevision expected,
                                               std::size_t index,
                                               RgnSessionPreparedPhase* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!output)
        return rgnExecutionInvalid;
    const auto* sequence = owner->session->prepared();
    if (!sequence || owner->session->report().phase != rgn::NavigationSessionPhase::ready
        || sequence->revision() != search::decode(expected) || index >= sequence->phases().size())
        return rgnExecutionAbsent;
    const auto& phase = sequence->phases()[index];
    *output = {phase.begin, phase.end, exec::encode(phase.candidate)};
    return rgnExecutionOk;
}

RgnExecutionStatus rgnSessionSmooth(RgnSessionHandle* owner,
                                    const RgnSessionSmoothingInput* setup,
                                    RgnSessionSmoothing* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!setup || !output || !rgn_c::readable(setup->modelPhases, setup->modelCount)
        || !rgn_c::readable(setup->fixedJunctions, setup->fixedCount))
        return rgnExecutionInvalid;
    return rgn_c::call([&] {
        *output = wire::encode(smooth(*owner, *setup));
        return rgnExecutionOk;
    });
}

RgnExecutionStatus rgnSessionFollow(RgnSessionHandle* owner,
                                    RgnSearchRevision execution,
                                    const RgnSessionFollowingInput* setup,
                                    RgnSessionFollowingAdmission* output) {
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    if (!setup || !output || !rgn_c::readable(setup->modelPhases, setup->modelCount)
        || !rgn_c::readable(setup->fixedJunctions, setup->fixedCount))
        return rgnExecutionInvalid;
    return rgn_c::call([&] {
        constexpr auto controlBytes = sizeof(rgn::WorkBudget);
        rgn::NavigationAdmission result = followingFailure(Issue::memoryLimit, Status::memoryLimit);
        rgn::QuotaResource adapter(setup->maximumInputBytes, owner->memory);
        std::unique_ptr<rgn::WorkBudget> grant;
        if (setup->maximumControlBytes >= controlBytes) {
            try {
                grant = std::make_unique<rgn::WorkBudget>(setup->work);
                result = follow(*owner, search::decode(execution), *setup, *grant, adapter);
            } catch (const rgn::QuotaResource::LimitExceeded&) {
                result = followingFailure(Issue::memoryLimit, Status::memoryLimit);
            } catch (const std::bad_alloc&) {
                result = followingFailure(Issue::allocationFailure, Status::allocationFailure);
            }
        }
        const auto used = grant ? grant->used() : 0;
        owner->retainAdmission(result.committed, std::move(grant));
        *output = {wire::encode(result),
                   result.following.has_value(),
                   result.following ? wire::encode(*result.following) : RgnSessionFollowingReport{},
                   used,
                   adapter.peak(),
                   controlBytes};
        return rgnExecutionOk;
    });
}
