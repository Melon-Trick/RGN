#pragma once

#include <BeyondTheStars/Navigation/Providers/MultiDomain/MultiDomainGraph.h>

#include <cstddef>
#include <string>
#include <vector>

namespace beyond_the_stars::multi_domain_detail {

struct DomainRouteStep {
    std::size_t orientation{};
    Path incomingPath;
};

struct DomainRoute {
    std::vector<DomainRouteStep> steps;
    NavProviderId goalProvider{};
    Path goalPath;
};

struct DomainRouteSearchResult {
    PathStatus status{PathStatus::invalidRequest};
    std::string message;
    DomainRoute route;
    std::size_t expansions{};

    [[nodiscard]] explicit operator bool() const noexcept {
        return status == PathStatus::success;
    }
};

class MultiDomainRouteSearch final {
public:
    [[nodiscard]] static DomainRouteSearchResult find(
        const MultiDomainGraph& graph, Vec3 start, Vec3 goal,
        const QueryOptions& queryOptions,
        const MultiDomainSettings& settings);
};

} // namespace beyond_the_stars::multi_domain_detail
