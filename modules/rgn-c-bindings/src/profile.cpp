// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "execution_boundary.h"
#include "movement_model_handle.h"
#include "profile_handle.h"
#include "session_codec.h"
#include <utility>
#include <vector>

namespace {
namespace exec = rgn_c::execution;
namespace search = rgn_c::search;
namespace wire = rgn_c::session;

using rgn_c::keyView;
using rgn_c::readable;

RgnSessionCatalogueReport catalogueFailure(rgn::MovementCatalogueStatus status) noexcept {
    return {wire::encode(status), {}};
}

RgnSessionProfileReport profileFailure(
    rgn::ConfigurationStatus status,
    rgn::MovementCatalogueStatus movement = rgn::MovementCatalogueStatus::ready) noexcept {
    return {wire::encode(status), wire::encode(movement)};
}

rgn::NavigationSettings navigationSettings(const RgnSessionProfileSetup& setup,
                                           std::string_view strategy) {
    return {std::string(strategy),
            search::decode(setup.search),
            exec::decodeExecutionMovementChecks(setup.checks),
            wire::decode(setup.sequence),
            exec::decodeExecutionSettings(setup.execution),
            setup.maximumPathBytes,
            wire::decode(setup.incremental)};
}

rgn::ConfigurationStatus smoothingSettings(const RgnSessionSmoothingSetup& setup,
                                           std::size_t maximumKeyBytes,
                                           std::size_t& remainingBytes,
                                           rgn::WorkBudget& work,
                                           rgn::NavigationSettings& settings) {
    using enum rgn::ConfigurationStatus;
    if (!readable(setup.passes, setup.passCount) || !setup.passCount
        || setup.passCount > setup.maximumPasses)
        return invalidSettings;
    if (setup.passCount > remainingBytes / sizeof(std::string))
        return memoryLimit;
    remainingBytes -= setup.passCount * sizeof(std::string);
    if (!work.consume(setup.passCount))
        return workLimit;
    const std::span passes(setup.passes, setup.passCount);
    // K pass keys, B total bytes. O(K+B) time and logical temporary storage
    // preflighted before allocation. The bound includes string records and
    // terminators. String capacity/allocator metadata and the native resolved
    // configuration's copies are separate.
    for (const auto key : passes) {
        if (!key.length || !readable(key.bytes, key.length))
            return invalidSettings;
        if (key.length > maximumKeyBytes)
            return keyLimit;
        if (key.length >= remainingBytes)
            return memoryLimit;
        remainingBytes -= key.length + 1;
        if (!work.consume(key.length))
            return workLimit;
    }
    rgn::SmoothingSettings value{{},
                                 setup.maximumAttempts,
                                 setup.maximumSpan,
                                 setup.maximumModels,
                                 setup.maximumFixedJunctions,
                                 setup.maximumScratchBytes,
                                 setup.maximumOutputBytes};
    value.maximumPasses = setup.maximumPasses;
    if (setup.gradient)
        value.gradient = wire::decode(*setup.gradient);
    if (setup.natural)
        value.natural = wire::decode(*setup.natural);
    value.chain.reserve(setup.passCount);
    for (const auto key : passes)
        value.chain.emplace_back(keyView(key));
    settings.smoothing = std::move(value);
    return ready;
}

rgn::ConfigurationStatus followingSettings(const RgnSessionFollowingSetup& setup,
                                           std::size_t maximumKeyBytes,
                                           std::size_t& remainingBytes,
                                           rgn::WorkBudget& work,
                                           rgn::NavigationSettings& settings) {
    using enum rgn::ConfigurationStatus;
    if (!setup.strategy.length || !readable(setup.strategy.bytes, setup.strategy.length)
        || !readable(setup.weights, setup.weightCount))
        return invalidSettings;
    if (setup.strategy.length > maximumKeyBytes || setup.strategy.length > setup.maximumKeyBytes)
        return keyLimit;
    if (setup.weightCount > setup.maximumCandidates)
        return collectionLimit;
    if (setup.strategy.length >= remainingBytes)
        return memoryLimit;
    if (!work.consume(setup.strategy.length))
        return workLimit;
    // A K-byte key has O(K) conversion work and logical temporary bytes.
    // Weights stay borrowed until the native resolver charges/copies them.
    remainingBytes -= setup.strategy.length + 1;
    settings.steering = rgn::SteeringSettings{setup.maximumSpeed,
                                              setup.maximumAcceleration,
                                              setup.arrivalRadius,
                                              setup.slowingRadius,
                                              setup.maximumTerms,
                                              setup.maximumSteeringScratchBytes,
                                              {},
                                              {},
                                              {}};
    settings.following = rgn::NavigationFollowingSettings{{std::string(keyView(setup.strategy)),
                                                           setup.lookAheadDistance,
                                                           setup.maximumPhaseCost,
                                                           setup.maximumLookAheadPhases,
                                                           setup.maximumModels,
                                                           setup.maximumFixedJunctions,
                                                           setup.maximumCandidates,
                                                           setup.maximumKeyBytes,
                                                           setup.maximumScratchBytes,
                                                           {},
                                                           setup.maximumRecoveryPhases},
                                                          {setup.weights, setup.weightCount},
                                                          setup.maximumPolicyBytes};
    return ready;
}
} // namespace

