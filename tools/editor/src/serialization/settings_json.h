#pragma once
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_traffic_arbitration.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/coordination/navigation_congestion.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>

#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <utility>

#include <nlohmann/json.hpp>
#include <rgn_editor/actors/capabilities.h>

#include "keys/settings_keys.h"
#include "size_json.h"
#include "value_json.h"

namespace rgn {
namespace settings_fields = rgn_editor::serialization_keys::settings;
} // namespace rgn

namespace rgn_editor {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(AgentCapabilities,
                                                walk,
                                                jump,
                                                drop,
                                                climb,
                                                ladder,
                                                customLimits,
                                                slopeDegrees,
                                                stepHeight,
                                                jumpRise,
                                                jumpDistance,
                                                fallDistance,
                                                jumpSpeed,
                                                climbHeight,
                                                climbSpeed,
                                                ladderSpeed)
}

// Tool-local serialization of numeric policies. Runtime pointers and plugin registrations
// belong to the host session and are never serialized as document data.
namespace rgn {
inline void to_json(nlohmann::json& json, const NavigationIncrementalSettings& settings) {
    json = {{settings_fields::maximumNodes, settings.maximumNodes},
            {settings_fields::maximumPortals, settings.maximumPortals},
            {settings_fields::maximumExpansions, settings.maximumExpansions},
            {settings_fields::algorithm, settings.algorithm},
            {settings_fields::useFineGraph, settings.useFineGraph},
            {settings_fields::computeBackend, settings.computeBackend}};
}
inline void from_json(const nlohmann::json& json, NavigationIncrementalSettings& settings) {
    NavigationIncrementalSettings parsed;
    // JSON owns numeric policy only; updating it cannot replace the host's ledger.
    parsed.memoryBudget = settings.memoryBudget;
    parsed.maximumNodes =
        rgn_editor::readJsonSize(json, settings_fields::maximumNodes, parsed.maximumNodes);
    parsed.maximumPortals =
        rgn_editor::readJsonSize(json, settings_fields::maximumPortals, parsed.maximumPortals);
    parsed.maximumExpansions = rgn_editor::readJsonSize(
        json, settings_fields::maximumExpansions, parsed.maximumExpansions);
    parsed.algorithm = json.value(settings_fields::algorithm, parsed.algorithm);
    parsed.useFineGraph = json.value(settings_fields::useFineGraph, parsed.useFineGraph);
    parsed.computeBackend = json.value(settings_fields::computeBackend, parsed.computeBackend);
    settings = std::move(parsed);
}
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(NavigationTrafficSettings,
                                                enabled,
                                                intervalSeconds,
                                                cooldownSeconds,
                                                minimumGainSeconds,
                                                minimumGainRatio,
                                                forecastTimeStep,
                                                maximumForecastSteps)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(NavigationCongestionSettings,
                                                maximumObservations,
                                                halfLifeSeconds,
                                                expirySeconds,
                                                blendFactor,
                                                deadband,
                                                maximumPenalty,
                                                scope)
inline void to_json(nlohmann::json& output, const Vec3& value) {
    output = rgn_editor::jsonValue(value);
}
inline void from_json(const nlohmann::json& input, Vec3& value) {
    rgn_editor::readJsonValue(input, value);
}

template <typename Identifier>
void to_json(nlohmann::json& json, const NavigationIdentifierSet<Identifier>& set) {
    json = nullptr;
    if (set.allowsAll())
        return;
    json = nlohmann::json::array();
    for (const auto id : set.values())
        json.push_back(id.value());
}
template <typename Identifier>
void from_json(const nlohmann::json& json, NavigationIdentifierSet<Identifier>& set) {
    if (json.is_null()) {
        set = NavigationIdentifierSet<Identifier>::all();
        return;
    }
    if (!json.is_array() || json.size() > 256)
        throw std::runtime_error("Liste de permissions invalide");
    set = {};
    for (const auto& value : json) {
        if (!value.is_number_unsigned() && !value.is_number_integer())
            throw std::runtime_error("Identifiant de permission invalide");
        if (value.is_number_integer() && !value.is_number_unsigned()
            && value.get<std::int64_t>() < 0)
            throw std::runtime_error("Identifiant de permission negatif");
        const auto id = Identifier::fromValue(value.get<std::uint64_t>());
        if (!id.valid())
            throw std::runtime_error("Identifiant de permission nul");
        static_cast<void>(set.allow(id));
    }
}
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(GroundBuildSettings,
                                                cellSize,
                                                cellHeight,
                                                maximumWalkableSlopeDegrees,
                                                agentHeight,
                                                agentRadius,
                                                maximumClimb,
                                                maximumJumpRise,
                                                maximumJumpDistance,
                                                maximumFallDistance,
                                                maximumEdgeLength,
                                                maximumEdgeError,
                                                minimumRegionSize,
                                                mergedRegionSize,
                                                regionPartitioning,
                                                maximumVerticesPerPolygon,
                                                detailSampleDistance,
                                                detailSampleMaximumError,
                                                spanMergeThreshold,
                                                maximumTriangles,
                                                maximumCellCount,
                                                maximumPathPolygons,
                                                maximumStraightPathPoints,
                                                maximumGeneratedLinks,
                                                candidateLinkOversampling,
                                                maximumCandidateLinks,
                                                maximumRejectedLinkDiagnostics,
                                                maximumInspectionCells)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(NavigationAgentProfile,
                                                domains,
                                                actions,
                                                radius,
                                                height,
                                                maximumSpeed,
                                                maximumAcceleration,
                                                maximumDeceleration,
                                                maximumJerk,
                                                maximumTurnRateRadians,
                                                moveOnlyInFacingDirection)
inline void to_json(nlohmann::json& output, const SmoothingSettings& settings) {
    if (settings.strategy)
        throw std::runtime_error("Algorithme de lissage hote non serialisable");
    output = {{settings_fields::mode, settings.mode},
              {settings_fields::maximumKnotOffset, settings.maximumKnotOffset},
              {settings_fields::preferredClearance, settings.preferredClearance},
              {settings_fields::curvatureWeight, settings.curvatureWeight},
              {settings_fields::clearanceWeight, settings.clearanceWeight},
              {settings_fields::iterations, settings.iterations}};
}
inline void from_json(const nlohmann::json& input, SmoothingSettings& settings) {
    if (input.contains(settings_fields::strategy) && !input.at(settings_fields::strategy).is_null())
        throw std::runtime_error("Algorithme de lissage hote non chargeable depuis une scene");
    const SmoothingSettings defaults;
    settings = defaults;
    settings.mode = input.value(settings_fields::mode, defaults.mode);
    settings.maximumKnotOffset =
        input.value(settings_fields::maximumKnotOffset, defaults.maximumKnotOffset);
    settings.preferredClearance =
        input.value(settings_fields::preferredClearance, defaults.preferredClearance);
    settings.curvatureWeight =
        input.value(settings_fields::curvatureWeight, defaults.curvatureWeight);
    settings.clearanceWeight =
        input.value(settings_fields::clearanceWeight, defaults.clearanceWeight);
    settings.iterations = input.value(settings_fields::iterations, defaults.iterations);
}
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(NavigationTrajectorySettings,
                                                agentRadius,
                                                tangentScale,
                                                maximumChordLength,
                                                maximumCurveDeviation,
                                                maximumSamples,
                                                maximumRepairIterations)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    RoutePreferences, extraClearance, clearanceWeight, slopeWeight, actionWeight)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(MotionPlanSettings,
                                                fitting,
                                                maximumSteeringRefinements,
                                                maximumSurfaceDeviation,
                                                maximumCorridorTriangles,
                                                smoothing,
                                                routing)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(NavigationProgressMonitorSettings,
                                                minimumProgressDistance,
                                                stallTimeoutSeconds,
                                                maximumSampleSeconds)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(MovementControllerSettings,
                                                waypointTolerance,
                                                lookAheadDistance,
                                                slowdownDistance,
                                                progress,
                                                motionPlan,
                                                maximumPredictionSteps,
                                                arrivalTolerance,
                                                predictionMode)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(SearchPolicy,
                                                algorithm,
                                                heuristic,
                                                heuristicWeight,
                                                connectivity,
                                                maximumExpandedNodes,
                                                allowPartial)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TraversalPolicy,
                                                agentRadius,
                                                preferredClearance,
                                                clearanceWeight,
                                                fixedTraversalCost,
                                                slopeWeight,
                                                actionWeight)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PostProcessPolicy,
                                                shortcutPath,
                                                smoothingSubdivisions,
                                                postProcessCostTolerance,
                                                corridorSampleSpacing,
                                                maximumCorridorCells)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TrajectoryPolicy,
                                                maximumSpeed,
                                                maximumLateralAcceleration)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(HierarchyPolicy,
                                                enabled,
                                                minimumDistanceVoxels,
                                                maximumExpandedNodes)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(KinematicLimits,
                                                initialDirection,
                                                minimumTurningRadius,
                                                maximumTurnRadiansPerStep,
                                                maximumPitchRadians,
                                                verticalMovementCostMultiplier,
                                                allowReverse,
                                                reverseCostMultiplier,
                                                requireGoalDirection,
                                                goalDirection,
                                                goalDirectionToleranceRadians)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    QueryPathPolicy, search, traversal, postProcessing, trajectory, hierarchy, kinematic)
inline void to_json(nlohmann::json& output, const QueryOptions& options) {
    const auto& execution = options.execution;
    const auto& policies = options.policies;
    if (execution.cancellationFlag || !execution.runtimeCancellationFlags.empty()
        || execution.observer || execution.memoryBudget
        || execution.deadline != std::chrono::steady_clock::time_point::max()
        || policies.heuristicCalculator || policies.traversalCostCalculator || policies.queryFilter
        || policies.generic)
        throw std::runtime_error("Services de requete de session non serialisables");
    output = options.pathPolicy();
}
inline void from_json(const nlohmann::json& input, QueryOptions& options) {
    for (const auto* key : {settings_fields::execution, settings_fields::policies})
        if (input.contains(key) && !input.at(key).is_null())
            throw std::runtime_error(
                "Services de requete de session non chargeables depuis une scene");
    const auto policy = input.get<QueryPathPolicy>();
    QueryOptions result{policy.search,
                        policy.traversal,
                        policy.postProcessing,
                        policy.trajectory,
                        policy.hierarchy,
                        policy.kinematic,
                        {},
                        {}};
    if (!result.valid())
        throw std::runtime_error("Configuration de requete invalide");
    options = std::move(result);
}
} // namespace rgn
