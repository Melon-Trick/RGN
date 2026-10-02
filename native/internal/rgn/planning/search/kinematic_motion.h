#pragma once

#include <rgn/planning/search/kinematic_state.h>

#include <optional>

namespace rgn::pathfinding_detail {

struct PreparedPathQuery;

struct KinematicTransition {
    KinematicState target{};
    float incrementalCost{};
};

[[nodiscard]] std::optional<KinematicTransition> evaluateKinematicTransition(
    const PreparedPathQuery& query, const KinematicState& current, Int3 neighbour);

} // namespace rgn::pathfinding_detail
