#pragma once

#include <beyond_the_stars/navigation/engine/navigation_engine_settings.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_types.h>
#include <beyond_the_stars/navigation/observability/navigation_diagnostics.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>

#include <memory>
#include <optional>
#include <vector>

namespace beyond_the_stars {

class GeometryProvider;
class INavigationProvider;
struct NavigationServiceRequestSettings;
class Volume;

/// High-level composition root for the common build -> agent -> navigate -> update workflow.
///
/// NavigationEngine owns region and agent lifetimes, hides provider identifiers and supplies safe
/// product defaults. It is the recommended application boundary. NavigationService and individual
/// providers remain available as expert APIs for integrations requiring complete policy control.
/// Like NavigationService, mutate and update one engine from a single gameplay thread.
class NavigationEngine final {
public:
    explicit NavigationEngine(NavigationEngineSettings settings = {});
    ~NavigationEngine();
    NavigationEngine(const NavigationEngine&) = delete;
    NavigationEngine& operator=(const NavigationEngine&) = delete;
    NavigationEngine(NavigationEngine&&) noexcept;
    NavigationEngine& operator=(NavigationEngine&&) noexcept;

    [[nodiscard]] bool valid() const noexcept;

    /// Registers a ready provider. This is the escape hatch for custom provider implementations.
    [[nodiscard]] NavigationRegionResult
    addProvider(std::shared_ptr<const INavigationProvider> provider);
    [[nodiscard]] NavigationRegionResult addVolume(std::shared_ptr<const Volume> volume);
    [[nodiscard]] NavigationRegionResult buildSurface(const GeometryProvider& geometry,
                                                      const SurfaceBuildSettings& settings = {});
#if defined(BEYONDTHESTARS_HAS_GROUND)
    [[nodiscard]] NavigationRegionResult buildGround(const GeometryProvider& geometry,
                                                     Aabb bounds,
                                                     const NavigationGroundSettings& settings = {});
    [[nodiscard]] NavigationRegionResult buildGroundAdvanced(const GeometryProvider& geometry,
                                                             Aabb bounds,
                                                             const GroundBuildSettings& settings);
    [[nodiscard]] std::optional<GroundDebugSnapshot>
    groundDebugSnapshot(NavigationRegionHandle region) const;
#endif
    bool removeRegion(NavigationRegionHandle region);

    [[nodiscard]] std::optional<NavigationEngineAgentHandle>
    createAgent(const NavigationAgentSettings& settings = {});
    bool destroyAgent(NavigationEngineAgentHandle agent);

    [[nodiscard]] NavigationStartResult
    navigate(NavigationEngineAgentHandle agent, Vec3 currentPosition, Vec3 destination);
    [[nodiscard]] NavigationStartResult
    navigateAdvanced(NavigationEngineAgentHandle agent,
                     Vec3 currentPosition,
                     Vec3 destination,
                     const NavigationServiceRequestSettings& settings);
    bool cancel(NavigationEngineAgentHandle agent);
    void cancelAll();

    [[nodiscard]] NavigationEngineFrame
    update(NavigationEngineAgentHandle agent, const MovementState& state, float deltaTime);
    [[nodiscard]] NavigationEngineFrame status(NavigationEngineAgentHandle agent) const;
    [[nodiscard]] std::optional<NavigationRouteView> route(NavigationEngineAgentHandle agent) const;

    [[nodiscard]] std::optional<NavTransitionId> connect(const NavigationConnection& connection);
    bool registerActionHandler(NavAction action, NavigationActionRegistration registration);
    bool unregisterActionHandler(NavAction action);

    [[nodiscard]] std::size_t regionCount() const noexcept;
    [[nodiscard]] std::size_t agentCount() const noexcept;
    [[nodiscard]] NavigationTransitionGenerationReport automaticTransitionReport() const;
    [[nodiscard]] std::vector<NavigationLogRecord> diagnostics() const;
    void clearDiagnostics() noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
