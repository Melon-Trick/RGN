#pragma once

#include <beyond_the_stars/engine/registry/navigation_motion_model_registry.h>
#include <beyond_the_stars/engine/registry/navigation_planner_registry.h>
#include <beyond_the_stars/engine/registry/navigation_policy_registries.h>
#include <beyond_the_stars/engine/registry/navigation_provider_registry.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace beyond_the_stars {

class GeometryProvider;
class NavigationActionSystem;

/// Non-owning host service table exposed during plugin registration.
struct NavigationPluginServices {
    NavigationPlannerRegistry* planners{};
    NavigationCostRegistry* costs{};
    NavigationConstraintRegistry* constraints{};
    NavigationHeuristicRegistry* heuristics{};
    NavigationProviderRegistry* providers{};
    NavigationActionSystem* actions{};
    NavigationMotionModelRegistry* motionModels{};

    [[nodiscard]] bool valid() const noexcept {
        return planners && costs && constraints && heuristics && providers;
    }
};

/// Semantic version reported by a loaded plugin.
struct NavigationPluginVersion {
    std::uint32_t major{};
    std::uint32_t minor{};
    std::uint32_t patch{};

    constexpr bool operator==(const NavigationPluginVersion&) const noexcept = default;
};

/// Exact host registrations owned by one plugin and removed on unload.
struct NavigationPluginExtensions {
    std::vector<NavigationPlannerHandle> planners;
    std::vector<NavigationCostHandle> costs;
    std::vector<NavigationConstraintHandle> constraints;
    std::vector<NavigationHeuristicHandle> heuristics;
    std::vector<NavigationProviderHandle> providers;
    std::vector<std::shared_ptr<const GeometryProvider>> geometry;
    std::vector<NavAction> actions;
    std::vector<NavigationMotionModelId> motionModels;
};

/// Immutable public metadata for one loaded plugin.
struct NavigationPluginInfo {
    std::string id;
    std::string name;
    std::filesystem::path path;
    NavigationPluginVersion version;
    std::uint64_t capabilities{};
    NavigationPluginExtensions extensions;
};

/// Actionable dynamic-library load failure.
enum class NavigationPluginLoadError {
    none,
    invalidHost,
    openFailed,
    entryPointMissing,
    incompatibleApi,
    invalidDescriptor,
    duplicateId,
    registrationFailed,
    initializationFailed,
};

/// Loaded plugin metadata or a diagnostic failure.
struct NavigationPluginLoadResult {
    std::optional<NavigationPluginInfo> plugin;
    NavigationPluginLoadError error{NavigationPluginLoadError::none};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return plugin.has_value() && error == NavigationPluginLoadError::none;
    }
};

/// Outcome of a plugin unload request.
enum class NavigationPluginUnloadStatus {
    unloaded,
    deferredUntilUnused,
    notFound,
    busy,
};

/// RAII dynamic-plugin loader with registry rollback and safe deferred unload.
///
/// Loading rolls back registrations on failure, including allocation exceptions. The registries
/// may expose registrations during the load callback; this is rollback, not isolation from readers.
/// Consumers must not start plugin actions before successful load, and must stop them before
/// host destruction or replacement. Move assignment retires the replaced host before returning. A library
/// remains mapped while compiled pipelines or other shared plugin lifetimes still reference it.
class NavigationPluginHost final {
public:
    /// Binds non-owning services, which must outlive this host.
    explicit NavigationPluginHost(NavigationPluginServices services);
    ~NavigationPluginHost();
    NavigationPluginHost(NavigationPluginHost&&) noexcept;
    NavigationPluginHost& operator=(NavigationPluginHost&&) noexcept;
    NavigationPluginHost(const NavigationPluginHost&) = delete;
    NavigationPluginHost& operator=(const NavigationPluginHost&) = delete;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] NavigationPluginLoadResult load(const std::filesystem::path& path);
    [[nodiscard]] NavigationPluginUnloadStatus unload(std::string_view id);
    [[nodiscard]] std::optional<NavigationPluginInfo> plugin(std::string_view id) const;
    [[nodiscard]] std::vector<NavigationPluginInfo> plugins() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace beyond_the_stars
