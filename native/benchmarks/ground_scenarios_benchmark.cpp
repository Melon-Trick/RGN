#include <beyond_the_stars/navigation/navigation.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <ratio>
#include <utility>
#include <vector>

namespace {

using beyond_the_stars::Aabb;
using beyond_the_stars::GroundBuildSettings;
using beyond_the_stars::GroundNavigationProvider;
using beyond_the_stars::Path;
using beyond_the_stars::PathStatus;
using beyond_the_stars::QueryOptions;
using beyond_the_stars::Triangle;
using beyond_the_stars::TriangleSoup;
using beyond_the_stars::Vec3;

using Clock = std::chrono::steady_clock;

struct Suite {
    std::size_t scenarios{};
    std::size_t passed{};
    std::size_t fullPaths{};
    std::size_t partialPaths{};
    std::size_t rejectedPaths{};
    double buildMilliseconds{};
    double queryMilliseconds{};
    float maximumHorizontalTransition{};
    float maximumVerticalTransition{};

    void record(bool success, const char* name) {
        ++scenarios;
        if (success) {
            ++passed;
        } else {
            std::cerr << "scenario failed: " << name << '\n';
        }
    }
};

void appendQuad(std::vector<Triangle>& triangles,
                float minimumX,
                float minimumY,
                float maximumX,
                float maximumY,
                float height) {
    triangles.push_back(
        {{minimumX, minimumY, height}, {maximumX, maximumY, height}, {minimumX, maximumY, height}});
    triangles.push_back(
        {{minimumX, minimumY, height}, {maximumX, minimumY, height}, {maximumX, maximumY, height}});
}

TriangleSoup flatGeometry() {
    std::vector<Triangle> triangles;
    appendQuad(triangles, -6.0F, -4.0F, 6.0F, 4.0F, 0.0F);
    return TriangleSoup(std::move(triangles));
}

TriangleSoup stepGeometry() {
    std::vector<Triangle> triangles;
    appendQuad(triangles, -6.0F, -3.0F, 0.0F, 3.0F, 0.0F);
    appendQuad(triangles, 0.0F, -3.0F, 6.0F, 3.0F, 1.0F);
    triangles.push_back({{0.0F, -3.0F, 0.0F}, {0.0F, 3.0F, 1.0F}, {0.0F, 3.0F, 0.0F}});
    triangles.push_back({{0.0F, -3.0F, 0.0F}, {0.0F, -3.0F, 1.0F}, {0.0F, 3.0F, 1.0F}});
    return TriangleSoup(std::move(triangles));
}

double elapsedMilliseconds(Clock::time_point started) {
    return std::chrono::duration<double, std::milli>(Clock::now() - started).count();
}

bool executable(const Path& path, const GroundBuildSettings& settings, Suite& suite) {
    if (path.points.size() < 2)
        return false;
    for (std::size_t index = 1; index < path.points.size(); ++index) {
        const Vec3 delta = path.points[index].position - path.points[index - 1].position;
        const float horizontal = std::sqrt(delta.x * delta.x + delta.y * delta.y);
        const float vertical = std::abs(delta.z);
        suite.maximumHorizontalTransition = std::max(suite.maximumHorizontalTransition, horizontal);
        suite.maximumVerticalTransition = std::max(suite.maximumVerticalTransition, vertical);
        if (delta.z > settings.maximumClimb + settings.cellHeight
            && (delta.z > settings.maximumJumpRise + settings.cellHeight
                || horizontal > settings.maximumJumpDistance + settings.cellSize))
            return false;
        if (-delta.z > settings.maximumClimb + settings.cellHeight
            && -delta.z > settings.maximumFallDistance + settings.cellHeight)
            return false;
    }
    return true;
}

bool samePath(const Path& first, const Path& second) {
    if (first.points.size() != second.points.size())
        return false;
    for (std::size_t index = 0; index < first.points.size(); ++index) {
        if (beyond_the_stars::distance(first.points[index].position, second.points[index].position)
            > 1.0e-5F)
            return false;
    }
    return true;
}

GroundBuildSettings settings(float cellSize, float radius, bool links) {
    GroundBuildSettings result;
    result.cellSize = cellSize;
    result.cellHeight = 0.1F;
    result.agentHeight = 1.8F;
    result.agentRadius = radius;
    result.maximumClimb = 0.6F;
    result.maximumJumpRise = 1.25F;
    result.maximumJumpDistance = 2.0F;
    result.maximumFallDistance = 3.0F;
    result.minimumRegionSize = 1;
    result.mergedRegionSize = 2;
    result.regionPartitioning = beyond_the_stars::GroundRegionPartitioning::monotone;
    result.maximumGeneratedLinks = links ? 256U : 0U;
    return result;
}

} // namespace

