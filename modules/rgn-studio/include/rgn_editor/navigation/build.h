#pragma once
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/world/volume/volume.h>

#include <chrono>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include <rgn_editor/actors/definition.h>

namespace rgn_editor {
struct BuildMetrics {
    double groundMs{}, volumeMs{}, agentGroundMs{}, debugMs{}, collisionMs{}, planningMs{};
    rgn::GroundBuildTimings groundStages;
};
struct AgentGround {
    std::shared_ptr<rgn::GroundNavigationProvider> provider =
        std::make_shared<rgn::GroundNavigationProvider>();
    rgn::GroundDebugSnapshot debug;
    rgn::NavigationInspection inspection;
};
struct NavigationBuildState {
    std::shared_ptr<rgn::GroundNavigationProvider> ground;
    std::shared_ptr<rgn::Volume> volume;
    std::vector<std::shared_ptr<AgentGround>> agentGround;
    rgn::GroundDebugSnapshot debug;
    rgn::NavigationInspection groundInspection, volumeInspection;
};
/// Immutable borrowed inputs, valid only for this synchronous build. No document,
/// Runner, renderer or physical simulation is retained by the builder.
struct NavigationBuildInput {
    const std::vector<rgn::Triangle>& triangles;
    rgn::Aabb bounds;
    std::span<const ActorDefinition> actors;
    rgn::GroundBuildSettings ground;
    rgn::InspectionSettings inspection;
    float voxelSize;
};
struct NavigationBuildResult {
    NavigationBuildState state;
    BuildMetrics metrics;
    std::string message;
    bool succeeded{};
};
class INavigationBuilder {
public:
    INavigationBuilder() = default;
    INavigationBuilder(const INavigationBuilder&) = default;
    INavigationBuilder& operator=(const INavigationBuilder&) = default;
    INavigationBuilder(INavigationBuilder&&) = default;
    INavigationBuilder& operator=(INavigationBuilder&&) = default;
    virtual ~INavigationBuilder() = default;
    /// Builds the requested domains and shared agent capability variants. A failed
    /// result owns diagnostic partial artifacts, never an admitted simulation.
    /// Native exceptions propagate to the job/Runner owner. Collision and planning
    /// metrics stay zero; they belong to subsequent simulation preparation.
    [[nodiscard]] virtual NavigationBuildResult
    build(const NavigationBuildInput& input,
          std::chrono::steady_clock::time_point started) const = 0;
};
/// Immutable built-in strategy, without a global registry or mutable service state.
[[nodiscard]] const INavigationBuilder& nativeNavigationBuilder() noexcept;
} // namespace rgn_editor
