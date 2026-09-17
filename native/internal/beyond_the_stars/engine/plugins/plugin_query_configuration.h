#pragma once

#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace beyond_the_stars::abi_detail {

// One field map for incoming public queries and outgoing plugin snapshots. Execution owners and
// callbacks are handled by their adapters, never reconstructed from this value-only projection.
template <typename Query, typename Policy, typename Visitor>
void visitPathPolicy(Query& query, Policy& policy, Visitor&& visit) {
#define BTS_QUERY_FIELD(cField, cppField)                                                          \
    visit(query.cField, policy.cppField, offsetof(BtsNavigationPathQuery, cField))
    BTS_QUERY_FIELD(agent_radius, traversal.agentRadius);
    BTS_QUERY_FIELD(algorithm, search.algorithm);
    BTS_QUERY_FIELD(maximum_expanded_nodes, search.maximumExpandedNodes);
    BTS_QUERY_FIELD(preferred_clearance, traversal.preferredClearance);
    BTS_QUERY_FIELD(clearance_weight, traversal.clearanceWeight);
    BTS_QUERY_FIELD(allow_partial, search.allowPartial);
    BTS_QUERY_FIELD(smoothing_subdivisions, postProcessing.smoothingSubdivisions);
    BTS_QUERY_FIELD(initial_direction, kinematic.initialDirection);
    BTS_QUERY_FIELD(minimum_turning_radius, kinematic.minimumTurningRadius);
    BTS_QUERY_FIELD(maximum_turn_radians_per_step, kinematic.maximumTurnRadiansPerStep);
    BTS_QUERY_FIELD(maximum_pitch_radians, kinematic.maximumPitchRadians);
    BTS_QUERY_FIELD(allow_reverse, kinematic.allowReverse);
    BTS_QUERY_FIELD(heuristic, search.heuristic);
    BTS_QUERY_FIELD(connectivity, search.connectivity);
    BTS_QUERY_FIELD(heuristic_weight, search.heuristicWeight);
    BTS_QUERY_FIELD(fixed_traversal_cost, traversal.fixedTraversalCost);
    BTS_QUERY_FIELD(shortcut_path, postProcessing.shortcutPath);
    BTS_QUERY_FIELD(post_process_cost_tolerance, postProcessing.postProcessCostTolerance);
    BTS_QUERY_FIELD(corridor_sample_spacing, postProcessing.corridorSampleSpacing);
    BTS_QUERY_FIELD(trajectory_maximum_speed, trajectory.maximumSpeed);
    BTS_QUERY_FIELD(trajectory_maximum_lateral_acceleration, trajectory.maximumLateralAcceleration);
    BTS_QUERY_FIELD(hierarchy_enabled, hierarchy.enabled);
    BTS_QUERY_FIELD(hierarchy_minimum_distance_voxels, hierarchy.minimumDistanceVoxels);
    BTS_QUERY_FIELD(hierarchy_maximum_expanded_nodes, hierarchy.maximumExpandedNodes);
    BTS_QUERY_FIELD(vertical_movement_cost_multiplier, kinematic.verticalMovementCostMultiplier);
    BTS_QUERY_FIELD(reverse_cost_multiplier, kinematic.reverseCostMultiplier);
    BTS_QUERY_FIELD(require_goal_direction, kinematic.requireGoalDirection);
    BTS_QUERY_FIELD(goal_direction, kinematic.goalDirection);
    BTS_QUERY_FIELD(goal_direction_tolerance_radians, kinematic.goalDirectionToleranceRadians);
    BTS_QUERY_FIELD(maximum_corridor_cells, postProcessing.maximumCorridorCells);
#undef BTS_QUERY_FIELD
}

[[nodiscard]] inline bool readPathPolicy(const BtsNavigationPathQuery& query,
                                         QueryOptions& policy) noexcept {
    bool valid = true;
    visitPathPolicy(query, policy, [&](const auto& input, auto& output, std::size_t offset) {
        if (offset > query.struct_size || sizeof(input) > query.struct_size - offset)
            return;
        using Output = std::remove_cvref_t<decltype(output)>;
        if constexpr (std::is_same_v<Output, Vec3>) {
            output = {input.x, input.y, input.z};
        } else if constexpr (std::is_same_v<Output, bool>) {
            output = input != 0;
        } else if constexpr (std::is_enum_v<Output>) {
            if (input == 0)
                valid = false;
            else
                output = static_cast<Output>(input - 1);
        } else if constexpr (std::is_integral_v<Output>) {
            if (!std::in_range<Output>(input))
                valid = false;
            else
                output = static_cast<Output>(input);
        } else {
            output = input;
        }
    });
    return valid && policy.valid();
}

[[nodiscard]] inline BtsNavigationPathQuery
writePathPolicy(const QueryOptions& policy, Vec3 start, Vec3 goal) noexcept {
    BtsNavigationPathQuery query{};
    query.struct_size = sizeof(query);
    query.struct_version = BTS_NATIVE_STRUCT_VERSION_1;
    query.start = {start.x, start.y, start.z};
    query.goal = {goal.x, goal.y, goal.z};
    visitPathPolicy(query, policy, [](auto& output, const auto& input, std::size_t) {
        using Input = std::remove_cvref_t<decltype(input)>;
        using Output = std::remove_cvref_t<decltype(output)>;
        if constexpr (std::is_same_v<Input, Vec3>)
            output = {input.x, input.y, input.z};
        else if constexpr (std::is_enum_v<Input>)
            output = static_cast<Output>(input) + 1;
        else
            output = static_cast<Output>(input);
    });
    return query;
}

} // namespace beyond_the_stars::abi_detail
