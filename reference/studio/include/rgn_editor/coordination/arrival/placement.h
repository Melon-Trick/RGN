#pragma once
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/planning/coordination/navigation_arrival_placement.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>
namespace rgn_editor {
inline constexpr std::array arrivalPlacementNames{
    std::pair{rgn::NavigationArrivalPlacementAlgorithm::tangentGrid,
              std::string_view{"tangent_grid"}},
    std::pair{rgn::NavigationArrivalPlacementAlgorithm::minimumCostPerimeter,
              std::string_view{"minimum_cost_perimeter"}}};
inline constexpr std::array stationaryVisibilityNames{
    std::pair{rgn::StationaryVisibilityPolicy::materialized, std::string_view{"materialized"}},
    std::pair{rgn::StationaryVisibilityPolicy::deferred, std::string_view{"deferred"}}};
/// Explicit startup placement and independent endpoint/spatial recovery permissions.
/// Startup placement can precede explicitly enabled reservations. Runtime endpoint
/// and spatial replacement remain incompatible with reservations. This policy
/// never enables CBS and owns configuration only, not prepared path payloads.
struct ArrivalPlacementPolicy {
    bool enabled{rgn::configuration::defaults::runtime::arrivalPlacement::enabled};
    bool allowRestedRetarget{
        rgn::configuration::defaults::runtime::arrivalPlacement::allowRestedRetarget};
    bool allowStationaryGuidance{
        rgn::configuration::defaults::runtime::arrivalPlacement::allowStationaryGuidance};
    std::size_t guidancePairChecks{
        rgn::configuration::defaults::runtime::arrivalPlacement::guidancePairChecks};
    rgn::NavigationArrivalPlacementAlgorithm algorithm{
        static_cast<rgn::NavigationArrivalPlacementAlgorithm>(
            rgn::configuration::defaults::runtime::arrivalPlacement::algorithm)};
    std::size_t option{rgn::configuration::defaults::runtime::arrivalPlacement::option};
    std::size_t maximumOptions{
        rgn::configuration::defaults::runtime::arrivalPlacement::maximumOptions};
    float margin{rgn::configuration::defaults::runtime::arrivalPlacement::margin};
    std::size_t maximumAgents{
        rgn::configuration::defaults::runtime::arrivalPlacement::maximumAgents};
    /// Per owning preparation ledger; retained payloads from other owners can overlap.
    /// This admits prepared payload and staging, not a scene/process RSS limit.
    std::size_t maximumPreparationBytes{
        rgn::configuration::defaults::runtime::arrivalPlacement::maximumPreparationBytes};
    /// Optional graph-routing request owned by stationary guidance. Omission preserves
    /// each actor's routing request, including unsupported provider-only fine capture.
    /// Explicit settings use their schema-generated defaults and never rewrite the actor.
    std::optional<rgn::NavigationIncrementalSettings> guidanceRouting;
    rgn::StationaryVisibilityPolicy guidanceVisibilityPolicy{
        static_cast<rgn::StationaryVisibilityPolicy>(
            rgn::configuration::defaults::pathfinding::stationaryGround::visibilityPolicy)};
    /// Explicit ordered preparation grant. Absence is structural (like guidanceRouting),
    /// not a default mode list: legacy scenes do not request preparation or alternatives.
    /// A present list must be nonempty and is valid only with stationary guidance.
    std::optional<std::vector<rgn::MovementPredictionMode>> guidancePredictionModes;
    /// Return an owning request so callers may supply temporaries or retain the selection.
    /// Shared budget ownership is preserved; this does not clone a route or its workspace.
    [[nodiscard]] rgn::NavigationIncrementalSettings
    stationaryRouting(const rgn::NavigationIncrementalSettings& actorRouting) const {
        return guidanceRouting.value_or(actorRouting);
    }
    [[nodiscard]] bool valid() const noexcept {
        return (!(allowRestedRetarget || allowStationaryGuidance) || enabled)
               && (!guidancePredictionModes
                   || (allowStationaryGuidance && !guidancePredictionModes->empty()
                       && std::ranges::all_of(*guidancePredictionModes,
                                              rgn::validMovementPredictionMode)))
               && rgn::validStationaryVisibilityPolicy(guidanceVisibilityPolicy)
               && (!guidanceRouting || guidanceRouting->valid()) && guidancePairChecks > 0
               && option > 0 && option < maximumOptions && std::isfinite(margin) && margin >= 0
               && maximumAgents > 0 && maximumPreparationBytes > 0;
    }
};
struct ArrivalPlacementAudit {
    rgn::PathStatus status{rgn::PathStatus::success};
    std::size_t participants{}, preparedRoutes{}, preparationBytes{};
    bool applied{};
};
} // namespace rgn_editor
