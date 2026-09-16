#pragma once
#include <beyond_the_stars/planning/core/query_options.h>

#include <utility>

namespace beyond_the_stars {
/// Callback-local query policy. The full settings remain available for domain-specific options.
class QuerySetup final {
public:
    QuerySetup& settings(QueryOptions value) {
        value_ = std::move(value);
        return *this;
    }
    QuerySetup& algorithm(SearchAlgorithm value) {
        value_.search.algorithm = value;
        return *this;
    }
    QuerySetup& search(SearchPolicy value) {
        value_.search = value;
        return *this;
    }
    QuerySetup& traversal(TraversalPolicy value) {
        value_.traversal = value;
        return *this;
    }
    QuerySetup& postProcessing(PostProcessPolicy value) {
        value_.postProcessing = value;
        return *this;
    }
    QuerySetup& maximumExpandedNodes(std::size_t value) {
        value_.search.maximumExpandedNodes = value;
        return *this;
    }
    /// Requests owned corridor cells with a hard count limit; zero preserves legacy behavior.
    QuerySetup& corridor(std::size_t maximumCells) {
        value_.postProcessing.corridor(maximumCells);
        return *this;
    }

private:
    friend class NavigationPlanner;
    QueryOptions value_;
};
} // namespace beyond_the_stars
