// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "ground_profile.h"
#include <rgn/support/quota_resource.h>
#include <cmath>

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

RgnGroundInput settingsOf(const RgnGroundProfileInput& input) noexcept {
    RgnGroundInput result{};
    result.strategy = input.strategy;
    result.edgeSpacing = input.edgeSpacing;
    result.projectionDistance = input.projectionDistance;
    result.positionError = input.positionError;
    result.velocityError = input.velocityError;
    result.timeError = input.timeError;
    result.maximumStep = input.maximumStep;
    result.sourceStates = input.sourceStates;
    result.sourceBytes = input.sourceBytes;
    result.searchStates = input.searchStates;
    result.queueEntries = input.queueEntries;
    result.searchBytes = input.searchBytes;
    result.pathBytes = input.pathBytes;
    result.checkBytes = input.checkBytes;
    result.sequencePhases = input.sequencePhases;
    result.sequenceScratchBytes = input.sequenceScratchBytes;
    result.sequenceBytes = input.sequenceBytes;
    result.samplingBytes = input.samplingBytes;
    return result;
}

RgnStatus create(const RgnGroundProfileInput& input,
                 std::span<const RgnNamedGroundMove> catalogue,
                 std::span<const RgnSteeringKey> selection,
                 const RgnNavigationOptions* options,
                 RgnGroundProfile*& result,
                 WorkBudget& work,
                 QuotaResource& scratch) {
    const auto strategy = strategyKey(input.strategy);
    if (strategy.empty() || !(input.edgeSpacing > 0) || !std::isfinite(input.edgeSpacing)
        || input.projectionDistance < 0 || !std::isfinite(input.projectionDistance))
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
        auto declaration = movementBuilder(entry.movement, std::nullopt).description();
        if (!declaration)
            return rgnInvalid;
        entries.push_back({key,
                           revision(entry.movement.model),
                           *declaration,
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

    const auto settings = settingsOf(input);
    auto values = groundSettings(settings, strategy);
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
    result = new RgnGroundProfile{.settings = settings,
                                  .configuration = std::move(*resolved.configuration)};
    return rgnReady;
}
} // namespace

RgnStatus rgn_java::access(const RgnGroundProfile* profile) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!profile)
        return rgnInvalid;
    return profile->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}

RgnStatus rgnGroundProfileCreate(const RgnGroundProfileInput* input,
                                 const RgnNamedGroundMove* catalogue,
                                 uint64_t catalogueCount,
                                 const RgnSteeringKey* selection,
                                 uint64_t selectionCount,
                                 const RgnNavigationOptions* options,
                                 RgnGroundProfile** profile,
                                 uint64_t* workUsed) {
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
        || catalogueCount > PTRDIFF_MAX / sizeof(RgnNamedGroundMove)
        || selectionCount > PTRDIFF_MAX / sizeof(RgnSteeringKey))
        return rgnMemoryLimit;
    const CallGuard call;
    auto& memory = *std::pmr::new_delete_resource();
    QuotaResource scratch(input->inputBytes, memory);
    WorkBudget work(input->work);
    RgnStatus status;
    try {
        status = create(*input,
                        {catalogue, catalogueCount},
                        {selection, selectionCount},
                        options,
                        *profile,
                        work,
                        scratch);
    } catch (const std::bad_alloc&) {
        status = scratch.exhausted() ? rgnMemoryLimit : rgnAllocationFailure;
    } catch (...) {
        status = rgnNativeFailure;
    }
    *workUsed = work.used();
    return status;
}

RgnStatus rgnGroundProfileDestroy(RgnGroundProfile* profile) {
    const auto status = access(profile);
    if (status != rgnReady)
        return status;
    delete profile;
    return rgnReady;
}
