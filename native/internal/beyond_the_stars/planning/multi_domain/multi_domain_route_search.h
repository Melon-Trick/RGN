#pragma once

#include <beyond_the_stars/planning/multi_domain/multi_domain_graph.h>
#include <beyond_the_stars/planning/multi_domain/provider_query_read_set.h>

#include <cstddef>
#include <string>
#include <vector>

namespace beyond_the_stars::multi_domain_detail {

struct DomainRouteStep {
    std::size_t orientation{};
    Path incomingPath;
    Vec3 entry{};
    Vec3 exit{};
};

struct DomainRoute {
    std::vector<DomainRouteStep> steps;
    NavProviderId goalProvider{};
    Vec3 goalRequest{};
    Path goalPath;
};

struct DomainRouteSearchResult {
    PathStatus status{PathStatus::invalidRequest};
    std::string message;
    DomainRoute route;
    std::size_t expansions{};
    ProviderQueryReadSet readSet{};

    [[nodiscard]] explicit operator bool() const noexcept {
        return status == PathStatus::success || status == PathStatus::partial;
    }
};

class MultiDomainRouteSearch final {
public:
    [[nodiscard]] static DomainRouteSearchResult find(const MultiDomainGraph& graph,
                                                      Vec3 start,
                                                      Vec3 goal,
                                                      const QueryOptions& queryOptions,
                                                      const MultiDomainSettings& settings);
};

} // namespace beyond_the_stars::multi_domain_detail
