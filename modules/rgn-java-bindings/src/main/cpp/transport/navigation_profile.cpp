// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"
#include "steering_program.h"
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
                         const NavigationOverrides* additions) {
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
    if (input.search) {
        const auto& selected = *input.search;
        std::string_view key;
        if (const auto status = profileKey(selected.strategy, input.setup.maximumKeyBytes, key);
            status != rgnReady)
            return failed(status);
        builder.routing().search(
            key, {selected.maximumStates, selected.maximumQueueEntries, selected.maximumBytes});
    }
    if (input.repair) {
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
        if (!selected.selection.strategy.empty())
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
                  const RgnNavigationSections* additionalSections,
                  const RgnNavigationSteeringLayers* steeringLayers) {
    const auto strategy = strategyKey(input.strategy);
    if (strategy.empty())
        return rgnInvalid;
    const auto repairStrategy =
        repair ? incrementalStrategyKey(repair->strategy) : std::string_view{};
    if (repair
        && (repair->reserved || repairStrategy.empty() || !repair->revision.identity
            || !repair->revision.revision || revision(repair->revision) == revision(input.profile)))
        return rgnInvalid;
    // Conversion uses O(C + S) temporary storage and work for C declarations
    // and S selected keys. Bytes and durations stay borrowed until the two
    // quota-backed kernel builders own them. Kernel lookup/copy work is separate.
    if (!work.consume(catalogue.size()) || !work.consume(selection.size()))
        return rgnWorkLimit;
    std::pmr::vector<MovementCatalogueInput> entries(&scratch);
    entries.reserve(catalogue.size());
    for (const auto& entry : catalogue) {
        const auto& fields = namedMove(entry);
        std::string_view key;
        if (const auto status = profileKey(fields.key, input.movementKeyBytes, key);
            status != rgnReady)
            return status;
        const auto model = declaration(entry);
        if (!model)
            return rgnInvalid;
        if (model->poseFromWorld && !orientation)
            return rgnUnsupported;
        entries.push_back({key,
                           revision(fields.movement.model),
                           *model,
                           {fields.movement.generationDistance, {&fields.movement.duration, 1}}});
    }
    std::pmr::vector<std::string_view> keys(&scratch);
    keys.resize(selection.size());
    for (std::size_t index = 0; index < selection.size(); ++index) {
        const auto status = profileKey(selection[index], input.movementKeyBytes, keys[index]);
        if (status != rgnReady)
            return status;
    }

    auto& memory = *std::pmr::new_delete_resource();
    MovementCatalogueLimits limits{
        input.movementEntries, input.movementKeyBytes, input.movementEntries, input.catalogueBytes};
    auto available = MovementCatalogueBuilder().entries(entries).build(
        revision(input.catalogue), limits, work, memory);
    if (!available.catalogue) {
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
    if (const auto status =
            configureProfileOptions(values,
                                    options,
                                    orientation ? &orientation->axes : nullptr,
                                    orientation ? orientation->avoidance : nullptr,
                                    orientation ? orientation->frame : RgnRevision{},
                                    work);
        status != rgnReady)
        return status;
    if (steeringLayers && composition) {
        const RgnNavigationSections common{.steering = steeringLayers->commonSettings};
        NavigationOverrides converted;
        RgnNavigationResolutionLimits sectionLimits{};
        sectionLimits.maximumStrategyKeyBytes = composition->maximumStrategyKeyBytes;
        if (const auto status = readNavigationSections(
                common, sectionLimits, {}, converted, work, steeringLayers->common);
            status != rgnReady)
            return status;
        // Four fixed roles: O(1) conversion/stack and shared choice acquisition.
        // Explicit common settings replace the entire legacy-derived block.
        // Native capture/resolution costs and inherited payloads are separate.
        if (converted.steering)
            values.steering = converted.steering;
        values.steeringChoice = std::move(converted.steeringChoice);
    }
    auto maximumKeyBytes = std::max(strategy.size(), repairStrategy.size());
    if (values.smoothing) {
        for (const auto& key : values.smoothing->strategies())
            maximumKeyBytes = std::max(maximumKeyBytes, key.size());
    }
    const auto* following = options ? options->following : nullptr;
    if (following)
        maximumKeyBytes = std::max(maximumKeyBytes, std::size_t{following->maximumKeyBytes});
    NavigationOverrides profileValues;
    const auto* profileChoice = steeringLayers ? steeringLayers->profile : nullptr;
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
                                   profileChoice);
        if (status != rgnReady)
            return status;
        maximumKeyBytes = sectionLimits.maximumStrategyKeyBytes;
    }
    NavigationOverrides additions;
    const auto* compositionChoice = steeringLayers ? steeringLayers->composition : nullptr;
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
        if (const auto status = readNavigationSections(sections,
                                                       sectionLimits,
                                                       orientation ? revision(orientation->frame)
                                                                   : SourceRevision{},
                                                       additions,
                                                       work,
                                                       compositionChoice);
            status != rgnReady)
            return status;
    }
    if (composition)
        maximumKeyBytes = composition->maximumStrategyKeyBytes;
    limits.maximumBytes = input.selectionBytes;
    const auto profileRevision = revision(input.profile);
    const NavigationResolutionLimits resolution{
        maximumKeyBytes,
        limits,
        additions.following ? additions.following->selection.maximumCandidates
                            : (configuration ? configuration->maximumFollowingCandidates
                                             : (following ? following->maximumCandidates : 0)),
        additions.following
            ? additions.following->maximumPolicyBytes
            : (configuration ? configuration->maximumFollowingBytes
                             : (following ? following->maximumConfigurationBytes : 0))};
    auto builder =
        NavigationConfigurationBuilder()
            .common(values, composition ? revision(composition->common) : profileRevision)
            .requestPolicy(
                {.strategy = repair != nullptr || (composition && composition->repair)
                             || (allowedRequestSections & rgnProfileRequestStrategy),
                 .search = (allowedRequestSections & rgnProfileRequestSearch) != 0,
                 .checks = (allowedRequestSections & rgnProfileRequestChecks) != 0,
                 .sequence = (allowedRequestSections & rgnProfileRequestSequence) != 0,
                 .execution = (allowedRequestSections & rgnProfileRequestExecution) != 0,
                 .path = (allowedRequestSections & rgnProfileRequestPath) != 0,
                 .incremental = repair != nullptr || (composition && composition->repair),
                 .steering = (allowedRequestSections & rgnProfileRequestSteering) != 0,
                 .smoothing = (allowedRequestSections & rgnProfileRequestSmoothing) != 0,
                 .following = (allowedRequestSections & rgnProfileRequestFollowing) != 0,
                 .steeringAvoidance =
                     (allowedRequestSections & rgnProfileRequestSteeringAvoidance) != 0,
                 .steeringChoice = (allowedRequestSections & rgnProfileRequestSteeringRecipe) != 0})
            .movements(*available.catalogue, keys, profileRevision)
            .movementRequestPolicy(movementPolicy);
    if (configuration || profileChoice)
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
                              additionalSections ? &additions : nullptr);
    auto resolved = builder.resolve(profileRevision, resolution, work, memory);
    if (!resolved.configuration)
        return resolved.status == ConfigurationStatus::movement
                   ? catalogueStatus(resolved.movementIssue)
                   : configurationStatus(resolved.status);
    NavigationProfileBuilder profileBuilder;
    profileBuilder.configuration(std::move(*resolved.configuration));
    if (repair)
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
                        const RgnNavigationSections* additionalSections = nullptr,
                        const RgnNavigationSteeringLayers* steeringLayers = nullptr) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!profile || !workUsed)
        return rgnInvalid;
    *profile = nullptr;
    *workUsed = 0;
    if (!input || input->reserved || !input->profile.identity || !input->profile.revision
        || !input->catalogue.identity || !input->catalogue.revision || !catalogue || !selection
        || !catalogueCount || !selectionCount)
        return rgnInvalid;
    if (catalogueCount > input->movementEntries || selectionCount > input->movementEntries
        || catalogueCount > PTRDIFF_MAX / sizeof(Entry)
        || selectionCount > PTRDIFF_MAX / sizeof(RgnSteeringKey))
        return rgnMemoryLimit;
    const CallGuard call;
    auto& memory = *std::pmr::new_delete_resource();
    QuotaResource scratch(input->inputBytes, memory);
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
                         additionalSections,
                         steeringLayers);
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

