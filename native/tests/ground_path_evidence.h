#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_path.h>

#include <chrono>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>

namespace ground_test {

using Clock = std::chrono::steady_clock;
inline double elapsedMs(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

struct Timings {
    double referenceBuildMs{};
    double streamBuildMs{};
    double referenceQueryMs{};
    double streamQueryMs{};
};

// Check both directions of the contract: every selected transition cell has exactly one
// action occurrence, and every action has the same snapshot identity and exact endpoints.
inline bool selectedActionsMatch(const beyond_the_stars::Path& path) {
    if (!beyond_the_stars::validPathDiscontinuities(path))
        return false;
    std::size_t occurrences{};
    for (const auto& span : path.topology) {
        if (!span.geometry.valid())
            return false;
        for (const auto& cell : span.geometry.cells()) {
            if (!cell.transition)
                continue;
            if (cell.vertexCount != 2 || occurrences >= path.discontinuities.size())
                return false;
            const auto& action = path.discontinuities[occurrences++];
            if (action.source != span.geometry.snapshot->source
                || action.reference != cell.reference || action.entryPathPoint < span.firstPathPoint
                || action.exitPathPoint > span.lastPathPoint)
                return false;
            const auto& vertices = span.geometry.snapshot->vertices;
            const auto a = vertices[cell.firstVertex];
            const auto b = vertices[cell.firstVertex + 1];
            const auto entry = path.points[action.entryPathPoint].position;
            const auto exit = path.points[action.exitPathPoint].position;
            if (!((a == entry && b == exit) || (b == entry && a == exit)))
                return false;
        }
    }
    return occurrences == path.discontinuities.size();
}

// Optional diagnostic output only. Full-precision native values, no smoothing or inferred arcs.
inline void writeEvidence(const std::string& filename,
                          std::span<const beyond_the_stars::Triangle> triangles,
                          const beyond_the_stars::Path& reference,
                          const beyond_the_stars::Path& streamed,
                          float tileSize,
                          std::span<const beyond_the_stars::GroundDebugPolygon> navmesh,
                          const Timings& timings,
                          std::span<const beyond_the_stars::Vec3> requestedEndpoints = {}) {
    std::ofstream output(filename);
    output << std::setprecision(std::numeric_limits<float>::max_digits10);
    const auto point = [&](beyond_the_stars::Vec3 value) {
        output << '[' << value.x << ',' << value.y << ',' << value.z << ']';
    };
    const auto path = [&](const beyond_the_stars::Path& value) {
        output << "{\"length\":" << value.length << ",\"points\":[";
        for (std::size_t i = 0; i < value.points.size(); ++i) {
            if (i != 0)
                output << ',';
            point(value.points[i].position);
        }
        output << "],\"actions\":[";
        for (std::size_t i = 0; i < value.discontinuities.size(); ++i) {
            if (i != 0)
                output << ',';
            const auto& action = value.discontinuities[i];
            output << "{\"source\":" << action.source << ",\"reference\":" << action.reference
                   << ",\"entry\":" << action.entryPathPoint << ",\"exit\":" << action.exitPathPoint
                   << '}';
        }
        output << "],\"corridor\":[";
        bool firstCell = true;
        for (const auto& span : value.topology) {
            for (const auto& cell : span.geometry.cells()) {
                if (cell.transition)
                    continue;
                if (!firstCell)
                    output << ',';
                firstCell = false;
                output << "{\"source\":" << span.geometry.snapshot->source
                       << ",\"reference\":" << cell.reference << ",\"vertices\":[";
                for (std::size_t i = 0; i < cell.boundaryVertexCount; ++i) {
                    if (i != 0)
                        output << ',';
                    point(span.geometry.snapshot->vertices[cell.firstVertex + i]);
                }
                output << "],\"triangles\":[";
                for (std::size_t i = 0; i < cell.triangleCount; ++i) {
                    if (i != 0)
                        output << ',';
                    output << '[';
                    const auto& triangle =
                        span.geometry.snapshot->triangles[cell.firstTriangle + i];
                    for (std::size_t corner = 0; corner < 3; ++corner) {
                        if (corner != 0)
                            output << ',';
                        point(span.geometry.snapshot->vertices[triangle[corner]]);
                    }
                    output << ']';
                }
                output << "]}";
            }
        }
        output << "]}";
    };
    output << "{\"timings_ms\":{\"reference_build\":" << timings.referenceBuildMs
           << ",\"stream_build\":" << timings.streamBuildMs
           << ",\"reference_query\":" << timings.referenceQueryMs
           << ",\"stream_query\":" << timings.streamQueryMs << "},\"tile_size\":" << tileSize
           << ",\"triangles\":[";
    for (std::size_t i = 0; i < triangles.size(); ++i) {
        if (i != 0)
            output << ',';
        output << '[';
        point(triangles[i].a);
        output << ',';
        point(triangles[i].b);
        output << ',';
        point(triangles[i].c);
        output << ']';
    }
    output << "],\"navigation_mesh\":[";
    for (std::size_t i = 0; i < navmesh.size(); ++i) {
        if (i != 0)
            output << ',';
        output << '[';
        for (std::size_t vertex = 0; vertex < navmesh[i].vertexCount; ++vertex) {
            if (vertex != 0)
                output << ',';
            point(navmesh[i].vertices[vertex]);
        }
        output << ']';
    }
    output << "],\"reference\":";
    path(reference);
    if (!requestedEndpoints.empty()) {
        output << ",\"requested_endpoints\":[";
        for (std::size_t index = 0; index < requestedEndpoints.size(); ++index) {
            if (index != 0)
                output << ',';
            point(requestedEndpoints[index]);
        }
        output << ']';
    }
    output << ",\"streamed\":";
    path(streamed);
    output << "}\n";
    if (!output)
        throw std::runtime_error("cannot write Ground test evidence: " + filename);
}

} // namespace ground_test
