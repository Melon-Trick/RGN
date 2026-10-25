#pragma once

#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cstddef>

namespace rgn {

/// Escalation level selected while repairing an invalidated route.
enum class NavigationReplanLevel {
    localAvoidance,
    partialReplan,
    fullReplan,
    failed,
};

/// Bounded work policy for local validation and partial route repair.
struct NavigationReplanSettings {
    std::size_t maximumValidatedSegments{static_cast<std::size_t>(
        configuration::defaults::planning::repair::maximumValidatedSegments)};
    std::size_t maximumRepairCandidates{static_cast<std::size_t>(
        configuration::defaults::planning::repair::maximumRepairCandidates)};
    bool enablePartialReplan{configuration::defaults::planning::repair::enablePartialReplan};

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
///
/// @par Strategy and invariants
/// Repair validates the unconsumed suffix, attempts a bounded collision-free rejoin and performs a
/// full query only when local reuse cannot be proven safe. The executed prefix is immutable; reused
/// points must still satisfy the current volume revision and QueryOptions.
/// Local refresh retains the original terminal waypoint and the validated connection
/// to the surviving suffix. Valid continuation refreshes annotations without reoptimizing
/// accepted geometry; newly queried partial/full repairs retain their post-processing policy.
///
/// @par Resource and failure policy
/// NavigationReplanSettings bounds validation and candidate work. Exhaustion is observable through
/// NavigationReplanResult and never silently accepts a stale suffix. The implementation may be
/// replaced by an incremental LPA*/D* Lite search once replay benchmarks prove a net gain.
class NavigationDynamicReplanner final {
public:
    /// Validates the remaining route, attempts bounded rejoin and falls back to a full search.
    /// Single-Volume routes only. Provider corridor snapshots and local actions require their
    /// original provider/Engine to replan; they are rejected before any repair work.
    [[nodiscard]] NavigationReplanResult
    repair(const Volume& volume,
           const Path& currentPath,
           Vec3 currentPosition,
           Vec3 goal,
           const QueryOptions& queryOptions = {},
           const NavigationReplanSettings& settings = {}) const;
};

} // namespace rgn
