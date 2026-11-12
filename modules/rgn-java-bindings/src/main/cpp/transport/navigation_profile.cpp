// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"
#include "movement/model.h"
#include "host_movement.h"
#include "movement_catalogue.h"
#include "steering_program.h"
#include <algorithm>
#include <limits>
#include <rgn/navigation/profile.h>
#include <rgn/support/quota_resource.h>

using namespace rgn;
using namespace rgn_java;

RgnStatus rgn_java::catalogueStatus(MovementCatalogueStatus status) noexcept {
    switch (status) {
        case MovementCatalogueStatus::ready:
            return rgnReady;
        case MovementCatalogueStatus::entryLimit:
        case MovementCatalogueStatus::keyLimit:
        case MovementCatalogueStatus::durationLimit:
        case MovementCatalogueStatus::memoryLimit:
            return rgnMemoryLimit;
        case MovementCatalogueStatus::workLimit:
            return rgnWorkLimit;
        case MovementCatalogueStatus::allocationFailure:
            return rgnAllocationFailure;
        case MovementCatalogueStatus::stale:
            return rgnStale;
        case MovementCatalogueStatus::unsupported:
            return rgnUnsupported;
        default:
            return rgnInvalid;
    }
}

RgnStatus
rgn_java::profileKey(RgnSteeringKey key, uint64_t limit, std::string_view& output) noexcept {
    if (!key.data || !key.bytes)
        return rgnInvalid;
    if (key.bytes > limit || key.bytes > PTRDIFF_MAX)
        return rgnMemoryLimit;
    output = {key.data, key.bytes};
    return rgnReady;
}

