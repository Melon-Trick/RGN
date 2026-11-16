// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "resources.h"

using namespace rgn;
using namespace rgn_java;
namespace {
uint32_t detail(GroundBuildStatus status) noexcept {
    switch (status) {
        case GroundBuildStatus::built:
            return rgnMeshBuilt;
        case GroundBuildStatus::empty:
            return rgnMeshEmpty;
        case GroundBuildStatus::invalidInput:
            return rgnMeshInvalidInput;
        case GroundBuildStatus::invalidSettings:
            return rgnMeshInvalidSettings;
        case GroundBuildStatus::precisionLoss:
            return rgnMeshPrecisionLoss;
        case GroundBuildStatus::numericRange:
            return rgnMeshNumericRange;
        case GroundBuildStatus::workLimit:
            return rgnMeshWorkLimit;
        case GroundBuildStatus::cellLimit:
            return rgnMeshCellLimit;
        case GroundBuildStatus::temporaryMemoryLimit:
            return rgnMeshTemporaryMemoryLimit;
        case GroundBuildStatus::retainedMemoryLimit:
            return rgnMeshRetainedMemoryLimit;
        case GroundBuildStatus::allocationFailure:
            return rgnMeshAllocationFailure;
        case GroundBuildStatus::resourceFailure:
            return rgnMeshResourceFailure;
        case GroundBuildStatus::backendFailure:
            return rgnMeshBackendFailure;
        case GroundBuildStatus::reentrant:
            return rgnMeshReentrant;
    }
    return rgnMeshUnavailable;
}
RgnGroundMeshStatistics statistics(const GroundBuildStatistics& s) noexcept {
    return {s.work,
            s.peakTemporaryBytes,
            s.retainedBytes,
            s.peakRetainedBytes,
            s.controlBytes,
            s.cellsX,
            s.cellsZ,
            s.heightVoxels,
            s.radiusVoxels,
            s.climbVoxels,
            s.topologyReused ? 1U : 0U};
}
}
RgnStatus rgnGroundMeshBuild(const RgnGroundMeshBuildInput* input,
                             RgnGroundMesh** output,
                             RgnGroundMeshBuildReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (!input || !input->geometry || input->reserved || input->topologyReuse > 1
        || (input->resident && !input->topologyReuse) || input->geometry->reserved
        || !input->geometry->revision.identity || !input->geometry->revision.revision
        || (input->triangleCount && !input->triangles))
        return report->status = rgnInvalid;
    if (input->resident) {
        if (const auto status = geometry::access(input->resident); status != rgnReady)
            return report->status = status;
    }
    if (input->triangleCount > SIZE_MAX / sizeof(Triangle)
        || input->triangleCount > input->inputBytes / sizeof(Triangle))
        return report->status = rgnMemoryLimit;
    const CallGuard guard;
    WorkBudget work(input->work);
    const geometry::WorkReporter observed{work, report->work};
    try {
        if (!work.consume(input->triangleCount))
            return report->status = rgnWorkLimit;
        report->conversionBytes = input->triangleCount * sizeof(Triangle);
        auto built =
            buildContextGroundGeometry(*input->geometry,
                                       {input->triangles, input->triangleCount},
                                       work,
                                       input->resident ? input->resident->value_.get() : nullptr,
                                       input->topologyReuse != 0);
        report->statistics = statistics(built.statistics);
        report->detail = detail(built.status);
        if (!built.mesh)
            return report->status = built.status == GroundBuildStatus::built ? rgnNativeFailure
                                                                             : wire(built.status);
        auto handle = std::make_unique<RgnGroundMesh>();
        handle->value_ = std::shared_ptr<const GroundMesh>(std::move(built.mesh));
        handle->statistics_ = built.statistics;
        // Fixed handle only. Implementation-dependent shared_ptr control block,
        // upstream allocator overhead and RSS are not included in this counter.
        report->transportControlBytes = sizeof(RgnGroundMesh);
        *output = handle.release();
        return report->status = rgnReady;
    } catch (const std::bad_alloc&) {
        return report->status = rgnAllocationFailure;
    } catch (...) {
        return report->status = rgnNativeFailure;
    }
}
RgnStatus rgnGroundMeshDestroy(RgnGroundMesh* mesh) {
    if (const auto status = geometry::access(mesh); status != rgnReady)
        return status;
    const CallGuard guard;
    delete mesh;
    return rgnReady;
}
