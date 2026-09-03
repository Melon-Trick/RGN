#pragma once

#include <beyond_the_stars/navigation/engine/navigation_engine_settings.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_types.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_stream.h>
#endif
#include <beyond_the_stars/navigation/observability/navigation_diagnostics.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>
#include <beyond_the_stars/navigation/runtime/navigation_action_system.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/navigation/volume/volume_build_settings.h>

#include <memory>
#include <optional>
#include <vector>

namespace beyond_the_stars {

class GeometryProvider;
class Volume;

/// High-level composition root for the common build -> agent -> navigate -> update workflow.
///
/// NavigationEngine owns region and agent lifetimes, hides provider identifiers and supplies safe
/// product defaults. It is the recommended application boundary. NavigationService and individual
/// providers remain available as specialized APIs for integrations requiring complete policy
/// control. Like NavigationService, mutate and update one engine from a single gameplay thread.
class NavigationEngine final {
public:
    explicit NavigationEngine(NavigationEngineSettings settings = {});
    ~NavigationEngine();
    NavigationEngine(const NavigationEngine&) = delete;
    NavigationEngine& operator=(const NavigationEngine&) = delete;
    NavigationEngine(NavigationEngine&&) noexcept;
    NavigationEngine& operator=(NavigationEngine&&) noexcept;

    [[nodiscard]] bool valid() const noexcept;

    /// Registers a custom backend. Ordinary integrations should use the build helpers below.
    [[nodiscard]] NavigationRegionResult
    registerProvider(std::shared_ptr<const INavigationProvider> provider);
    [[nodiscard]] NavigationRegionResult addVolume(std::shared_ptr<const Volume> volume);
    /// Voxelizes geometry into an SVO-backed volume and registers it as one engine region.
    [[nodiscard]] NavigationRegionResult buildVolume(const GeometryProvider& geometry,
                                                     Aabb bounds,
                                                     const VolumeBuildSettings& settings = {});
    [[nodiscard]] NavigationRegionResult buildSurface(const GeometryProvider& geometry,
                                                      const SurfaceBuildSettings& settings = {});
#if defined(BEYONDTHESTARS_HAS_GROUND)
    [[nodiscard]] NavigationRegionResult buildGround(const GeometryProvider& geometry,
                                                     Aabb bounds,
                                                     const NavigationGroundSettings& settings = {});
    [[nodiscard]] NavigationRegionResult
    buildGround(const GeometryProvider& geometry, Aabb bounds, const GroundBuildSettings& settings);
    /// Creates a persistent native-owned tiled Ground world from one authoritative snapshot.
    [[nodiscard]] NavigationRegionResult
    buildGroundStream(const GeometryProvider& geometry,
                      Aabb bounds,
                      const GroundBuildSettings& buildSettings = {},
                      const GroundStreamingSettings& streamingSettings = {},
                      GroundStreamingUpdate* outputUpdate = nullptr);
    /// Synchronizes geometry into a persistent Ground world without replacing its region handle.
    [[nodiscard]] GroundStreamingUpdate
    synchronizeGroundStream(NavigationRegionHandle region,
                            const GeometryProvider& geometry,
                            Aabb bounds,
                            const GroundBuildSettings& buildSettings = {},
                            const GroundStreamingSettings& streamingSettings = {});
    /// Rebuilds one logical Ground region and publishes it without invalidating its handle.
    [[nodiscard]] NavigationRegionResult replaceGround(NavigationRegionHandle region,
                                                       const GeometryProvider& geometry,
                                                       Aabb bounds,
                                                       const GroundBuildSettings& settings);
    [[nodiscard]] std::optional<GroundDebugSnapshot>
    captureGroundDebug(NavigationRegionHandle region) const;
    [[nodiscard]] std::optional<GroundField> groundInfo(NavigationRegionHandle region) const;
#endif
    bool removeRegion(NavigationRegionHandle region);

    [[nodiscard]] std::optional<NavTransitionId>
    connectRegions(const NavigationConnection& connection);
    bool registerTraversalAction(NavAction action, NavigationActionRegistration registration);
    bool unregisterTraversalAction(NavAction action);

    [[nodiscard]] std::optional<NavigationEngineAgentHandle>
    createAgent(const NavigationAgentSettings& settings = {});
    bool destroyAgent(NavigationEngineAgentHandle agent);

    [[nodiscard]] NavigationStartResult
    navigate(NavigationEngineAgentHandle agent, Vec3 currentPosition, Vec3 destination);
    [[nodiscard]] NavigationStartResult navigate(NavigationEngineAgentHandle agent,
                                                 Vec3 currentPosition,
                                                 Vec3 destination,
                                                 const NavigationRequestSettings& settings);
    bool cancel(NavigationEngineAgentHandle agent);
    void cancelAll();

    [[nodiscard]] NavigationEngineFrame
    update(NavigationEngineAgentHandle agent, const MovementState& state, float deltaTime);
    [[nodiscard]] NavigationEngineFrame status(NavigationEngineAgentHandle agent) const;
    [[nodiscard]] std::optional<NavigationRouteView> route(NavigationEngineAgentHandle agent) const;

    [[nodiscard]] std::size_t regionCount() const noexcept;
    [[nodiscard]] std::size_t agentCount() const noexcept;

    [[nodiscard]] NavigationTransitionGenerationReport automaticTransitionReport() const;
    [[nodiscard]] std::vector<NavigationLogRecord> diagnosticRecords() const;
    void clearDiagnostics() noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