namespace {
RgnNavigationProfileInput commonInput(const RgnGroundProfileInput& input) noexcept {
    return {input.profile,        input.catalogue,       input.strategy,
            input.reserved,       input.positionError,   input.velocityError,
            input.timeError,      input.maximumStep,     input.searchStates,
            input.queueEntries,   input.searchBytes,     input.pathBytes,
            input.checkBytes,     input.sequencePhases,  input.sequenceScratchBytes,
            input.sequenceBytes,  input.samplingBytes,   input.work,
            input.inputBytes,     input.movementEntries, input.movementKeyBytes,
            input.catalogueBytes, input.selectionBytes};
}

std::optional<MovementDescription> declaration(const RgnNamedGroundMove& entry) noexcept {
    return movementBuilder(entry.movement, std::nullopt).description();
}

std::optional<MovementDescription> declaration(const RgnNamedNavigationMove& entry) noexcept {
    if (entry.reserved || entry.hasMaximumControlAcceleration > 1)
        return {};
    return movementBuilder(entry.movement,
                           entry.hasMaximumControlAcceleration
                               ? std::optional{entry.maximumControlAcceleration}
                               : std::nullopt)
        .description();
}

std::optional<MovementDescription> declaration(const RgnNamedProfileMove& entry) noexcept {
    if (entry.reserved || entry.poseFromWorld > 1)
        return {};
    auto model = declaration(entry.entry);
    if (model)
        model->poseFromWorld = entry.poseFromWorld != 0;
    return model;
}

const auto& namedMove(const auto& entry) noexcept {
    return entry;
}

const RgnNamedNavigationMove& namedMove(const RgnNamedProfileMove& entry) noexcept {
    return entry.entry;
}
struct ProfilePolicies {
    std::optional<NavigationRoutingDomains> common, profile;
    uint32_t followingProgramLayers{};
    const RgnSearchKey* commonSearch{};
    const RgnSearchKey* profileSearch{};
    const RgnNavigationRepairLayers* repairs{};
    const MovementCatalogue* catalogue{};
    const RgnMovementCatalogueUse* catalogueUse{};
    bool sourceManaged{};
};
struct RepairChoices {
    std::optional<NavigationRepairSettings> common, profile;
};
RgnStatus
readRepairChoices(const RgnNavigationRepairLayers* input, RepairChoices& output, WorkBudget& work) {
    if (!input)
        return rgnReady;
    auto remaining = input->maximumKeyBytes;
    // Two fixed roles, K total characters: O(K) charged standard copies under
    // the aggregate wire cap. Native setup PMR/capture and controls are separate.
    const auto read = [&](const RgnNavigationRepairSelection* row,
                          std::optional<NavigationRepairSettings>& target) {
        if (!row)
            return RgnStatus{rgnReady};
        std::string_view key;
        if (const auto status = profileKey(row->strategy, remaining, key); status != rgnReady)
            return status;
        if (!work.consume(1) || !work.consume(key.size()))
            return RgnStatus{rgnWorkLimit};
        remaining -= key.size();
        target = NavigationRepairSettings{std::string(key),
                                          {row->maximumScratchBytes, row->maximumChangedStates},
                                          revision(row->revision)};
        return RgnStatus{rgnReady};
    };
    if (const auto status = read(input->common, output.common); status != rgnReady)
        return status;
    return read(input->profile, output.profile);
}
static_assert(static_cast<uint32_t>(NavigationRoutingDomains::ground) == rgnRoutingGround);
static_assert(static_cast<uint32_t>(NavigationRoutingDomains::volume) == rgnRoutingVolume);
static_assert(static_cast<uint32_t>(NavigationRoutingDomains::groundAndVolume) == rgnRoutingBoth);

RgnStatus composeProfile(const NavigationConfigurationBuilder& source,
                         const RgnNavigationProfileComposition& input,
                         const RgnNavigationRepairSettings* repair,
                         SourceRevision revision,
                         NavigationResolutionLimits resolution,
                         std::optional<NavigationProfile>& result,
                         WorkBudget& work,
                         QuotaResource& scratch,
                         std::pmr::memory_resource& durable,
                         RgnNavigationCompositionReport& report,
                         const NavigationOverrides* additions,
                         std::optional<NavigationRoutingDomains> domains,
                         const RepairChoices& repairs) {
    const auto& capture = input.capture;
    auto captured = source.capture({capture.maximumKeyBytes,
                                    capture.maximumPasses,
                                    capture.maximumWeights,
                                    capture.maximumMovementItems,
                                    capture.maximumDurations,
                                    capture.maximumBytes},
                                   work,
                                   scratch);
    report.captureWork = captured.statistics.work;
    report.captureKeyBytes = captured.statistics.keyBytes;
    report.capturePasses = captured.statistics.passes;
    report.captureWeights = captured.statistics.weights;
    report.captureMovementItems = captured.statistics.movementItems;
    report.captureDurations = captured.statistics.durations;
    report.captureResidentBytes = captured.statistics.residentBytes;
    report.capturePeakBytes = captured.statistics.peakBytes;
    report.captureQuotaControlBytes = captured.statistics.quotaControlBytes;
    if (!captured.input)
        return configurationStatus(captured.status);
    NavigationProfileBuilder builder(std::move(*captured.input),
                                     revision,
                                     rgn_java::revision(input.effective),
                                     {input.setup.maximumKeyBytes,
                                      input.setup.maximumPasses,
                                      input.setup.maximumBytes,
                                      input.setup.maximumFollowingWeights},
                                     work,
                                     scratch);
    const auto statistics = [&] {
        const auto used = builder.compositionStatistics();
        report.compositionWork = used.work;
        report.keyBytes = used.keyBytes;
        report.passes = used.passes;
        report.compositionResidentBytes = used.residentBytes;
        report.compositionPeakBytes = used.peakBytes;
        report.compositionQuotaControlBytes = used.quotaControlBytes;
        report.followingWeights = used.followingWeights;
    };
    const auto failed = [&](RgnStatus status) {
        statistics();
        return status;
    };
    if (domains)
        builder.routing().domains(*domains);
    if (input.search) {
        const auto& selected = *input.search;
        std::string_view key;
        if (const auto status = profileKey(selected.strategy, input.setup.maximumKeyBytes, key);
            status != rgnReady)
            return failed(status);
        builder.routing().search(
            key, {selected.maximumStates, selected.maximumQueueEntries, selected.maximumBytes});
    }
    if (repairs.common)
        builder.routing().commonRepair(
            repairs.common->strategy, repairs.common->resources, repairs.common->revision);
    if (repairs.profile) {
        builder.routing().repair(
            repairs.profile->strategy, repairs.profile->resources, repairs.profile->revision);
    } else if (input.repair) {
        const auto& selected = *input.repair;
        std::string_view key;
        if (const auto status = profileKey(selected.strategy, input.setup.maximumKeyBytes, key);
            status != rgnReady)
            return failed(status);
        builder.routing().repair(key,
                                 {selected.maximumScratchBytes, selected.maximumChangedStates},
                                 rgn_java::revision(selected.revision));
    } else if (repair) {
        builder.routing().repair(incrementalStrategyKey(repair->strategy),
                                 {repair->searchScratchBytes, repair->changedStates},
                                 rgn_java::revision(repair->revision));
    }
    if (input.smoothing) {
        const auto& selected = *input.smoothing;
        if (!selected.parameters || !selected.passes || !selected.passCount
            || selected.parameters->strategies || selected.parameters->strategyCount)
            return failed(rgnInvalid);
        const auto& parameters = *selected.parameters;
        if (selected.passCount > PTRDIFF_MAX / sizeof(RgnSteeringKey)
            || selected.passCount > parameters.maximumPasses
            || selected.passCount > parameters.maximumConfigurationBytes / sizeof(RgnSteeringKey))
            return failed(rgnMemoryLimit);
        if (!work.consume(selected.passCount))
            return failed(rgnWorkLimit);
        std::optional<SmoothingSettings> values;
        if (const auto status = configureSmoothingParameters(values, parameters);
            status != rgnReady)
            return failed(status);
        auto chain = builder.smoothing(*values);
        auto remaining =
            parameters.maximumConfigurationBytes - selected.passCount * sizeof(RgnSteeringKey);
        // P descriptors, K characters: O(P+K) conversion/setup, no intermediate
        // standard key list. Wire bytes are checked before traversal; the native
        // chain charges/copies each key under its own grant and aggregate PMR.
        // Capture/resolution, callbacks and durable standard publication excluded.
        for (const auto pass : std::span(selected.passes, selected.passCount)) {
            std::string_view key;
            if (const auto status = profileKey(pass, input.setup.maximumKeyBytes, key);
                status != rgnReady)
                return failed(status);
            if (key.size() > remaining)
                return failed(rgnMemoryLimit);
            remaining -= key.size();
            chain.then(key);
        }
    }
    if (additions && additions->steering) {
        auto steering = builder.steering(*additions->steering);
        if (additions->steeringChoice) {
            if (const auto* recipe = std::get_if<SteeringRecipe>(&*additions->steeringChoice))
                steering.recipe(*recipe);
            else
                steering.program(std::get<SteeringProgram>(*additions->steeringChoice));
        }
        if (additions->steeringAvoidance)
            steering.avoidance(*additions->steeringAvoidance);
    }
    if (additions && additions->following) {
        const auto& selected = *additions->following;
        auto parameters = selected.selection;
        parameters.strategy.clear();
        auto chain = builder.following(parameters, selected.maximumPolicyBytes);
        if (selected.useSteeringProgram)
            chain.useSteeringProgram();
        else if (!selected.selection.strategy.empty())
            chain.linear(selected.selection.strategy);
        chain.weights(selected.weights).guideRecovery(selected.selection.maximumRecoveryPhases);
        if (selected.oriented)
            chain.axes(*selected.oriented);
    }
    if (additions && additions->execution) {
        auto parameters = *additions->execution;
        parameters.recovery.reset();
        auto chain = builder.execution(parameters);
        if (additions->execution->recovery)
            chain.recovery(*additions->execution->recovery);
    }
    auto built = builder.build(resolution, work, durable);
    report.movementIssue = movementIssue(built.movementIssue);
    statistics();
    if (!built.profile)
        return built.status == ConfigurationStatus::movement ? catalogueStatus(built.movementIssue)
                                                             : configurationStatus(built.status);
    report.movementResidentBytes = built.memory.movementResidentBytes;
    report.movementPeakBytes = built.memory.movementPeakBytes;
    report.followingResidentBytes = built.memory.followingResidentBytes;
    report.followingPeakBytes = built.memory.followingPeakBytes;
    result = std::move(built.profile);
    return rgnReady;
}

template <class Entry>
RgnStatus resolve(const RgnNavigationProfileInput& input,
                  std::span<const Entry> catalogue,
                  std::span<const RgnSteeringKey> selection,
                  const RgnNavigationOptions* options,
                  const RgnNavigationRepairSettings* repair,
                  const RgnProfileOrientation* orientation,
                  std::optional<NavigationProfile>& result,
                  WorkBudget& work,
                  QuotaResource& scratch,
                  uint32_t allowedRequestSections,
                  MovementRequestPolicy movementPolicy,
                  const RgnNavigationProfileSections* configuration,
                  const RgnNavigationProfileComposition* composition,
                  RgnNavigationCompositionReport* compositionReport,
                  const RgnNavigationProfileAssembly* assembly,
                  std::span<const RgnProfileGravityTransfer> transfers,
                  std::span<const RgnProfileHostMovement> models,
                  ProfilePolicies policies) {
    const auto* additionalSections = assembly ? assembly->additions : nullptr;
    const auto* common = assembly ? assembly->common : nullptr;
    const auto strategy = strategyKey(input.strategy);
    if (strategy.empty()
        && !(common && common->values
             && (common->values->strategy || common->values->incremental || policies.commonSearch)))
        return rgnInvalid;
    const auto repairStrategy =
        repair ? incrementalStrategyKey(repair->strategy) : std::string_view{};
    if (repair
        && (repair->reserved || repairStrategy.empty() || !repair->revision.identity
            || !repair->revision.revision || revision(repair->revision) == revision(input.profile)))
        return rgnInvalid;
    RepairChoices repairChoices;
    if (const auto status = readRepairChoices(policies.repairs, repairChoices, work);
        status != rgnReady)
        return status;
    // C catalogue entries, S selected keys, T transfers, M hosted rows:
    // O(C + S + T + M) conversion work and O(C + S) scratch. Walk both
    // ordered tables once. Share hosted models and borrow keys and durations
    // until the catalogue owns its generation data.
    if (!work.consume(catalogue.size()) || !work.consume(selection.size())
        || !work.consume(transfers.size()) || !work.consume(models.size()))
        return rgnWorkLimit;
    std::pmr::vector<MovementCatalogueInput> entries(&scratch);
    entries.reserve(catalogue.size());
    for (const auto& entry : catalogue) {
        const auto& fields = namedMove(entry);
        std::string_view key;
        if (const auto status = profileKey(fields.key, input.movementKeyBytes, key);
            status != rgnReady)
            return status;
        if (!models.empty() && models.front().catalogueIndex == entries.size()) {
            const auto& hosted = models.front();
            if (!hosted.model
                || (!transfers.empty() && transfers.front().catalogueIndex == entries.size()))
                return rgnInvalid;
            if (hosted.model->owner != std::this_thread::get_id())
                return rgnWrongThread;
            entries.push_back({key,
                               hosted.model->model->revision(),
                               hosted.model->model,
                               {hosted.generationDistance, {&hosted.duration, 1}}});
            models = models.subspan(1);
            continue;
        }
        auto model = declaration(entry);
        if (!model)
            return rgnInvalid;
        if (!transfers.empty() && transfers.front().catalogueIndex == entries.size()) {
            const auto& transfer = transfers.front();
            const auto interval = [](RgnVelocityInterval value) {
                return MovementInterval{value.minimum, value.maximum};
            };
            model->velocityTransfer = GravityTransfer{interval(transfer.departureVelocity),
                                                      interval(transfer.arrivalVelocity),
                                                      interval(transfer.initialChange),
                                                      interval(transfer.terminalChange)};
            transfers = transfers.subspan(1);
        }
        entries.push_back({key,
                           revision(fields.movement.model),
                           *model,
                           {fields.movement.generationDistance, {&fields.movement.duration, 1}}});
    }
    if (!transfers.empty() || !models.empty())
        return rgnInvalid;
    std::pmr::vector<std::string_view> keys(&scratch);
    keys.resize(selection.size());
    for (std::size_t index = 0; index < selection.size(); ++index) {
        const auto status = profileKey(selection[index], input.movementKeyBytes, keys[index]);
        if (status != rgnReady)
            return status;
    }

    auto& memory = *std::pmr::new_delete_resource();
    MovementCatalogueLimits limits{input.movementEntries,
                                   input.movementKeyBytes,
                                   policies.catalogueUse
                                       ? policies.catalogueUse->maximumSelectedDurations
                                       : input.movementEntries,
                                   input.catalogueBytes};
    MovementCatalogueBuild available{MovementCatalogueStatus::ready, {}, {}};
    if (policies.catalogue) {
        if (policies.catalogue->revision() != revision(input.catalogue))
            return rgnStale;
        available.catalogue = *policies.catalogue;
    } else if (!policies.sourceManaged) {
        available = MovementCatalogueBuilder().entries(entries).build(
            revision(input.catalogue), limits, work, memory);
    }
    if (!policies.sourceManaged && !available.catalogue) {
        if (compositionReport)
            compositionReport->movementIssue = movementIssue(available.status);
        return catalogueStatus(available.status);
    }

    NavigationSettings values{
        std::string(strategy),
        {input.searchStates, input.queueEntries, input.searchBytes},
        {input.checkBytes, input.positionError, input.velocityError},
        {input.sequencePhases, input.sequenceScratchBytes, input.sequenceBytes},
        {input.positionError,
         input.velocityError,
         input.timeError,
         input.maximumStep,
         input.samplingBytes},
        input.pathBytes};
    if (policies.common)
        values.routingDomains = *policies.common;
    if (const auto status = configureProfileOptions(
            values,
            options,
            orientation ? &orientation->axes : nullptr,
            orientation ? orientation->avoidance : nullptr,
            orientation ? orientation->frame : RgnRevision{},
            work,
            common && common->values ? requestedSections(*common->values, assembly->commonChoice)
                                     : 0);
        status != rgnReady)
        return status;
    if (common || (assembly && assembly->commonChoice)) {
        if (common && !common->values)
            return rgnInvalid;
        const RgnNavigationSections empty{};
        const auto& sections = common ? *common->values : empty;
        if (sections.strategy && sections.incremental)
            return rgnInvalid;
        NavigationOverrides converted;
        RgnNavigationResolutionLimits sectionLimits{};
        sectionLimits.maximumStrategyKeyBytes =
            common ? common->maximumKeyBytes : composition->maximumStrategyKeyBytes;
        sectionLimits.followingCandidates = common ? common->maximumFollowingCandidates : 0;
        if (const auto status = readNavigationSections(
                sections,
                sectionLimits,
                orientation ? revision(orientation->frame) : SourceRevision{},
                converted,
                work,
                assembly->commonChoice,
                policies.followingProgramLayers & rgnFollowingProgramCommon,
                policies.commonSearch);
            status != rgnReady)
            return status;
        // Fixed typed common blocks: O(1) assembly over the shared decoder.
        // Key/pass/weight copies retain their charged O(K+P+W) capture costs;
        // standard value allocations, choices and model/host costs are separate.
        // This constructs ONE common value, never a profile-origin override.
        if (converted.strategy)
            values.strategy = std::move(*converted.strategy);
        if (converted.checks)
            values.checks = *converted.checks;
        if (converted.sequence)
            values.sequence = *converted.sequence;
        if (converted.execution)
            values.execution = *converted.execution;
        if (converted.steering)
            values.steering = std::move(converted.steering);
        if (converted.smoothing)
            values.smoothing = std::move(converted.smoothing);
        if (converted.following)
            values.following = std::move(converted.following);
        if (converted.steeringAvoidance)
            values.steeringAvoidance = converted.steeringAvoidance;
        if (converted.steeringChoice)
            values.steeringChoice = std::move(converted.steeringChoice);
        if (sections.incremental) {
            const auto& incremental = *sections.incremental;
            const auto key = incrementalStrategyKey(incremental.strategy);
            if (!work.consume(key.size()))
                return rgnWorkLimit;
            values.strategy = std::string(key);
            values.incremental =
                NavigationIncrementalResources{incremental.scratchBytes, incremental.changedStates};
        }
        if (common && (sections.strategy || sections.incremental)
            && values.strategy.size() > common->maximumKeyBytes)
            return rgnMemoryLimit;
    }
    auto maximumKeyBytes = std::max(values.strategy.size(), repairStrategy.size());
    if (values.smoothing) {
        for (const auto& key : values.smoothing->strategies())
            maximumKeyBytes = std::max(maximumKeyBytes, key.size());
    }
    const auto* following = options ? options->following : nullptr;
    if (following)
        maximumKeyBytes = std::max(maximumKeyBytes, std::size_t{following->maximumKeyBytes});
    NavigationOverrides profileValues;
    const auto* profileChoice = assembly ? assembly->profileChoice : nullptr;
    if (configuration || profileChoice) {
        if (configuration && !configuration->values)
            return rgnInvalid;
        const RgnNavigationSections empty{};
        const auto& sections = configuration ? *configuration->values : empty;
        if (sections.incremental)
            return rgnUnsupported; // Repair owns its strategy/revision and separate snapshot.
        RgnNavigationResolutionLimits sectionLimits{};
        sectionLimits.maximumStrategyKeyBytes =
            configuration ? configuration->maximumKeyBytes : composition->maximumStrategyKeyBytes;
        sectionLimits.followingCandidates =
            configuration ? configuration->maximumFollowingCandidates : 0;
        const auto status =
            readNavigationSections(sections,
                                   sectionLimits,
                                   orientation ? revision(orientation->frame) : SourceRevision{},
                                   profileValues,
                                   work,
                                   profileChoice,
                                   policies.followingProgramLayers & rgnFollowingProgramProfile,
                                   policies.profileSearch);
        if (status != rgnReady)
            return status;
        maximumKeyBytes = sectionLimits.maximumStrategyKeyBytes;
    }
    NavigationOverrides additions;
    const auto* compositionChoice = assembly ? assembly->compositionChoice : nullptr;
    if (additionalSections || compositionChoice) {
        // Three fixed roles: O(1) conversion/stack, no copied recipe key payload.
        // The shared reader charges present descriptors; the native subchain
        // charges its mutations separately under the same enclosing grant.
        // Standard controls, refcount and upstream retirement are separate.
        if (!composition)
            return rgnInvalid;
        constexpr uint32_t supported = rgnProfileRequestSteering | rgnProfileRequestSteeringRecipe
                                       | rgnProfileRequestSteeringAvoidance
                                       | rgnProfileRequestFollowing | rgnProfileRequestExecution;
        const RgnNavigationSections empty{};
        const auto& sections = additionalSections ? *additionalSections : empty;
        const auto present = requestedSections(sections, compositionChoice);
        if (present & ~supported)
            return rgnUnsupported;
        if ((present & (rgnProfileRequestSteeringRecipe | rgnProfileRequestSteeringAvoidance))
            && !sections.steering)
            return rgnInvalid;
        RgnNavigationResolutionLimits sectionLimits{};
        sectionLimits.maximumStrategyKeyBytes = composition->maximumStrategyKeyBytes;
        sectionLimits.followingCandidates =
            sections.following ? sections.following->maximumCandidates : 0;
        if (const auto status = readNavigationSections(
                sections,
                sectionLimits,
                orientation ? revision(orientation->frame) : SourceRevision{},
                additions,
                work,
                compositionChoice,
                policies.followingProgramLayers & rgnFollowingProgramComposition);
            status != rgnReady)
            return status;
    }
    if (composition)
        maximumKeyBytes = composition->maximumStrategyKeyBytes;
    limits.maximumBytes = input.selectionBytes;
    const auto profileRevision = revision(input.profile);
    auto followingCandidates = configuration ? configuration->maximumFollowingCandidates
                                             : (following ? following->maximumCandidates : 0);
    auto followingBytes = configuration ? configuration->maximumFollowingBytes
                                        : (following ? following->maximumConfigurationBytes : 0);
    if (assembly) {
        followingCandidates = assembly->maximumFollowingCandidates;
        followingBytes = assembly->maximumFollowingBytes;
        // Fixed layer precedence selects only the publication cap; the native
        // resolver still validates ALL supplied layers under the global grant.
        // O(1) time/stack, no maxima inferred and no work/memory grant growth.
        if (additions.following)
            followingBytes =
                std::min(followingBytes, uint64_t{additions.following->maximumPolicyBytes});
        else if (configuration && configuration->values->following)
            followingBytes = std::min(followingBytes, configuration->maximumFollowingBytes);
        else if (common && common->values->following)
            followingBytes = std::min(followingBytes, common->maximumFollowingBytes);
        else if (following)
            followingBytes = std::min(followingBytes, following->maximumConfigurationBytes);
    }
    if (!composition && policies.repairs && (repairChoices.common || repairChoices.profile))
        maximumKeyBytes = std::max(maximumKeyBytes, std::size_t{policies.repairs->maximumKeyBytes});
    const NavigationResolutionLimits resolution{
        maximumKeyBytes, limits, followingCandidates, followingBytes};
    const bool hasRepair = repair || (composition && composition->repair) || repairChoices.common
                           || repairChoices.profile;
    std::pmr::vector<MovementOverride> overrides(&scratch);
    if (policies.catalogueUse) {
        const auto& use = *policies.catalogueUse;
        if (!work.consume(use.overrideCount))
            return rgnWorkLimit;
        overrides.resize(use.overrideCount);
        std::size_t durations{};
        for (std::size_t index = 0; index < overrides.size(); ++index) {
            const auto& source = use.overrides[index];
            if (const auto status = readMovementOverrideValue(source.values,
                                                              input.movementKeyBytes,
                                                              use.maximumSelectedDurations,
                                                              overrides[index],
                                                              durations);
                status != rgnReady)
                return status;
            if (source.definition) {
                MovementDefinitionOverride value{};
                if (const auto status = readMovementDefinition(*source.definition, value);
                    status != rgnReady)
                    return status;
                overrides[index].definition = std::move(value);
            }
        }
    }
    auto builder =
        NavigationConfigurationBuilder()
            .common(values, composition ? revision(composition->common) : profileRevision)
            .requestPolicy(
                {.strategy = hasRepair || (allowedRequestSections & rgnProfileRequestStrategy),
                 .search = (allowedRequestSections & rgnProfileRequestSearch) != 0,
                 .checks = (allowedRequestSections & rgnProfileRequestChecks) != 0,
                 .sequence = (allowedRequestSections & rgnProfileRequestSequence) != 0,
                 .execution = (allowedRequestSections & rgnProfileRequestExecution) != 0,
                 .path = (allowedRequestSections & rgnProfileRequestPath) != 0,
                 .incremental = hasRepair,
                 .steering = (allowedRequestSections & rgnProfileRequestSteering) != 0,
                 .smoothing = (allowedRequestSections & rgnProfileRequestSmoothing) != 0,
                 .following = (allowedRequestSections & rgnProfileRequestFollowing) != 0,
                 .steeringAvoidance =
                     (allowedRequestSections & rgnProfileRequestSteeringAvoidance) != 0,
                 .steeringChoice =
                     (allowedRequestSections & rgnProfileRequestSteeringRecipe) != 0});
    // Source-managed profiles deliberately have NO movement selection, including
    // an empty one. Preserve advanced-source validation; never strip a snapshot.
    if (!policies.sourceManaged)
        builder.movements(*available.catalogue, keys, profileRevision, overrides)
            .movementRequestPolicy(movementPolicy);
    if (!composition && policies.profile)
        profileValues.routingDomains = policies.profile;
    if (configuration || profileChoice || profileValues.routingDomains)
        builder.profile(profileValues, profileRevision);
    if (composition)
        return composeProfile(builder,
                              *composition,
                              repair,
                              profileRevision,
                              resolution,
                              result,
                              work,
                              scratch,
                              memory,
                              *compositionReport,
                              additionalSections ? &additions : nullptr,
                              policies.profile,
                              repairChoices);
    auto resolved = builder.resolve(profileRevision, resolution, work, memory);
    if (!resolved.configuration)
        return resolved.status == ConfigurationStatus::movement
                   ? catalogueStatus(resolved.movementIssue)
                   : configurationStatus(resolved.status);
    NavigationProfileBuilder profileBuilder;
    profileBuilder.configuration(std::move(*resolved.configuration));
    if (repairChoices.common)
        profileBuilder.commonRepair(*repairChoices.common);
    if (repairChoices.profile)
        profileBuilder.repair(*repairChoices.profile);
    else if (repair)
        profileBuilder.repair({std::string(repairStrategy),
                               {repair->searchScratchBytes, repair->changedStates},
                               revision(repair->revision)});
    auto built = profileBuilder.build(resolution, work, memory);
    if (!built.profile)
        return built.status == ConfigurationStatus::movement ? catalogueStatus(built.movementIssue)
                                                             : configurationStatus(built.status);
    result = std::move(built.profile);
    return rgnReady;
}
template <class Entry, class Handle, class Factory>
RgnStatus createProfile(const RgnNavigationProfileInput* input,
                        const Entry* catalogue,
                        uint64_t catalogueCount,
                        const RgnSteeringKey* selection,
                        uint64_t selectionCount,
                        const RgnNavigationOptions* options,
                        Handle** profile,
                        uint64_t* workUsed,
                        Factory publish,
                        const RgnNavigationRepairSettings* repair = nullptr,
                        const RgnProfileOrientation* orientation = nullptr,
                        uint32_t allowedRequestSections = 0,
                        MovementRequestPolicy movementPolicy = {},
                        const RgnNavigationProfileSections* profileSections = nullptr,
                        const RgnNavigationProfileComposition* composition = nullptr,
                        RgnNavigationCompositionReport* compositionReport = nullptr,
                        const RgnNavigationProfileAssembly* assembly = nullptr,
                        std::span<const RgnProfileGravityTransfer> transfers = {},
                        std::span<const RgnProfileHostMovement> models = {},
                        ProfilePolicies policies = {}) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!profile || !workUsed)
        return rgnInvalid;
    *profile = nullptr;
    *workUsed = 0;
    if (!input || input->reserved || !input->profile.identity || !input->profile.revision
        || (!policies.sourceManaged
            && (!input->catalogue.identity || !input->catalogue.revision
                || (!policies.catalogue && (!catalogue || !catalogueCount || !selectionCount))))
        || (policies.sourceManaged
            && (input->catalogue.identity || input->catalogue.revision || catalogue
                || catalogueCount || selection || selectionCount || policies.catalogue
                || policies.catalogueUse || !transfers.empty() || !models.empty()
                || movementPolicy.selection || movementPolicy.objective
                || movementPolicy.generation))
        || (selectionCount && !selection))
        return rgnInvalid;
    if (catalogueCount > input->movementEntries || selectionCount > input->movementEntries
        || catalogueCount > PTRDIFF_MAX / sizeof(Entry)
        || selectionCount > PTRDIFF_MAX / sizeof(RgnSteeringKey))
        return rgnMemoryLimit;
    if (policies.catalogueUse
        && (policies.catalogueUse->overrideCount > input->movementEntries
            || policies.catalogueUse->overrideCount > PTRDIFF_MAX / sizeof(MovementOverride)))
        return rgnMemoryLimit;
    if (transfers.size_bytes() > input->inputBytes
        || models.size_bytes() > input->inputBytes - transfers.size_bytes())
        return rgnMemoryLimit;
    const CallGuard call;
    auto& memory = *std::pmr::new_delete_resource();
    QuotaResource scratch(input->inputBytes - transfers.size_bytes() - models.size_bytes(), memory);
    WorkBudget work(input->work);
    RgnStatus status;
    try {
        std::optional<NavigationProfile> configuration;
        status = resolve(*input,
                         std::span<const Entry>{catalogue, catalogueCount},
                         {selection, selectionCount},
                         options,
                         repair,
                         orientation,
                         configuration,
                         work,
                         scratch,
                         allowedRequestSections,
                         movementPolicy,
                         profileSections,
                         composition,
                         compositionReport,
                         assembly,
                         transfers,
                         models,
                         policies);
        if (status == rgnReady)
            *profile = publish(std::move(*configuration));
    } catch (const std::bad_alloc&) {
        status = scratch.exhausted() ? rgnMemoryLimit : rgnAllocationFailure;
    } catch (...) {
        status = rgnNativeFailure;
    }
    *workUsed = work.used();
    // Nested capture/setup quotas see upstream exhaustion as allocation failure.
    // The enclosing conversion quota owns that limit and classifies it here.
    if (status != rgnReady && scratch.exhausted())
        status = rgnMemoryLimit;
    if (compositionReport)
        compositionReport->conversionPeakBytes = scratch.peak();
    return status;
}
bool validProfileOptions(const RgnNavigationProfileOptions* options,
                         const RgnMovementRequestPolicy* policy) noexcept {
    return options && !options->reserved
           && (!policy
               || (!policy->reserved && policy->selection <= 1 && policy->objective <= 1
                   && policy->generation <= 1))
           && !(options->allowedRequestSections & ~rgnProfileRequestAll);
}
} // namespace

