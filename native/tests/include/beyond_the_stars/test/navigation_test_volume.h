#pragma once

#include <beyond_the_stars/navigation/volume/volume_builder.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace beyond_the_stars {

enum class NavigationTestDistribution {
    uniform,
    clustered,
    perlinNoise,
    ring,
    disc,
    spline,
};

enum class NavigationDiscOrientation {
    xy,
    xz,
    yz
};

struct NavigationTestVolumeSettings {
    Aabb bounds{{-16.0F, -16.0F, -16.0F}, {16.0F, 16.0F, 16.0F}};
    NavigationTestDistribution distribution{NavigationTestDistribution::uniform};
    std::uint64_t randomSeed{13'371};
    float occlusionFraction{0.10F};
    float minimumObstacleSize{1.0F};
    float maximumObstacleSize{3.0F};
    std::size_t maximumObstacles{1'000};

    std::size_t clusterCount{5};
    float clusterRadius{6.0F};
    float noiseScale{0.12F};

    float ringRadius{10.0F};
    float ringThickness{2.0F};
    std::size_t ringObstacleCount{48};
    float ringVerticalSpacing{0.0F};

    float discRadius{10.0F};
    float discDensity{0.35F};
    NavigationDiscOrientation discOrientation{NavigationDiscOrientation::xy};

    float splineRadius{2.0F};
    float splineLength{24.0F};
    std::size_t splinePointCount{24};
    float splineSpacing{1.5F};
    bool randomizeSpline{true};

    [[nodiscard]] bool valid() const noexcept;
};

class NavigationTestVolume final : public GeometryProvider {
public:
    explicit NavigationTestVolume(NavigationTestVolumeSettings settings = {});

    [[nodiscard]] bool generate();
    [[nodiscard]] const NavigationTestVolumeSettings& settings() const noexcept {
        return settings_;
    }
    [[nodiscard]] const std::vector<Aabb>& obstacles() const noexcept {
        return obstacles_;
    }
    [[nodiscard]] float estimatedOcclusionFraction() const noexcept;
    [[nodiscard]] const std::string& error() const noexcept {
        return error_;
    }
    [[nodiscard]] BuildResult build(VolumeBuildSettings settings = {}) const;

    void forEachTriangle(const std::function<void(const Triangle&)>& visitor) const override;

private:
    void addObstacle(Vec3 center, float size);

    NavigationTestVolumeSettings settings_;
    std::vector<Aabb> obstacles_;
    std::string error_;
};

} // namespace beyond_the_stars
