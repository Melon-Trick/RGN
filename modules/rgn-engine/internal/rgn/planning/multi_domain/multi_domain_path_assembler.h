#pragma once

#include <rgn/planning/multi_domain/multi_domain_route_search.h>

namespace rgn::multi_domain_detail {

class MultiDomainPathAssembler final {
public:
    [[nodiscard]] static MultiDomainPathResult assemble(const MultiDomainGraph& graph,
                                                        DomainRouteSearchResult search);
};

} // namespace rgn::multi_domain_detail
