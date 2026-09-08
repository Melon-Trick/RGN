#include <beyond_the_stars/navigation/navigation.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <random>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "ground_path_evidence.h"

namespace {
using namespace beyond_the_stars;

struct Mesh {
    std::vector<Triangle> triangles;
    Aabb bounds;
};

Mesh readObj(const std::string& filename) {
    std::ifstream input(filename);
    if (!input)
        throw std::runtime_error("cannot read corpus mesh: " + filename);
    std::vector<Vec3> vertices;
    Mesh result;
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream row(line);
        std::string kind;
        row >> kind;
        if (kind == "v") {
            Vec3 point;
            if (!(row >> point.x >> point.z >> point.y) || !point.finite())
                throw std::runtime_error("invalid OBJ vertex");
            if (vertices.empty())
                result.bounds = {point, point};
            result.bounds.min = {std::min(result.bounds.min.x, point.x),
                                 std::min(result.bounds.min.y, point.y),
                                 std::min(result.bounds.min.z, point.z)};
            result.bounds.max = {std::max(result.bounds.max.x, point.x),
                                 std::max(result.bounds.max.y, point.y),
                                 std::max(result.bounds.max.z, point.z)};
            vertices.push_back(point);
        } else if (kind == "f") {
            std::vector<std::size_t> face;
            std::string token;
            while (row >> token) {
                const auto index = std::stoll(token.substr(0, token.find('/')));
                const auto resolved =
                    index > 0 ? index - 1 : static_cast<long long>(vertices.size()) + index;
                if (index == 0 || resolved < 0
                    || static_cast<std::size_t>(resolved) >= vertices.size())
                    throw std::runtime_error("invalid OBJ face index");
                face.push_back(static_cast<std::size_t>(resolved));
            }
            if (face.size() < 3)
                throw std::runtime_error("incomplete OBJ face");
            // Swapping Y/Z changes handedness: reverse winding after fan triangulation.
            for (std::size_t corner = 2; corner < face.size(); ++corner)
                result.triangles.push_back(
                    {vertices[face[0]], vertices[face[corner]], vertices[face[corner - 1]]});
        }
        if (vertices.size() > 1'000'000 || result.triangles.size() > 2'000'000)
            throw std::runtime_error("corpus mesh exceeds the importer limit");
    }
    if (result.triangles.empty())
        throw std::runtime_error("empty corpus mesh");
    result.bounds.min.z -= 1;
    result.bounds.max.z += 3;
    return result;
}

bool wellFormed(const Path& path) {
    if (path.points.empty() || !std::isfinite(path.length) || path.length < 0)
        return false;
    for (const auto& point : path.points)
        if (!point.position.finite())
            return false;
    for (const auto& span : path.topology)
        if (!span.geometry.valid() || span.firstPathPoint > span.lastPathPoint
            || span.lastPathPoint >= path.points.size())
            return false;
    for (const auto& action : path.discontinuities)
        if (!action.valid(path.points.size()))
            return false;
    return !path.topology.empty() && ground_test::selectedActionsMatch(path);
}

struct Counts {
    std::size_t queries{};
    std::size_t referenceSuccess{};
    std::size_t lostRoutes{};
    std::size_t extraRoutes{};
    std::size_t actionDifferences{};
    std::size_t malformedRoutes{};
    std::size_t unsupportedOrigins{};
    std::size_t queryErrors{};
    float maximumLengthRatio{1};
};

bool supportedOrigin(const Path& path) {
    if (!wellFormed(path))
        return false;
    const Vec3 point = path.points.front().position;
    // Independent interpolation of the retained detailed triangles. Only the origin is checked:
    // this is not a swept-body or full-route certificate. Coordinates are rebased before products.
    const auto cross = [](Vec3 a, Vec3 b) {
        return static_cast<double>(a.x) * static_cast<double>(b.y)
               - static_cast<double>(a.y) * static_cast<double>(b.x);
    };
    for (const auto& span : path.topology) {
        if (span.firstPathPoint != 0)
            continue;
        const auto& vertices = span.geometry.snapshot->vertices;
        for (const auto& triangle : span.geometry.triangles()) {
            const Vec3 a = vertices[triangle[0]];
            const Vec3 ab = vertices[triangle[1]] - a;
            const Vec3 ac = vertices[triangle[2]] - a;
            const Vec3 ap = point - a;
            const double determinant = cross(ab, ac);
            if (determinant == 0)
                continue;
            const double u = cross(ap, ac) / determinant;
            const double v = cross(ab, ap) / determinant;
            const double height = static_cast<double>(a.z) + u * static_cast<double>(ab.z)
                                  + v * static_cast<double>(ac.z);
            // Numerical allowances for float mesh coordinates, not the raster height band.
            if (u >= -1.0e-5 && v >= -1.0e-5 && u + v <= 1.0 + 1.0e-5
                && std::abs(height - static_cast<double>(point.z)) <= 1.0e-3)
                return true;
        }
    }
    return false;
}

