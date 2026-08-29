#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/registry/navigation_motion_model_registry.h>
#include <beyond_the_stars/navigation/registry/navigation_planner_registry.h>
#include <beyond_the_stars/navigation/registry/navigation_policy_registries.h>
#include <beyond_the_stars/navigation/registry/navigation_provider_registry.h>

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

struct NavigationPluginVersion {
    std::uint32_t major{};
    std::uint32_t minor{};
    std::uint32_t patch{};

    constexpr bool operator==(const NavigationPluginVersion&) const noexcept =
        default;
};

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

struct NavigationPluginInfo {
    std::string id;
    std::string name;
    std::filesystem::path path;
    NavigationPluginVersion version;
    std::uint64_t capabilities{};
    NavigationPluginExtensions extensions;
};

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

struct NavigationPluginLoadResult {
    std::optional<NavigationPluginInfo> plugin;
    NavigationPluginLoadError error{NavigationPluginLoadError::none};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return plugin.has_value() && error == NavigationPluginLoadError::none;
    }
};

enum class NavigationPluginUnloadStatus {
    unloaded,
    deferredUntilUnused,
    notFound,
    busy,
};

class NavigationPluginHost final {
public:
    explicit NavigationPluginHost(NavigationPluginServices services);
    ~NavigationPluginHost();
    NavigationPluginHost(NavigationPluginHost&&) noexcept;
    NavigationPluginHost& operator=(NavigationPluginHost&&) noexcept;
    NavigationPluginHost(const NavigationPluginHost&) = delete;
    NavigationPluginHost& operator=(const NavigationPluginHost&) = delete;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] NavigationPluginLoadResult load(
        const std::filesystem::path& path);
    [[nodiscard]] NavigationPluginUnloadStatus unload(std::string_view id);
    [[nodiscard]] std::optional<NavigationPluginInfo> plugin(
        std::string_view id) const;
    [[nodiscard]] std::vector<NavigationPluginInfo> plugins() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace beyond_the_stars
