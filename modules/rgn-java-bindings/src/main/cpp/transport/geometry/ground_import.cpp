// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "resources.h"
#include <rgn/support/quota_resource.h>
#include <utility>
#include <vector>

using namespace rgn;
using namespace rgn_java;
namespace {
std::pair<RgnStatus, uint32_t> outcome(GroundImportStatus value) noexcept {
    switch (value) {
        case GroundImportStatus::imported:
            return {rgnReady, rgnMeshImportImported};
        case GroundImportStatus::empty:
            return {rgnNoPath, rgnMeshImportEmpty};
        case GroundImportStatus::invalidInput:
            return {rgnInvalid, rgnMeshImportInvalidInput};
        case GroundImportStatus::invalidSettings:
            return {rgnInvalid, rgnMeshImportInvalidSettings};
        case GroundImportStatus::precisionLoss:
            return {rgnNumericRange, rgnMeshImportPrecisionLoss};
        case GroundImportStatus::numericRange:
            return {rgnNumericRange, rgnMeshImportNumericRange};
        case GroundImportStatus::workLimit:
            return {rgnWorkLimit, rgnMeshImportWorkLimit};
        case GroundImportStatus::vertexLimit:
            return {rgnMemoryLimit, rgnMeshImportVertexLimit};
        case GroundImportStatus::polygonLimit:
            return {rgnMemoryLimit, rgnMeshImportPolygonLimit};
        case GroundImportStatus::cornerLimit:
            return {rgnMemoryLimit, rgnMeshImportCornerLimit};
        case GroundImportStatus::retainedMemoryLimit:
            return {rgnMemoryLimit, rgnMeshImportRetainedMemoryLimit};
        case GroundImportStatus::allocationFailure:
            return {rgnAllocationFailure, rgnMeshImportAllocationFailure};
        case GroundImportStatus::resourceFailure:
            return {rgnNativeFailure, rgnMeshImportResourceFailure};
    }
    return {rgnNativeFailure, rgnMeshImportUnavailable};
}
uint32_t issue(GroundImportIssue value) noexcept {
    switch (value) {
        case GroundImportIssue::none:
            return rgnMeshImportIssueNone;
        case GroundImportIssue::revision:
            return rgnMeshImportIssueRevision;
        case GroundImportIssue::frame:
            return rgnMeshImportIssueFrame;
        case GroundImportIssue::settings:
            return rgnMeshImportIssueSettings;
        case GroundImportIssue::vertex:
            return rgnMeshImportIssueVertex;
        case GroundImportIssue::polygon:
            return rgnMeshImportIssuePolygon;
        case GroundImportIssue::corner:
            return rgnMeshImportIssueCorner;
        case GroundImportIssue::edge:
            return rgnMeshImportIssueEdge;
    }
    return UINT32_MAX;
}
bool reserve(uint64_t& remaining, uint64_t count, std::size_t bytes) noexcept {
    if (count > static_cast<uint64_t>(PTRDIFF_MAX) / bytes || count > remaining / bytes)
        return false;
    remaining -= count * bytes;
    return true;
}
}
RgnStatus rgnGroundMeshImport(const RgnGroundMeshImportInput* input,
                              RgnGroundMesh** output,
                              RgnGroundMeshImportReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (!input || input->reserved || !input->settings || (input->vertexCount && !input->vertices)
        || (input->polygonCount && !input->polygons) || (input->cornerCount && !input->corners))
        return report->status = rgnInvalid;
    const auto up = groundUpAxis(input->up);
    if (!up) {
        report->issue = rgnMeshImportIssueFrame;
        return report->status = rgnInvalid;
    }
    auto bytes = input->inputBytes;
    if (input->vertexCount > static_cast<uint64_t>(PTRDIFF_MAX) / sizeof(RgnVec3)
        || input->polygonCount > static_cast<uint64_t>(PTRDIFF_MAX) / sizeof(RgnGroundPolygon)
        || input->cornerCount > static_cast<uint64_t>(PTRDIFF_MAX) / sizeof(RgnGroundCorner)
        || !reserve(bytes, input->vertexCount, sizeof(Vec3))
        || !reserve(bytes, input->polygonCount, sizeof(GroundPolygon))
        || !reserve(bytes, input->cornerCount, sizeof(GroundCorner)))
        return report->status = rgnMemoryLimit;
    const CallGuard guard;
    WorkBudget work(input->work);
    const geometry::WorkReporter observed{work, report->work};
    QuotaResource conversion(input->inputBytes, *std::pmr::new_delete_resource());
    const auto finish = [&](RgnStatus status) {
        report->conversionBytes = conversion.peak();
        return report->status = status;
    };
    if (!work.consume(1))
        return finish(rgnWorkLimit);
    try {
        // V+P+C records: O(V+P+C) temporary conversion under inputBytes/work,
        // then one kernel-owned copy under retainedBytes. No aliasing C structs
        // as C++ objects, retained input pointers, query cache or per-agent copy.
        std::pmr::vector<Vec3> vertices(&conversion);
        std::pmr::vector<GroundPolygon> polygons(&conversion);
        std::pmr::vector<GroundCorner> corners(&conversion);
        vertices.reserve(input->vertexCount);
        polygons.reserve(input->polygonCount);
        corners.reserve(input->cornerCount);
        for (const auto& v : std::span(input->vertices, input->vertexCount)) {
            if (!work.consume(1))
                return finish(rgnWorkLimit);
            vertices.push_back(vector(v));
        }
        for (const auto& p : std::span(input->polygons, input->polygonCount)) {
            if (!work.consume(1))
                return finish(rgnWorkLimit);
            polygons.push_back({p.firstCorner, p.cornerCount, vector(p.center)});
        }
        for (const auto& c : std::span(input->corners, input->cornerCount)) {
            if (!work.consume(1))
                return finish(rgnWorkLimit);
            if (c.reserved || c.hasNeighbor > 1 || (!c.hasNeighbor && c.neighbor)) {
                report->detail = rgnMeshImportInvalidInput;
                report->issue = rgnMeshImportIssueCorner;
                report->hasElement = 1;
                report->element = corners.size();
                return finish(rgnInvalid);
            }
            corners.push_back({c.vertex, c.hasNeighbor ? std::optional{c.neighbor} : std::nullopt});
        }
        const auto& s = *input->settings;
        const GroundSettings settings{s.cellSize,
                                      s.cellHeight,
                                      s.bodyHeight,
                                      s.bodyRadius,
                                      s.climb,
                                      s.slopeDegrees,
                                      s.contourErrorCells,
                                      s.edgeLengthCells,
                                      s.minimumRegionCells,
                                      s.mergeRegionCells,
                                      s.verticesPerPolygon,
                                      s.inputError};
        auto result = importGroundMesh({vertices,
                                        polygons,
                                        corners,
                                        {vector(input->origin), *up},
                                        settings,
                                        revision(input->revision)},
                                       {input->maximumVertices,
                                        input->maximumPolygons,
                                        input->maximumCorners,
                                        input->retainedBytes},
                                       work,
                                       *std::pmr::new_delete_resource());
        const auto [status, detail] = outcome(result.status);
        report->detail = detail;
        report->issue = issue(result.issue);
        report->hasElement = result.element ? 1U : 0U;
        report->element = result.element.value_or(0);
        report->retainedBytes = result.statistics.retainedBytes;
        report->peakRetainedBytes = result.statistics.peakRetainedBytes;
        report->controlBytes = result.statistics.controlBytes;
        if (!result.mesh)
            return finish(status);
        if (status != rgnReady)
            return finish(rgnNativeFailure);
        auto handle = std::make_unique<RgnGroundMesh>();
        handle->value_ = std::shared_ptr<const GroundMesh>(std::move(result.mesh));
        handle->statistics_.work = result.statistics.work;
        handle->statistics_.retainedBytes = result.statistics.retainedBytes;
        handle->statistics_.peakRetainedBytes = result.statistics.peakRetainedBytes;
        handle->statistics_.controlBytes = result.statistics.controlBytes;
        report->transportControlBytes = sizeof(RgnGroundMesh);
        *output = handle.release();
        return finish(rgnReady);
    } catch (const std::bad_alloc&) {
        report->retainedBytes = 0;
        report->controlBytes = 0;
        return finish(conversion.exhausted() ? rgnMemoryLimit : rgnAllocationFailure);
    } catch (...) {
        report->retainedBytes = 0;
        report->controlBytes = 0;
        return finish(rgnNativeFailure);
    }
}
