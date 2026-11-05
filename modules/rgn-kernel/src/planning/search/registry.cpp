// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/search_registry.h>
#include <rgn/planning/incremental_search.h>
#include "builtins.h"
#include <new>
#include <utility>

namespace rgn {
SearchRegistry::SearchRegistry() {
    factories_.emplace(searchAlgorithms::aStar, search_detail::makeAStar);
    factories_.emplace(searchAlgorithms::dijkstra, search_detail::makeDijkstra);
}
bool SearchRegistry::add(std::string key, SearchFactory factory) {
    if (key.empty() || !factory)
        return false;
    return factories_.emplace(std::move(key), std::move(factory)).second;
}
SearchCreation SearchRegistry::create(std::string_view key,
                                      SearchSpace& source,
                                      SearchState start,
                                      WorkBudget& work,
                                      SearchLimits limits,
                                      std::pmr::memory_resource& upstream) const noexcept {
    try {
        const auto found = factories_.find(std::string(key));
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

namespace rgn {
IncrementalSearchRegistry::IncrementalSearchRegistry() {
    factories_.emplace(searchAlgorithms::lpaStar, search_detail::makeLpaStar);
    factories_.emplace(searchAlgorithms::dStarLite, search_detail::makeDStarLite);
    factories_.emplace(searchAlgorithms::dStar, search_detail::makeDStar);
}
bool IncrementalSearchRegistry::add(std::string key, IncrementalSearchFactory factory) {
    return !key.empty() && factory && factories_.emplace(std::move(key), std::move(factory)).second;
}
IncrementalSearchCreation
IncrementalSearchRegistry::create(std::string_view key,
                                  std::shared_ptr<const RevisableSearchGraph> graph,
                                  IncrementalSearchRequest request,
                                  IncrementalSearchLimits limits,
                                  WorkBudget& work,
                                  std::pmr::memory_resource& memory) const noexcept {
    try {
        const auto found = factories_.find(std::string(key));
        if (found == factories_.end())
            return {IncrementalCreationStatus::unknownStrategy, {}};
        if (!graph)
            return {IncrementalCreationStatus::invalidInput, {}};
        auto result = found->second(std::move(graph), request, limits, work, memory);
        if (!result)
            return {IncrementalCreationStatus::invalidFactory, {}};
        return {IncrementalCreationStatus::ready, std::move(result)};
    } catch (const std::bad_alloc&) {
        return {IncrementalCreationStatus::allocationFailure, {}};
    } catch (...) {
        return {IncrementalCreationStatus::callbackFailure, {}};
    }
}
}
