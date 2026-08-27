#include <BeyondTheStars/Nav3D/Nav3D.h>

#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}
}

int main() {
    using namespace beyond_the_stars;
    bool ok = true;

    const std::array distributions{
        Nav3DTestDistribution::uniform,
        Nav3DTestDistribution::clustered,
        Nav3DTestDistribution::perlinNoise,
        Nav3DTestDistribution::ring,
        Nav3DTestDistribution::disc,
        Nav3DTestDistribution::spline,
    };
    for (const auto distribution : distributions) {
        Nav3DTestVolumeSettings settings;
        settings.bounds = {{-8.0F, -8.0F, -8.0F}, {8.0F, 8.0F, 8.0F}};
        settings.distribution = distribution;
        settings.randomSeed = 42;
        settings.occlusionFraction = 0.08F;
        settings.minimumObstacleSize = 0.75F;
        settings.maximumObstacleSize = 1.5F;
        settings.maximumObstacles = 64;
        settings.clusterCount = 3;
        settings.clusterRadius = 3.0F;
        settings.ringRadius = 5.0F;
        settings.ringObstacleCount = 18;
        settings.discRadius = 5.0F;
        settings.discDensity = 0.5F;
        settings.splineLength = 12.0F;
        settings.splinePointCount = 16;

        Nav3DTestVolume first(settings);
        Nav3DTestVolume second(settings);
        ok &= require(first.generate() && second.generate(),
                      "every upstream procedural distribution must generate");
        ok &= require(!first.obstacles().empty(),
                      "every upstream procedural distribution must create geometry");
        ok &= require(first.obstacles() == second.obstacles(),
                      "procedural fixtures must reproduce exactly from their seed");
        ok &= require(first.obstacles().size() <= settings.maximumObstacles,
                      "procedural fixtures must enforce their allocation budget");
        for (const Aabb& obstacle : first.obstacles())
            ok &= require(settings.bounds.contains(obstacle.min) &&
                              settings.bounds.contains(obstacle.max),
                          "procedural obstacles must stay inside the fixture bounds");
    }

    Nav3DTestVolumeSettings invalid;
    invalid.occlusionFraction = std::numeric_limits<float>::quiet_NaN();
    Nav3DTestVolume rejected(invalid);
    ok &= require(!rejected.generate() && !rejected.error().empty(),
                  "invalid procedural settings must fail explicitly");

    const auto empty = Volume::empty(
        {{-4.0F, -4.0F, -4.0F}, {4.0F, 4.0F, 4.0F}}, {1.0F, 0.0F, 1'024});
    ok &= require(static_cast<bool>(empty), "path/raycast fixture volume must build");
    if (!empty) return EXIT_FAILURE;
    empty.volume->setOccupied({{-.5F, -1.5F, -1.5F}, {.5F, 1.5F, 1.5F}}, true);

    for (const auto algorithm : {SearchAlgorithm::aStar, SearchAlgorithm::thetaStar,
                                 SearchAlgorithm::lazyThetaStar}) {
        QueryOptions options;
        options.algorithm = algorithm;
        options.maximumExpandedNodes = 10'000;
        const auto path = Nav3DPathTest::run(
            *empty.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, options);
        ok &= require(path.query.status == PathStatus::success && path.reachedTarget,
                      "portable upstream path harness must validate every algorithm");
        ok &= require(path.query.path.points.size() >= 3,
                      "portable upstream path harness must preserve obstacle detours");
    }

    const auto blocked = Nav3DRaycasterTest::run(
        *empty.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F});
    ok &= require(blocked.hit.blocked && !blocked.reachedEnd &&
                      !blocked.hit.traversal.empty() && blocked.hit.visitedVoxelCount > 0,
                  "portable upstream ray harness must retain its obstruction traversal");
    const auto clear = Nav3DRaycasterTest::run(
        *empty.volume, {-3.5F, 3.5F, 3.5F}, {3.5F, 3.5F, 3.5F});
    ok &= require(!clear.hit.blocked && clear.reachedEnd &&
                      clear.hit.fraction >= 1.0F && !clear.hit.traversal.empty(),
                  "portable upstream ray harness must report complete clear traversal");
    const auto invalidRay = Nav3DRaycasterTest::run(
        *empty.volume, {std::numeric_limits<float>::quiet_NaN(), 0.0F, 0.0F},
        {3.5F, 0.0F, 0.0F});
    ok &= require(invalidRay.hit.blocked && !invalidRay.reachedEnd,
                  "portable upstream ray harness must fail closed for invalid input");

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
