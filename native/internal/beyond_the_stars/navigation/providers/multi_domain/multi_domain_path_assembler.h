#pragma once

#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_route_search.h>

namespace beyond_the_stars::multi_domain_detail {

class MultiDomainPathAssembler final {
public:
    [[nodiscard]] static MultiDomainPathResult assemble(const MultiDomainGraph& graph,
                                                        DomainRouteSearchResult search);
};

} // namespace beyond_the_stars::multi_domain_detail