RgnStatus rgn_java::access(const RgnNavigationProfile* profile) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!profile)
        return rgnInvalid;
    return profile->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}

RgnStatus
rgn_java::refuseProfileOpen(RgnStatus status, RgnPlan** handle, RgnPlanReport* report) noexcept {
    if (handle)
        *handle = nullptr;
    if (report) {
        *report = {};
        report->status = status;
    }
    return status;
}

RgnStatus
rgn_java::refuseSessionOpen(RgnStatus status, RgnPlan** handle, RgnSessionReport* report) noexcept {
    if (report)
        *report = {};
    return refuseProfileOpen(status, handle, report ? &report->plan : nullptr);
}

RgnStatus rgn_java::profileFollowingStatus(const RgnNavigationProfile& profile,
                                           const RgnOrientedFollowingHost* host) noexcept {
    if (!profile.orientationFrame.identity)
        return host ? rgnInvalid : rgnReady;
    if (!host)
        return rgnUnsupported;
    if (!validFollowingHost(*host))
        return rgnInvalid;
    return revision(host->frame) == profile.orientationFrame ? rgnReady : rgnStale;
}

RgnStatus rgnNavigationProfileCreate(const RgnNavigationProfileInput* input,
                                     const RgnNamedNavigationMove* catalogue,
                                     uint64_t catalogueCount,
                                     const RgnSteeringKey* selection,
                                     uint64_t selectionCount,
                                     const RgnNavigationOptions* options,
                                     RgnNavigationProfile** profile,
                                     uint64_t* workUsed) {
    return rgnNavigationProfileCreateWithRepair(input,
                                                catalogue,
                                                catalogueCount,
                                                selection,
                                                selectionCount,
                                                options,
                                                nullptr,
                                                profile,
                                                workUsed);
}