RgnStatus rgnNavigationProfileCompose(const RgnNavigationProfileInput* input,
                                      const RgnNamedProfileMove* catalogue,
                                      uint64_t catalogueCount,
                                      const RgnSteeringKey* selection,
                                      uint64_t selectionCount,
                                      const RgnNavigationProfileOptions* options,
                                      const RgnMovementRequestPolicy* policy,
                                      const RgnNavigationProfileComposition* composition,
                                      RgnNavigationProfile** profile,
                                      RgnNavigationCompositionReport* report) {
    return rgnNavigationProfileComposeSections(input,
                                               catalogue,
                                               catalogueCount,
                                               selection,
                                               selectionCount,
                                               options,
                                               policy,
                                               composition,
                                               nullptr,
                                               profile,
                                               report);
}

RgnStatus rgnNavigationProfileComposeSections(const RgnNavigationProfileInput* input,
                                              const RgnNamedProfileMove* catalogue,
                                              uint64_t catalogueCount,
                                              const RgnSteeringKey* selection,
                                              uint64_t selectionCount,
                                              const RgnNavigationProfileOptions* options,
                                              const RgnMovementRequestPolicy* policy,
                                              const RgnNavigationProfileComposition* composition,
                                              const RgnNavigationSections* additions,
                                              RgnNavigationProfile** profile,
                                              RgnNavigationCompositionReport* report) {
    return rgnNavigationProfileComposeSteering(input,
                                               catalogue,
                                               catalogueCount,
                                               selection,
                                               selectionCount,
                                               options,
                                               policy,
                                               composition,
                                               additions,
                                               nullptr,
                                               profile,
                                               report);
}

