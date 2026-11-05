// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "builtins.h"
#include <new>
#include <utility>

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
