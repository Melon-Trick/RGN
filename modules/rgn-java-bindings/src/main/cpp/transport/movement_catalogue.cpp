// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "movement_catalogue.h"
#include "movement/model.h"
#include "host_movement.h"
#include <rgn/support/quota_resource.h>

using namespace rgn;
using namespace rgn_java;

RgnStatus rgn_java::access(const RgnMovementCatalogue* handle) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle)
        return rgnInvalid;
    return handle->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}
RgnStatus rgn_java::readMovementDefinition(const RgnMovementDefinition& input,
                                           MovementDefinitionOverride& output) noexcept {
    if (bool(input.description) == bool(input.hosted))
        return rgnInvalid;
    output.modelRevision = revision(input.model);
    if (input.hosted) {
        if (input.hosted->owner != std::this_thread::get_id())
            return rgnWrongThread;
        output.value = input.hosted->model;
        return rgnReady;
    }
    const auto& inputValue = *input.description;
    if (inputValue.hasMaximumControlAcceleration > 1 || inputValue.poseFromWorld > 1)
        return rgnInvalid;
    // Adapt only physical fields to the existing interpreter. Generation is
    // carried independently by the catalogue and never inferred from a name.
    RgnMove physical{};
    physical.speed = inputValue.maximumSpeed;
    physical.acceleration = inputValue.maximumAcceleration;
    physical.range = inputValue.maximumRange;
    physical.maximumDuration = inputValue.maximumDuration;
    physical.costPerSecond = inputValue.costPerSecond;
    physical.fixedCost = inputValue.fixedCost;
    physical.priority = inputValue.priority;
    physical.metric = inputValue.metric;
    physical.contact = inputValue.contact;
    physical.endpoints = inputValue.endpoints;
    auto description = movementBuilder(physical,
                                       inputValue.hasMaximumControlAcceleration
                                           ? std::optional{inputValue.maximumControlAcceleration}
                                           : std::nullopt)
                           .description();
    if (!description)
        return rgnInvalid;
    description->poseFromWorld = inputValue.poseFromWorld != 0;
    if (inputValue.transfer) {
        const auto interval = [](RgnVelocityInterval value) {
            return MovementInterval{value.minimum, value.maximum};
        };
        const auto& t = *inputValue.transfer;
        description->velocityTransfer = GravityTransfer{interval(t.departureVelocity),
                                                        interval(t.arrivalVelocity),
                                                        interval(t.initialChange),
                                                        interval(t.terminalChange)};
    }
    output.value = *description;
    return rgnReady;
}
namespace {
void statistics(RgnMovementCatalogueReport& output, const MovementCatalogueStatistics& stats) {
    output.entries = stats.entries;
    output.keyBytes = stats.keyBytes;
    output.durations = stats.durations;
    output.sharedEntries = stats.sharedEntries;
    output.externalModels = stats.externalModels;
    output.residentBytes = stats.residentBytes;
    output.peakBytes = stats.peakBytes;
    output.quotaControlBytes = stats.quotaControlBytes;
    output.nativeWork = stats.work;
}
RgnStatus rows(const RgnMovementCatalogueRow* input,
               uint64_t count,
               const RgnMovementCatalogueInput& limits,
               std::pmr::vector<MovementCatalogueInput>& output) {
    output.reserve(count);
    for (const auto& row : std::span(input, count)) {
        std::string_view key;
        if (const auto status = profileKey(row.key, limits.maximumKeyBytes, key);
            status != rgnReady)
            return status;
        if (!row.generation.durations || !row.generation.durationCount)
            return rgnInvalid;
        if (row.generation.durationCount > limits.maximumDurations
            || row.generation.durationCount > PTRDIFF_MAX / sizeof(double))
            return rgnMemoryLimit;
        MovementDefinitionOverride definition{};
        if (const auto status = readMovementDefinition(row.definition, definition);
            status != rgnReady)
            return status;
        output.push_back({key,
                          definition.modelRevision,
                          std::move(definition.value),
                          {row.generation.maximumDistance,
                           {row.generation.durations, row.generation.durationCount}}});
    }
    return rgnReady;
}
RgnVelocityInterval interval(MovementInterval value) {
    return {value.minimum, value.maximum};
}
void entry(const CatalogueMovement& value, RgnMovementCatalogueEntry& output) {
    const auto choice = value.choice();
    output.key = {value.key().data(), value.key().size()};
    output.model = {value.modelRevision().identity, value.modelRevision().revision};
    output.generation = {choice.maximumDistance, choice.durations.data(), choice.durations.size()};
    output.externalModel = value.externalModel();
    if (!value.description())
        return;
    const auto& d = *value.description();
    auto& result = output.description;
    result.maximumSpeed = d.limits.maximumSpeed;
    result.maximumAcceleration = d.limits.maximumAcceleration;
    result.maximumRange = d.limits.maximumRange;
    result.maximumDuration = d.limits.maximumDuration;
    result.costPerSecond = d.objective.costPerSecond;
    result.fixedCost = d.objective.fixedCost;
    result.priority = d.objective.priority;
    result.metric = d.metric == MovementMetric::spatial ? rgnSpatial : rgnGravityPlane;
    result.contact = static_cast<uint32_t>(d.contact);
    result.endpoints = static_cast<uint32_t>(d.endpoints);
    result.poseFromWorld = d.poseFromWorld;
    result.hasMaximumControlAcceleration = d.maximumControlAcceleration.has_value();
    result.maximumControlAcceleration = d.maximumControlAcceleration.value_or(0);
    if (d.velocityTransfer) {
        const auto& t = *d.velocityTransfer;
        output.transfer = {interval(t.departureVelocity),
                           interval(t.arrivalVelocity),
                           interval(t.initialChange),
                           interval(t.terminalChange)};
        result.transfer = &output.transfer;
    }
}
}
RgnStatus rgnMovementCatalogueCreate(const RgnMovementCatalogueInput* input,
                                     RgnMovementCatalogue** handle,
                                     RgnMovementCatalogueReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !report)
        return rgnInvalid;
    *handle = nullptr;
    *report = {};
    if (!input || (input->entryCount && !input->entries)
        || (input->replacementCount && !input->replacements))
        return report->status = rgnInvalid;
    if (input->base) {
        if (const auto status = access(input->base); status != rgnReady)
            return report->status = status;
    }
    if (input->entryCount > PTRDIFF_MAX / sizeof(MovementCatalogueInput)
        || input->replacementCount > PTRDIFF_MAX / sizeof(MovementCatalogueInput))
        return report->status = rgnMemoryLimit;
    const CallGuard call;
    WorkBudget work(input->work);
    auto& upstream = *std::pmr::new_delete_resource();
    QuotaResource memory(input->conversionBytes, upstream);
    const auto finish = [&](RgnStatus status) {
        report->status = status;
        report->work = work.used();
        report->conversionPeakBytes = memory.peak();
        return status;
    };
    try {
        if (!work.consume(input->entryCount) || !work.consume(input->replacementCount))
            return finish(rgnWorkLimit);
        // N changed rows: O(N) charged conversion and O(N) PMR descriptors.
        // Keys/durations borrow through build; native validation/copies, sorting,
        // retained entries and model allocation keep their own exact accounting.
        std::pmr::vector<MovementCatalogueInput> added(&memory), replaced(&memory);
        if (const auto status = rows(input->entries, input->entryCount, *input, added);
            status != rgnReady)
            return finish(status);
        if (const auto status =
                rows(input->replacements, input->replacementCount, *input, replaced);
            status != rgnReady)
            return finish(status);
        MovementCatalogueBuilder builder;
        if (input->base)
            builder.base(input->base->value);
        auto built = builder.entries(added).replace(replaced).build(revision(input->revision),
                                                                    {input->maximumEntries,
                                                                     input->maximumKeyBytes,
                                                                     input->maximumDurations,
                                                                     input->maximumBytes},
                                                                    work,
                                                                    upstream);
        statistics(*report, built.statistics);
        report->movementIssue = movementIssue(built.status);
        if (!built.catalogue)
            return finish(catalogueStatus(built.status));
        report->revision = input->revision;
        report->handleBytes = sizeof(RgnMovementCatalogue);
        finish(rgnReady);
        auto result = std::make_unique<RgnMovementCatalogue>(
            RgnMovementCatalogue{.value = std::move(*built.catalogue), .report = *report});
        *handle = result.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return finish(memory.exhausted() ? rgnMemoryLimit : rgnAllocationFailure);
    } catch (...) {
        return finish(rgnNativeFailure);
    }
}
RgnStatus rgnMovementCatalogueShare(const RgnMovementCatalogue* source,
                                    RgnMovementCatalogue** result) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!result)
        return rgnInvalid;
    *result = nullptr;
    if (const auto status = access(source); status != rgnReady)
        return status;
    const CallGuard call;
    try {
        *result = new RgnMovementCatalogue{.value = source->value, .report = source->report};
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
RgnStatus rgnMovementCatalogueInspect(const RgnMovementCatalogue* source,
                                      RgnMovementCatalogueReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(source); status != rgnReady)
        return status;
    *output = source->report;
    return rgnReady;
}
RgnStatus rgnMovementCatalogueBorrowModelCallbacks(const RgnMovementCatalogue* source,
                                                   uint64_t index) {
    if (const auto status = access(source); status != rgnReady)
        return status;
    const auto entries = source->value.entries();
    if (index >= entries.size())
        return rgnInvalid;
    const CallGuard call;
    // One owned slot: O(1) lookup/stack, no model/directory copy or retained loan.
    // Hook/host/VM costs are external; algorithm counters/grants are unchanged.
    const auto choice = entries[index]->choice();
    return borrowHostMovementCallbacks(*choice.model);
}
RgnStatus rgnMovementCatalogueEntry(const RgnMovementCatalogue* source,
                                    uint64_t index,
                                    RgnMovementCatalogueEntry* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(source); status != rgnReady)
        return status;
    if (index >= source->value.entries().size())
        return rgnAbsent;
    entry(*source->value.entries()[index], *output);
    return rgnReady;
}
RgnStatus rgnMovementCatalogueFind(const RgnMovementCatalogue* source,
                                   RgnSteeringKey key,
                                   uint64_t maximumKeyBytes,
                                   RgnMovementCatalogueEntry* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(source); status != rgnReady)
        return status;
    std::string_view name;
    if (const auto status = profileKey(key, maximumKeyBytes, name); status != rgnReady)
        return status;
    const auto found = source->value.find(name);
    if (!found)
        return rgnAbsent;
    entry(*found, *output);
    return rgnReady;
}
RgnStatus rgnMovementCatalogueDestroy(RgnMovementCatalogue* handle) {
    if (const auto status = access(handle); status != rgnReady)
        return status;
    const CallGuard call;
    delete handle;
    return rgnReady;
}
