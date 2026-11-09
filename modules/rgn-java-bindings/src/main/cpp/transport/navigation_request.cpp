// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"
#include <rgn/support/quota_resource.h>
#include <algorithm>

using namespace rgn;
using namespace rgn_java;

namespace {
RgnRevision wireRevision(SourceRevision value) noexcept {
    return {value.identity, value.revision};
}
uint32_t movementIssue(MovementCatalogueStatus issue) noexcept {
    switch (issue) {
        case MovementCatalogueStatus::ready:
            return rgnMovementIssueNone;
        case MovementCatalogueStatus::invalidSettings:
            return rgnMovementIssueInvalid;
        case MovementCatalogueStatus::duplicateKey:
            return rgnMovementIssueDuplicateKey;
        case MovementCatalogueStatus::unknownKey:
            return rgnMovementIssueUnknownKey;
        case MovementCatalogueStatus::revisionConflict:
            return rgnMovementIssueRevisionConflict;
        case MovementCatalogueStatus::stale:
            return rgnMovementIssueStale;
        case MovementCatalogueStatus::unsupported:
            return rgnMovementIssueUnsupported;
        case MovementCatalogueStatus::entryLimit:
            return rgnMovementIssueEntryLimit;
        case MovementCatalogueStatus::keyLimit:
            return rgnMovementIssueKeyLimit;
        case MovementCatalogueStatus::durationLimit:
            return rgnMovementIssueDurationLimit;
        case MovementCatalogueStatus::workLimit:
            return rgnMovementIssueWorkLimit;
        case MovementCatalogueStatus::memoryLimit:
            return rgnMovementIssueMemoryLimit;
        case MovementCatalogueStatus::allocationFailure:
            return rgnMovementIssueAllocationFailure;
    }
    return rgnMovementIssueInvalid;
}
RgnMovementConfigurationReport movementInfo(const NavigationConfiguration& config) noexcept {
    const auto& provenance = config.movementProvenance();
    const auto stats = config.movementStatistics();
    if (!provenance)
        return {};
    return {wireRevision(provenance->effective),
            wireRevision(provenance->catalogue),
            wireRevision(provenance->profile),
            provenance->request ? wireRevision(*provenance->request) : RgnRevision{},
            bool(provenance->request),
            static_cast<uint32_t>(provenance->selection),
            stats.sharedTable,
            0,
            stats.selected,
            stats.sharedEntries,
            stats.changedEntries,
            stats.residentBytes,
            stats.peakBytes,
            stats.quotaControlBytes};
}
struct RequestValues {
    std::pmr::vector<std::string_view> selection;
    std::pmr::vector<MovementOverride> overrides;
    explicit RequestValues(std::pmr::memory_resource& memory)
        : selection(&memory), overrides(&memory) {}
    RgnStatus read(const RgnMovementRequest& input,
                   const RgnNavigationResolutionLimits& limits,
                   WorkBudget& work) {
        if (input.reserved || input.hasSelection > 1
            || (!input.hasSelection && (input.selection || input.selectionCount))
            || (input.selectionCount && !input.selection)
            || (input.overrideCount && !input.overrides))
            return rgnInvalid;
        if (input.selectionCount > limits.movementEntries
            || input.overrideCount > limits.movementEntries
            || input.selectionCount > PTRDIFF_MAX / sizeof(RgnSteeringKey)
            || input.overrideCount > PTRDIFF_MAX / sizeof(RgnMovementOverride))
            return rgnMemoryLimit;
        // S selected keys and R patches: O(S+R) bounded metadata conversion.
        // Strings/duration arrays remain borrowed; the native resolver charges
        // their validation/copy/lookup costs and owns changed payloads.
        if (!work.consume(input.selectionCount) || !work.consume(input.overrideCount))
            return rgnWorkLimit;
        selection.resize(input.selectionCount);
        for (std::size_t i = 0; i < selection.size(); ++i) {
            const auto status =
                profileKey(input.selection[i], limits.movementKeyBytes, selection[i]);
            if (status != rgnReady)
                return status;
        }
        overrides.resize(input.overrideCount);
        std::size_t durations{};
        for (std::size_t i = 0; i < overrides.size(); ++i) {
            const auto& source = input.overrides[i];
            auto& target = overrides[i];
            const auto status = profileKey(source.key, limits.movementKeyBytes, target.key);
            if (status != rgnReady)
                return status;
            if (source.objective) {
                const auto& objective = *source.objective;
                if (objective.reserved)
                    return rgnInvalid;
                target.objective = MovementObjectiveOverride{
                    {objective.costPerSecond, objective.fixedCost, objective.priority},
                    revision(objective.model)};
            }
            if (source.generation) {
                const auto& generation = *source.generation;
                if (generation.durationCount && !generation.durations)
                    return rgnInvalid;
                if (generation.durationCount > limits.movementDurations - durations
                    || generation.durationCount > PTRDIFF_MAX / sizeof(double))
                    return rgnMemoryLimit;
                durations += generation.durationCount;
                target.generation = MovementGeneration{
                    generation.maximumDistance, {generation.durations, generation.durationCount}};
            }
        }
        return rgnReady;
    }
    MovementRequestOverrides view(bool selected) const noexcept {
        return {selected ? std::optional{std::span<const std::string_view>(selection)}
                         : std::nullopt,
                overrides};
    }
};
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

RgnFollowingConfigurationReport followingInfo(const NavigationConfiguration& config) noexcept {
    const auto stats = config.followingStatistics();
    return {stats.candidates,
            stats.residentBytes,
            stats.peakBytes,
            stats.quotaControlBytes,
            stats.sharedTable,
            0};
}

RgnStatus resolveProfileRequest(const RgnNavigationProfile* parent,
                                const RgnNavigationRequest* request,
                                const RgnNavigationResolutionLimits* limits,
                                RgnNavigationProfile** profile,
                                RgnNavigationRequestReport* report,
                                const RgnMovementRequest* movements,
                                const RgnMovementResolutionLimits* movementLimits,
                                RgnMovementRequestReport* movementReport,
                                const RgnNavigationSections* sections = nullptr,
                                const RgnNavigationSectionLimits* sectionLimits = nullptr,
                                RgnNavigationSectionReport* sectionReport = nullptr) {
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
    if (sections) {
        // The root's repair derivation needs native strategy/incremental grants.
        // Only explicit EXTERNAL bits authorize user-supplied sections.
        if (requestedSections(*sections) & ~parent->allowedRequestSections)
            return finish(rgnRefused);
        if (sections->incremental && !parent->repair)
            return finish(rgnUnsupported);
    }
    const auto fresh = [&](RgnRevision candidate) {
        return candidate.identity && candidate.revision
               && revision(candidate) != parent->configuration.provenance().effective
               && (!parent->repair
                   || revision(candidate) != parent->repair->provenance().effective);
    };
    if (!fresh(request->revision)
        || (parent->repair
                ? (!fresh(request->repairRevision)
                   || revision(request->revision) == revision(request->repairRevision))
                : (request->repairRevision.identity || request->repairRevision.revision)))
        return finish(rgnInvalid);
    const CallGuard call;
    WorkBudget work(limits->work);
    auto& memory = *std::pmr::new_delete_resource();
    QuotaResource scratch(movementLimits ? movementLimits->inputBytes : 0, memory);
    RequestValues converted(scratch);
    const auto finishWork = [&](RgnStatus failure) {
        report->work = work.used();
        if (movementReport)
            movementReport->inputPeakBytes = scratch.peak();
        return finish(failure);
    };
    try {
        if (movements) {
            const auto convertedStatus = converted.read(*movements, *limits, work);
            if (convertedStatus != rgnReady)
                return finishWork(convertedStatus);
        }
        const auto movementChanges = converted.view(movements && movements->hasSelection);
        NavigationOverrides changes;
        if (request->sections & rgnProfileRequestSearch)
            changes.search =
                SearchLimits{request->searchStates, request->queueEntries, request->searchBytes};
        if (request->sections & rgnProfileRequestPath)
            changes.maximumPathBytes = request->pathBytes;
        if (sections) {
            const auto read =
                readNavigationSections(*sections, *limits, parent->orientationFrame, changes, work);
            if (read != rgnReady)
                return finishWork(read);
        }
        NavigationResolutionLimits resources{limits->maximumStrategyKeyBytes,
                                             {limits->movementEntries,
                                              limits->movementKeyBytes,
                                              limits->movementDurations,
                                              movementLimits ? movementLimits->movementBytes : 0},
                                             limits->followingCandidates,
                                             sectionLimits ? sectionLimits->followingBytes : 0};
        const auto resolveRequest = [&](SourceRevision version) {
            auto builder = NavigationConfigurationBuilder();
            builder.base(parent->configuration).request(changes, version);
            if (movements)
                builder.movementRequest(movementChanges, version);
            return builder.resolve(version, resources, work, memory);
        };
        auto resolved = resolveRequest(revision(request->revision));
        const auto resultStatus = [&](const NavigationConfigurationResult& result) {
            if (movementReport)
                movementReport->movementIssue = movementIssue(result.movementIssue);
            return result.status == ConfigurationStatus::movement
                       ? catalogueStatus(result.movementIssue)
                       : (result.status == ConfigurationStatus::forbiddenOverride
                              ? rgnRefused
                              : configurationStatus(result.status));
        };
        if (!resolved.configuration) {
            return finishWork(resultStatus(resolved));
        }
        std::unique_ptr<const NavigationConfiguration> repair;
        if (parent->repair) {
            changes.strategy = parent->repair->values().strategy;
            changes.incremental = parent->repair->values().incremental;
            if (sections && sections->incremental) {
                const auto& value = *sections->incremental;
                changes.strategy = std::string(incrementalStrategyKey(value.strategy));
                changes.incremental =
                    NavigationIncrementalResources{value.scratchBytes, value.changedStates};
            }
            // Both snapshots derive from the ORIGINAL static root. Native bases
            // cannot already be requests; deriving from the incremental snapshot
            // would bypass this ownership rule and accumulate ancestor layers.
            if (movementLimits) {
                // First payload remains resident while the second resolver uses
                // its own surviving quota owner. Combined peak is bounded by B:
                // max(peak1, resident1+peak2). No short-lived upstream is retained.
                resources.movements.maximumBytes -=
                    resolved.configuration->movementStatistics().residentBytes;
            }
            if (sectionLimits)
                resources.maximumFollowingBytes -=
                    resolved.configuration->followingStatistics().residentBytes;
            auto incremental = resolveRequest(revision(request->repairRevision));
            if (!incremental.configuration) {
                return finishWork(resultStatus(incremental));
            }
            repair = std::make_unique<const NavigationConfiguration>(
                std::move(*incremental.configuration));
        }
        // Without movement changes: M choices, K following units, S navigation
        // keys/values give O(M+K+S) work and O(S)+O(1) new controls. With changes,
        // the native resolver's indexed lookup/sort/copy bound applies twice for
        // repair; unchanged entries stay shared, changed payloads may be separate.
        // Inherited residency, allocator and navigation copies remain excluded
        // from the movement payload cap, never a claim about process RSS.
        auto output = std::unique_ptr<RgnNavigationProfile>(
            new RgnNavigationProfile{.configuration = std::move(*resolved.configuration),
                                     .repair = std::move(repair),
                                     .orientationFrame = parent->orientationFrame,
                                     .allowedRequestSections = parent->allowedRequestSections});
        report->configuration = configurationInfo(output->configuration);
        if (output->repair) {
            report->hasRepair = 1;
            report->repair = configurationInfo(*output->repair);
        }
        if (movementReport) {
            const auto first = movementInfo(output->configuration);
            const auto second =
                output->repair ? movementInfo(*output->repair) : RgnMovementConfigurationReport{};
            movementReport->configuration = first;
            movementReport->repair = second;
            movementReport->tablesResidentBytes = first.residentBytes + second.residentBytes;
            movementReport->tablesPeakBytes =
                std::max(first.peakBytes, first.residentBytes + second.peakBytes);
        }
        if (sectionReport) {
            sectionReport->configuration = navigationSectionOrigins(output->configuration);
            sectionReport->following = followingInfo(output->configuration);
            if (output->repair) {
                sectionReport->repair = navigationSectionOrigins(*output->repair);
                sectionReport->repairFollowing = followingInfo(*output->repair);
            }
            const auto first = sectionReport->following;
            const auto second = sectionReport->repairFollowing;
            sectionReport->followingResidentBytes = first.residentBytes + second.residentBytes;
            sectionReport->followingPeakBytes =
                std::max(first.peakBytes, first.residentBytes + second.peakBytes);
        }
        *profile = output.release();
    } catch (const std::bad_alloc&) {
        return finishWork(scratch.exhausted() ? rgnMemoryLimit : rgnAllocationFailure);
    } catch (...) {
        return finishWork(rgnNativeFailure);
    }
    return finishWork(rgnReady);
}
} // namespace