void compare(GroundNavigationProvider& reference,
             GroundNavigationStream& stream,
             Vec3 start,
             Vec3 goal,
             Counts& counts,
             std::span<const Triangle> triangles,
             const std::string& evidence,
             ground_test::Timings timings) {
    QueryOptions options;
    options.search.allowPartial = false;
    auto started = ground_test::Clock::now();
    const auto expected = reference.findPath(start, goal, options);
    timings.referenceQueryMs = ground_test::elapsedMs(started);
    started = ground_test::Clock::now();
    const auto actual = stream.findPath(start, goal, options);
    timings.streamQueryMs = ground_test::elapsedMs(started);
    if (!evidence.empty() && expected && actual)
        ground_test::writeEvidence(evidence,
                                   triangles,
                                   expected.path,
                                   actual.path,
                                   16,
                                   stream.debugSnapshot().polygons,
                                   timings);
    ++counts.queries;
    const bool reached = expected.status == PathStatus::success;
    const bool streamed = actual.status == PathStatus::success;
    counts.referenceSuccess += static_cast<std::size_t>(reached);
    counts.lostRoutes += static_cast<std::size_t>(reached && !streamed);
    counts.extraRoutes += static_cast<std::size_t>(!reached && streamed);
    counts.queryErrors += static_cast<std::size_t>(
        (expected.status != PathStatus::success && expected.status != PathStatus::noPath)
        || (actual.status != PathStatus::success && actual.status != PathStatus::noPath));
    if (reached && !streamed && counts.lostRoutes <= 8)
        std::cerr << "lost route start=" << start.x << ',' << start.y << ',' << start.z
                  << " goal=" << goal.x << ',' << goal.y << ',' << goal.z
                  << " reason=" << actual.message << '\n';
    if (!reached && streamed && counts.extraRoutes <= 8)
        std::cerr << "extra route start=" << start.x << ',' << start.y << ',' << start.z
                  << " goal=" << goal.x << ',' << goal.y << ',' << goal.z
                  << " reference_reason=" << expected.message << '\n';
    counts.malformedRoutes += static_cast<std::size_t>(reached && !wellFormed(expected.path));
    counts.malformedRoutes += static_cast<std::size_t>(streamed && !wellFormed(actual.path));
    counts.unsupportedOrigins +=
        static_cast<std::size_t>(reached && !supportedOrigin(expected.path));
    counts.unsupportedOrigins +=
        static_cast<std::size_t>(streamed && !supportedOrigin(actual.path));
    if (reached && streamed) {
        counts.actionDifferences += static_cast<std::size_t>(expected.path.discontinuities.size()
                                                             != actual.path.discontinuities.size());
        if (expected.path.length > 1)
            counts.maximumLengthRatio =
                std::max(counts.maximumLengthRatio, actual.path.length / expected.path.length);
    }
}

