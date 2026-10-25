#pragma once

#include <rgn/native_api.h>
#include <rgn/planning/core/query_options.h>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace rgn::abi_detail {

// One field map for incoming public queries and outgoing plugin snapshots. Execution owners and
// callbacks are handled by their adapters, never reconstructed from this value-only projection.
template <typename Query, typename Policy, typename Visitor>
void visitPathPolicy(Query& query, Policy& policy, Visitor&& visit) {
#define RGN_QUERY_FIELD(cField, cppField)                                                          \
    visit(query.cField, policy.cppField, offsetof(RgnNavigationPathQuery, cField))
    RGN_QUERY_FIELD(agent_radius, traversal.agentRadius);
    RGN_QUERY_FIELD(algorithm, search.algorithm);
    RGN_QUERY_FIELD(maximum_expanded_nodes, search.maximumExpandedNodes);
    RGN_QUERY_FIELD(preferred_clearance, traversal.preferredClearance);
    RGN_QUERY_FIELD(clearance_weight, traversal.clearanceWeight);
    RGN_QUERY_FIELD(allow_partial, search.allowPartial);
    RGN_QUERY_FIELD(smoothing_subdivisions, postProcessing.smoothingSubdivisions);
    RGN_QUERY_FIELD(initial_direction, kinematic.initialDirection);
    RGN_QUERY_FIELD(minimum_turning_radius, kinematic.minimumTurningRadius);
    RGN_QUERY_FIELD(maximum_turn_radians_per_step, kinematic.maximumTurnRadiansPerStep);
    RGN_QUERY_FIELD(maximum_pitch_radians, kinematic.maximumPitchRadians);
    RGN_QUERY_FIELD(allow_reverse, kinematic.allowReverse);
    RGN_QUERY_FIELD(heuristic, search.heuristic);
    RGN_QUERY_FIELD(connectivity, search.connectivity);
    RGN_QUERY_FIELD(heuristic_weight, search.heuristicWeight);
    RGN_QUERY_FIELD(fixed_traversal_cost, traversal.fixedTraversalCost);
    RGN_QUERY_FIELD(shortcut_path, postProcessing.shortcutPath);
    RGN_QUERY_FIELD(post_process_cost_tolerance, postProcessing.postProcessCostTolerance);
    RGN_QUERY_FIELD(corridor_sample_spacing, postProcessing.corridorSampleSpacing);
    RGN_QUERY_FIELD(trajectory_maximum_speed, trajectory.maximumSpeed);
    RGN_QUERY_FIELD(trajectory_maximum_lateral_acceleration, trajectory.maximumLateralAcceleration);
    RGN_QUERY_FIELD(hierarchy_enabled, hierarchy.enabled);
    RGN_QUERY_FIELD(hierarchy_minimum_distance_voxels, hierarchy.minimumDistanceVoxels);
    RGN_QUERY_FIELD(hierarchy_maximum_expanded_nodes, hierarchy.maximumExpandedNodes);
    RGN_QUERY_FIELD(vertical_movement_cost_multiplier, kinematic.verticalMovementCostMultiplier);
    RGN_QUERY_FIELD(reverse_cost_multiplier, kinematic.reverseCostMultiplier);
    RGN_QUERY_FIELD(require_goal_direction, kinematic.requireGoalDirection);
    RGN_QUERY_FIELD(goal_direction, kinematic.goalDirection);
    RGN_QUERY_FIELD(goal_direction_tolerance_radians, kinematic.goalDirectionToleranceRadians);
    RGN_QUERY_FIELD(maximum_corridor_cells, postProcessing.maximumCorridorCells);
#undef RGN_QUERY_FIELD
}

[[nodiscard]] inline bool readPathPolicy(const RgnNavigationPathQuery& query,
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
            else {
                // Mapped policy enums have fixed underlying types. Preserve unknown wire
                // identities until policy.valid() rejects the complete private projection.
                // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
                output = static_cast<Output>(input - 1);
            }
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

[[nodiscard]] inline RgnNavigationPathQuery
writePathPolicy(const QueryOptions& policy, Vec3 start, Vec3 goal) noexcept {
    RgnNavigationPathQuery query{};
    query.struct_size = sizeof(query);
    query.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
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

} // namespace rgn::abi_detail
