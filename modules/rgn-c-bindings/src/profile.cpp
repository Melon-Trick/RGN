// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "execution_boundary.h"
#include "profile_handle.h"
#include "session_codec.h"
#include <limits>
#include <utility>
#include <vector>

namespace {
namespace exec = rgn_c::execution;
namespace search = rgn_c::search;
namespace wire = rgn_c::session;

template <class T>
bool readable(const T* value, std::size_t count) noexcept {
    return (!count || value) && count <= std::numeric_limits<std::ptrdiff_t>::max() / sizeof(T);
}

std::string_view key(RgnSessionKey value) {
    if (!value.length)
        return {};
    if (!readable(value.bytes, value.length))
        throw std::invalid_argument("Invalid key storage");
    return {value.bytes, value.length};
}

template <class Owner>
RgnExecutionStatus release(Owner* owner) noexcept {
    if (rgn_c::CallbackScope::active())
        return rgnExecutionReentrant;
    if (!owner)
        return rgnExecutionOk;
    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)
        return status;
    delete owner;
    return rgnExecutionOk;
}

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
                inputs.push_back({key(entry.key),
                                  exec::decodeExecutionSourceRevision(entry.model),
                                  exec::decodeExecutionMovementDescription(entry.description),
                                  {entry.maximumDistance, {entry.durations, entry.durationCount}}});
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
    return release(owner);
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
            const auto settings = navigationSettings(*setup, key(setup->strategy));
            auto& upstream = *std::pmr::new_delete_resource();
            rgn::QuotaResource adapter(setup->maximumAdapterBytes, upstream);
            // O(S) views for S selected keys. The native resolver owns lookup,
            // selection order, published storage and its cumulative budget.
            std::pmr::vector<std::string_view> selection(&adapter);
            selection.reserve(setup->selectionCount);
            for (const auto selected : std::span(setup->selection, setup->selectionCount))
                selection.push_back(key(selected));
            const rgn::NavigationResolutionLimits limits{setup->maximumStrategyKeyBytes,
                                                         wire::decode(setup->selectionLimits)};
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
    return release(owner);
}