bool run(const std::string& filename,
         std::size_t queryPairs,
         bool links,
         std::mt19937::result_type seed,
         const std::string& evidence) {
    auto mesh = readObj(filename);
    GroundBuildSettings build;
    build.cellSize = 0.3F;
    build.cellHeight = 0.2F;
    build.agentRadius = 0.6F;
    build.agentHeight = 2;
    build.maximumClimb = 0.9F;
    build.maximumJumpRise = 1.25F;
    build.maximumJumpDistance = 4;
    build.maximumFallDistance = 3;
    build.minimumRegionSize = 8;
    build.mergedRegionSize = 20;
    build.maximumGeneratedLinks = links ? 8'192U : 0U;
    build.maximumCellCount = 16'000'000;
    build.maximumPathPolygons = 8'192;
    build.maximumStraightPathPoints = 8'192;
    GroundStreamingSettings settings;
    settings.tileSize = 16;
    settings.tileBorder = 2;
    settings.maximumTiles = 4'096;
    settings.coarseCellScale = 2;
    settings.asynchronousRefinement = true;
    GroundNavigationProvider reference;
    GroundNavigationStream stream;
    std::vector<std::pair<Vec3, Vec3>> queries;
    Vec3 editCenter;
    bool ok = true;
    for (int phase = 0; phase < 2; ++phase) {
        std::size_t removed{};
        if (phase == 1) {
            removed = std::erase_if(mesh.triangles, [&](const Triangle& triangle) {
                const Vec3 center = (triangle.a + triangle.b + triangle.c) * (1.0F / 3.0F);
                return std::abs(center.x - editCenter.x) < 3
                       && std::abs(center.y - editCenter.y) < 3;
            });
            if (removed == 0 || mesh.triangles.empty())
                throw std::runtime_error("local edit must remove a nonempty part of the corpus");
        }
        const TriangleSoup geometry(mesh.triangles);
        ground_test::Timings timings;
        auto started = ground_test::Clock::now();
        const auto built = reference.build(geometry, mesh.bounds, build);
        timings.referenceBuildMs = ground_test::elapsedMs(started);
        started = ground_test::Clock::now();
        const auto published = stream.synchronize(geometry, mesh.bounds, build, settings);
        stream.waitForRefinement();
        timings.streamBuildMs = ground_test::elapsedMs(started);
        if (!built || !published || stream.lastRefinementStatus() != GroundStreamingStatus::success)
            throw std::runtime_error("corpus build/refinement failed: " + built.message + " "
                                     + published.message);
        if (phase == 0) {
            std::vector<Vec3> centers;
            for (const auto& polygon : reference.debugSnapshot().polygons) {
                Vec3 center;
                for (std::size_t index = 0; index < polygon.vertexCount; ++index)
                    center = center + polygon.vertices[index];
                centers.push_back(center * (1.0F / static_cast<float>(polygon.vertexCount)));
            }
            if (centers.size() < 2)
                throw std::runtime_error("corpus must produce multiple navigable polygons");
            editCenter = centers[centers.size() / 2];
            std::mt19937 random(seed);
            for (std::size_t query = 0; query < queryPairs; ++query) {
                const auto start = centers[random() % centers.size()];
                const auto goal = centers[random() % centers.size()];
                queries.emplace_back(start, goal);
            }
        } else if (published.rebuiltTileCount >= published.activeTileCount) {
            throw std::runtime_error("local corpus edit rebuilt the complete stream");
        }
        Counts counts;
        std::size_t index{};
        for (const auto& [start, goal] : queries) {
            const auto file = !evidence.empty() && (index == 0 || index == 13)
                                  ? evidence + "-phase" + std::to_string(phase) + "-query"
                                        + std::to_string(index) + ".json"
                                  : "";
            compare(reference, stream, start, goal, counts, mesh.triangles, file, timings);
            compare(reference, stream, goal, start, counts, mesh.triangles, "", timings);
            ++index;
        }
        std::cout << "mesh=" << filename << " phase=" << phase << " links=" << links
                  << " seed=" << seed << " triangles=" << mesh.triangles.size()
                  << " removed=" << removed << " tiles=" << published.activeTileCount
                  << " rebuilt=" << published.rebuiltTileCount << " queries=" << counts.queries
                  << " reference_success=" << counts.referenceSuccess
                  << " lost_routes=" << counts.lostRoutes << " extra_routes=" << counts.extraRoutes
                  << " action_differences=" << counts.actionDifferences
                  << " malformed_routes=" << counts.malformedRoutes
                  << " unsupported_origins=" << counts.unsupportedOrigins
                  << " query_errors=" << counts.queryErrors
                  << " max_length_ratio=" << counts.maximumLengthRatio << '\n'
                  << std::flush;
        // A success in the monolithic oracle establishes reachability to preserve. Extra routes
        // and length/action differences remain explicit audit results, not an equivalence claim.
        ok &= counts.referenceSuccess > 0 && counts.lostRoutes == 0 && counts.malformedRoutes == 0
              && counts.unsupportedOrigins == 0 && counts.queryErrors == 0;
    }
    return ok;
}
} // namespace

int main(int argc, char** argv) {
    try {
        if (argc < 2 || argc > 6)
            throw std::runtime_error("expected OBJ path, optional query-pair count, links/walk, "
                                     "seed and evidence output prefix");
        const auto count = argc >= 3 ? std::stoull(argv[2]) : 64ULL;
        const std::string mode = argc >= 4 ? argv[3] : "walk";
        const auto seed = argc >= 5 ? std::stoull(argv[4]) : 42ULL;
        if (count == 0 || count > 4'096 || (mode != "links" && mode != "walk")
            || seed > std::mt19937::max())
            throw std::runtime_error("invalid corpus arguments");
        return run(argv[1],
                   static_cast<std::size_t>(count),
                   mode == "links",
                   static_cast<std::mt19937::result_type>(seed),
                   argc == 6 ? argv[5] : "")
                   ? EXIT_SUCCESS
                   : EXIT_FAILURE;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return EXIT_FAILURE;
    }
}
