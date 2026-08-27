#pragma once

#include <BeyondTheStars/Nav3D/Nav3DData.h>

#include <cstddef>
#include <string>

namespace beyond_the_stars {

struct GroundBuildSettings {
    float cellSize{0.3F};
    float cellHeight{0.2F};
    float maximumWalkableSlopeDegrees{45.0F};
    int spanMergeThreshold{1};
    std::size_t maximumTriangles{5'000'000};
    std::size_t maximumCellCount{16'777'216};
};

enum class GroundBuildStatus { success, invalidInput, budgetExceeded, allocationFailure, rasterizationFailure };

struct GroundField {
    Aabb bounds{};
    int width{};
    int depth{};
    std::size_t triangleCount{};
    std::size_t walkableTriangleCount{};
    std::size_t spanCount{};
};

struct GroundBuildResult {
    GroundBuildStatus status{GroundBuildStatus::invalidInput};
    GroundField field{};
    std::string message;
    [[nodiscard]] explicit operator bool() const noexcept { return status == GroundBuildStatus::success; }
};

class GroundNavigation final {
public:
    [[nodiscard]] GroundBuildResult rasterize(const GeometryProvider& geometry, Aabb bounds,
                                               const GroundBuildSettings& settings = {}) const;
};

} // namespace beyond_the_stars
