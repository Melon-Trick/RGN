#pragma once

#include <beyond_the_stars/navigation/geometry/geometry_provider.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace beyond_the_stars {

using SurfacePatchId = std::uint64_t;

enum class SurfaceBuildStatus {
    success,
    invalidInput,
    budgetExceeded,
};

struct SurfaceBuildSettings {
    float maximumProjectionDistance{1.0F};
    float edgeWeldTolerance{1.0e-4F};
    float maximumNormalAngleDegrees{100.0F};
    float normalChangeCost{0.25F};
    std::size_t maximumTriangles{100'000};
    std::size_t maximumEdges{500'000};

    [[nodiscard]] bool valid() const noexcept;
};

struct SurfaceBuildResult {
    SurfaceBuildStatus status{SurfaceBuildStatus::invalidInput};
    std::size_t patchCount{};
    std::size_t edgeCount{};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return status == SurfaceBuildStatus::success;
    }
};

struct SurfacePatchInfo {
    SurfacePatchId id{};
    Triangle triangle{};
    Vec3 center{};
    Vec3 normal{};
    std::size_t neighbourCount{};
    bool enabled{};
};

struct SurfaceProjectionResult {
    SurfacePatchId patch{};
    Vec3 position{};
    Vec3 normal{};
    float distance{};
};

class SurfaceNavigationProvider final : public INavigationProvider {
public:
    SurfaceNavigationProvider();
    ~SurfaceNavigationProvider() override;
    SurfaceNavigationProvider(SurfaceNavigationProvider&&) noexcept;
    SurfaceNavigationProvider& operator=(SurfaceNavigationProvider&&) noexcept;
    SurfaceNavigationProvider(const SurfaceNavigationProvider&) = delete;
    SurfaceNavigationProvider& operator=(const SurfaceNavigationProvider&) = delete;

    [[nodiscard]] SurfaceBuildResult build(
        const GeometryProvider& geometry,
        const SurfaceBuildSettings& settings = {});
    [[nodiscard]] NavDomain domain() const noexcept override {
        return navigation_domains::surface;
    }
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] Aabb bounds() const noexcept override;
    [[nodiscard]] PathResult findPath(
        Vec3 start, Vec3 goal,
        const QueryOptions& options = {}) const override;

    [[nodiscard]] std::optional<SurfaceProjectionResult> project(
        Vec3 point, float maximumDistance = -1.0F) const;
    [[nodiscard]] std::vector<std::optional<SurfaceProjectionResult>> projectBatch(
        std::span<const Vec3> points, float maximumDistance = -1.0F) const;

    bool setPatchEnabled(SurfacePatchId id, bool enabled);
    [[nodiscard]] std::size_t setPatchesEnabled(const Aabb& area, bool enabled);
    [[nodiscard]] std::optional<SurfacePatchInfo> patch(
        SurfacePatchId id) const;
    [[nodiscard]] std::vector<SurfacePatchInfo> patches() const;
    [[nodiscard]] std::uint64_t revision() const noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
