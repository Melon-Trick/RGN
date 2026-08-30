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

struct NavigationPlannerDescriptor {
    std::string name;
    std::optional<SearchAlgorithm> builtInAlgorithm;
    NavigationPlannerFunction execute{};
    const void* context{};
    std::shared_ptr<const void> lifetime;

    [[nodiscard]] bool valid() const noexcept {
        return !name.empty() && execute != nullptr;
    }
};

[[nodiscard]] NavigationPlannerDescriptor makeVolumePlannerDescriptor(SearchAlgorithm algorithm,
                                                                      std::string name = {});

class NavigationPlannerRegistry final {
public:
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
