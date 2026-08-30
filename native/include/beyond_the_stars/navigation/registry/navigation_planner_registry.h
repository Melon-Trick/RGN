#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/registry/navigation_registry_handles.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <string>

namespace beyond_the_stars {

class Volume;
class NavigationEventSink;

using NavigationPlannerFunction =
    PathResult (*)(const void*, const Volume&, Vec3, Vec3, const QueryOptions&);

/// Type-erased planner entry stored by NavigationPlannerRegistry.
///
/// @warning The callback must remain valid for as long as the descriptor is registered.
/// Keep callback-owned state in lifetime and expose it through context.
struct NavigationPlannerDescriptor {
    /// Human-readable stable name used by diagnostics and tooling.
    std::string name;
    /// Built-in algorithm represented by the callback, when applicable.
    std::optional<SearchAlgorithm> builtInAlgorithm;
    /// Non-owning invocation function. A null function makes the descriptor invalid.
    NavigationPlannerFunction execute{};
    /// Opaque value passed as the callback's first argument.
    const void* context{};
    /// Optional owner that keeps context and callback state alive.
    std::shared_ptr<const void> lifetime;

    /// Returns whether the descriptor has a name and executable callback.
    [[nodiscard]] bool valid() const noexcept {
        return !name.empty() && execute != nullptr;
    }
};

/// Creates a descriptor backed by Volume::findPath for @p algorithm.
[[nodiscard]] NavigationPlannerDescriptor makeVolumePlannerDescriptor(SearchAlgorithm algorithm,
                                                                      std::string name = {});

/// Thread-safe registry of replaceable global-search implementations.
///
/// Handles are generational: removing an entry invalidates every copy of its handle.
class NavigationPlannerRegistry final {
public:
    /// Constructs an empty registry and optionally publishes lifecycle events.
    explicit NavigationPlannerRegistry(std::shared_ptr<NavigationEventSink> events = {});
    ~NavigationPlannerRegistry();
    NavigationPlannerRegistry(NavigationPlannerRegistry&&) noexcept;
    NavigationPlannerRegistry& operator=(NavigationPlannerRegistry&&) noexcept;
    NavigationPlannerRegistry(const NavigationPlannerRegistry&) = delete;
    NavigationPlannerRegistry& operator=(const NavigationPlannerRegistry&) = delete;

    [[nodiscard]] std::optional<NavigationPlannerHandle>
    registerPlanner(NavigationPlannerDescriptor descriptor);
    [[nodiscard]] bool unregisterPlanner(NavigationPlannerHandle handle);
    [[nodiscard]] std::optional<NavigationPlannerDescriptor>
    resolve(NavigationPlannerHandle handle) const;
    [[nodiscard]] bool contains(NavigationPlannerHandle handle) const;
    [[nodiscard]] std::size_t size() const;
    void clear();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace beyond_the_stars
