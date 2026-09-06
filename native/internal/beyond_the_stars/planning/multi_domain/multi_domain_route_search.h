#pragma once

#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_graph.h>
#include <beyond_the_stars/planning/multi_domain/provider_query_read_set.h>

#include <cstddef>
#include <string>

namespace beyond_the_stars::multi_domain_detail {

struct DomainRouteStep {
    std::size_t orientation{};
    Path incomingPath;
    Vec3 entry{};
    Vec3 exit{};
};

struct DomainRoute {
    DomainRoute() = default;
    explicit DomainRoute(foundation_detail::BudgetMemoryResource* memory)
        : steps(foundation_detail::BudgetAllocator<DomainRouteStep>{memory}) {}
    foundation_detail::BudgetVector<DomainRouteStep> steps;
    NavProviderId goalProvider{};
    Vec3 goalRequest{};
    Path goalPath;
};

struct DomainRouteSearchResult {
    PathStatus status{PathStatus::invalidRequest};
    std::string message;
    DomainRoute route;
    std::size_t expansions{};
    ProviderQueryReadSet readSet;

    [[nodiscard]] explicit operator bool() const noexcept {
        return status == PathStatus::success || status == PathStatus::partial;
    }
};

class MultiDomainRouteSearch final {
public:
    [[nodiscard]] static DomainRouteSearchResult
    find(const MultiDomainGraph& graph,
         Vec3 start,
         Vec3 goal,
         const QueryOptions& queryOptions,
         const MultiDomainSettings& settings,
         foundation_detail::BudgetMemoryResource* memory);
};

} // namespace beyond_the_stars::multi_domain_detail
