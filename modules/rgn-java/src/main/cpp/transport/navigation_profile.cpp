// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"
#include <rgn/support/quota_resource.h>

using namespace rgn;
using namespace rgn_java;

namespace {
RgnStatus wireCatalogue(MovementCatalogueStatus status) noexcept {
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

RgnStatus viewKey(RgnSteeringKey key, uint64_t limit, std::string_view& output) noexcept {
    if (!key.data || !key.bytes)
        return rgnInvalid;
    if (key.bytes > limit || key.bytes > PTRDIFF_MAX)
        return rgnMemoryLimit;
    output = {key.data, key.bytes};
    return rgnReady;
}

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

template <class Entry>
RgnStatus resolve(const RgnNavigationProfileInput& input,
                  std::span<const Entry> catalogue,
                  std::span<const RgnSteeringKey> selection,
                  const RgnNavigationOptions* options,
                  std::optional<NavigationConfiguration>& result,
                  WorkBudget& work,
                  QuotaResource& scratch) {
    const auto strategy = strategyKey(input.strategy);
    if (strategy.empty())
        return rgnInvalid;
    // Conversion uses O(C + S) temporary storage and work for C declarations
    // and S selected keys. Bytes and durations stay borrowed until the two
    // quota-backed kernel builders own them. Kernel lookup/copy work is separate.
    if (!work.consume(catalogue.size()) || !work.consume(selection.size()))
        return rgnWorkLimit;
    std::pmr::vector<MovementCatalogueInput> entries(&scratch);
    entries.reserve(catalogue.size());
    for (const auto& entry : catalogue) {
        std::string_view key;
        if (const auto status = viewKey(entry.key, input.movementKeyBytes, key); status != rgnReady)
            return status;
        const auto model = declaration(entry);
        if (!model)
            return rgnInvalid;
        entries.push_back({key,
                           revision(entry.movement.model),
                           *model,
                           {entry.movement.generationDistance, {&entry.movement.duration, 1}}});
    }
    std::pmr::vector<std::string_view> keys(&scratch);
    keys.resize(selection.size());
    for (std::size_t index = 0; index < selection.size(); ++index) {
        const auto status = viewKey(selection[index], input.movementKeyBytes, keys[index]);
        if (status != rgnReady)
            return status;
    }

    auto& memory = *std::pmr::new_delete_resource();
    MovementCatalogueLimits limits{
        input.movementEntries, input.movementKeyBytes, input.movementEntries, input.catalogueBytes};
    auto available = MovementCatalogueBuilder().entries(entries).build(
        revision(input.catalogue), limits, work, memory);
    if (!available.catalogue)
        return wireCatalogue(available.status);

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
    if (const auto status = configureOptions(values, options, work); status != rgnReady)
        return status;
    auto maximumKeyBytes = strategy.size();
    if (values.smoothing) {
        for (const auto& key : values.smoothing->strategies())
            maximumKeyBytes = std::max(maximumKeyBytes, key.size());
    }
    const auto* following = options ? options->following : nullptr;
    if (following)
        maximumKeyBytes = std::max(maximumKeyBytes, std::size_t{following->maximumKeyBytes});
    limits.maximumBytes = input.selectionBytes;
    const auto profileRevision = revision(input.profile);
    auto resolved = NavigationConfigurationBuilder()
                        .common(values, profileRevision)
                        .requestPolicy({})
                        .movements(*available.catalogue, keys, profileRevision)
                        .movementRequestPolicy({})
                        .resolve(profileRevision,
                                 {maximumKeyBytes,
                                  limits,
                                  following ? following->maximumCandidates : 0,
                                  following ? following->maximumConfigurationBytes : 0},
                                 work,
                                 memory);
    if (!resolved.configuration)
        return resolved.status == ConfigurationStatus::movement
                   ? wireCatalogue(resolved.movementIssue)
                   : configurationStatus(resolved.status);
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
                        Factory publish) {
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
        status = resolve(*input,
                         std::span<const Entry>{catalogue, catalogueCount},
                         {selection, selectionCount},
                         options,
                         configuration,
                         work,
                         scratch);
        if (status == rgnReady)
            *profile = publish(std::move(*configuration));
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

RgnStatus rgnNavigationProfileCreate(const RgnNavigationProfileInput* input,
                                     const RgnNamedNavigationMove* catalogue,
                                     uint64_t catalogueCount,
                                     const RgnSteeringKey* selection,
                                     uint64_t selectionCount,
                                     const RgnNavigationOptions* options,
                                     RgnNavigationProfile** profile,
                                     uint64_t* workUsed) {
    return createProfile(input,
                         catalogue,
                         catalogueCount,
                         selection,
                         selectionCount,
                         options,
                         profile,
                         workUsed,
                         [](NavigationConfiguration config) {
                             return new RgnNavigationProfile{.configuration = std::move(config)};
                         });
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
                         [input](NavigationConfiguration config) {
                             return new RgnGroundProfile{{input->edgeSpacing,
                                                          input->projectionDistance,
                                                          input->sourceStates,
                                                          input->sourceBytes},
                                                         {.configuration = std::move(config)}};
                         });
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