std::size_t rgnSessionCatalogueHandleBytes() {
    return sizeof(RgnSessionCatalogueHandle);
}

std::size_t rgnSessionProfileHandleBytes() {
    return sizeof(RgnSessionProfileHandle);
}

RgnExecutionStatus rgnSessionCatalogueCreate(const RgnSessionCatalogueSetup* setup,
                                             RgnSessionCatalogueHandle** slot,
                                             RgnSessionCatalogueReport* output) {
    if (rgn_c::CallbackScope::active())
        return rgnExecutionReentrant;
    if (!setup || !slot || *slot || !output || !readable(setup->entries, setup->count))
        return rgnExecutionInvalid;
    if (setup->maximumHandleBytes < sizeof(RgnSessionCatalogueHandle)) {
        *output = catalogueFailure(rgn::MovementCatalogueStatus::memoryLimit);
        return rgnExecutionOk;
    }
    if (setup->count > setup->limits.maximumEntries) {
        *output = catalogueFailure(rgn::MovementCatalogueStatus::entryLimit);
        return rgnExecutionOk;
    }
    rgn::WorkBudget work(setup->work);
    if (!work.consume(setup->count)) {
        *output = catalogueFailure(rgn::MovementCatalogueStatus::workLimit);
        return rgnExecutionOk;
    }
    return rgn_c::call([&] {
        try {
            // O(N) time and fixed-size views for N wire entries. Key and
            // duration payloads are borrowed, then the native builder owns
            // and charges their actual copies and validation.
            auto& upstream = *std::pmr::new_delete_resource();
            rgn::QuotaResource adapter(setup->maximumAdapterBytes, upstream);
            std::pmr::vector<rgn::MovementCatalogueInput> inputs(&adapter);
            inputs.reserve(setup->count);
            for (const auto& entry : std::span(setup->entries, setup->count)) {
                if (!readable(entry.durations, entry.durationCount))
                    return rgnExecutionInvalid;
                rgn::MovementCatalogueInput input{
                    keyView(entry.key),
                    exec::decodeExecutionSourceRevision(entry.model),
                    rgn::MovementDescription{},
                    {entry.maximumDistance, {entry.durations, entry.durationCount}}};
                if (entry.hostModel) {
                    const auto access = rgn_c::access(entry.hostModel);
                    if (access != rgnExecutionOk)
                        return access;
                    if (entry.description.velocityTransfer.present) {
                        *output = catalogueFailure(rgn::MovementCatalogueStatus::invalidSettings);
                        return rgnExecutionOk;
                    }
                    input.definition = entry.hostModel->value;
                } else {
                    input.definition = exec::decodeExecutionMovementDescription(entry.description);
                }
                inputs.push_back(std::move(input));
            }
            auto built = rgn::MovementCatalogueBuilder{}.entries(inputs).build(
                search::decode(setup->revision), wire::decode(setup->limits), work, upstream);
            if (built.catalogue)
                *slot = new RgnSessionCatalogueHandle{std::move(*built.catalogue)};
            *output = {wire::encode(built.status), wire::encode(built.statistics)};
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            *output = catalogueFailure(rgn::MovementCatalogueStatus::memoryLimit);
        } catch (const std::bad_alloc&) {
            *output = catalogueFailure(rgn::MovementCatalogueStatus::allocationFailure);
        }
        return rgnExecutionOk;
    });
}

RgnExecutionStatus rgnSessionCatalogueRelease(RgnSessionCatalogueHandle* owner) {
    return rgn_c::release(owner);
}