RgnStatus rgnNavigationProfileComposeSteering(const RgnNavigationProfileInput* input,
                                              const RgnNamedProfileMove* catalogue,
                                              uint64_t catalogueCount,
                                              const RgnSteeringKey* selection,
                                              uint64_t selectionCount,
                                              const RgnNavigationProfileOptions* options,
                                              const RgnMovementRequestPolicy* policy,
                                              const RgnNavigationProfileComposition* composition,
                                              const RgnNavigationSections* additions,
                                              const RgnNavigationSteeringLayers* steeringLayers,
                                              RgnNavigationProfile** profile,
                                              RgnNavigationCompositionReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!report) {
        if (profile)
            *profile = nullptr;
        return rgnInvalid;
    }
    *report = {};
    uint64_t work{};
    // Configured profiles use the same resolver/grant without fabricating capture
    // revisions or staging limits. Only the existing profile layer is allowed:
    // O(1) checks/state; payload conversion and resolution retain their own costs.
    const bool configuredChoice = !composition && steeringLayers && options
                                  && options->configuration && steeringLayers->profile
                                  && !steeringLayers->commonSettings && !steeringLayers->common
                                  && !steeringLayers->composition && !additions;
    const bool valid = validProfileOptions(options, policy) && (composition || configuredChoice)
                       && !(options->repair && composition && composition->repair);
    const auto status = createProfile(
        valid ? input : nullptr,
        catalogue,
        catalogueCount,
        selection,
        selectionCount,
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
        valid ? additions : nullptr,
        valid ? steeringLayers : nullptr);
    report->work = work;
    report->status = status;
    return status;
}
