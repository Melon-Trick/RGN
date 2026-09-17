#pragma once
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <cstdint>
#include <stdexcept>

#include <bts_editor/agent_capabilities.h>
#include <nlohmann/json.hpp>

namespace bts_editor {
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
namespace beyond_the_stars {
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
    output = {{"mode", settings.mode},
              {"maximumKnotOffset", settings.maximumKnotOffset},
              {"preferredClearance", settings.preferredClearance},
              {"curvatureWeight", settings.curvatureWeight},
              {"clearanceWeight", settings.clearanceWeight},
              {"iterations", settings.iterations}};
}
inline void from_json(const nlohmann::json& input, SmoothingSettings& settings) {
    if (input.contains("strategy") && !input.at("strategy").is_null())
        throw std::runtime_error("Algorithme de lissage hote non chargeable depuis une scene");
    const SmoothingSettings defaults;
    settings = defaults;
    settings.mode = input.value("mode", defaults.mode);
    settings.maximumKnotOffset = input.value("maximumKnotOffset", defaults.maximumKnotOffset);
    settings.preferredClearance = input.value("preferredClearance", defaults.preferredClearance);
    settings.curvatureWeight = input.value("curvatureWeight", defaults.curvatureWeight);
    settings.clearanceWeight = input.value("clearanceWeight", defaults.clearanceWeight);
    settings.iterations = input.value("iterations", defaults.iterations);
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
                                                motionPlan)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    SearchPolicy, algorithm, connectivity, maximumExpandedNodes, allowPartial)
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
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(QueryOptions, search, traversal, postProcessing)
} // namespace beyond_the_stars
