// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"

using namespace rgn;
using namespace rgn_java;

namespace {
RgnRevision wireRevision(SourceRevision value) noexcept {
    return {value.identity, value.revision};
}
RgnNavigationConfigurationInfo configurationInfo(const NavigationConfiguration& config) noexcept {
    const auto& provenance = config.provenance();
    const auto& values = config.values();
    const auto movements = config.movementStatistics();
    return {wireRevision(provenance.effective),
            wireRevision(provenance.common),
            provenance.profile ? wireRevision(*provenance.profile) : RgnRevision{},
            provenance.request ? wireRevision(*provenance.request) : RgnRevision{},
            bool(provenance.profile),
            bool(provenance.request),
            static_cast<uint32_t>(config.origins().search),
            static_cast<uint32_t>(config.origins().path),
            values.search.maximumStates,
            values.search.maximumQueuedEntries,
            values.search.maximumBytes,
            values.maximumPathBytes,
            movements.sharedEntries,
            movements.sharedTable,
            config.followingStatistics().sharedTable};
}

} // namespace

RgnStatus rgnNavigationProfileResolveRequest(const RgnNavigationProfile* parent,
                                             const RgnNavigationRequest* request,
                                             const RgnNavigationResolutionLimits* limits,
                                             RgnNavigationProfile** profile,
                                             RgnNavigationRequestReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!profile || !report)
        return rgnInvalid;
    *profile = nullptr;
    *report = {};
    auto finish = [&](RgnStatus status) {
        report->status = status;
        return status;
    };
    const auto status = access(parent);
    if (status != rgnReady)
        return finish(status);
    if (!request || !limits || request->reserved
        || (request->sections & ~(rgnProfileRequestSearch | rgnProfileRequestPath)))
        return finish(rgnInvalid);
    const auto repairRevision = request->repairRevision.identity || request->repairRevision.revision
                                    ? std::optional{revision(request->repairRevision)}
                                    : std::nullopt;
    if (!parent->value.validRequestRevisions(revision(request->revision), repairRevision))
        return finish(rgnInvalid);
    const CallGuard call;
    WorkBudget work(limits->work);
    auto& memory = *std::pmr::new_delete_resource();
    const auto finishWork = [&](RgnStatus outcome) {
        report->work = work.used();
        return finish(outcome);
    };
    try {
        NavigationOverrides changes;
        if (request->sections & rgnProfileRequestSearch)
            changes.search =
                SearchLimits{request->searchStates, request->queueEntries, request->searchBytes};
        if (request->sections & rgnProfileRequestPath)
            changes.maximumPathBytes = request->pathBytes;
        NavigationResolutionLimits resources{
            limits->maximumStrategyKeyBytes,
            {limits->movementEntries, limits->movementKeyBytes, limits->movementDurations, 0},
            limits->followingCandidates,
            0};
        const auto repairRequest = repairRevision
                                       ? std::optional{NavigationRepairRequest{*repairRevision, {}}}
                                       : std::nullopt;
        auto resolved = parent->value.request(
            {changes, revision(request->revision), repairRequest}, resources, work, memory);
        if (!resolved.profile) {
            return finishWork(resolved.status == ConfigurationStatus::movement
                                  ? catalogueStatus(resolved.movementIssue)
                                  : (resolved.status == ConfigurationStatus::forbiddenOverride
                                         ? rgnRefused
                                         : configurationStatus(resolved.status)));
        }
        auto output = std::unique_ptr<RgnNavigationProfile>(new RgnNavigationProfile{
            .value = std::move(*resolved.profile), .orientationFrame = parent->orientationFrame});
        report->configuration = configurationInfo(output->value.configuration);
        if (output->value.repair) {
            report->hasRepair = 1;
            report->repair = configurationInfo(*output->value.repair);
        }
        *profile = output.release();
    } catch (const std::bad_alloc&) {
        return finishWork(rgnAllocationFailure);
    } catch (...) {
        return finishWork(rgnNativeFailure);
    }
    return finishWork(rgnReady);
}