RgnStatus rgnNavigationProfileCreateWithRepair(const RgnNavigationProfileInput* input,
                                               const RgnNamedNavigationMove* catalogue,
                                               uint64_t catalogueCount,
                                               const RgnSteeringKey* selection,
                                               uint64_t selectionCount,
                                               const RgnNavigationOptions* options,
                                               const RgnNavigationRepairSettings* repair,
                                               RgnNavigationProfile** profile,
                                               uint64_t* workUsed) {
    return createProfile(
        input,
        catalogue,
        catalogueCount,
        selection,
        selectionCount,
        options,
        profile,
        workUsed,
        [](NavigationProfile value) { return new RgnNavigationProfile{.value = std::move(value)}; },
        repair);
}

RgnStatus rgnGroundProfileCreate(const RgnGroundProfileInput* input,
                                 const RgnNamedGroundMove* catalogue,
                                 uint64_t catalogueCount,
                                 const RgnSteeringKey* selection,
                                 uint64_t selectionCount,
                                 const RgnNavigationOptions* options,
                                 RgnGroundProfile** profile,
                                 uint64_t* workUsed) {
    const auto common = input ? commonInput(*input) : RgnNavigationProfileInput{};
    const bool valid =
        input && validProfileGroundSpacing(input->edgeSpacing, input->projectionDistance);
    return createProfile(valid ? &common : nullptr,
                         catalogue,
                         catalogueCount,
                         selection,
                         selectionCount,
                         options,
                         profile,
                         workUsed,
                         [input](NavigationProfile value) {
                             return new RgnGroundProfile{{input->edgeSpacing,
                                                          input->projectionDistance,
                                                          input->sourceStates,
                                                          input->sourceBytes},
                                                         {.value = std::move(value)}};
                         });
}

