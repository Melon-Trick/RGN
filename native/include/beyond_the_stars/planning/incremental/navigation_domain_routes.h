#pragma once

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
    explicit NavigationDomainRoutes(NavigationIncrementalSettings settings = {}, bool flow = false);
    ~NavigationDomainRoutes();
    NavigationDomainRoutes(const NavigationDomainRoutes&) = delete;
    NavigationDomainRoutes& operator=(const NavigationDomainRoutes&) = delete;
    NavigationDomainRoutes(NavigationDomainRoutes&&) = delete;
    NavigationDomainRoutes& operator=(NavigationDomainRoutes&&) = delete;
    [[nodiscard]] NavigationIncrementalInfo info() const;
    void clear();

private:
    friend struct multi_domain_detail::RetainedRouteAccess;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace beyond_the_stars
