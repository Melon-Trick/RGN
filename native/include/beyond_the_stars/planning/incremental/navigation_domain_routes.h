#pragma once

#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <memory>

namespace beyond_the_stars {
namespace multi_domain_detail {
struct RetainedRouteAccess;
}

/// Retained goal routing over provider-validated segments and explicit transitions.
/// Share only when serializing calls is acceptable. Different goals/profiles invalidate costs;
/// provider revisions invalidate their cached estimates. Final segments are always materialized
/// by their provider and checked against the same publication before returning a route.
class NavigationDomainRoutes final {
public:
    explicit NavigationDomainRoutes(const NavigationIncrementalSettings& settings = {},
                                    bool flow = false);
    ~NavigationDomainRoutes();
    NavigationDomainRoutes(const NavigationDomainRoutes&) = delete;
    NavigationDomainRoutes& operator=(const NavigationDomainRoutes&) = delete;
    NavigationDomainRoutes(NavigationDomainRoutes&&) = delete;
    NavigationDomainRoutes& operator=(NavigationDomainRoutes&&) = delete;
    [[nodiscard]] NavigationIncrementalInfo info() const;
    /// Last internal terrain repair, distinct from the high-level info(). Missing providers
    /// return invalidRequest. Zero aggregates counters (saturating), with no common
    /// goal/generation. The context retains at most one goal field per provider.
    [[nodiscard]] NavigationIncrementalInfo providerInfo(NavProviderId provider) const;
    void clear();

private:
    friend struct multi_domain_detail::RetainedRouteAccess;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace beyond_the_stars