RgnStatus rgnNavigationProfileCreateWithOrientation(const RgnNavigationProfileInput* input,
                                                    const RgnNamedProfileMove* catalogue,
                                                    uint64_t catalogueCount,
                                                    const RgnSteeringKey* selection,
                                                    uint64_t selectionCount,
                                                    const RgnNavigationOptions* options,
                                                    const RgnNavigationRepairSettings* repair,
                                                    const RgnProfileOrientation* orientation,
                                                    RgnNavigationProfile** profile,
                                                    uint64_t* workUsed) {
    return createProfile(
        orientation ? input : nullptr,
        catalogue,
        catalogueCount,
        selection,
        selectionCount,
        options,
        profile,
        workUsed,
        [orientation](NavigationProfile value) {
            return new RgnNavigationProfile{.value = std::move(value),
                                            .orientationFrame = revision(orientation->frame)};
        },
        repair,
        orientation);
}

RgnStatus rgnGroundProfileDestroy(RgnGroundProfile* profile) {
    const auto status = access(profile ? &profile->resolved : nullptr);
    if (status != rgnReady)
        return status;
    delete profile;
    return rgnReady;
}

RgnStatus rgnNavigationProfileDestroy(RgnNavigationProfile* profile) {
    const auto status = access(profile);
    if (status != rgnReady)
        return status;
    delete profile;
    return rgnReady;
}

