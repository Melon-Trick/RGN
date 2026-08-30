#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <cstddef>

namespace beyond_the_stars {

/// Escalation level selected while repairing an invalidated route.
enum class NavigationReplanLevel {
    localAvoidance,
    partialReplan,
    fullReplan,
    failed,
};

/// Bounded work policy for local validation and partial route repair.
struct NavigationReplanSettings {
    std::size_t maximumValidatedSegments{64};
    std::size_t maximumRepairCandidates{16};
    bool enablePartialReplan{true};

    [[nodiscard]] bool valid() const noexcept {
        return maximumValidatedSegments > 0 && maximumRepairCandidates > 0;
    }
};

/// Repaired path and exact work/reuse diagnostics.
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

/// Escalating local-to-global path repair service.
class NavigationDynamicReplanner final {
public:
    /// Validates the remaining route, attempts bounded rejoin and falls back to a full search.
    [[nodiscard]] NavigationReplanResult
    repair(const Volume& volume,
           const Path& currentPath,
           Vec3 currentPosition,
           Vec3 goal,
           const QueryOptions& queryOptions = {},
           const NavigationReplanSettings& settings = {}) const;
};

} // namespace beyond_the_stars
