#pragma once
#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/planning/coordination/navigation_arrival_placement.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <string_view>
#include <utility>
namespace rgn_editor {
inline constexpr std::array arrivalPlacementNames{
    std::pair{rgn::NavigationArrivalPlacementAlgorithm::tangentGrid,
              std::string_view{"tangent_grid"}},
    std::pair{rgn::NavigationArrivalPlacementAlgorithm::minimumCostPerimeter,
              std::string_view{"minimum_cost_perimeter"}}};
/// Explicit startup placement and independent endpoint/spatial recovery permissions.
/// Startup placement can precede explicitly enabled reservations. Runtime endpoint
/// and spatial replacement remain incompatible with reservations. This policy
/// never enables CBS and owns no retained allocation.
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
    [[nodiscard]] bool valid() const noexcept {
        return (!(allowRestedRetarget || allowStationaryGuidance) || enabled)
               && guidancePairChecks > 0 && option > 0 && option < maximumOptions
               && std::isfinite(margin) && margin >= 0 && maximumAgents > 0
               && maximumPreparationBytes > 0;
    }
};
struct ArrivalPlacementAudit {
    rgn::PathStatus status{rgn::PathStatus::success};
    std::size_t participants{}, preparedRoutes{}, preparationBytes{};
    bool applied{};
};
} // namespace rgn_editor
