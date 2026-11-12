// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/ground.h>
#include <rgn/planning/ground_search.h>
#include <rgn/planning/search_registry.h>
#include "support/tracking_resource.h"
#include <array>
#include <bit>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include <cstdio>

namespace {
using namespace rgn;
using rgn_tests::TrackingResource;
constexpr std::uint64_t credits = 100000;
const GroundImportLimits limits{100, 100, 100, 65536};
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
struct Fixture {
    std::vector<Vec3> vertices{{0, 0, 0}, {0, 0, 2}, {2, 0, 2}, {2, 0, 0}, {4, 0, 2}, {4, 0, 0}};
    std::vector<GroundPolygon> polygons{{0, 4, {1, 0, 1}}, {4, 4, {3, 0, 1}}};
    std::vector<GroundCorner> corners{
        {0, {}}, {1, {}}, {2, 1}, {3, {}}, {3, 0}, {2, {}}, {4, {}}, {5, {}}};
    GroundFrame frame{{0, 0, 0}, GroundUpAxis::positiveY};
    GroundSettings settings{.5, .25, 1, .2, .5, 45, 1.3F, 12, 0, 0, 6, 1e-5};
    SourceRevision revision{7, 1};
    GroundTopologyInput input() const {
        return {vertices, polygons, corners, frame, settings, revision};
    }
};
GroundImportResult imported(const Fixture& fixture,
                            TrackingResource& memory,
                            GroundImportLimits caps = limits,
                            std::uint64_t work = credits) {
    WorkBudget budget(work);
    return importGroundMesh(fixture.input(), caps, budget, memory);
}
void values() {
    TrackingResource memory;
    Fixture fixture;
    fixture.vertices[0].x = -0.;
    fixture.vertices.push_back({std::numeric_limits<double>::denorm_min(), 0, 1});
    auto result = imported(fixture, memory);
    require(result.status == GroundImportStatus::imported && result.mesh
                && result.issue == GroundImportIssue::none,
            "owned imported topology");
    require(result.statistics.retainedBytes == memory.live
                && result.statistics.peakRetainedBytes == memory.peak,
            "measured memory");
    require(result.mesh->vertices().data() != fixture.vertices.data()
                && result.mesh->polygons().data() != fixture.polygons.data(),
            "no host array retained");
    for (std::size_t i = 0; i < fixture.vertices.size(); ++i) {
        const auto a = std::bit_cast<std::array<std::uint64_t, 3>>(fixture.vertices[i]);
        const auto b = std::bit_cast<std::array<std::uint64_t, 3>>(result.mesh->vertices()[i]);
        require(a == b, "exact local double components");
    }
    fixture.vertices[0] = {99, 99, 99};
    fixture.settings.bodyHeight = 2;
    fixture.revision.revision = 2;
    require(result.mesh->vertices()[0].x == 0 && result.mesh->settings().bodyHeight == 1
                && result.mesh->revision() == SourceRevision{7, 1},
            "immutable snapshot");
    result.mesh.reset();
    require(memory.live == 0, "owner deallocated");
}
void contracts() {
    const auto invalid = GroundImportStatus::invalidInput;
    for (unsigned fault = 0; fault < 10; ++fault) {
        Fixture fixture;
        if (fault == 0)
            fixture.vertices[0].x = std::numeric_limits<double>::quiet_NaN();
        if (fault == 1)
            fixture.corners[0].vertex = 99;
        if (fault == 2)
            fixture.corners[0].neighbor = 99;
        if (fault == 3)
            fixture.polygons[0].firstCorner = 99;
        if (fault == 4)
            fixture.polygons[0].cornerCount = 2;
        if (fault == 5)
            fixture.polygons[0].center.y = std::numeric_limits<double>::infinity();
        if (fault == 6)
            fixture.corners[1].vertex = fixture.corners[0].vertex;
        if (fault == 7)
            fixture.revision.identity = 0;
        if (fault == 8)
            fixture.frame.up = static_cast<GroundUpAxis>(99);
        if (fault == 9)
            fixture.settings.cellSize = 0;
        TrackingResource memory;
        auto result = imported(fixture, memory);
        require(result.status == (fault == 9 ? GroundImportStatus::invalidSettings : invalid)
                    && !result.mesh && memory.live == 0,
                "invalid structure refused");
        if (fault < 7)
            require(result.element.has_value(), "record issue index");
        require(result.issue != GroundImportIssue::none, "issue retained");
    }
    Fixture fixture;
    TrackingResource memory;
    fixture.polygons[1].firstCorner = 0; // overlapping/non-packed spans are legal
    fixture.corners[4].neighbor.reset(); // adjacency need not be reciprocal
    auto result = imported(fixture, memory);
    require(result.status == GroundImportStatus::imported, "no undocumented packing requirement");
    result.mesh.reset();
    fixture.vertices.clear();
    fixture.polygons.clear();
    fixture.corners.clear();
    result = imported(fixture, memory);
    require(result.status == GroundImportStatus::empty && !result.mesh && memory.live == 0,
            "empty is not a mesh");
}
void precision() {
    Fixture fixture;
    TrackingResource memory;
    fixture.frame.origin = {1e12, -1e12, 1e12};
    auto result = imported(fixture, memory);
    require(result.mesh && result.mesh->vertices()[2].x == 2
                && result.mesh->frame().origin == fixture.frame.origin,
            "large origin local data");
    result.mesh.reset();
    fixture.frame.origin = {1e16, 0, 0};
    fixture.vertices[0].x = .25;
    result = imported(fixture, memory);
    require(result.status == GroundImportStatus::precisionLoss
                && result.issue == GroundImportIssue::vertex && result.element == 0 && !result.mesh,
            "world round trip honors public error bound");
    fixture = Fixture{};
    fixture.vertices[0].x = -std::numeric_limits<double>::max();
    fixture.vertices[1].x = std::numeric_limits<double>::max();
    result = imported(fixture, memory);
    require(result.status == GroundImportStatus::numericRange
                && result.issue == GroundImportIssue::edge && !result.mesh,
            "nonrepresentable edge");
    require(memory.live == 0, "numeric refusal owns nothing");
}
struct ThrowingResource final : std::pmr::memory_resource {
    void* do_allocate(std::size_t, std::size_t) override {
        throw std::runtime_error("upstream marker");
    }
    void do_deallocate(void*, std::size_t, std::size_t) override {}
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
void resources() {
    Fixture fixture;
    TrackingResource memory;
    auto built = imported(fixture, memory);
    require(built.mesh != nullptr, "baseline import");
    const auto work = built.statistics.work, bytes = built.statistics.peakRetainedBytes;
    built.mesh.reset();
    auto caps = limits;
    caps.maximumRetainedBytes = bytes;
    auto exact = imported(fixture, memory, caps, work);
    require(exact.mesh != nullptr, "exact work/retained grants");
    exact.mesh.reset();
    for (unsigned fault = 0; fault < 5; ++fault) {
        caps = limits;
        std::uint64_t budget = work;
        if (fault == 0)
            --budget;
        if (fault == 1)
            caps.maximumRetainedBytes = bytes - 1;
        if (fault == 2)
            caps.maximumVertices = fixture.vertices.size() - 1;
        if (fault == 3)
            caps.maximumPolygons = fixture.polygons.size() - 1;
        if (fault == 4)
            caps.maximumCorners = fixture.corners.size() - 1;
        const GroundImportStatus reasons[]{GroundImportStatus::workLimit,
                                           GroundImportStatus::retainedMemoryLimit,
                                           GroundImportStatus::vertexLimit,
                                           GroundImportStatus::polygonLimit,
                                           GroundImportStatus::cornerLimit};
        auto result = imported(fixture, memory, caps, budget);
        require(result.status == reasons[fault] && !result.mesh && memory.live == 0
                    && result.statistics.retainedBytes == 0,
                "bounded refusal no leak");
    }
    for (std::size_t allocations = 0; allocations < 3; ++allocations) {
        memory.successfulLimit = memory.allocations + allocations;
        auto failed = imported(fixture, memory);
        require(failed.status == GroundImportStatus::allocationFailure && !failed.mesh
                    && memory.live == 0,
                "upstream bad_alloc cleanup");
    }
    ThrowingResource broken;
    WorkBudget budget(credits);
    auto failed = importGroundMesh(fixture.input(), limits, budget, broken);
    require(failed.status == GroundImportStatus::resourceFailure && !failed.mesh,
            "upstream failure classified");
    memory.successfulLimit = std::numeric_limits<std::size_t>::max();
    WorkBudget shared(work + 5);
    require(shared.consume(5), "prior grant work");
    auto result = importGroundMesh(fixture.input(), limits, shared, memory);
    require(result.mesh && result.statistics.work == work && shared.used() == work + 5,
            "same cumulative budget, delta statistics");
}
SearchReport
route(const GroundMesh& mesh, std::uint32_t start, std::uint32_t goal, std::string_view key) {
    GroundSearchSpace source(mesh, goal, {17, 1});
    WorkBudget work(credits);
    SearchRegistry registry;
    auto query = registry.create(
        key, source, {start}, work, {100, 100, 65536}, *std::pmr::new_delete_resource());
    require(query.query != nullptr, "real search owner");
    auto report = query.query->advance(credits);
    if (report.status == SearchStatus::found) {
        std::vector<SearchPathStep> path(report.pathSize);
        require(query.query->copyPath(path) == SearchCopyStatus::copied && path.size() == 2
                    && path[1].action.has_value(),
                "native connectivity path");
    }
    return report;
}
void consumers() {
    Fixture fixture;
    fixture.corners[4].neighbor.reset();
    TrackingResource memory;
    auto importedMesh = imported(fixture, memory);
    require(importedMesh.mesh != nullptr, "consumer import");
    for (const auto key : {searchAlgorithms::aStar, searchAlgorithms::dijkstra}) {
        auto forward = route(*importedMesh.mesh, 0, 1, key);
        require(forward.status == SearchStatus::found && forward.cost == 2,
                "exact imported graph cost");
        require(route(*importedMesh.mesh, 1, 0, key).status == SearchStatus::noPath,
                "directed neighbor preserved");
    }
}
} // namespace
int main(int argc, char** argv) {
    try {
        if (argc != 2)
            return 2;
        const std::string category = argv[1];
        if (category == "values")
            values();
        else if (category == "contracts")
            contracts();
        else if (category == "precision")
            precision();
        else if (category == "resources")
            resources();
        else if (category == "consumers")
            consumers();
        else
            return 2;
        std::printf("PASS ground import %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