int main() {
    Suite suite;
    constexpr std::array<float, 3> cellSizes{0.1F, 0.2F, 0.25F};
    constexpr std::array<float, 3> radii{0.15F, 0.2F, 0.3F};
    const TriangleSoup floor = flatGeometry();
    const TriangleSoup step = stepGeometry();
    const Aabb flatBounds{{-6.0F, -4.0F, -1.0F}, {6.0F, 4.0F, 2.0F}};
    const Aabb stepBounds{{-6.0F, -3.0F, -1.0F}, {6.0F, 3.0F, 3.0F}};

    for (const float cellSize : cellSizes) {
        for (const float radius : radii) {
            const GroundBuildSettings linked = settings(cellSize, radius, true);
            GroundNavigationProvider flatProvider;
            auto started = Clock::now();
            const auto flatBuild = flatProvider.build(floor, flatBounds, linked);
            suite.buildMilliseconds += elapsedMilliseconds(started);
            started = Clock::now();
            const auto flatPath = flatProvider.findPath({-5.0F, 0.0F, 0.0F}, {5.0F, 0.0F, 0.0F});
            suite.queryMilliseconds += elapsedMilliseconds(started);
            const bool flatPass = flatBuild && flatPath && executable(flatPath.path, linked, suite);
            suite.fullPaths += static_cast<std::size_t>(flatPass);
            suite.record(flatPass, "flat route");

            GroundNavigationProvider stepProvider;
            started = Clock::now();
            const auto stepBuild = stepProvider.build(step, stepBounds, linked);
            suite.buildMilliseconds += elapsedMilliseconds(started);
            started = Clock::now();
            const auto ascent = stepProvider.findPath({-5.0F, 0.0F, 0.0F}, {5.0F, 0.0F, 1.0F});
            const auto descent = stepProvider.findPath({5.0F, 0.0F, 1.0F}, {-5.0F, 0.0F, 0.0F});
            const auto repeated = stepProvider.findPath({-5.0F, 0.0F, 0.0F}, {5.0F, 0.0F, 1.0F});
            suite.queryMilliseconds += elapsedMilliseconds(started);
            const bool ascentPass = stepBuild && ascent && executable(ascent.path, linked, suite);
            const bool descentPass =
                stepBuild && descent && executable(descent.path, linked, suite);
            const bool deterministic =
                ascentPass && repeated && samePath(ascent.path, repeated.path);
            suite.fullPaths +=
                static_cast<std::size_t>(ascentPass) + static_cast<std::size_t>(descentPass);
            suite.record(ascentPass, "automatic ascent link");
            if (!descentPass) {
                const auto debug = stepProvider.debugSnapshot();
                std::size_t downward{};
                std::size_t upward{};
                std::size_t bidirectional{};
                for (const auto& link : debug.links) {
                    downward += static_cast<std::size_t>(link.end.z < link.start.z - 0.5F);
                    upward += static_cast<std::size_t>(link.end.z > link.start.z + 0.5F);
                    bidirectional += static_cast<std::size_t>(link.bidirectional);
                }
                std::cerr << "descent detail: cell=" << cellSize << ", radius=" << radius
                          << ", links=" << stepBuild.field.generatedLinkCount
                          << ", down=" << downward << ", up=" << upward
                          << ", bidirectional=" << bidirectional
                          << ", status=" << static_cast<int>(descent.status)
                          << ", message=" << descent.message
                          << ", points=" << descent.path.points.size() << '\n';
            }
            suite.record(descentPass, "automatic descent link");
            suite.record(deterministic, "deterministic repeated query");

            const GroundBuildSettings disconnected = settings(cellSize, radius, false);
            GroundNavigationProvider disconnectedProvider;
            started = Clock::now();
            const auto disconnectedBuild =
                disconnectedProvider.build(step, stepBounds, disconnected);
            suite.buildMilliseconds += elapsedMilliseconds(started);
            started = Clock::now();
            const auto rejected =
                disconnectedProvider.findPath({-5.0F, 0.0F, 0.0F}, {5.0F, 0.0F, 1.0F});
            QueryOptions partialOptions;
            partialOptions.search.allowPartial = true;
            const auto partial = disconnectedProvider.findPath(
                {-5.0F, 0.0F, 0.0F}, {5.0F, 0.0F, 1.0F}, partialOptions);
            suite.queryMilliseconds += elapsedMilliseconds(started);
            const bool rejectionPass = disconnectedBuild && rejected.status == PathStatus::noPath;
            const bool partialPass = disconnectedBuild && partial.status == PathStatus::partial
                                     && executable(partial.path, disconnected, suite)
                                     && partial.path.points.back().position.x < 0.0F;
            suite.rejectedPaths += static_cast<std::size_t>(rejectionPass);
            suite.partialPaths += static_cast<std::size_t>(partialPass);
            suite.record(rejectionPass, "disconnected full query rejection");
            suite.record(partialPass, "reachable partial frontier");
        }
    }

    std::cout << "scenarios=" << suite.scenarios << '\n'
              << "passed=" << suite.passed << '\n'
              << "failed=" << suite.scenarios - suite.passed << '\n'
              << "full_paths=" << suite.fullPaths << '\n'
              << "partial_paths=" << suite.partialPaths << '\n'
              << "rejected_paths=" << suite.rejectedPaths << '\n'
              << "build_total_ms=" << suite.buildMilliseconds << '\n'
              << "query_total_ms=" << suite.queryMilliseconds << '\n'
              << "maximum_horizontal_transition=" << suite.maximumHorizontalTransition << '\n'
              << "maximum_vertical_transition=" << suite.maximumVerticalTransition << '\n';
    return suite.scenarios == suite.passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
