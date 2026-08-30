#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/navigation/volume/volume_build_settings.h>
#include <beyond_the_stars/test/navigation_test_volume.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <random>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

Vec3 orientedDiscPoint(NavigationDiscOrientation orientation, Vec3 center, float x, float y) {
    switch (orientation) {
        case NavigationDiscOrientation::xy:
            return center + Vec3{x, y, 0.0F};
        case NavigationDiscOrientation::xz:
            return center + Vec3{x, 0.0F, y};
        case NavigationDiscOrientation::yz:
            return center + Vec3{0.0F, x, y};
    }
    return center;
}

void emitBox(const Aabb& box, const std::function<void(const Triangle&)>& visitor) {
    const Vec3 a{box.min.x, box.min.y, box.min.z};
    const Vec3 b{box.max.x, box.min.y, box.min.z};
    const Vec3 c{box.max.x, box.max.y, box.min.z};
    const Vec3 d{box.min.x, box.max.y, box.min.z};
    const Vec3 e{box.min.x, box.min.y, box.max.z};
    const Vec3 f{box.max.x, box.min.y, box.max.z};
    const Vec3 g{box.max.x, box.max.y, box.max.z};
    const Vec3 h{box.min.x, box.max.y, box.max.z};
    const std::array<Triangle, 12> triangles{{
        {a, c, b},
        {a, d, c},
        {e, f, g},
        {e, g, h},
        {a, b, f},
        {a, f, e},
        {d, h, g},
        {d, g, c},
        {a, e, h},
        {a, h, d},
        {b, c, g},
        {b, g, f},
    }};
    for (const auto& triangle : triangles)
        visitor(triangle);
}

float hashNoise(Vec3 point, std::uint64_t seed, float scale) {
    const double value = std::sin(static_cast<double>(point.x * scale) * 12.9898
                                  + static_cast<double>(point.y * scale) * 78.233
                                  + static_cast<double>(point.z * scale) * 37.719
                                  + static_cast<double>(seed % 1'000'003U))
                         * 43758.5453;
    return static_cast<float>(value - std::floor(value));
}

} // namespace

bool NavigationTestVolumeSettings::valid() const noexcept {
    const Vec3 size = bounds.size();
    return bounds.valid() && size.x > 0.0F && size.y > 0.0F && size.z > 0.0F
           && std::isfinite(occlusionFraction) && occlusionFraction >= 0.0F
           && occlusionFraction <= 1.0F && std::isfinite(minimumObstacleSize)
           && std::isfinite(maximumObstacleSize) && minimumObstacleSize > 0.0F
           && maximumObstacleSize >= minimumObstacleSize && maximumObstacles > 0 && clusterCount > 0
           && std::isfinite(clusterRadius) && clusterRadius >= 0.0F && std::isfinite(noiseScale)
           && noiseScale > 0.0F && std::isfinite(ringRadius) && ringRadius >= 0.0F
           && std::isfinite(ringThickness) && ringThickness >= 0.0F && ringObstacleCount > 0
           && std::isfinite(ringVerticalSpacing) && std::isfinite(discRadius) && discRadius >= 0.0F
           && std::isfinite(discDensity) && discDensity >= 0.0F && discDensity <= 1.0F
           && std::isfinite(splineRadius) && splineRadius >= 0.0F && std::isfinite(splineLength)
           && splineLength >= 0.0F && splinePointCount > 0 && std::isfinite(splineSpacing)
           && splineSpacing > 0.0F;
}

NavigationTestVolume::NavigationTestVolume(NavigationTestVolumeSettings settings)
    : settings_(std::move(settings)) {}

void NavigationTestVolume::addObstacle(Vec3 center, float size) {
    if (obstacles_.size() >= settings_.maximumObstacles)
        return;
    const Vec3 half{size * 0.5F, size * 0.5F, size * 0.5F};
    Aabb obstacle{center - half, center + half};
    obstacle.min.x = std::max(obstacle.min.x, settings_.bounds.min.x);
    obstacle.min.y = std::max(obstacle.min.y, settings_.bounds.min.y);
    obstacle.min.z = std::max(obstacle.min.z, settings_.bounds.min.z);
    obstacle.max.x = std::min(obstacle.max.x, settings_.bounds.max.x);
    obstacle.max.y = std::min(obstacle.max.y, settings_.bounds.max.y);
    obstacle.max.z = std::min(obstacle.max.z, settings_.bounds.max.z);
    if (obstacle.valid() && obstacle.size().x > 0.0F && obstacle.size().y > 0.0F
        && obstacle.size().z > 0.0F)
        obstacles_.push_back(obstacle);
}

