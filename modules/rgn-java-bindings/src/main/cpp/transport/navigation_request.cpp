// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"
#include "movement_catalogue.h"
#include <rgn/support/quota_resource.h>

using namespace rgn;
using namespace rgn_java;

uint32_t rgn_java::movementIssue(MovementCatalogueStatus issue) noexcept {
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
RgnStatus rgn_java::readMovementOverrideValue(const RgnMovementOverride& source,
                                              uint64_t maximumKeyBytes,
                                              uint64_t maximumDurations,
                                              MovementOverride& target,
                                              std::size_t& durations) noexcept {
    const auto status = profileKey(source.key, maximumKeyBytes, target.key);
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
        if (generation.durationCount > maximumDurations - durations
            || generation.durationCount > PTRDIFF_MAX / sizeof(double))
            return rgnMemoryLimit;
        durations += generation.durationCount;
        target.generation = MovementGeneration{generation.maximumDistance,
                                               {generation.durations, generation.durationCount}};
    }
    return rgnReady;
}

namespace {
RgnRevision wireRevision(SourceRevision value) noexcept {
    return {value.identity, value.revision};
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
            const auto status = readMovementOverrideValue(input.overrides[i],
                                                          limits.movementKeyBytes,
                                                          limits.movementDurations,
                                                          overrides[i],
                                                          durations);
            if (status != rgnReady)
                return status;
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
                                RgnNavigationSectionReport* sectionReport = nullptr,
                                const RgnSteeringChoice* choice = nullptr,
                                bool useFollowingProgram = false,
                                const RgnSearchKey* strategy = nullptr,
                                const RgnNavigationRepairOverride* repairChoice = nullptr) {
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
        const auto present = requestedSections(*sections, choice, strategy)
                             | (repairChoice ? rgnProfileRequestIncremental : 0);
        if (present & ~parent->allowedRequestSections)
            return finish(rgnRefused);
        if (repairChoice && sections->incremental)
            return finish(rgnInvalid);
        if ((sections->incremental || repairChoice) && !parent->value.repair)
            return finish(rgnUnsupported);
    }
    const auto repairRevision = request->repairRevision.identity || request->repairRevision.revision
                                    ? std::optional{revision(request->repairRevision)}
                                    : std::nullopt;
    if (!parent->value.validRequestRevisions(revision(request->revision), repairRevision))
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
            const auto read = readNavigationSections(*sections,
                                                     *limits,
                                                     parent->orientationFrame,
                                                     changes,
                                                     work,
                                                     choice,
                                                     useFollowingProgram,
                                                     strategy);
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
        std::optional<NavigationRepairRequest> repairRequest;
        if (repairRevision) {
            repairRequest = NavigationRepairRequest{*repairRevision, {}};
            if (repairChoice) {
                std::string_view key;
                if (const auto code =
                        profileKey({repairChoice->strategy.data, repairChoice->strategy.bytes},
                                   limits->maximumStrategyKeyBytes,
                                   key);
                    code != rgnReady)
                    return finishWork(code);
                if (!work.consume(1) || !work.consume(key.size()))
                    return finishWork(rgnWorkLimit);
                repairRequest->settings = NavigationRepairOverride{
                    key, {repairChoice->maximumScratchBytes, repairChoice->maximumChangedStates}};
            } else if (sections && sections->incremental) {
                const auto& value = *sections->incremental;
                repairRequest->settings =
                    NavigationRepairOverride{incrementalStrategyKey(value.strategy),
                                             {value.scratchBytes, value.changedStates}};
            }
        }
        auto resolved = parent->value.request({changes,
                                               revision(request->revision),
                                               repairRequest,
                                               movements ? &movementChanges : nullptr},
                                              resources,
                                              work,
                                              memory);
        if (!resolved.profile) {
            if (movementReport)
                movementReport->movementIssue = movementIssue(resolved.movementIssue);
            return finishWork(resolved.status == ConfigurationStatus::movement
                                  ? catalogueStatus(resolved.movementIssue)
                                  : (resolved.status == ConfigurationStatus::forbiddenOverride
                                         ? rgnRefused
                                         : configurationStatus(resolved.status)));
        }
        auto output = std::unique_ptr<RgnNavigationProfile>(
            new RgnNavigationProfile{.value = std::move(*resolved.profile),
                                     .orientationFrame = parent->orientationFrame,
                                     .allowedRequestSections = parent->allowedRequestSections});
        report->configuration = configurationInfo(output->value.configuration);
        if (output->value.repair) {
            report->hasRepair = 1;
            report->repair = configurationInfo(*output->value.repair);
        }
        if (movementReport) {
            const auto first = movementInfo(output->value.configuration);
            const auto second = output->value.repair ? movementInfo(*output->value.repair)
                                                     : RgnMovementConfigurationReport{};
            movementReport->configuration = first;
            movementReport->repair = second;
            movementReport->tablesResidentBytes = resolved.memory.movementResidentBytes;
            movementReport->tablesPeakBytes = resolved.memory.movementPeakBytes;
        }
        if (sectionReport) {
            sectionReport->configuration = navigationSectionOrigins(output->value.configuration);
            sectionReport->following = followingInfo(output->value.configuration);
            if (output->value.repair) {
                sectionReport->repair = navigationSectionOrigins(*output->value.repair);
                sectionReport->repairFollowing = followingInfo(*output->value.repair);
            }
            sectionReport->followingResidentBytes = resolved.memory.followingResidentBytes;
            sectionReport->followingPeakBytes = resolved.memory.followingPeakBytes;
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
    return rgnNavigationProfileResolveSectionsWithChoice(
        parent, navigation, sections, movements, limits, nullptr, profile, report);
}

RgnStatus rgnNavigationProfileResolveSectionsWithChoice(const RgnNavigationProfile* parent,
                                                        const RgnNavigationRequest* navigation,
                                                        const RgnNavigationSections* sections,
                                                        const RgnMovementRequest* movements,
                                                        const RgnNavigationSectionLimits* limits,
                                                        const RgnSteeringChoice* choice,
                                                        RgnNavigationProfile** profile,
                                                        RgnNavigationSectionReport* report) {
    return rgnNavigationProfileResolveSectionsWithPolicies(
        parent, navigation, sections, movements, limits, choice, 0, profile, report);
}

RgnStatus rgnNavigationProfileResolveSectionsWithPolicies(const RgnNavigationProfile* parent,
                                                          const RgnNavigationRequest* navigation,
                                                          const RgnNavigationSections* sections,
                                                          const RgnMovementRequest* movements,
                                                          const RgnNavigationSectionLimits* limits,
                                                          const RgnSteeringChoice* choice,
                                                          uint32_t useFollowingProgram,
                                                          RgnNavigationProfile** profile,
                                                          RgnNavigationSectionReport* report) {
    return rgnNavigationProfileResolveSectionsWithSearchKey(parent,
                                                            navigation,
                                                            sections,
                                                            movements,
                                                            limits,
                                                            choice,
                                                            useFollowingProgram,
                                                            nullptr,
                                                            profile,
                                                            report);
}
RgnStatus rgnNavigationProfileResolveSectionsWithSearchKey(const RgnNavigationProfile* parent,
                                                           const RgnNavigationRequest* navigation,
                                                           const RgnNavigationSections* sections,
                                                           const RgnMovementRequest* movements,
                                                           const RgnNavigationSectionLimits* limits,
                                                           const RgnSteeringChoice* choice,
                                                           uint32_t useFollowingProgram,
                                                           const RgnSearchKey* strategy,
                                                           RgnNavigationProfile** profile,
                                                           RgnNavigationSectionReport* report) {
    return rgnNavigationProfileResolveSectionsWithStrategies(parent,
                                                             navigation,
                                                             sections,
                                                             movements,
                                                             limits,
                                                             choice,
                                                             useFollowingProgram,
                                                             strategy,
                                                             nullptr,
                                                             profile,
                                                             report);
}
RgnStatus
rgnNavigationProfileResolveSectionsWithStrategies(const RgnNavigationProfile* parent,
                                                  const RgnNavigationRequest* navigation,
                                                  const RgnNavigationSections* sections,
                                                  const RgnMovementRequest* movements,
                                                  const RgnNavigationSectionLimits* limits,
                                                  const RgnSteeringChoice* choice,
                                                  uint32_t useFollowingProgram,
                                                  const RgnSearchKey* strategy,
                                                  const RgnNavigationRepairOverride* repairChoice,
                                                  RgnNavigationProfile** profile,
                                                  RgnNavigationSectionReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!profile || !report)
        return rgnInvalid;
    *profile = nullptr;
    *report = {};
    if (!sections || !limits || useFollowingProgram > 1
        || (useFollowingProgram && !sections->following)) {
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
                                 report,
                                 choice,
                                 useFollowingProgram != 0,
                                 strategy,
                                 repairChoice);
}

RgnStatus rgnNavigationProfileInspectMovements(const RgnNavigationProfile* profile,
                                               RgnMovementConfigurationReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(profile); status != rgnReady)
        return status;
    *output = movementInfo(profile->value.configuration);
    return rgnReady;
}
