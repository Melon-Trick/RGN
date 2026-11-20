// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/search_registry.h>
#include "builtins.h"
#include <new>
#include <utility>

namespace rgn {
SearchRegistry::SearchRegistry() {
    factories_.emplace(searchAlgorithms::aStar, search_detail::makeAStar);
    factories_.emplace(searchAlgorithms::dijkstra, search_detail::makeDijkstra);
    factories_.emplace(searchAlgorithms::thetaStar, search_detail::makeThetaStar);
    factories_.emplace(searchAlgorithms::lazyThetaStar, search_detail::makeLazyThetaStar);
}
bool SearchRegistry::add(std::string key, SearchFactory factory) {
    if (key.empty() || !factory)
        return false;
    return factories_.emplace(std::move(key), std::move(factory)).second;
}
bool SearchRegistry::contains(std::string_view key) const noexcept {
    // For N registered keys of maximum length L (including the input), lookup
    // is expected O(L), worst-case O(N * L), with O(1) temporary memory and no
    // key copy or allocation. This excludes invoking a factory or using its query.
    return factories_.contains(key);
}
SearchCreation SearchRegistry::create(std::string_view key,
                                      SearchSpace& source,
                                      SearchState start,
                                      WorkBudget& work,
                                      SearchLimits limits,
                                      std::pmr::memory_resource& upstream) const noexcept {
    try {
        const auto found = factories_.find(key);
        if (found == factories_.end())
            return {SearchCreationStatus::unknownStrategy, {}};
        auto query = found->second(source, start, work, limits, upstream);
        if (!query)
            return {SearchCreationStatus::invalidFactory, {}};
        return {SearchCreationStatus::ready, std::move(query)};
    } catch (const std::bad_alloc&) {
        return {SearchCreationStatus::allocationFailure, {}};
    } catch (...) {
        return {SearchCreationStatus::callbackFailure, {}};
    }
}
} // namespace rgn
