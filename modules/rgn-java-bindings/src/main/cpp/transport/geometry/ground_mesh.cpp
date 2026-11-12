// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "resources.h"
#include <algorithm>
#include <limits>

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
uint32_t up(GroundUpAxis value) noexcept {
    switch (value) {
        case GroundUpAxis::positiveX:
            return rgnPositiveX;
        case GroundUpAxis::positiveY:
            return rgnPositiveY;
        case GroundUpAxis::positiveZ:
            return rgnPositiveZ;
        case GroundUpAxis::negativeX:
            return rgnNegativeX;
        case GroundUpAxis::negativeY:
            return rgnNegativeY;
        case GroundUpAxis::negativeZ:
            return rgnNegativeZ;
    }
    return UINT32_MAX;
}
template <class Output, class Read, class Convert>
RgnStatus page(const RgnGroundMesh* mesh,
               uint64_t first,
               Output* output,
               uint64_t capacity,
               uint64_t work,
               uint64_t* written,
               Read read,
               Convert convert) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!written)
        return rgnInvalid;
    *written = 0;
    if (const auto status = geometry::access(mesh); status != rgnReady)
        return status;
    if (capacity && !output)
        return rgnInvalid;
    const CallGuard guard;
    const auto values = read(*mesh->value_);
    if (first > values.size())
        return rgnInvalid;
    const auto count = std::min<uint64_t>(capacity, values.size() - first);
    if (count > work)
        return rgnWorkLimit;
    // N copied records: O(N) time/caller output, O(1) native stack, no heap or
    // retained cursor. Preflight makes refusal atomic. Backend/host costs excluded.
    for (uint64_t i = 0; i < count; ++i)
        output[i] = convert(values[first + i]);
    *written = count;
    return rgnReady;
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
RgnStatus rgnGroundMeshInspect(const RgnGroundMesh* mesh, RgnGroundMeshInfo* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = geometry::access(mesh); status != rgnReady)
        return status;
    const CallGuard guard;
    const auto& value = *mesh->value_;
    const auto frame = value.frame();
    const auto s = value.settings();
    *output = {geometry::revisionWire(value.revision()),
               wire(frame.origin),
               up(frame.up),
               0,
               {s.cellSize,
                s.cellHeight,
                s.bodyHeight,
                s.bodyRadius,
                s.maximumClimb,
                s.maximumInputError,
                s.maximumSlopeDegrees,
                s.maximumContourErrorCells,
                s.maximumEdgeLengthCells,
                s.minimumRegionAreaCells,
                s.mergeRegionAreaCells,
                s.maximumVerticesPerPolygon},
               statistics(mesh->statistics_),
               value.vertices().size(),
               value.polygons().size(),
               value.corners().size()};
    return rgnReady;
}
RgnStatus rgnGroundMeshVertices(const RgnGroundMesh* mesh,
                                uint64_t first,
                                RgnVec3* output,
                                uint64_t capacity,
                                uint64_t work,
                                uint64_t* written) {
    return page(
        mesh,
        first,
        output,
        capacity,
        work,
        written,
        [](const GroundMesh& m) { return m.vertices(); },
        [](Vec3 v) { return wire(v); });
}
RgnStatus rgnGroundMeshPolygons(const RgnGroundMesh* mesh,
                                uint64_t first,
                                RgnGroundPolygon* output,
                                uint64_t capacity,
                                uint64_t work,
                                uint64_t* written) {
    return page(
        mesh,
        first,
        output,
        capacity,
        work,
        written,
        [](const GroundMesh& m) { return m.polygons(); },
        [](const GroundPolygon& p) {
            return RgnGroundPolygon{p.firstCorner, p.cornerCount, wire(p.center)};
        });
}
RgnStatus rgnGroundMeshCorners(const RgnGroundMesh* mesh,
                               uint64_t first,
                               RgnGroundCorner* output,
                               uint64_t capacity,
                               uint64_t work,
                               uint64_t* written) {
    return page(
        mesh,
        first,
        output,
        capacity,
        work,
        written,
        [](const GroundMesh& m) { return m.corners(); },
        [](const GroundCorner& c) {
            return RgnGroundCorner{c.vertex, c.neighbor.value_or(0), c.neighbor ? 1U : 0U, 0};
        });
}
RgnStatus rgnGroundMeshDestroy(RgnGroundMesh* mesh) {
    if (const auto status = geometry::access(mesh); status != rgnReady)
        return status;
    const CallGuard guard;
    delete mesh;
    return rgnReady;
}
