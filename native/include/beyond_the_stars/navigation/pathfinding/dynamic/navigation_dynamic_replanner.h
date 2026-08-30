#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_planner.h>

#include <cstddef>

namespace beyond_the_stars {

enum class NavigationReplanLevel {
    localAvoidance,
    partialReplan,
    fullReplan,
    failed,
};

struct NavigationReplanSettings {
    std::size_t maximumValidatedSegments{64};
    std::size_t maximumRepairCandidates{16};
    bool enablePartialReplan{true};

    [[nodiscard]] bool valid() const noexcept {
        return maximumValidatedSegments > 0 && maximumRepairCandidates > 0;
    }
};

struct NavigationReplanResult {
    NavigationReplanLevel level{NavigationReplanLevel::failed};
    PathResult query{};
    std::size_t rejoinPointIndex{};
    std::size_t validatedSegments{};
    std::size_t repairCandidatesEvaluated{};
    std::size_t reusedPathPoints{};
    std::size_t searchedNodes{};

    [[nodiscard]] explicit operator bool() const noexcept {
        return level != NavigationReplanLevel::failed && static_cast<bool>(query);
    }
};

class NavigationDynamicReplanner final {
public:
    [[nodiscard]] NavigationReplanResult
    repair(const Volume& volume,
           const Path& currentPath,
           Vec3 currentPosition,
           Vec3 goal,
           const QueryOptions& queryOptions = {},
           const NavigationReplanSettings& settings = {}) const;
};

} // namespace beyond_the_stars
