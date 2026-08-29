#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace beyond_the_stars {

class Volume;
struct NavigationTrajectoryBuildResult;

struct NavigationTrajectorySettings {
    float agentRadius{};
    float tangentScale{1.0F};
    float maximumChordLength{0.5F};
    float maximumCurveDeviation{0.025F};
    std::size_t maximumSamples{65'536};
    std::size_t maximumRepairIterations{12};

    [[nodiscard]] bool valid() const noexcept;
};

struct NavigationTrajectorySample {
    Vec3 position{};
    Vec3 tangent{};
    Vec3 facing{};
    float distance{};
    float normalizedDistance{};
    float curvature{};
    std::size_t segment{};

    [[nodiscard]] bool valid() const noexcept;
};

enum class NavigationTrajectoryBuildStatus {
    success,
    invalidSettings,
    invalidPath,
    noCollisionFreeCurve,
    sampleBudgetExceeded,
};

class NavigationTrajectory final {
public:
    NavigationTrajectory();
    ~NavigationTrajectory();
    NavigationTrajectory(NavigationTrajectory&&) noexcept;
    NavigationTrajectory& operator=(NavigationTrajectory&&) noexcept;
    NavigationTrajectory(const NavigationTrajectory&) = delete;
    NavigationTrajectory& operator=(const NavigationTrajectory&) = delete;

    [[nodiscard]] static NavigationTrajectoryBuildResult build(
        const Path& path, const Volume& volume,
        NavigationTrajectorySettings settings = {});

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] bool validFor(const Volume& volume) const noexcept;
    [[nodiscard]] float length() const noexcept;
    [[nodiscard]] std::size_t segmentCount() const noexcept;
    [[nodiscard]] std::size_t sampleCount() const noexcept;
    [[nodiscard]] std::uint64_t volumeRevision() const noexcept;
    [[nodiscard]] const Path& sourcePath() const noexcept;
    [[nodiscard]] std::optional<NavigationTrajectorySample> sample(
        float distance) const noexcept;
    [[nodiscard]] std::optional<NavigationTrajectorySample> sampleNormalized(
        float normalizedDistance) const noexcept;

    // Rebuilds only the continuous curve over the retained path topology.
    // It never performs a new graph search and commits atomically on success.
    [[nodiscard]] NavigationTrajectoryBuildStatus retarget(
        const Volume& volume, Vec3 destination);

private:
    struct Implementation;
    explicit NavigationTrajectory(std::unique_ptr<Implementation> implementation);
    std::unique_ptr<Implementation> implementation_;
};

struct NavigationTrajectoryBuildResult {
    std::optional<NavigationTrajectory> trajectory;
    NavigationTrajectoryBuildStatus status{
        NavigationTrajectoryBuildStatus::invalidPath};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return trajectory.has_value() &&
               status == NavigationTrajectoryBuildStatus::success;
    }
};

} // namespace beyond_the_stars
