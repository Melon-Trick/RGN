#pragma once

#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>

#include <memory>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace coordination_test {
// The same retained-policy contract is replayed on synthetic and external, edited worlds.
inline bool verifyCongestion(const beyond_the_stars::INavigationProvider& provider,
                             beyond_the_stars::Vec3 start,
                             beyond_the_stars::Vec3 goal) {
    using namespace beyond_the_stars;
    TrajectoryConstraintStamp stamp;
    auto identity = std::make_shared<NavigationQueryCallbacks>();
    identity->traversalCost([&](const QueryPolicyContext& c) {
        stamp = {c.domain, c.source, c.revision};
        return c.defaultValue;
    });
    QueryOptions options;
    options.search.allowPartial = false;
    options.customPolicy(identity);
    const auto reference = provider.findPath(start, goal, options);
    if (!reference)
        return false;
    NavigationCongestion congestion(
        NavigationCongestionSettings{}.appliesTo(CongestionScope::world));
    if (!congestion.advance(stamp, 0) || !congestion.observe(1, provider.bounds(), 2))
        throw std::runtime_error("congestion provider setup");
    // Independent uniform-density host oracle. An increased cost can exhaust the existing
    // high-level search budget; compare with the SAME policy, not an unpenalized search.
    auto oracle = std::make_shared<NavigationQueryCallbacks>();
    oracle->traversalCost([](const QueryPolicyContext& c) {
        return c.defaultValue + 2 * distance(c.from, c.to);
    });
    options.customPolicy(oracle);
    const auto expected = provider.findPath(start, goal, options);
    options.customPolicy(congestion.capture());
    const auto rerouted = provider.findPath(start, goal, options);
    if (rerouted.status != expected.status
        || (rerouted && (rerouted.path.cost <= reference.path.cost
                        || std::abs(rerouted.path.cost - expected.path.cost) > 1.0e-5F * expected.path.cost))
        || (!rerouted && (!rerouted.path.points.empty() || rerouted.status != PathStatus::budgetExceeded)))
        throw std::runtime_error("global congestion must influence domain search costs: baseline="
                                 + std::to_string(reference.path.cost)
                                 + " actual=" + std::to_string(rerouted.path.cost)
                                 + " status=" + std::to_string(static_cast<int>(rerouted.status))
                                 + " " + rerouted.message);
    if (!rerouted)
        std::cout << "congestion: native and uniform host oracle both exhaust the unchanged search budget\n";
    if (!congestion.advance(stamp, 20))
        throw std::runtime_error("expire provider observations");
    options.customPolicy(congestion.capture());
    const auto expired = provider.findPath(start, goal, options);
    if (!expired || expired.path.cost != reference.path.cost)
        throw std::runtime_error("expired observations restore baseline routing cost");
    return true;
}
} // namespace coordination_test
