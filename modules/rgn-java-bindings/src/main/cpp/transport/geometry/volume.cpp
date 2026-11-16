// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "resources.h"
using namespace rgn;
using namespace rgn_java;
namespace {
uint32_t detail(VolumeStatus status) noexcept {
    switch (status) {
        case VolumeStatus::ready:
            return rgnVolumeReady;
        case VolumeStatus::outside:
            return rgnVolumeOutside;
        case VolumeStatus::invalidInput:
            return rgnVolumeInvalidInput;
        case VolumeStatus::invalidSettings:
            return rgnVolumeInvalidSettings;
        case VolumeStatus::numericRange:
            return rgnVolumeNumericRange;
        case VolumeStatus::workLimit:
            return rgnVolumeWorkLimit;
        case VolumeStatus::cellLimit:
            return rgnVolumeCellLimit;
        case VolumeStatus::temporaryMemoryLimit:
            return rgnVolumeTemporaryMemoryLimit;
        case VolumeStatus::retainedMemoryLimit:
            return rgnVolumeRetainedMemoryLimit;
        case VolumeStatus::allocationFailure:
            return rgnVolumeAllocationFailure;
        case VolumeStatus::resourceFailure:
            return rgnVolumeResourceFailure;
        case VolumeStatus::callbackFailure:
            return rgnVolumeCallbackFailure;
        case VolumeStatus::stale:
            return rgnVolumeStale;
        case VolumeStatus::stopped:
            return rgnVolumeStopped;
        case VolumeStatus::missingData:
            return rgnVolumeMissingData;
        case VolumeStatus::unsupported:
            return rgnVolumeUnsupported;
    }
    return rgnVolumeUnavailable;
}
RgnVolumeStatistics statistics(const VolumeBuildStatistics& s) noexcept {
    return {s.work,
            s.classifications,
            s.cells,
            s.branches,
            s.leaves,
            s.freeLeaves,
            s.blockedLeaves,
            s.mixedLeaves,
            s.unknownLeaves,
            s.peakTemporaryBytes,
            s.retainedBytes,
            s.peakRetainedBytes,
            s.controlBytes,
            s.descriptorBytes,
            s.deepestLeaf,
            0};
}
}
RgnStatus rgnVolumeBuild(const RgnVolumeBuildInput* input,
                         RgnVolumeClassify classify,
                         void* user,
                         RgnVolume** output,
                         RgnVolumeBuildReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (!input || input->reserved || !classify || !input->revision.identity
        || !input->revision.revision)
        return report->status = rgnInvalid;
    const CallGuard guard;
    WorkBudget work(input->work);
    const geometry::WorkReporter observed{work, report->work};
    try {
        RgnVolumeRegionInput geometry{};
        geometry.origin = input->origin;
        geometry.localBounds = input->localBounds;
        geometry.maximumDepth = input->maximumDepth;
        geometry.temporaryBytes = input->temporaryBytes;
        geometry.retainedBytes = input->retainedBytes;
        geometry.cells = input->cells;
        auto built = buildVolumeGeometry(geometry,
                                         revision(input->revision),
                                         classify,
                                         user,
                                         work,
                                         *std::pmr::new_delete_resource());
        report->detail = detail(built.status);
        report->statistics = statistics(built.statistics);
        if (!built.volume)
            return report->status =
                       built.status == VolumeStatus::ready ? rgnNativeFailure : wire(built.status);
        auto handle = std::make_unique<RgnVolume>();
        handle->value_ = std::shared_ptr<const Volume>(std::move(built.volume));
        report->transportControlBytes =
            sizeof(RgnVolume); // excludes shared_ptr control/allocator/RSS
        *output = handle.release();
        return report->status = rgnReady;
    } catch (const std::bad_alloc&) {
        return report->status = rgnAllocationFailure;
    } catch (...) {
        return report->status = rgnNativeFailure;
    }
}
RgnStatus rgnVolumeDestroy(RgnVolume* volume) {
    if (const auto status = geometry::access(volume); status != rgnReady)
        return status;
    const CallGuard guard;
    delete volume;
    return rgnReady;
}
