// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "resources.h"
#include "../navigation_profile.h"
#include <rgn/support/quota_resource.h>
using namespace rgn;
using namespace rgn_java;

RgnStatus rgnNavigationContextGroundMesh(const RgnGroundMesh* mesh,
                                         const RgnGroundProfileSource* source,
                                         RgnGroundSample sampler,
                                         void* user,
                                         const RgnNavigationRegistries* registries,
                                         const RgnNavigationContextLimits* limits,
                                         RgnNavigationContext** output,
                                         RgnNavigationContextReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (const auto status = geometry::access(mesh); status != rgnReady)
        return report->status = status;
    if (!source || !sampler || !limits
        || !validProfileGroundSpacing(source->edgeSpacing, source->projectionDistance))
        return report->status = rgnInvalid;
    SelectedNavigationRegistries selected;
    if (registries) {
        if (const auto status = selectNavigationRegistries(registries, selected);
            status != rgnReady)
            return report->status = status;
    }
    const CallGuard guard;
    WorkBudget work(limits->work);
    const geometry::WorkReporter observed{work, report->work};
    try {
        NavigationBuilder builder;
        builder.ground(mesh->value_,
                       std::make_shared<HostWorld>(RgnGroundHost{sampler, nullptr, user},
                                                   geometry::revisionWire(mesh->value_->revision()),
                                                   RgnVec3{}),
                       {source->edgeSpacing, source->projectionDistance},
                       {source->sourceStates, source->sourceBytes});
        // Accessible shared payload, not new bytes allocated per context. Count
        // it once at its geometry owner; capture/source/host costs stay separate.
        report->geometryRetainedBytes = mesh->statistics_.retainedBytes;
        report->geometryControlBytes = mesh->statistics_.controlBytes;
        return report->status = captureNavigationContext(builder,
                                                         *limits,
                                                         work,
                                                         output,
                                                         *report,
                                                         sizeof(HostWorld),
                                                         std::move(selected.search),
                                                         std::move(selected.repair));
    } catch (const std::bad_alloc&) {
        return report->status = rgnAllocationFailure;
    } catch (...) {
        return report->status = rgnNativeFailure;
    }
}
RgnStatus rgnNavigationContextVolumeResource(const RgnVolume* volume,
                                             const RgnVolumeSourceLimits* source,
                                             const RgnVolumeVariant* variants,
                                             uint64_t count,
                                             const RgnNavigationRegistries* registries,
                                             const RgnNavigationContextLimits* limits,
                                             RgnNavigationContext** output,
                                             RgnNavigationContextReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (const auto status = geometry::access(volume); status != rgnReady)
        return report->status = status;
    if (!source || !limits || !variants || !count)
        return report->status = rgnInvalid;
    if (count > limits->maximumVariants
        || count > limits->inputBytes / sizeof(VolumeMovementVariant))
        return report->status = rgnMemoryLimit;
    SelectedNavigationRegistries selected;
    if (registries) {
        if (const auto status = selectNavigationRegistries(registries, selected);
            status != rgnReady)
            return report->status = status;
    }
    const CallGuard guard;
    WorkBudget work(limits->work);
    const geometry::WorkReporter observed{work, report->work};
    if (const auto status = geometry::hostVolumeState(*volume); status != VolumeStatus::ready)
        return report->status = wire(status);
    QuotaResource conversion(limits->inputBytes, *std::pmr::new_delete_resource());
    try {
        std::pmr::vector<VolumeMovementVariant> values(&conversion);
        if (!work.consume(count))
            return report->status = rgnWorkLimit;
        values.reserve(count);
        for (const auto& v : std::span(variants, count)) {
            if (!vector(v.velocity).finite())
                return report->status = rgnInvalid;
            values.push_back({vector(v.velocity), v.hostState});
        }
        NavigationBuilder builder;
        builder.volume(volume->value_,
                       values,
                       {source->bytes, source->scratchBytes, source->proposalsPerState});
        const auto& stats = volume->value_->statistics();
        report->geometryRetainedBytes = stats.retainedBytes;
        report->geometryControlBytes = stats.controlBytes;
        // V variants: O(V) conversion/capture under explicit input/capture caps.
        // O(1) geometry owner shares; no tree copy or classifier callback.
        return report->status = captureNavigationContext(builder,
                                                         *limits,
                                                         work,
                                                         output,
                                                         *report,
                                                         0,
                                                         std::move(selected.search),
                                                         std::move(selected.repair));
    } catch (const std::bad_alloc&) {
        return report->status = conversion.exhausted() ? rgnMemoryLimit : rgnAllocationFailure;
    } catch (...) {
        return report->status = rgnNativeFailure;
    }
}
