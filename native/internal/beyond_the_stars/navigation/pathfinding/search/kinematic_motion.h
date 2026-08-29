#pragma once

#include <beyond_the_stars/navigation/pathfinding/search/kinematic_state.h>

#include <optional>

namespace beyond_the_stars::pathfinding_detail {

struct PreparedPathQuery;

struct KinematicTransition {
    KinematicState target{};
    float incrementalCost{};
};

[[nodiscard]] std::optional<KinematicTransition>
evaluateKinematicTransition(
    const PreparedPathQuery& query, const KinematicState& current,
    Int3 neighbour);

} // namespace beyond_the_stars::pathfinding_detail
