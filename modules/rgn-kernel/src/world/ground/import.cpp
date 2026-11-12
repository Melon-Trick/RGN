// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/ground.h>
#include <rgn/support/quota_resource.h>
#include <cmath>
#include <limits>
#include <vector>

namespace rgn {
namespace {
using Status = GroundImportStatus;
using Issue = GroundImportIssue;
struct Failure {
    Status status;
    Issue issue;
    std::optional<std::size_t> element;
};
void require(bool value,
             Status status,
             Issue issue = Issue::none,
             std::optional<std::size_t> element = {}) {
    if (!value)
        throw Failure{status, issue, element};
}
void charge(WorkBudget& work) {
    require(work.consume(1), Status::workLimit);
}
void representable(Vec3 local, const GroundTopologyInput& input, Issue issue, std::size_t index) {
    const auto world = input.frame.toWorld(local);
    require(world.has_value(), Status::numericRange, issue, index);
    const auto returned = input.frame.toLocal(*world);
    require(returned.has_value(), Status::numericRange, issue, index);
    const auto error = input.settings.maximumInputError;
    require(std::abs(returned->x - local.x) <= error && std::abs(returned->y - local.y) <= error
                && std::abs(returned->z - local.z) <= error,
            Status::precisionLoss,
            issue,
            index);
}
template <class T>
void representable(std::span<const T> values, Issue issue) {
    require(values.size() <= static_cast<std::size_t>(PTRDIFF_MAX) / sizeof(T),
            Status::numericRange,
            issue);
}
class ImportedMesh final : public GroundMesh {
public:
    ImportedMesh(const GroundTopologyInput& input,
                 std::size_t bytes,
                 std::pmr::memory_resource& upstream)
        : memory_(bytes, upstream), vertices_(&memory_), polygons_(&memory_), corners_(&memory_),
          frame_(input.frame), settings_(input.settings), revision_(input.revision) {}
    std::span<const Vec3> vertices() const noexcept override {
        return vertices_;
    }
    std::span<const GroundPolygon> polygons() const noexcept override {
        return polygons_;
    }
    std::span<const GroundCorner> corners() const noexcept override {
        return corners_;
    }
    GroundFrame frame() const noexcept override {
        return frame_;
    }
    GroundSettings settings() const noexcept override {
        return settings_;
    }
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    void copy(const GroundTopologyInput& input, WorkBudget& work) {
        copy(input.vertices, vertices_, work);
        copy(input.polygons, polygons_, work);
        copy(input.corners, corners_, work);
    }
    GroundImportStatistics statistics(std::uint64_t work) const noexcept {
        return {work, memory_.resident(), memory_.peak(), sizeof(ImportedMesh)};
    }
    bool exhausted() const noexcept {
        return memory_.exhausted();
    }

private:
    template <class T>
    static void copy(std::span<const T> source, std::pmr::vector<T>& output, WorkBudget& work) {
        output.reserve(source.size());
        for (const auto& value : source) {
            charge(work);
            output.push_back(value);
        }
    }
    QuotaResource memory_;
    std::pmr::vector<Vec3> vertices_;
    std::pmr::vector<GroundPolygon> polygons_;
    std::pmr::vector<GroundCorner> corners_;
    const GroundFrame frame_;
    const GroundSettings settings_;
    const SourceRevision revision_;
};
void validate(const GroundTopologyInput& input, GroundImportLimits limits, WorkBudget& work) {
    charge(work);
    require(
        input.revision.identity && input.revision.revision, Status::invalidInput, Issue::revision);
    require(
        input.frame.toLocal(input.frame.origin).has_value(), Status::invalidInput, Issue::frame);
    require(input.settings.valid(), Status::invalidSettings, Issue::settings);
    require(input.vertices.size() <= limits.maximumVertices, Status::vertexLimit, Issue::vertex);
    require(input.polygons.size() <= limits.maximumPolygons, Status::polygonLimit, Issue::polygon);
    require(input.corners.size() <= limits.maximumCorners, Status::cornerLimit, Issue::corner);
    representable(input.vertices, Issue::vertex);
    representable(input.polygons, Issue::polygon);
    representable(input.corners, Issue::corner);
    require(input.polygons.size() <= std::numeric_limits<std::uint32_t>::max(),
            Status::numericRange,
            Issue::polygon);
    if (input.vertices.empty() && input.polygons.empty() && input.corners.empty())
        throw Failure{Status::empty, Issue::none, {}};
    require(!input.vertices.empty(), Status::invalidInput, Issue::vertex);
    require(!input.polygons.empty(), Status::invalidInput, Issue::polygon);
    require(!input.corners.empty(), Status::invalidInput, Issue::corner);
    for (std::size_t index = 0; index < input.vertices.size(); ++index) {
        charge(work);
        const auto value = input.vertices[index];
        require(value.finite(), Status::invalidInput, Issue::vertex, index);
        representable(value, input, Issue::vertex, index);
    }
    for (std::size_t index = 0; index < input.corners.size(); ++index) {
        charge(work);
        const auto& value = input.corners[index];
        require(value.vertex < input.vertices.size()
                    && (!value.neighbor || *value.neighbor < input.polygons.size()),
                Status::invalidInput,
                Issue::corner,
                index);
    }
    for (std::size_t index = 0; index < input.polygons.size(); ++index) {
        charge(work);
        const auto& polygon = input.polygons[index];
        require(polygon.center.finite() && polygon.cornerCount >= 3
                    && polygon.cornerCount
                           <= static_cast<std::size_t>(input.settings.maximumVerticesPerPolygon)
                    && polygon.firstCorner <= input.corners.size()
                    && polygon.cornerCount <= input.corners.size() - polygon.firstCorner,
                Status::invalidInput,
                Issue::polygon,
                index);
        representable(polygon.center, input, Issue::polygon, index);
        for (std::size_t edge = 0; edge < polygon.cornerCount; ++edge) {
            charge(work);
            const auto current = polygon.firstCorner + edge;
            const auto next = polygon.firstCorner + (edge + 1) % polygon.cornerCount;
            const auto delta = input.vertices[input.corners[next].vertex]
                               - input.vertices[input.corners[current].vertex];
            const auto length = delta.length();
            require(std::isfinite(length), Status::numericRange, Issue::edge, current);
            require(length > 0, Status::invalidInput, Issue::edge, current);
        }
    }
}
} // namespace
GroundImportResult importGroundMesh(const GroundTopologyInput& input,
                                    GroundImportLimits limits,
                                    WorkBudget& work,
                                    std::pmr::memory_resource& upstream) {
    const auto start = work.used();
    std::unique_ptr<ImportedMesh> mesh;
    Status status = Status::resourceFailure;
    Issue issue = Issue::none;
    std::optional<std::size_t> element;
    try {
        // V vertices, P polygons, C corners, E total corners in polygon spans:
        // O(V+P+C+E) validation/copy time, O(V+P+C) retained payload, O(1)
        // auxiliary validation state. Shared/non-packed spans may make E>C.
        // Every record/edge/copy consumes work. No OGC geometry proof or
        // physical/host/allocator work, sorting, clipping or ID rewriting.
        validate(input, limits, work);
        mesh = std::make_unique<ImportedMesh>(input, limits.maximumRetainedBytes, upstream);
        mesh->copy(input, work);
        const auto statistics = mesh->statistics(work.used() - start);
        return {Status::imported, Issue::none, {}, std::move(mesh), statistics};
    } catch (const Failure& failure) {
        status = failure.status;
        issue = failure.issue;
        element = failure.element;
    } catch (const std::bad_alloc&) {
        status =
            mesh && mesh->exhausted() ? Status::retainedMemoryLimit : Status::allocationFailure;
    } catch (...) {
        status = Status::resourceFailure;
    }
    const auto peak = mesh ? mesh->statistics(work.used() - start).peakRetainedBytes : 0;
    // No candidate escapes refusal; only the observed transient retained peak survives.
    return {status, issue, element, {}, {work.used() - start, 0, peak, 0}};
}
} // namespace rgn