RgnStatus rgnNavigationProfileCreateConfigured(const RgnNavigationProfileInput* input,
                                               const RgnNamedProfileMove* catalogue,
                                               uint64_t catalogueCount,
                                               const RgnSteeringKey* selection,
                                               uint64_t selectionCount,
                                               const RgnNavigationProfileOptions* options,
                                               RgnNavigationProfile** profile,
                                               uint64_t* workUsed) {
    return rgnNavigationProfileCreateWithMovementPolicy(input,
                                                        catalogue,
                                                        catalogueCount,
                                                        selection,
                                                        selectionCount,
                                                        options,
                                                        nullptr,
                                                        profile,
                                                        workUsed);
}

RgnStatus rgnNavigationProfileCreateWithMovementPolicy(const RgnNavigationProfileInput* input,
                                                       const RgnNamedProfileMove* catalogue,
                                                       uint64_t catalogueCount,
                                                       const RgnSteeringKey* selection,
                                                       uint64_t selectionCount,
                                                       const RgnNavigationProfileOptions* options,
                                                       const RgnMovementRequestPolicy* policy,
                                                       RgnNavigationProfile** profile,
                                                       uint64_t* workUsed) {
    const bool valid = validProfileOptions(options, policy);
    return createProfile(
        valid ? input : nullptr,
        catalogue,
        catalogueCount,
        selection,
        selectionCount,
        valid ? options->navigation : nullptr,
        profile,
        workUsed,
        [options](NavigationProfile value) {
            return new RgnNavigationProfile{
                .value = std::move(value),
                .orientationFrame =
                    options->orientation ? revision(options->orientation->frame) : SourceRevision{},
                .allowedRequestSections = options->allowedRequestSections};
        },
        valid ? options->repair : nullptr,
        valid ? options->orientation : nullptr,
        valid ? options->allowedRequestSections : 0,
        policy ? MovementRequestPolicy{policy->selection != 0,
                                       policy->objective != 0,
                                       policy->generation != 0}
               : MovementRequestPolicy{},
        valid ? options->configuration : nullptr);
}

