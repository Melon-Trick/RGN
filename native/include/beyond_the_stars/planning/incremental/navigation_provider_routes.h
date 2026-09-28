#pragma once

#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <memory>

namespace beyond_the_stars {
/// Retained LPA*/D* Lite costs on a provider's fine graph. Shares the native incremental
/// solver; the provider owns edge semantics, projection and continuous path certification.
/// Calls are serialized. Host policies must remain immutable and must not reenter this object.
class NavigationProviderRoutes final {
public:
    explicit NavigationProviderRoutes(std::shared_ptr<const INavigationProvider> provider,
                                      const NavigationIncrementalSettings& settings = {},
                                      bool flow = false);
    ~NavigationProviderRoutes();
    /// Copies the admitted costs/frontier into an independent mutable context under the source
    /// lock. Immutable terrain/topology stay shared. O(V) new storage; allocation failure leaves
    /// the source intact. Replacing the copy's source never invalidates the original context.
    NavigationProviderRoutes(const NavigationProviderRoutes& other);
    NavigationProviderRoutes& operator=(const NavigationProviderRoutes&) = delete;
    NavigationProviderRoutes(NavigationProviderRoutes&&) = delete;
    NavigationProviderRoutes& operator=(NavigationProviderRoutes&&) = delete;
    [[nodiscard]] PathResult find(Vec3 start, Vec3 goal, const QueryOptions& requested = {});
    [[nodiscard]] NavigationFlowField field(Vec3 goal, const QueryOptions& requested = {});
    [[nodiscard]] NavigationIncrementalInfo info() const;
    /// Replace a captured generation in the same domain. Stable node IDs retain repair values;
    /// every edge/projection is captured and certified again before a path is returned.
    bool source(std::shared_ptr<const INavigationProvider> provider);
    void clear();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace beyond_the_stars