RgnStatus rgnNavigationProfileResolveRequest(const RgnNavigationProfile* parent,
                                             const RgnNavigationRequest* request,
                                             const RgnNavigationResolutionLimits* limits,
                                             RgnNavigationProfile** profile,
                                             RgnNavigationRequestReport* report) {
    return resolveProfileRequest(
        parent, request, limits, profile, report, nullptr, nullptr, nullptr);
}
RgnStatus rgnNavigationProfileResolveMovementRequest(const RgnNavigationProfile* parent,
                                                     const RgnNavigationRequest* navigation,
                                                     const RgnMovementRequest* movements,
                                                     const RgnMovementResolutionLimits* limits,
                                                     RgnNavigationProfile** profile,
                                                     RgnMovementRequestReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!profile || !report)
        return rgnInvalid;
    *profile = nullptr;
    *report = {};
    if (!movements || !limits) {
        report->navigation.status = rgnInvalid;
        return rgnInvalid;
    }
    return resolveProfileRequest(parent,
                                 navigation,
                                 &limits->navigation,
                                 profile,
                                 &report->navigation,
                                 movements,
                                 limits,
                                 report);
}

RgnStatus rgnNavigationProfileResolveSections(const RgnNavigationProfile* parent,
                                              const RgnNavigationRequest* navigation,
                                              const RgnNavigationSections* sections,
                                              const RgnMovementRequest* movements,
                                              const RgnNavigationSectionLimits* limits,
                                              RgnNavigationProfile** profile,
                                              RgnNavigationSectionReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!profile || !report)
        return rgnInvalid;
    *profile = nullptr;
    *report = {};
    if (!sections || !limits) {
        report->movement.navigation.status = rgnInvalid;
        return rgnInvalid;
    }
    return resolveProfileRequest(parent,
                                 navigation,
                                 &limits->movement.navigation,
                                 profile,
                                 &report->movement.navigation,
                                 movements,
                                 &limits->movement,
                                 &report->movement,
                                 sections,
                                 limits,
                                 report);
}