RgnStatus rgnNavigationProfileAssemble(const RgnNavigationProfileAssembly* assembly,
                                       RgnNavigationProfile** profile,
                                       RgnNavigationCompositionReport* report) {
    return rgnNavigationProfileAssembleWithGravityTransfers(assembly, nullptr, 0, profile, report);
}

RgnStatus
rgnNavigationProfileAssembleWithGravityTransfers(const RgnNavigationProfileAssembly* assembly,
                                                 const RgnProfileGravityTransfer* transfers,
                                                 uint64_t transferCount,
                                                 RgnNavigationProfile** profile,
                                                 RgnNavigationCompositionReport* report) {
    const RgnProfileMovementExtensions extensions{transfers, nullptr, transferCount, 0};
    return rgnNavigationProfileAssembleWithMovementModels(assembly, &extensions, profile, report);
}

RgnStatus
rgnNavigationProfileAssembleWithMovementModels(const RgnNavigationProfileAssembly* assembly,
                                               const RgnProfileMovementExtensions* extensions,
                                               RgnNavigationProfile** profile,
                                               RgnNavigationCompositionReport* report) {
    return rgnNavigationProfileAssembleWithRoutingDomains(
        assembly, extensions, 0, 0, profile, report);
}

RgnStatus
rgnNavigationProfileAssembleWithRoutingDomains(const RgnNavigationProfileAssembly* assembly,
                                               const RgnProfileMovementExtensions* extensions,
                                               uint32_t commonDomains,
                                               uint32_t profileDomains,
                                               RgnNavigationProfile** profile,
                                               RgnNavigationCompositionReport* report) {
    const RgnNavigationProfilePolicies policies{commonDomains, profileDomains, 0, 0};
    return rgnNavigationProfileAssembleWithPolicies(
        assembly, extensions, &policies, profile, report);
}

