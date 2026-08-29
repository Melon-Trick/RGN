#pragma once

#include <BeyondTheStars/Navigation/Providers/MultiDomain/MultiDomainRouteSearch.h>

namespace beyond_the_stars::multi_domain_detail {

class MultiDomainPathAssembler final {
public:
    [[nodiscard]] static MultiDomainPathResult assemble(
        const MultiDomainGraph& graph, DomainRouteSearchResult search);
};

} // namespace beyond_the_stars::multi_domain_detail