RgnExecutionStatus rgnSessionProfileCreate(const RgnSessionProfileSetup* setup,
                                           const RgnSessionCatalogueHandle* catalogue,
                                           RgnSessionProfileHandle** slot,
                                           RgnSessionProfileReport* output) {
    if (const auto status = rgn_c::access(catalogue); status != rgnExecutionOk)
        return status;
    if (!setup || !slot || *slot || !output || !readable(setup->selection, setup->selectionCount))
        return rgnExecutionInvalid;
    if (setup->maximumHandleBytes < sizeof(RgnSessionProfileHandle)) {
        *output = profileFailure(rgn::ConfigurationStatus::memoryLimit);
        return rgnExecutionOk;
    }
    if (setup->strategy.length > setup->maximumStrategyKeyBytes) {
        *output = profileFailure(rgn::ConfigurationStatus::keyLimit);
        return rgnExecutionOk;
    }
    if (setup->selectionCount > setup->selectionLimits.maximumEntries) {
        *output = profileFailure(rgn::ConfigurationStatus::movement,
                                 rgn::MovementCatalogueStatus::entryLimit);
        return rgnExecutionOk;
    }
    rgn::WorkBudget work(setup->work);
    if (!work.consume(setup->strategy.length) || !work.consume(setup->selectionCount)) {
        *output = profileFailure(rgn::ConfigurationStatus::workLimit);
        return rgnExecutionOk;
    }
    return rgn_c::call([&] {
        try {
            auto settings = navigationSettings(*setup, keyView(setup->strategy));
            auto remainingBytes = setup->maximumAdapterBytes;
            if (setup->smoothing) {
                const auto status = smoothingSettings(*setup->smoothing,
                                                      setup->maximumStrategyKeyBytes,
                                                      remainingBytes,
                                                      work,
                                                      settings);
                if (status != rgn::ConfigurationStatus::ready) {
                    *output = profileFailure(status);
                    return rgnExecutionOk;
                }
            }
            if (setup->following) {
                const auto status = followingSettings(*setup->following,
                                                      setup->maximumStrategyKeyBytes,
                                                      remainingBytes,
                                                      work,
                                                      settings);
                if (status != rgn::ConfigurationStatus::ready) {
                    *output = profileFailure(status);
                    return rgnExecutionOk;
                }
            }
            auto& upstream = *std::pmr::new_delete_resource();
            rgn::QuotaResource adapter(remainingBytes, upstream);
            // O(S) views for S selected keys. The native resolver owns lookup,
            // selection order, published storage and its cumulative budget.
            std::pmr::vector<std::string_view> selection(&adapter);
            selection.reserve(setup->selectionCount);
            for (const auto selected : std::span(setup->selection, setup->selectionCount))
                selection.push_back(keyView(selected));
            const rgn::NavigationResolutionLimits limits{
                setup->maximumStrategyKeyBytes,
                wire::decode(setup->selectionLimits),
                setup->following ? setup->following->maximumCandidates : 0,
                setup->following ? setup->following->maximumConfigurationBytes : 0};
            const rgn::NavigationOverrides overrides{};
            const auto profileRevision = search::decode(setup->profileRevision);
            auto resolved =
                rgn::NavigationConfigurationBuilder{}
                    .common(settings, search::decode(setup->commonRevision))
                    .profile(overrides, profileRevision)
                    .requestPolicy({})
                    .movements(catalogue->value, selection, profileRevision)
                    .movementRequestPolicy({})
                    .resolve(search::decode(setup->effectiveRevision), limits, work, upstream);
            if (!resolved.configuration) {
                *output = profileFailure(resolved.status, resolved.movementIssue);
                return rgnExecutionOk;
            }
            auto built = rgn::NavigationProfileBuilder{}
                             .configuration(std::move(*resolved.configuration))
                             .build(limits, work, upstream);
            if (built.profile)
                *slot = new RgnSessionProfileHandle{std::move(*built.profile)};
            *output = profileFailure(built.status, built.movementIssue);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            *output = profileFailure(rgn::ConfigurationStatus::memoryLimit);
        } catch (const std::bad_alloc&) {
            *output = profileFailure(rgn::ConfigurationStatus::allocationFailure);
        }
        return rgnExecutionOk;
    });
}

RgnExecutionStatus rgnSessionProfileRelease(RgnSessionProfileHandle* owner) {
    return rgn_c::release(owner);
}
