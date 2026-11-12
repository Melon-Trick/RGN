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
uint32_t region(VolumeRegion value) noexcept {
    switch (value) {
        case VolumeRegion::free:
            return rgnGeometryFree;
        case VolumeRegion::blocked:
            return rgnGeometryBlocked;
        case VolumeRegion::mixed:
            return rgnGeometryMixed;
        case VolumeRegion::unknown:
            return rgnGeometryUnknown;
        case VolumeRegion::mixedUnknown:
            return rgnGeometryMixedUnknown;
    }
    return UINT32_MAX;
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
RgnVolumeCell cell(const VolumeCell& value, SourceRevision revision) noexcept {
    return {{geometry::revisionWire(revision), value.id.value, 0},
            {wire(value.bounds.minimum()), wire(value.bounds.maximum())},
            region(value.region),
            value.depth,
            value.leaf ? 1U : 0U,
            0};
}
template <class Operation>
RgnStatus query(const RgnVolume* volume,
                const RgnVolumeQueryLimits* limits,
                RgnVolumeQueryReport* report,
                Operation operation) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!report)
        return rgnInvalid;
    *report = {};
    if (const auto status = geometry::access(volume); status != rgnReady)
        return report->status = status;
    if (!limits)
        return report->status = rgnInvalid;
    const CallGuard guard;
    if (const auto status = geometry::hostVolumeState(*volume); status != VolumeStatus::ready) {
        report->detail = detail(status);
        return report->status = wire(status);
    }
    report->revision = geometry::revisionWire(volume->value_->revision());
    WorkBudget work(limits->work);
    const geometry::WorkReporter observed{work, report->work};
    WorkContext context{work, *std::pmr::new_delete_resource()};
    try {
        const auto result = operation(context);
        report->detail = detail(result.status);
        report->peakTemporaryBytes = result.statistics.peakTemporaryBytes;
        report->visitedCells = result.statistics.visitedCells;
        report->offeredCells = result.statistics.offeredCells;
        report->status =
            result.status == VolumeStatus::stopped ? rgnCancelled : wire(result.status);
        if (report->callbackStatus == rgnWorkLimit)
            report->status = rgnWorkLimit;
        else if (result.status != VolumeStatus::workLimit && report->callbackStatus != rgnReady
                 && report->callbackStatus != rgnCancelled)
            report->status = rgnCallbackFailure;
        return report->status;
    } catch (const std::bad_alloc&) {
        return report->status = rgnAllocationFailure;
    } catch (...) {
        return report->status = rgnNativeFailure;
    }
}
class Visitor final : public VolumeCellSink {
public:
    Visitor(RgnVolumeCellVisitor callback,
            void* user,
            SourceRevision revision,
            WorkContext& context,
            uint32_t& status)
        : callback_(callback), user_(user), revision_(revision), context_(context),
          status_(status) {}
    bool offer(const VolumeCell& value) override {
        if (!context_.work.consume(1))
            return false;
        const auto output = cell(value, revision_);
        uint64_t work{};
        try {
            status_ =
                callback_(user_, &output, context_.work.limit() - context_.work.used(), &work);
        } catch (...) {
            status_ = rgnCallbackFailure;
        }
        if (!context_.work.consume(work))
            return false;
        return status_ == rgnReady;
    }

private:
    RgnVolumeCellVisitor callback_;
    void* user_;
    SourceRevision revision_;
    WorkContext& context_;
    uint32_t& status_;
};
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
RgnStatus rgnVolumeInspect(const RgnVolume* volume, RgnVolumeInfo* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = geometry::access(volume); status != rgnReady)
        return status;
    const CallGuard guard;
    if (const auto status = geometry::hostVolumeState(*volume); status != VolumeStatus::ready)
        return wire(status);
    const auto& v = *volume->value_;
    *output = {geometry::revisionWire(v.revision()),
               wire(v.origin()),
               {wire(v.bounds().minimum()), wire(v.bounds().maximum())},
               v.settings().maximumDepth,
               v.fullyKnown() ? 1U : 0U,
               statistics(v.statistics()),
               volume->external_ ? rgnVolumeStorageExternal : rgnVolumeStorageNative,
               0,
               volume->declaredExternalBytes_};
    return rgnReady;
}
RgnStatus rgnVolumeLocate(const RgnVolume* volume,
                          RgnVec3 point,
                          const RgnVolumeQueryLimits* limits,
                          RgnVolumeCellResult* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    return query(volume, limits, &output->report, [&](WorkContext& context) {
        const auto result = volume->value_->locate(vector(point), context);
        if (result.status == VolumeStatus::ready && result.cell) {
            output->cell = cell(*result.cell, volume->value_->revision());
            output->hasCell = 1;
        }
        return VolumeVisitResult{result.status == VolumeStatus::ready && !result.cell
                                     ? VolumeStatus::invalidInput
                                     : result.status,
                                 result.statistics};
    });
}
RgnStatus rgnVolumeCellRead(const RgnVolume* volume,
                            const RgnVolumeCellRef* reference,
                            const RgnVolumeQueryLimits* limits,
                            RgnVolumeCellResult* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    // The qualified input may be output->cell.reference from the prior locate.
    // Preserve this fixed-size value before initializing the result (O(1) stack).
    const bool present = reference != nullptr;
    const auto selected = present ? *reference : RgnVolumeCellRef{};
    *output = {};
    return query(volume, limits, &output->report, [&](WorkContext& context) {
        if (!present || selected.reserved)
            return VolumeVisitResult{VolumeStatus::invalidInput, {}};
        if (revision(selected.revision) != volume->value_->revision())
            return VolumeVisitResult{VolumeStatus::stale, {}};
        const auto result = volume->value_->cell({selected.value}, limits->scratchBytes, context);
        if (result.status == VolumeStatus::ready && result.cell) {
            output->cell = cell(*result.cell, volume->value_->revision());
            output->hasCell = 1;
        }
        return VolumeVisitResult{result.status == VolumeStatus::ready && !result.cell
                                     ? VolumeStatus::invalidInput
                                     : result.status,
                                 result.statistics};
    });
}
RgnStatus rgnVolumeClassifyRegion(const RgnVolume* volume,
                                  const RgnBounds* bounds,
                                  const RgnVolumeQueryLimits* limits,
                                  RgnVolumeRegionResult* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    return query(volume, limits, &output->report, [&](WorkContext& context) {
        const auto box = bounds
                             ? Aabb::fromCorners(vector(bounds->minimum), vector(bounds->maximum))
                             : std::nullopt;
        if (!box)
            return VolumeVisitResult{VolumeStatus::invalidInput, {}};
        const auto result = volume->value_->classify(*box, limits->scratchBytes, context);
        if (result.check.status == VolumeStatus::ready) {
            output->region = region(result.check.region);
            output->hasRegion = 1;
        }
        return VolumeVisitResult{result.check.status, result.statistics};
    });
}
RgnStatus rgnVolumeVisit(const RgnVolume* volume,
                         const RgnBounds* bounds,
                         const RgnVolumeQueryLimits* limits,
                         RgnVolumeCellVisitor visitor,
                         void* user,
                         RgnVolumeQueryReport* output) {
    return query(volume, limits, output, [&](WorkContext& context) {
        const auto box = bounds
                             ? Aabb::fromCorners(vector(bounds->minimum), vector(bounds->maximum))
                             : std::nullopt;
        if (!box || !visitor)
            return VolumeVisitResult{VolumeStatus::invalidInput, {}};
        Visitor sink(visitor, user, volume->value_->revision(), context, output->callbackStatus);
        // Delegates the bounded native traversal. One fixed wire cell per offer;
        // no copied tree, retained query or callback snapshot. Native depth/cell
        // traversal/scratch are reported by the kernel; host allocations excluded.
        return volume->value_->visit(*box, sink, limits->scratchBytes, context);
    });
}
RgnStatus rgnVolumeDestroy(RgnVolume* volume) {
    if (const auto status = geometry::access(volume); status != rgnReady)
        return status;
    const CallGuard guard;
    if (volume->external_ && volume->value_.use_count() != 1)
        return rgnAuthorityUnresolved;
    delete volume;
    return rgnReady;
}