RgnStatus
rgnNavigationProfileAssembleWithPolicies(const RgnNavigationProfileAssembly* assembly,
                                         const RgnProfileMovementExtensions* extensions,
                                         const RgnNavigationProfilePolicies* inputPolicies,
                                         RgnNavigationProfile** profile,
                                         RgnNavigationCompositionReport* report) {
    return rgnNavigationProfileAssembleWithSearchKeys(
        assembly, extensions, inputPolicies, nullptr, profile, report);
}
RgnStatus
rgnNavigationProfileAssembleWithSearchKeys(const RgnNavigationProfileAssembly* assembly,
                                           const RgnProfileMovementExtensions* extensions,
                                           const RgnNavigationProfilePolicies* inputPolicies,
                                           const RgnNavigationProfileSearchKeys* searchKeys,
                                           RgnNavigationProfile** profile,
                                           RgnNavigationCompositionReport* report) {
    return rgnNavigationProfileAssembleWithRepairLayers(
        assembly, extensions, inputPolicies, searchKeys, nullptr, profile, report);
}
RgnStatus
rgnNavigationProfileAssembleWithRepairLayers(const RgnNavigationProfileAssembly* assembly,
                                             const RgnProfileMovementExtensions* extensions,
                                             const RgnNavigationProfilePolicies* inputPolicies,
                                             const RgnNavigationProfileSearchKeys* searchKeys,
                                             const RgnNavigationRepairLayers* repairs,
                                             RgnNavigationProfile** profile,
                                             RgnNavigationCompositionReport* report) {
    return rgnNavigationProfileAssembleWithCatalogue(
        assembly, extensions, inputPolicies, searchKeys, repairs, nullptr, profile, report);
}
namespace {
RgnStatus assembleProfile(const RgnNavigationProfileAssembly* assembly,
                          const RgnProfileMovementExtensions* extensions,
                          const RgnNavigationProfilePolicies* inputPolicies,
                          const RgnNavigationProfileSearchKeys* searchKeys,
                          const RgnNavigationRepairLayers* repairs,
                          const RgnMovementCatalogueUse* availability,
                          RgnNavigationProfile** profile,
                          RgnNavigationCompositionReport* report,
                          bool sourceManaged) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!report) {
        if (profile)
            *profile = nullptr;
        return rgnInvalid;
    }
    *report = {};
    const RgnNavigationProfilePolicies defaults{};
    const auto& selected = inputPolicies ? *inputPolicies : defaults;
    constexpr uint32_t programLayers =
        rgnFollowingProgramCommon | rgnFollowingProgramProfile | rgnFollowingProgramComposition;
    if (!assembly || selected.commonDomains > rgnRoutingBoth
        || selected.profileDomains > rgnRoutingBoth || selected.reserved
        || (selected.followingProgramLayers & ~programLayers)) {
        if (profile)
            *profile = nullptr;
        return report->status = rgnInvalid;
    }
    const RgnProfileMovementExtensions empty{};
    const auto& rows = extensions ? *extensions : empty;
    if ((rows.transferCount && !rows.transfers) || (rows.modelCount && !rows.models)
        || rows.transferCount > assembly->catalogueCount
        || rows.modelCount > assembly->catalogueCount - rows.transferCount) {
        if (profile)
            *profile = nullptr;
        return report->status = rgnInvalid;
    }
    if (rows.transferCount > PTRDIFF_MAX / sizeof(RgnProfileGravityTransfer)
        || rows.modelCount > PTRDIFF_MAX / sizeof(RgnProfileHostMovement)) {
        if (profile)
            *profile = nullptr;
        return report->status = rgnMemoryLimit;
    }
    if (availability) {
        const auto invalid = [&](RgnStatus status) {
            if (profile)
                *profile = nullptr;
            return report->status = status;
        };
        if (!availability->catalogue || assembly->catalogue || assembly->catalogueCount
            || rows.transferCount || rows.modelCount
            || (availability->overrideCount && !availability->overrides))
            return invalid(rgnInvalid);
        if (const auto status = access(availability->catalogue); status != rgnReady)
            return invalid(status);
    }
    const auto* options = assembly->options;
    const auto* policy = assembly->policy;
    const auto* composition = assembly->composition;
    const auto hasFollowing = [](const RgnNavigationProfileSections* section) {
        return section && section->values && section->values->following;
    };
    const auto layers = selected.followingProgramLayers;
    const bool valid =
        validProfileOptions(options, policy)
        && (!searchKeys
            || ((!searchKeys->common || (assembly->common && assembly->common->values))
                && (!searchKeys->profile
                    || (options->configuration && options->configuration->values))))
        && !(options->repair && composition && composition->repair)
        && !(repairs && repairs->profile
             && (options->repair || (composition && composition->repair)))
        && (composition
            || (!assembly->common && !assembly->commonChoice && !assembly->additions
                && !assembly->compositionChoice))
        && (!assembly->profileChoice || options->configuration || composition)
        && (!(layers & rgnFollowingProgramCommon) || hasFollowing(assembly->common))
        && (!(layers & rgnFollowingProgramProfile) || hasFollowing(options->configuration))
        && (!(layers & rgnFollowingProgramComposition)
            || (assembly->additions && assembly->additions->following));
    uint64_t work{};
    const ProfilePolicies policies{
        selected.commonDomains
            ? std::optional{static_cast<NavigationRoutingDomains>(selected.commonDomains)}
            : std::nullopt,
        selected.profileDomains
            ? std::optional{static_cast<NavigationRoutingDomains>(selected.profileDomains)}
            : std::nullopt,
        layers,
        searchKeys ? searchKeys->common : nullptr,
        searchKeys ? searchKeys->profile : nullptr,
        repairs,
        availability ? &availability->catalogue->value : nullptr,
        availability,
        sourceManaged};
    const auto status = createProfile(
        valid ? assembly->input : nullptr,
        assembly->catalogue,
        assembly->catalogueCount,
        assembly->selection,
        assembly->selectionCount,
        valid ? options->navigation : nullptr,
        profile,
        &work,
        [options](NavigationProfile value) {
            return new RgnNavigationProfile{
                .value = std::move(value),
                .orientationFrame =
                    options->orientation ? revision(options->orientation->frame) : SourceRevision{},
                .allowedRequestSections = options->allowedRequestSections};
        },
        valid ? options->repair : nullptr,
        valid ? options->orientation : nullptr,
        valid ? options->allowedRequestSections : 0,
        valid && policy ? MovementRequestPolicy{policy->selection != 0,
                                                policy->objective != 0,
                                                policy->generation != 0}
                        : MovementRequestPolicy{},
        valid ? options->configuration : nullptr,
        valid ? composition : nullptr,
        report,
        valid ? assembly : nullptr,
        {rows.transfers, rows.transferCount},
        {rows.models, rows.modelCount},
        policies);
    report->work = work;
    return report->status = status;
}

} // namespace
RgnStatus rgnNavigationProfileAssembleWithCatalogue(const RgnNavigationProfileAssembly* assembly,
                                                    const RgnProfileMovementExtensions* extensions,
                                                    const RgnNavigationProfilePolicies* policies,
                                                    const RgnNavigationProfileSearchKeys* keys,
                                                    const RgnNavigationRepairLayers* repairs,
                                                    const RgnMovementCatalogueUse* catalogue,
                                                    RgnNavigationProfile** profile,
                                                    RgnNavigationCompositionReport* report) {
    return assembleProfile(
        assembly, extensions, policies, keys, repairs, catalogue, profile, report, false);
}
RgnStatus rgnNavigationProfileAssembleForSource(const RgnNavigationProfileAssembly* assembly,
                                                const RgnNavigationProfilePolicies* policies,
                                                const RgnNavigationProfileSearchKeys* keys,
                                                const RgnNavigationRepairLayers* repairs,
                                                RgnNavigationProfile** profile,
                                                RgnNavigationCompositionReport* report) {
    return assembleProfile(
        assembly, nullptr, policies, keys, repairs, nullptr, profile, report, true);
}

RgnStatus rgnNavigationProfileRoutingDomains(const RgnNavigationProfile* profile,
                                             uint32_t* domains) {
    if (const auto status = access(profile); status != rgnReady)
        return status;
    if (!domains)
        return rgnInvalid;
    *domains = static_cast<uint32_t>(profile->value.configuration.values().routingDomains);
    return rgnReady;
}

RgnStatus rgnNavigationProfileInspectRepairChoice(const RgnNavigationProfile* profile,
                                                  RgnNavigationRepairProvenance* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(profile); status != rgnReady)
        return status;
    const auto& provenance = profile->value.repairProvenance;
    if (!provenance)
        return rgnUnsupported;
    *output = {{provenance->revision.identity, provenance->revision.revision},
               static_cast<uint32_t>(provenance->origin),
               0};
    return rgnReady;
}
RgnStatus rgnNavigationProfileModelCount(const RgnNavigationProfile* profile, uint64_t* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = 0;
    if (const auto status = access(profile); status != rgnReady)
        return status;
    const auto primary = profile->value.configuration.movementChoices().size();
    const auto repair = profile->value.repair ? profile->value.repair->movementChoices().size() : 0;
    if (repair > std::numeric_limits<uint64_t>::max() - primary)
        return rgnNumericRange;
    // Two immutable span lengths: O(1) time/stack, no table/model capture.
    *output = primary + repair;
    return rgnReady;
}
RgnStatus rgnNavigationProfileBorrowModelCallbacks(const RgnNavigationProfile* profile,
                                                   uint64_t index) {
    if (const auto status = access(profile); status != rgnReady)
        return status;
    const auto primary = profile->value.configuration.movementChoices();
    const auto repair = profile->value.repair ? profile->value.repair->movementChoices()
                                              : std::span<const MovementChoice>{};
    const MovementModel* model{};
    if (index < primary.size())
        model = primary[index].model.get();
    else if (index - primary.size() < repair.size())
        model = repair[index - primary.size()].model.get();
    else
        return rgnInvalid;
    const CallGuard call;
    // O(1) borrowed selected slot; includes repair without keeping an availability
    // directory. No allocation, extra shared owner, grant renewal or actuation.
    return borrowHostMovementCallbacks(*model);
}
