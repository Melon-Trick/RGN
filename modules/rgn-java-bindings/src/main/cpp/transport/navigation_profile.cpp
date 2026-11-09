// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"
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

template <class Entry>
RgnStatus resolve(const RgnNavigationProfileInput& input,
                  std::span<const Entry> catalogue,
                  std::span<const RgnSteeringKey> selection,
                  const RgnNavigationOptions* options,
                  const RgnNavigationRepairSettings* repair,
                  const RgnProfileOrientation* orientation,
                  std::optional<NavigationConfiguration>& result,
                  std::optional<NavigationConfiguration>& repairResult,
                  WorkBudget& work,
                  QuotaResource& scratch,
                  uint32_t allowedRequestSections,
                  MovementRequestPolicy movementPolicy,
                  const RgnNavigationProfileSections* configuration) {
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
    if (!available.catalogue)
        return catalogueStatus(available.status);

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
    auto maximumKeyBytes = std::max(strategy.size(), repairStrategy.size());
    if (values.smoothing) {
        for (const auto& key : values.smoothing->strategies())
            maximumKeyBytes = std::max(maximumKeyBytes, key.size());
    }
    const auto* following = options ? options->following : nullptr;
    if (following)
        maximumKeyBytes = std::max(maximumKeyBytes, std::size_t{following->maximumKeyBytes});
    NavigationOverrides profileValues;
    if (configuration) {
        if (!configuration->values)
            return rgnInvalid;
        if (configuration->values->incremental)
            return rgnUnsupported; // Repair owns its strategy/revision and separate snapshot.
        RgnNavigationResolutionLimits sectionLimits{};
        sectionLimits.maximumStrategyKeyBytes = configuration->maximumKeyBytes;
        sectionLimits.followingCandidates = configuration->maximumFollowingCandidates;
        const auto status =
            readNavigationSections(*configuration->values,
                                   sectionLimits,
                                   orientation ? revision(orientation->frame) : SourceRevision{},
                                   profileValues,
                                   work);
        if (status != rgnReady)
            return status;
        maximumKeyBytes = configuration->maximumKeyBytes;
    }
    limits.maximumBytes = input.selectionBytes;
    const auto profileRevision = revision(input.profile);
    const NavigationResolutionLimits resolution{
        maximumKeyBytes,
        limits,
        configuration ? configuration->maximumFollowingCandidates
                      : (following ? following->maximumCandidates : 0),
        configuration ? configuration->maximumFollowingBytes
                      : (following ? following->maximumConfigurationBytes : 0)};
    auto builder =
        NavigationConfigurationBuilder()
            .common(values, profileRevision)
            .requestPolicy(
                {.strategy =
                     repair != nullptr || (allowedRequestSections & rgnProfileRequestStrategy),
                 .search = (allowedRequestSections & rgnProfileRequestSearch) != 0,
                 .checks = (allowedRequestSections & rgnProfileRequestChecks) != 0,
                 .sequence = (allowedRequestSections & rgnProfileRequestSequence) != 0,
                 .execution = (allowedRequestSections & rgnProfileRequestExecution) != 0,
                 .path = (allowedRequestSections & rgnProfileRequestPath) != 0,
                 .incremental = repair != nullptr,
                 .steering = (allowedRequestSections & rgnProfileRequestSteering) != 0,
                 .smoothing = (allowedRequestSections & rgnProfileRequestSmoothing) != 0,
                 .following = (allowedRequestSections & rgnProfileRequestFollowing) != 0,
                 .steeringAvoidance =
                     (allowedRequestSections & rgnProfileRequestSteeringAvoidance) != 0,
                 .steeringRecipe = (allowedRequestSections & rgnProfileRequestSteeringRecipe) != 0})
            .movements(*available.catalogue, keys, profileRevision)
            .movementRequestPolicy(movementPolicy);
    if (configuration)
        builder.profile(profileValues, profileRevision);
    auto resolved = builder.resolve(profileRevision, resolution, work, memory);
    if (!resolved.configuration)
        return resolved.status == ConfigurationStatus::movement
                   ? catalogueStatus(resolved.movementIssue)
                   : configurationStatus(resolved.status);
    if (repair) {
        NavigationOverrides changes;
        changes.strategy = std::string(repairStrategy);
        changes.incremental =
            NavigationIncrementalResources{repair->searchScratchBytes, repair->changedStates};
        const auto repairRevision = revision(repair->revision);
        // For M inherited movements, K following key/weight units and S owned
        // navigation key bytes/entries, setup takes O(M + K + S) time. Retained
        // growth is O(S) plus O(1) shared table handles, with no new table payload.
        auto incremental = NavigationConfigurationBuilder()
                               .base(*resolved.configuration)
                               .request(changes, repairRevision)
                               .resolve(repairRevision, resolution, work, memory);
        if (!incremental.configuration)
            return incremental.status == ConfigurationStatus::movement
                       ? catalogueStatus(incremental.movementIssue)
                       : configurationStatus(incremental.status);
        repairResult = std::move(incremental.configuration);
    }
    result = std::move(resolved.configuration);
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
                        const RgnNavigationProfileSections* profileSections = nullptr) {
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
        std::optional<NavigationConfiguration> configuration;
        std::optional<NavigationConfiguration> repairConfiguration;
        status = resolve(*input,
                         std::span<const Entry>{catalogue, catalogueCount},
                         {selection, selectionCount},
                         options,
                         repair,
                         orientation,
                         configuration,
                         repairConfiguration,
                         work,
                         scratch,
                         allowedRequestSections,
                         movementPolicy,
                         profileSections);
        if (status == rgnReady)
            *profile = publish(std::move(*configuration), std::move(repairConfiguration));
    } catch (const std::bad_alloc&) {
        status = scratch.exhausted() ? rgnMemoryLimit : rgnAllocationFailure;
    } catch (...) {
        status = rgnNativeFailure;
    }
    *workUsed = work.used();
    return status;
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
        [](NavigationConfiguration config, std::optional<NavigationConfiguration> incremental) {
            auto repairConfig =
                incremental
                    ? std::make_unique<const NavigationConfiguration>(std::move(*incremental))
                    : nullptr;
            return new RgnNavigationProfile{.configuration = std::move(config),
                                            .repair = std::move(repairConfig)};
        },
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
    return createProfile(
        valid ? &common : nullptr,
        catalogue,
        catalogueCount,
        selection,
        selectionCount,
        options,
        profile,
        workUsed,
        [input](NavigationConfiguration config, std::optional<NavigationConfiguration>) {
            return new RgnGroundProfile{{input->edgeSpacing,
                                         input->projectionDistance,
                                         input->sourceStates,
                                         input->sourceBytes},
                                        {.configuration = std::move(config)}};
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
        [orientation](NavigationConfiguration config,
                      std::optional<NavigationConfiguration> incremental) {
            auto repairConfig =
                incremental
                    ? std::make_unique<const NavigationConfiguration>(std::move(*incremental))
                    : nullptr;
            return new RgnNavigationProfile{.configuration = std::move(config),
                                            .repair = std::move(repairConfig),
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
    const bool valid = options && !options->reserved
                       && (!policy
                           || (!policy->reserved && policy->selection <= 1 && policy->objective <= 1
                               && policy->generation <= 1))
                       && !(options->allowedRequestSections & ~rgnProfileRequestAll);
    return createProfile(
        valid ? input : nullptr,
        catalogue,
        catalogueCount,
        selection,
        selectionCount,
        valid ? options->navigation : nullptr,
        profile,
        workUsed,
        [options](NavigationConfiguration config, std::optional<NavigationConfiguration> repair) {
            return new RgnNavigationProfile{
                .configuration = std::move(config),
                .repair = repair
                              ? std::make_unique<const NavigationConfiguration>(std::move(*repair))
                              : nullptr,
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