bool NavigationTestVolume::generate() {
    obstacles_.clear();
    error_.clear();
    if (!settings_.valid()) {
        error_ = "invalid procedural test-volume settings";
        return false;
    }

    std::mt19937_64 random(settings_.randomSeed);
    std::uniform_real_distribution<float> unit(0.0F, 1.0F);
    std::uniform_real_distribution<float> obstacleSize(settings_.minimumObstacleSize,
                                                       settings_.maximumObstacleSize);
    const Vec3 center = settings_.bounds.center();
    auto randomPoint = [&]() {
        return Vec3{settings_.bounds.min.x + unit(random) * settings_.bounds.size().x,
                    settings_.bounds.min.y + unit(random) * settings_.bounds.size().y,
                    settings_.bounds.min.z + unit(random) * settings_.bounds.size().z};
    };
    const Vec3 boundsSize = settings_.bounds.size();
    const double volume = static_cast<double>(boundsSize.x) * static_cast<double>(boundsSize.y)
                          * static_cast<double>(boundsSize.z);
    const double meanSize = 0.5
                            * (static_cast<double>(settings_.minimumObstacleSize)
                               + static_cast<double>(settings_.maximumObstacleSize));
    const auto requested =
        static_cast<std::size_t>(std::ceil(volume * static_cast<double>(settings_.occlusionFraction)
                                           / (meanSize * meanSize * meanSize)));
    const std::size_t target = std::min(settings_.maximumObstacles, requested);

    switch (settings_.distribution) {
        case NavigationTestDistribution::uniform:
            for (std::size_t index = 0; index < target; ++index)
                addObstacle(randomPoint(), obstacleSize(random));
            break;

        case NavigationTestDistribution::clustered: {
            std::vector<Vec3> clusters;
            clusters.reserve(settings_.clusterCount);
            for (std::size_t index = 0; index < settings_.clusterCount; ++index)
                clusters.push_back(randomPoint());
            std::normal_distribution<float> offset(0.0F, settings_.clusterRadius / 3.0F);
            for (std::size_t index = 0; index < target; ++index) {
                const Vec3 origin = clusters[index % clusters.size()];
                addObstacle(origin + Vec3{offset(random), offset(random), offset(random)},
                            obstacleSize(random));
            }
            break;
        }

        case NavigationTestDistribution::perlinNoise: {
            const std::size_t attempts = std::max<std::size_t>(target * 8, 64);
            for (std::size_t index = 0; index < attempts && obstacles_.size() < target; ++index) {
                const Vec3 point = randomPoint();
                if (hashNoise(point, settings_.randomSeed, settings_.noiseScale)
                    >= 1.0F - settings_.occlusionFraction)
                    addObstacle(point, obstacleSize(random));
            }
            break;
        }

        case NavigationTestDistribution::ring: {
            const std::size_t count =
                std::min(settings_.maximumObstacles, settings_.ringObstacleCount);
            for (std::size_t index = 0; index < count; ++index) {
                const float angle =
                    math::tau * static_cast<float>(index) / static_cast<float>(count);
                const float radius =
                    settings_.ringRadius + (unit(random) - 0.5F) * settings_.ringThickness;
                const float z = center.z
                                + settings_.ringVerticalSpacing * static_cast<float>(index % 3)
                                - settings_.ringVerticalSpacing;
                addObstacle(
                    {center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius, z},
                    obstacleSize(random));
            }
            break;
        }

        case NavigationTestDistribution::disc: {
            const float step =
                std::max(settings_.minimumObstacleSize, settings_.maximumObstacleSize);
            const auto stepCount =
                static_cast<std::size_t>(std::floor((2.0F * settings_.discRadius) / step));
            for (std::size_t yIndex = 0; yIndex <= stepCount; ++yIndex)
                for (std::size_t xIndex = 0; xIndex <= stepCount; ++xIndex) {
                    const float y = -settings_.discRadius + static_cast<float>(yIndex) * step;
                    const float x = -settings_.discRadius + static_cast<float>(xIndex) * step;
                    if (x * x + y * y > settings_.discRadius * settings_.discRadius
                        || unit(random) > settings_.discDensity)
                        continue;
                    addObstacle(orientedDiscPoint(settings_.discOrientation, center, x, y),
                                obstacleSize(random));
                }
            break;
        }

        case NavigationTestDistribution::spline: {
            const std::size_t count =
                std::min(settings_.maximumObstacles, settings_.splinePointCount);
            for (std::size_t index = 0; index < count; ++index) {
                const float t =
                    count == 1 ? 0.5F : static_cast<float>(index) / static_cast<float>(count - 1);
                const float x = (t - 0.5F) * settings_.splineLength;
                const float phase = math::tau * t;
                Vec3 point{center.x + x,
                           center.y + std::sin(phase) * settings_.splineRadius,
                           center.z + std::cos(phase) * settings_.splineRadius};
                if (settings_.randomizeSpline) {
                    const float jitter = settings_.splineSpacing * 0.25F;
                    point += Vec3{(unit(random) - 0.5F) * jitter,
                                  (unit(random) - 0.5F) * jitter,
                                  (unit(random) - 0.5F) * jitter};
                }
                addObstacle(point, obstacleSize(random));
            }
            break;
        }
    }
    return true;
}

float NavigationTestVolume::estimatedOcclusionFraction() const noexcept {
    const Vec3 size = settings_.bounds.size();
    const double total =
        static_cast<double>(size.x) * static_cast<double>(size.y) * static_cast<double>(size.z);
    if (!(total > 0.0))
        return 0.0F;
    double occupied = 0.0;
    for (const Aabb& obstacle : obstacles_) {
        const Vec3 obstacleSize = obstacle.size();
        occupied += static_cast<double>(obstacleSize.x) * static_cast<double>(obstacleSize.y)
                    * static_cast<double>(obstacleSize.z);
    }
    return static_cast<float>(std::min(1.0, occupied / total));
}

BuildResult NavigationTestVolume::build(VolumeBuildSettings settings) const {
    if (!settings_.valid())
        return {{}, BuildError::invalidData, "invalid procedural test-volume settings"};
    return VolumeBuilder{}.build(settings_.bounds, *this, settings);
}

void NavigationTestVolume::forEachTriangle(
    const std::function<void(const Triangle&)>& visitor) const {
    for (const Aabb& obstacle : obstacles_)
        emitBox(obstacle, visitor);
}

} // namespace beyond_the_stars
